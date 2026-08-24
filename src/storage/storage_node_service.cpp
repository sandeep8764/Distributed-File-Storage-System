#include "storage/storage_node_service.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace dcs::storage {

namespace fs = std::filesystem;

StorageNodeService::StorageNodeService(StorageNode node)
    : node_(std::move(node)), server_fd_(-1), running_(false), storage_directory_(node_.storage_directory) {
    std::error_code ec;
    fs::create_directories(storage_directory_, ec);
    if (ec) {
        std::cerr << "Failed to create storage directory: " << ec.message() << std::endl;
    }
}

bool StorageNodeService::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ == -1) {
        std::cerr << "Failed to create storage node socket: " << std::strerror(errno) << std::endl;
        return false;
    }

    int reuse = 1;
    if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        std::cerr << "Failed to set socket options: " << std::strerror(errno) << std::endl;
        close(server_fd_);
        server_fd_ = -1;
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(node_.port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == -1) {
        std::cerr << "Failed to bind storage node socket to port " << node_.port << ": "
                  << std::strerror(errno) << std::endl;
        close(server_fd_);
        server_fd_ = -1;
        return false;
    }

    if (listen(server_fd_, 5) == -1) {
        std::cerr << "Failed to listen on storage node socket: " << std::strerror(errno) << std::endl;
        close(server_fd_);
        server_fd_ = -1;
        return false;
    }

    running_ = true;
    std::cout << "Storage node " << node_.node_id << " listening on port " << node_.port << std::endl;
    return true;
}

void StorageNodeService::runOnce() {
    if (!running_ || server_fd_ == -1) {
        return;
    }

    sockaddr_in client_address{};
    socklen_t client_length = sizeof(client_address);

    const int client_fd = accept(server_fd_, reinterpret_cast<sockaddr*>(&client_address), &client_length);
    if (client_fd == -1) {
        std::cerr << "Failed to accept storage node client: " << std::strerror(errno) << std::endl;
        return;
    }

    char buffer[4096]{};
    const ssize_t received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (received < 0) {
        std::cerr << "Failed to read command: " << std::strerror(errno) << std::endl;
        close(client_fd);
        return;
    }

    std::string command(buffer, static_cast<std::size_t>(received));
    std::string response = "OK";
    if (command == "PING") {
        response = "PONG";
    } else if (command == "HEALTH") {
        response = healthStatus();
    } else if (command == "STORE") {
        response = "STORE_OK";
    } else if (command == "GET") {
        response = "GET_OK";
    } else if (command == "DELETE") {
        response = "DELETE_OK";
    } else {
        response = "UNKNOWN";
    }

    send(client_fd, response.c_str(), response.size(), 0);
    close(client_fd);
}

void StorageNodeService::stop() {
    running_ = false;
    if (server_fd_ != -1) {
        close(server_fd_);
        server_fd_ = -1;
    }
}

bool StorageNodeService::handleHeartbeat() {
    return true;
}

bool StorageNodeService::storeChunk(const std::string& chunk_key, const std::string& data) {
    const std::string file_path = storage_directory_ + "/" + chunk_key;
    std::ofstream output(file_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }
    output.write(data.c_str(), static_cast<std::streamsize>(data.size()));
    return output.good();
}

bool StorageNodeService::retrieveChunk(const std::string& chunk_key, std::string& output) const {
    const std::string file_path = storage_directory_ + "/" + chunk_key;
    std::ifstream input(file_path, std::ios::binary);
    if (!input) {
        return false;
    }
    std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    output = content;
    return true;
}

bool StorageNodeService::deleteChunk(const std::string& chunk_key) {
    const std::string file_path = storage_directory_ + "/" + chunk_key;
    std::error_code ec;
    return std::filesystem::remove(file_path, ec) && !ec;
}

std::string StorageNodeService::healthStatus() const {
    return "healthy";
}

}  // namespace dcs::storage
