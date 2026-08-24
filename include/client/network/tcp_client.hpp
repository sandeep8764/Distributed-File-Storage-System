#ifndef DISTRIBUTED_CLOUD_STORAGE_TCP_CLIENT_HPP
#define DISTRIBUTED_CLOUD_STORAGE_TCP_CLIENT_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace dcs::client::network {

class TcpClient {
public:
    TcpClient();
    explicit TcpClient(const std::string& server_ip, std::uint16_t port = 8080);
    ~TcpClient();

    bool connectToServer(const std::string& server_ip, std::uint16_t port);
    void close();

    bool uploadFile(const std::string& local_path);
    bool downloadFile(const std::string& filename, const std::string& destination_path);
    std::vector<std::string> listFiles();
    bool deleteFile(const std::string& filename);

private:
    int socket_fd_;
    std::string server_ip_;
    std::uint16_t port_;
};

}  // namespace dcs::client::network

#endif  // DISTRIBUTED_CLOUD_STORAGE_TCP_CLIENT_HPP
