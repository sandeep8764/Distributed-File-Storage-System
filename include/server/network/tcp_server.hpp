#ifndef DISTRIBUTED_CLOUD_STORAGE_TCP_SERVER_HPP
#define DISTRIBUTED_CLOUD_STORAGE_TCP_SERVER_HPP

#include "common/protocol.hpp"
#include "common/thread_pool.hpp"
#include "storage/file_manager.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace dcs::server::network {

class TcpServer {
public:
    explicit TcpServer(std::uint16_t port = 8080, const std::string& storage_directory = "./storage");
    ~TcpServer();

    bool start();
    void runOnce();
    void stop();

private:
    static constexpr std::size_t kReceiveBufferSize = 4096;

    int server_fd_;
    int client_fd_;
    std::uint16_t port_;
    bool running_;
    dcs::common::ThreadPool thread_pool_;
    dcs::storage::FileManager file_manager_;

    void handleClientRequest(int socket_fd);
    bool handleUpload(int socket_fd, const dcs::common::RequestHeader& header);
    bool handleDownload(int socket_fd, const dcs::common::RequestHeader& header);
    bool handleList(int socket_fd);
    bool handleDelete(int socket_fd, const dcs::common::RequestHeader& header);
};

}  // namespace dcs::server::network

#endif  // DISTRIBUTED_CLOUD_STORAGE_TCP_SERVER_HPP
