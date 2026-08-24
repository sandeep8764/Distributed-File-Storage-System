#ifndef DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_HEALTH_MONITOR_HPP
#define DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_HEALTH_MONITOR_HPP

#include "storage/storage_node.hpp"

#include <chrono>
#include <cstdint>
#include <string>

namespace dcs::storage {

class StorageNodeHealthMonitor {
public:
    explicit StorageNodeHealthMonitor(std::chrono::seconds heartbeat_interval = std::chrono::seconds(30));

    bool checkNode(const StorageNode& node) const;
    std::chrono::seconds heartbeatInterval() const;
    void setHeartbeatInterval(std::chrono::seconds interval);

private:
    std::chrono::seconds heartbeat_interval_;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_HEALTH_MONITOR_HPP
