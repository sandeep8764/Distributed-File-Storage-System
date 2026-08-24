#ifndef DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_MANAGER_HPP
#define DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_MANAGER_HPP

#include "storage/storage_node.hpp"
#include "storage/storage_node_health_monitor.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace dcs::storage {

class StorageNodeSelectionStrategy {
public:
    virtual ~StorageNodeSelectionStrategy() = default;
    virtual std::string selectNode(const std::vector<StorageNode>& nodes) const = 0;
};

class FirstAvailableNodeStrategy : public StorageNodeSelectionStrategy {
public:
    std::string selectNode(const std::vector<StorageNode>& nodes) const override;
};

class StorageNodeManager {
public:
    explicit StorageNodeManager(std::unique_ptr<StorageNodeSelectionStrategy> strategy = std::make_unique<FirstAvailableNodeStrategy>());

    void addNode(const StorageNode& node);
    void removeNode(const std::string& node_id);
    std::vector<StorageNode> nodes() const;
    std::optional<StorageNode> findNode(const std::string& node_id) const;
    std::optional<StorageNode> selectNodeForStorage() const;

    void markNodeHealthy(const std::string& node_id);
    void markNodeUnhealthy(const std::string& node_id);
    void markNodeOffline(const std::string& node_id);
    bool isNodeHealthy(const std::string& node_id) const;

    void performHeartbeatCheck(const std::string& node_id);
    void performHealthChecks();

private:
    std::vector<StorageNode> nodes_;
    std::unique_ptr<StorageNodeSelectionStrategy> strategy_;
    StorageNodeHealthMonitor health_monitor_;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_STORAGE_NODE_MANAGER_HPP
