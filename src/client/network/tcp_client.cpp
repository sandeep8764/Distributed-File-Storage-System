#include "client/network/tcp_client.hpp"

#include "common/protocol.hpp"
#include "storage/file_manager.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace dcs::client::network {

TcpClient::TcpClient() : socket_fd_(-1), server_ip_("127.0.0.1"), port_(8080) {}

TcpClient::TcpClient(const std::string& server_ip, std::uint16_t port)
    : socket_fd_(-1), server_ip_(server_ip), port_(port) {}

TcpClient::~TcpClient() {
    close();
}

bool TcpClient::connectToServer(const std::string& server_ip, std::uint16_t port) {
    socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd_ == -1) {
        std::cerr << "Failed to create client socket: " << std::strerror(errno) << std::endl;
        return false;
    }

    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(port);
    if (inet_pton(AF_INET, server_ip.c_str(), &server_address.sin_addr) <= 0) {
        std::cerr << "Invalid server IP address: " << server_ip << std::endl;
        close();
        return false;
    }

    if (::connect(socket_fd_, reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == -1) {
        std::cerr << "Failed to connect to server " << server_ip << ":" << port << ": "
                  << std::strerror(errno) << std::endl;
        close();
        return false;
    }

    server_ip_ = server_ip;
    port_ = port;
    return true;
}

void TcpClient::close() {
    if (socket_fd_ != -1) {
        ::close(socket_fd_);
        socket_fd_ = -1;
    }
}

bool TcpClient::uploadFile(const std::string& local_path) {
    if (local_path.empty()) {
        std::cerr << "Upload path is empty." << std::endl;
        return false;
    }

    std::ifstream input(local_path, std::ios::binary);
    if (!input) {
        std::cerr << "Unable to open file for upload: " << local_path << std::endl;
        return false;
    }

    std::filesystem::path path(local_path);
    const std::string filename = path.filename().string();
    std::error_code ec;
    const std::uint64_t file_size = std::filesystem::file_size(local_path, ec);
    if (ec) {
        std::cerr << "Unable to get file size for: " << local_path << std::endl;
        return false;
    }

    dcs::common::RequestHeader header{};
    std::memset(&header, 0, sizeof(header));
    std::snprintf(header.command, sizeof(header.command), "UPLOAD");
    std::snprintf(header.filename, sizeof(header.filename), "%s", filename.c_str());
    header.payload_size = file_size;

    if (!dcs::common::sendHeader(socket_fd_, header)) {
        return false;
    }

    char buffer[dcs::common::kChunkSize];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        const std::streamsize count = input.gcount();
        if (!dcs::common::sendAll(socket_fd_, buffer, static_cast<std::size_t>(count))) {
            return false;
        }
    }

    if (!input.eof()) {
        std::cerr << "Failed to read file completely while uploading." << std::endl;
        return false;
    }

    char response_buffer[128]{};
    const ssize_t received = recv(socket_fd_, response_buffer, sizeof(response_buffer) - 1, 0);
    if (received < 0) {
        std::cerr << "Failed to receive upload acknowledgement: " << std::strerror(errno) << std::endl;
        return false;
    }
    if (received == 0) {
        std::cerr << "Server closed the connection while uploading." << std::endl;
        return false;
    }

    std::cout << "Server response: " << std::string(response_buffer, static_cast<std::size_t>(received))
              << std::endl;
    return true;
}

bool TcpClient::downloadFile(const std::string& filename, const std::string& destination_path) {
    if (filename.empty() || destination_path.empty()) {
        std::cerr << "Filename and destination path are required." << std::endl;
        return false;
    }

    dcs::common::RequestHeader header{};
    std::memset(&header, 0, sizeof(header));
    std::snprintf(header.command, sizeof(header.command), "DOWNLOAD");
    std::snprintf(header.filename, sizeof(header.filename), "%s", filename.c_str());
    header.payload_size = 0;

    if (!dcs::common::sendHeader(socket_fd_, header)) {
        return false;
    }

    dcs::common::RequestHeader response_header{};
    if (!dcs::common::recvHeader(socket_fd_, response_header)) {
        return false;
    }

    const std::string response_command = dcs::common::trimString(response_header.command, sizeof(response_header.command));
    if (response_command != "DOWNLOAD") {
        std::cerr << "Unexpected response command: " << response_command << std::endl;
        return false;
    }

    const std::string file_name = dcs::common::trimString(response_header.filename, sizeof(response_header.filename));
    if (file_name.empty()) {
        std::cerr << "Server did not provide a valid filename." << std::endl;
        return false;
    }

    std::ofstream output(destination_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "Unable to create destination file: " << destination_path << std::endl;
        return false;
    }

    std::uint64_t remaining = response_header.payload_size;
    char buffer[dcs::common::kChunkSize];
    while (remaining > 0) {
        const std::size_t chunk_size = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, sizeof(buffer)));
        const ssize_t received = recv(socket_fd_, buffer, chunk_size, 0);
        if (received < 0) {
            std::cerr << "recv() failed while downloading file: " << std::strerror(errno) << std::endl;
            return false;
        }
        if (received == 0) {
            std::cerr << "Connection closed before download completed." << std::endl;
            return false;
        }

        output.write(buffer, received);
        if (!output) {
            std::cerr << "Failed to write downloaded data to disk." << std::endl;
            return false;
        }

        remaining -= static_cast<std::uint64_t>(received);
    }

    return true;
}

std::vector<std::string> TcpClient::listFiles() {
    dcs::common::RequestHeader header{};
    std::memset(&header, 0, sizeof(header));
    std::snprintf(header.command, sizeof(header.command), "LIST");
    std::snprintf(header.filename, sizeof(header.filename), "%s", "");
    header.payload_size = 0;

    if (!dcs::common::sendHeader(socket_fd_, header)) {
        return {};
    }

    dcs::common::RequestHeader response_header{};
    if (!dcs::common::recvHeader(socket_fd_, response_header)) {
        return {};
    }

    const std::uint64_t response_size = response_header.payload_size;
    std::vector<char> payload(response_size);
    if (response_size > 0) {
        if (!dcs::common::recvExact(socket_fd_, payload.data(), static_cast<std::size_t>(response_size))) {
            return {};
        }
    }

    std::string content(payload.begin(), payload.end());
    std::stringstream stream(content);
    std::vector<std::string> items;
    std::string item;
    while (std::getline(stream, item)) {
        if (!item.empty()) {
            items.push_back(item);
        }
    }
    return items;
}

bool TcpClient::deleteFile(const std::string& filename) {
    if (filename.empty()) {
        std::cerr << "Filename is required for delete." << std::endl;
        return false;
    }

    dcs::common::RequestHeader header{};
    std::memset(&header, 0, sizeof(header));
    std::snprintf(header.command, sizeof(header.command), "DELETE");
    std::snprintf(header.filename, sizeof(header.filename), "%s", filename.c_str());
    header.payload_size = 0;

    if (!dcs::common::sendHeader(socket_fd_, header)) {
        return false;
    }

    char response[128]{};
    const ssize_t received = recv(socket_fd_, response, sizeof(response) - 1, 0);
    if (received < 0) {
        std::cerr << "Failed to receive delete response: " << std::strerror(errno) << std::endl;
        return false;
    }
    if (received == 0) {
        std::cerr << "Server closed the connection during delete." << std::endl;
        return false;
    }

    std::cout << "Server response: " << std::string(response, static_cast<std::size_t>(received))
              << std::endl;
    return true;
}

}  // namespace dcs::client::network
