#ifndef DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_HPP
#define DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_HPP

#include <cstdint>
#include <string>

enum class NodeStatus {
    healthy,
    unhealthy,
    offline
};

namespace dcs::storage {

struct StorageNode {
    std::string node_id;
    std::string host;
    std::uint16_t port = 0;
    std::string storage_directory;
    NodeStatus status = NodeStatus::healthy;
    bool heartbeat_enabled = true;
    std::uint32_t heartbeat_interval_seconds = 30;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_HPP
