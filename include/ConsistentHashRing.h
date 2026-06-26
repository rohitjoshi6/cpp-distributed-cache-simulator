#pragma once

#include "NodeInfo.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

class ConsistentHashRing {
public:
    explicit ConsistentHashRing(std::size_t virtualNodes = 64);

    void addNode(const NodeInfo& node);
    void removeNode(const NodeInfo& node);
    [[nodiscard]] bool empty() const;
    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::size_t virtualNodeCount() const;
    [[nodiscard]] std::vector<NodeInfo> nodes() const;
    [[nodiscard]] NodeInfo primaryForKey(const std::string& key) const;
    [[nodiscard]] std::vector<NodeInfo> replicasForKey(const std::string& key,
                                                       std::size_t replicationFactor) const;
    [[nodiscard]] std::uint64_t hashKey(const std::string& value) const;

private:
    std::size_t virtualNodes_;
    std::map<std::uint64_t, NodeInfo> ring_;
    std::set<std::string> nodeIds_;
};
