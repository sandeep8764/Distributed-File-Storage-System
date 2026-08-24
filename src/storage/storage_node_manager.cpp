#include "storage/storage_node_manager.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace dcs::storage {

std::string FirstAvailableNodeStrategy::selectNode(const std::vector<StorageNode>& nodes) const {
    for (const auto& node : nodes) {
        if (node.status == NodeStatus::healthy) {
            return node.node_id;
        }
    }
    return {};
}

StorageNodeManager::StorageNodeManager(std::unique_ptr<StorageNodeSelectionStrategy> strategy)
    : strategy_(std::move(strategy)) {
    if (!strategy_) {
        strategy_ = std::make_unique<FirstAvailableNodeStrategy>();
    }
}

void StorageNodeManager::addNode(const StorageNode& node) {
    if (std::any_of(nodes_.begin(), nodes_.end(), [&node](const StorageNode& candidate) {
            return candidate.node_id == node.node_id;
        })) {
        return;
    }
    nodes_.push_back(node);
}

void StorageNodeManager::removeNode(const std::string& node_id) {
    nodes_.erase(
        std::remove_if(nodes_.begin(), nodes_.end(), [&node_id](const StorageNode& node) {
            return node.node_id == node_id;
        }),
        nodes_.end());
}

std::vector<StorageNode> StorageNodeManager::nodes() const {
    return nodes_;
}

std::optional<StorageNode> StorageNodeManager::findNode(const std::string& node_id) const {
    auto it = std::find_if(nodes_.begin(), nodes_.end(), [&node_id](const StorageNode& node) {
        return node.node_id == node_id;
    });
    if (it == nodes_.end()) {
        return std::nullopt;
    }
    return *it;
}

std::optional<StorageNode> StorageNodeManager::selectNodeForStorage() const {
    if (!strategy_) {
        return std::nullopt;
    }

    const std::string selection = strategy_->selectNode(nodes_);
    if (selection.empty()) {
        return std::nullopt;
    }

    auto it = std::find_if(nodes_.begin(), nodes_.end(), [&selection](const StorageNode& node) {
        return node.node_id == selection;
    });
    if (it == nodes_.end()) {
        return std::nullopt;
    }
    return *it;
}

void StorageNodeManager::markNodeHealthy(const std::string& node_id) {
    auto it = std::find_if(nodes_.begin(), nodes_.end(), [&node_id](StorageNode& node) {
        return node.node_id == node_id;
    });
    if (it != nodes_.end()) {
        it->status = NodeStatus::healthy;
    }
}

void StorageNodeManager::markNodeUnhealthy(const std::string& node_id) {
    auto it = std::find_if(nodes_.begin(), nodes_.end(), [&node_id](StorageNode& node) {
        return node.node_id == node_id;
    });
    if (it != nodes_.end()) {
        it->status = NodeStatus::unhealthy;
    }
}

void StorageNodeManager::markNodeOffline(const std::string& node_id) {
    auto it = std::find_if(nodes_.begin(), nodes_.end(), [&node_id](StorageNode& node) {
        return node.node_id == node_id;
    });
    if (it != nodes_.end()) {
        it->status = NodeStatus::offline;
    }
}

bool StorageNodeManager::isNodeHealthy(const std::string& node_id) const {
    const auto node = findNode(node_id);
    return node.has_value() && node->status == NodeStatus::healthy;
}

void StorageNodeManager::performHeartbeatCheck(const std::string& node_id) {
    const auto node = findNode(node_id);
    if (!node.has_value()) {
        return;
    }

    if (health_monitor_.checkNode(*node)) {
        markNodeHealthy(node_id);
    } else {
        markNodeUnhealthy(node_id);
    }
}

void StorageNodeManager::performHealthChecks() {
    for (auto& node : nodes_) {
        if (node.heartbeat_enabled) {
            performHeartbeatCheck(node.node_id);
        }
    }
}

}  // namespace dcs::storage
