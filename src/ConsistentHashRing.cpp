#include "ConsistentHashRing.h"

#include <algorithm>
#include <stdexcept>

ConsistentHashRing::ConsistentHashRing(std::size_t virtualNodes)
    : virtualNodes_(virtualNodes == 0 ? 1 : virtualNodes) {}

void ConsistentHashRing::addNode(const NodeInfo& node) {
    const std::string id = node.id();
    if (!nodeIds_.insert(id).second) {
        return;
    }

    for (std::size_t replica = 0; replica < virtualNodes_; ++replica) {
        ring_[hashKey(id + "#" + std::to_string(replica))] = node;
    }
}

void ConsistentHashRing::removeNode(const NodeInfo& node) {
    const std::string id = node.id();
    if (nodeIds_.erase(id) == 0) {
        return;
    }

    for (auto it = ring_.begin(); it != ring_.end();) {
        if (it->second == node) {
            it = ring_.erase(it);
        } else {
            ++it;
        }
    }
}

bool ConsistentHashRing::empty() const {
    return ring_.empty();
}

std::size_t ConsistentHashRing::size() const {
    return nodeIds_.size();
}

std::size_t ConsistentHashRing::virtualNodeCount() const {
    return virtualNodes_;
}

std::vector<NodeInfo> ConsistentHashRing::nodes() const {
    std::vector<NodeInfo> result;
    result.reserve(nodeIds_.size());
    std::set<std::string> seen;
    for (const auto& [_, node] : ring_) {
        if (seen.insert(node.id()).second) {
            result.push_back(node);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

NodeInfo ConsistentHashRing::primaryForKey(const std::string& key) const {
    if (ring_.empty()) {
        throw std::runtime_error("hash ring has no nodes");
    }

    const auto hash = hashKey(key);
    auto it = ring_.lower_bound(hash);
    if (it == ring_.end()) {
        it = ring_.begin();
    }
    return it->second;
}

std::vector<NodeInfo> ConsistentHashRing::replicasForKey(const std::string& key,
                                                         std::size_t replicationFactor) const {
    std::vector<NodeInfo> result;
    if (ring_.empty() || replicationFactor == 0) {
        return result;
    }

    const std::size_t targetCount = std::min(replicationFactor, nodeIds_.size());
    const auto hash = hashKey(key);
    auto it = ring_.lower_bound(hash);
    if (it == ring_.end()) {
        it = ring_.begin();
    }

    std::set<std::string> seen;
    while (result.size() < targetCount) {
        if (seen.insert(it->second.id()).second) {
            result.push_back(it->second);
        }
        ++it;
        if (it == ring_.end()) {
            it = ring_.begin();
        }
    }
    return result;
}

std::uint64_t ConsistentHashRing::hashKey(const std::string& value) const {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char ch : value) {
        hash ^= ch;
        hash *= 1099511628211ULL;
    }
    hash ^= hash >> 30;
    hash *= 0xbf58476d1ce4e5b9ULL;
    hash ^= hash >> 27;
    hash *= 0x94d049bb133111ebULL;
    hash ^= hash >> 31;
    return hash;
}
