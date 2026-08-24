#include "storage/file_manager.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace dcs::storage {

namespace fs = std::filesystem;

FileManager::FileManager(std::string storage_directory) : storage_directory_(std::move(storage_directory)) {
    if (!storage_directory_.empty()) {
        std::error_code ec;
        fs::create_directories(storage_directory_, ec);
        if (ec) {
            std::cerr << "Failed to create storage directory: " << ec.message() << std::endl;
        }
    }
}

bool FileManager::setStorageDirectory(const std::string& storage_directory) {
    if (storage_directory.empty()) {
        return false;
    }

    storage_directory_ = storage_directory;
    std::error_code ec;
    fs::create_directories(storage_directory_, ec);
    if (ec) {
        std::cerr << "Failed to create storage directory: " << ec.message() << std::endl;
        return false;
    }

    return true;
}

std::string FileManager::storageDirectory() const {
    return storage_directory_;
}

bool FileManager::fileExists(const std::string& filename) const {
    if (filename.empty()) {
        return false;
    }

    return fs::exists(resolveStoragePath(filename));
}

std::uintmax_t FileManager::fileSize(const std::string& filename) const {
    if (!fileExists(filename)) {
        return 0;
    }

    std::error_code ec;
    const auto size = fs::file_size(resolveStoragePath(filename), ec);
    if (ec) {
        return 0;
    }
    return size;
}

std::vector<std::string> FileManager::listFiles() const {
    std::vector<std::string> files;

    if (!fs::exists(storage_directory_)) {
        return files;
    }

    for (const auto& entry : fs::directory_iterator(storage_directory_)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path().filename().string());
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

bool FileManager::deleteFile(const std::string& filename) {
    if (filename.empty()) {
        return false;
    }

    const auto path = resolveStoragePath(filename);
    std::error_code ec;
    if (fs::exists(path) && fs::remove(path, ec)) {
        return true;
    }

    if (ec) {
        std::cerr << "Failed to delete file: " << ec.message() << std::endl;
    }
    return false;
}

bool FileManager::uploadFile(const std::string& local_path, const std::string& remote_name) {
    if (local_path.empty()) {
        return false;
    }

    std::ifstream input(local_path, std::ios::binary);
    if (!input) {
        std::cerr << "Unable to open local file for upload: " << local_path << std::endl;
        return false;
    }

    const std::string final_name = remote_name.empty() ? fs::path(local_path).filename().string() : remote_name;
    const auto target_path = resolveStoragePath(final_name);

    std::ofstream output(target_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "Unable to open storage target: " << target_path << std::endl;
        return false;
    }

    char buffer[4096];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        output.write(buffer, input.gcount());
    }

    return input.good() || input.eof();
}

bool FileManager::downloadFile(const std::string& remote_name, const std::string& local_path) const {
    if (remote_name.empty() || local_path.empty()) {
        return false;
    }

    if (!fileExists(remote_name)) {
        return false;
    }

    std::ifstream input(resolveStoragePath(remote_name), std::ios::binary);
    if (!input) {
        std::cerr << "Unable to read stored file: " << remote_name << std::endl;
        return false;
    }

    std::ofstream output(local_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "Unable to create local download target: " << local_path << std::endl;
        return false;
    }

    char buffer[4096];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        output.write(buffer, input.gcount());
    }

    return output.good();
}

bool FileManager::writeDataFromSocket(int socket_fd, const std::string& filename, std::uint64_t expected_size) {
    if (socket_fd < 0 || filename.empty()) {
        return false;
    }

    const auto target_path = resolveStoragePath(filename);
    std::ofstream output(target_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "Failed to create destination file: " << target_path << std::endl;
        return false;
    }

    std::uint64_t total_written = 0;
    char buffer[4096];

    while (total_written < expected_size) {
        const std::size_t remaining = static_cast<std::size_t>(std::min<std::uint64_t>(expected_size - total_written, sizeof(buffer)));
        const ssize_t received = recv(socket_fd, buffer, remaining, 0);
        if (received < 0) {
            std::cerr << "recv() failed while writing file: " << std::strerror(errno) << std::endl;
            return false;
        }
        if (received == 0) {
            std::cerr << "Connection closed before transfer completed." << std::endl;
            return false;
        }

        output.write(buffer, received);
        if (!output) {
            std::cerr << "Failed to write file data." << std::endl;
            return false;
        }

        total_written += static_cast<std::uint64_t>(received);
    }

    return total_written == expected_size;
}

bool FileManager::sendFileToSocket(int socket_fd, const std::string& filename) const {
    if (socket_fd < 0 || filename.empty()) {
        return false;
    }

    if (!fileExists(filename)) {
        std::cerr << "File does not exist: " << filename << std::endl;
        return false;
    }

    std::ifstream input(resolveStoragePath(filename), std::ios::binary);
    if (!input) {
        std::cerr << "Unable to open stored file: " << filename << std::endl;
        return false;
    }

    char buffer[4096];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        const std::streamsize count = input.gcount();
        std::size_t total_sent = 0;

        while (total_sent < static_cast<std::size_t>(count)) {
            const ssize_t sent = send(socket_fd, buffer + total_sent, static_cast<std::size_t>(count) - total_sent, 0);
            if (sent < 0) {
                std::cerr << "send() failed while sending file: " << std::strerror(errno) << std::endl;
                return false;
            }
            if (sent == 0) {
                std::cerr << "send() returned 0 unexpectedly while sending file." << std::endl;
                return false;
            }
            total_sent += static_cast<std::size_t>(sent);
        }
    }

    return true;
}

std::string FileManager::resolveStoragePath(const std::string& filename) const {
    return fs::path(storage_directory_) / safeFileName(filename);
}

std::string FileManager::safeFileName(const std::string& filename) const {
    if (filename.empty()) {
        return "";
    }

    std::string safe = filename;
    const std::string invalid_chars = "/\\:*?\"<>|";
    for (char& ch : safe) {
        if (invalid_chars.find(ch) != std::string::npos) {
            ch = '_';
        }
    }
    return safe;
}

}  // namespace dcs::storage
