#include "storage/storage_node_health_monitor.hpp"

#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace dcs::storage {

StorageNodeHealthMonitor::StorageNodeHealthMonitor(std::chrono::seconds heartbeat_interval)
    : heartbeat_interval_(heartbeat_interval) {}

bool StorageNodeHealthMonitor::checkNode(const StorageNode& node) const {
    if (node.host.empty() || node.port == 0) {
        return false;
    }

    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        std::cerr << "Unable to create heartbeat socket for node " << node.node_id << std::endl;
        return false;
    }

    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(node.port);

    if (inet_pton(AF_INET, node.host.c_str(), &server_address.sin_addr) <= 0) {
        std::cerr << "Invalid heartbeat address for node " << node.node_id << std::endl;
        close(socket_fd);
        return false;
    }

    timeval timeout{};
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;

    setsockopt(socket_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    const bool connected = connect(socket_fd, reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == 0;
    if (!connected) {
        close(socket_fd);
        return false;
    }

    const std::string request = "PING";
    const ssize_t sent = send(socket_fd, request.c_str(), request.size(), 0);
    if (sent < 0) {
        close(socket_fd);
        return false;
    }

    char buffer[128]{};
    const ssize_t received = recv(socket_fd, buffer, sizeof(buffer) - 1, 0);
    close(socket_fd);

    return received > 0 && std::strcmp(buffer, "PONG") == 0;
}

std::chrono::seconds StorageNodeHealthMonitor::heartbeatInterval() const {
    return heartbeat_interval_;
}

void StorageNodeHealthMonitor::setHeartbeatInterval(std::chrono::seconds interval) {
    heartbeat_interval_ = interval;
}

}  // namespace dcs::storage
