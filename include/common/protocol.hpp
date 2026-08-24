#ifndef DISTRIBUTED_CLOUD_STORAGE_PROTOCOL_HPP
#define DISTRIBUTED_CLOUD_STORAGE_PROTOCOL_HPP

#include <cstddef>
#include <cstdint>
#include <string>

namespace dcs::common {

constexpr std::size_t kChunkSize = 4096;
constexpr std::size_t kCommandLength = 16;
constexpr std::size_t kFilenameLength = 256;

struct RequestHeader {
    char command[kCommandLength];
    char filename[kFilenameLength];
    std::uint64_t payload_size;
};

bool sendAll(int socket_fd, const void* data, std::size_t length);
bool recvExact(int socket_fd, void* data, std::size_t length);
bool sendHeader(int socket_fd, const RequestHeader& header);
bool recvHeader(int socket_fd, RequestHeader& header);
std::string trimString(const char* input, std::size_t input_length);

}  // namespace dcs::common

#endif  // DISTRIBUTED_CLOUD_STORAGE_PROTOCOL_HPP
