#include "server/network/tcp_server.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace dcs::server::network {

TcpServer::TcpServer(std::uint16_t port, const std::string& storage_directory)
    : server_fd_(-1),
      client_fd_(-1),
      port_(port),
      running_(false),
      thread_pool_(4),
      file_manager_(storage_directory) {}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ == -1) {
        std::cerr << "Failed to create socket: " << std::strerror(errno) << std::endl;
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
    address.sin_port = htons(port_);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == -1) {
        std::cerr << "Failed to bind socket to port " << port_ << ": " << std::strerror(errno)
                  << std::endl;
        close(server_fd_);
        server_fd_ = -1;
        return false;
    }

    if (listen(server_fd_, 5) == -1) {
        std::cerr << "Failed to listen on socket: " << std::strerror(errno) << std::endl;
        close(server_fd_);
        server_fd_ = -1;
        return false;
    }

    running_ = true;
    std::cout << "Server listening on port " << port_ << std::endl;
    return true;
}

void TcpServer::runOnce() {
    if (!running_) {
        return;
    }

    sockaddr_in client_address{};
    socklen_t client_length = sizeof(client_address);

    const int accepted_fd = accept(server_fd_, reinterpret_cast<sockaddr*>(&client_address), &client_length);
    if (accepted_fd == -1) {
        std::cerr << "Failed to accept connection: " << std::strerror(errno) << std::endl;
        return;
    }

    client_fd_ = accepted_fd;
    thread_pool_.enqueue([this, accepted_fd]() {
        handleClientRequest(accepted_fd);
        close(accepted_fd);
    });
}

void TcpServer::handleClientRequest(int socket_fd) {
    dcs::common::RequestHeader header{};
    if (!dcs::common::recvHeader(socket_fd, header)) {
        std::cerr << "Failed to read client request header." << std::endl;
        return;
    }

    const std::string command = dcs::common::trimString(header.command, sizeof(header.command));
    std::cout << "Received command: " << command << std::endl;

    if (command == "UPLOAD") {
        handleUpload(socket_fd, header);
        return;
    }
    if (command == "DOWNLOAD") {
        handleDownload(socket_fd, header);
        return;
    }
    if (command == "LIST") {
        handleList(socket_fd);
        return;
    }
    if (command == "DELETE") {
        handleDelete(socket_fd, header);
        return;
    }

    const std::string error_message = "ERROR: unsupported command";
    send(socket_fd, error_message.c_str(), error_message.size(), 0);
}

bool TcpServer::handleUpload(int socket_fd, const dcs::common::RequestHeader& header) {
    const std::string filename = dcs::common::trimString(header.filename, sizeof(header.filename));
    if (filename.empty()) {
        const std::string error_message = "ERROR: missing filename";
        send(socket_fd, error_message.c_str(), error_message.size(), 0);
        return false;
    }

    if (!file_manager_.writeDataFromSocket(socket_fd, filename, header.payload_size)) {
        const std::string error_message = "ERROR: upload failed";
        send(socket_fd, error_message.c_str(), error_message.size(), 0);
        return false;
    }

    const std::string success_message = "OK: upload complete";
    if (!dcs::common::sendAll(socket_fd, success_message.c_str(), success_message.size())) {
        return false;
    }

    return true;
}

bool TcpServer::handleDownload(int socket_fd, const dcs::common::RequestHeader& header) {
    const std::string filename = dcs::common::trimString(header.filename, sizeof(header.filename));
    if (filename.empty() || !file_manager_.fileExists(filename)) {
        dcs::common::RequestHeader response{};
        std::memset(&response, 0, sizeof(response));
        std::snprintf(response.command, sizeof(response.command), "ERROR");
        std::snprintf(response.filename, sizeof(response.filename), "%s", filename.c_str());
        response.payload_size = 0;
        dcs::common::sendHeader(socket_fd, response);
        return false;
    }

    const std::uint64_t file_size = file_manager_.fileSize(filename);
    dcs::common::RequestHeader response{};
    std::memset(&response, 0, sizeof(response));
    std::snprintf(response.command, sizeof(response.command), "DOWNLOAD");
    std::snprintf(response.filename, sizeof(response.filename), "%s", filename.c_str());
    response.payload_size = file_size;
    if (!dcs::common::sendHeader(socket_fd, response)) {
        return false;
    }

    return file_manager_.sendFileToSocket(socket_fd, filename);
}

bool TcpServer::handleList(int socket_fd) {
    const auto files = file_manager_.listFiles();
    std::ostringstream stream;
    for (const auto& file : files) {
        stream << file << '\n';
    }
    const std::string payload = stream.str();

    dcs::common::RequestHeader response{};
    std::memset(&response, 0, sizeof(response));
    std::snprintf(response.command, sizeof(response.command), "LIST");
    response.payload_size = payload.size();
    if (!dcs::common::sendHeader(socket_fd, response)) {
        return false;
    }
    if (!payload.empty() && !dcs::common::sendAll(socket_fd, payload.c_str(), payload.size())) {
        return false;
    }
    return true;
}

bool TcpServer::handleDelete(int socket_fd, const dcs::common::RequestHeader& header) {
    const std::string filename = dcs::common::trimString(header.filename, sizeof(header.filename));
    const bool deleted = file_manager_.deleteFile(filename);
    const std::string response = deleted ? "OK: file deleted" : "ERROR: delete failed";
    send(socket_fd, response.c_str(), response.size(), 0);
    return deleted;
}

void TcpServer::stop() {
    if (client_fd_ != -1) {
        close(client_fd_);
        client_fd_ = -1;
    }

    if (server_fd_ != -1) {
        close(server_fd_);
        server_fd_ = -1;
    }

    thread_pool_.shutdown();
    running_ = false;
}

}  // namespace dcs::server::network
