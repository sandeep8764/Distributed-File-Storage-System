#ifndef DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_SERVICE_HPP
#define DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_SERVICE_HPP

#include "storage/storage_node.hpp"

#include <cstdint>
#include <string>

namespace dcs::storage {

class StorageNodeService {
public:
    explicit StorageNodeService(StorageNode node);

    bool start();
    void runOnce();
    void stop();

    bool handleHeartbeat();
    bool storeChunk(const std::string& chunk_key, const std::string& data);
    bool retrieveChunk(const std::string& chunk_key, std::string& output) const;
    bool deleteChunk(const std::string& chunk_key);
    std::string healthStatus() const;

private:
    StorageNode node_;
    int server_fd_;
    bool running_;
    std::string storage_directory_;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_SERVICE_HPP
