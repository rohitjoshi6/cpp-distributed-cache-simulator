#pragma once

#include "ConsistentHashRing.h"
#include "TcpClient.h"

#include <cstddef>
#include <string>
#include <vector>

class CacheClient {
public:
    CacheClient(std::vector<NodeInfo> nodes,
                std::size_t replicationFactor = 2,
                std::size_t virtualNodes = 64);

    [[nodiscard]] std::string put(const std::string& key, const std::string& value);
    [[nodiscard]] std::string get(const std::string& key);
    [[nodiscard]] std::string remove(const std::string& key);
    [[nodiscard]] std::string stats();
    [[nodiscard]] std::string health();
    [[nodiscard]] std::vector<NodeInfo> targetsForKey(const std::string& key) const;

    void addNode(const NodeInfo& node);
    void removeNode(const NodeInfo& node);
    [[nodiscard]] std::vector<NodeInfo> nodes() const;

private:
    [[nodiscard]] std::string sendToNode(const NodeInfo& node, const std::string& command) const;

    ConsistentHashRing ring_;
    std::size_t replicationFactor_;
    TcpClient tcp_;
};
