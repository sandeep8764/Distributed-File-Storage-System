#include "common/protocol.hpp"

#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace dcs::common {

bool sendAll(int socket_fd, const void* data, std::size_t length) {
    const auto* buffer = static_cast<const unsigned char*>(data);
    std::size_t total_sent = 0;

    while (total_sent < length) {
        const ssize_t sent = send(socket_fd, buffer + total_sent, length - total_sent, 0);
        if (sent < 0) {
            std::cerr << "send() failed: " << std::strerror(errno) << std::endl;
            return false;
        }
        if (sent == 0) {
            std::cerr << "send() returned 0 unexpectedly." << std::endl;
            return false;
        }
        total_sent += static_cast<std::size_t>(sent);
    }

    return true;
}

bool recvExact(int socket_fd, void* data, std::size_t length) {
    auto* buffer = static_cast<unsigned char*>(data);
    std::size_t total_received = 0;

    while (total_received < length) {
        const ssize_t received = recv(socket_fd, buffer + total_received, length - total_received, 0);
        if (received < 0) {
            std::cerr << "recv() failed: " << std::strerror(errno) << std::endl;
            return false;
        }
        if (received == 0) {
            std::cerr << "Connection closed before full data was received." << std::endl;
            return false;
        }
        total_received += static_cast<std::size_t>(received);
    }

    return true;
}

bool sendHeader(int socket_fd, const RequestHeader& header) {
    return sendAll(socket_fd, &header, sizeof(header));
}

bool recvHeader(int socket_fd, RequestHeader& header) {
    std::memset(&header, 0, sizeof(header));
    return recvExact(socket_fd, &header, sizeof(header));
}

std::string trimString(const char* input, std::size_t input_length) {
    std::string result(input, input_length);
    const std::size_t end = result.find('\0');
    if (end != std::string::npos) {
        result.resize(end);
    }
    while (!result.empty() && (result.back() == '\r' || result.back() == '\n')) {
        result.pop_back();
    }
    return result;
}

}  // namespace dcs::common
