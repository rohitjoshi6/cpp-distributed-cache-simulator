#include "CacheClient.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>

CacheClient::CacheClient(std::vector<NodeInfo> nodes,
                         std::size_t replicationFactor,
                         std::size_t virtualNodes)
    : ring_(virtualNodes),
      replicationFactor_(replicationFactor == 0 ? 1 : replicationFactor),
      tcp_(800) {
    for (const auto& node : nodes) {
        ring_.addNode(node);
    }
}

std::string CacheClient::put(const std::string& key, const std::string& value) {
    const auto targets = targetsForKey(key);
    if (targets.empty()) {
        return "ERROR cluster has no nodes";
    }

    std::size_t success = 0;
    std::ostringstream errors;
    for (const auto& node : targets) {
        const auto response = sendToNode(node, "PUT " + key + " " + value);
        if (response.rfind("OK", 0) == 0) {
            ++success;
        } else {
            errors << " [" << node.id() << " => " << response << "]";
        }
    }

    if (success > 0) {
        std::ostringstream out;
        out << "OK replicas_written=" << success << "/" << targets.size();
        if (success != targets.size()) {
            out << " warnings=" << errors.str();
        }
        return out.str();
    }
    return "ERROR write failed on all replicas" + errors.str();
}

std::string CacheClient::get(const std::string& key) {
    const auto targets = targetsForKey(key);
    if (targets.empty()) {
        return "ERROR cluster has no nodes";
    }

    std::ostringstream errors;
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const auto response = sendToNode(targets[i], "GET " + key);
        if (response.rfind("VALUE ", 0) == 0) {
            if (i == 0) {
                return response;
            }
            return response + " (served_by_replica=" + targets[i].id() + ")";
        }
        errors << " [" << targets[i].id() << " => " << response << "]";
    }
    return "NOT_FOUND" + errors.str();
}

std::string CacheClient::remove(const std::string& key) {
    const auto targets = targetsForKey(key);
    if (targets.empty()) {
        return "ERROR cluster has no nodes";
    }

    std::size_t success = 0;
    std::ostringstream errors;
    for (const auto& node : targets) {
        const auto response = sendToNode(node, "DELETE " + key);
        if (response.rfind("OK", 0) == 0 || response == "NOT_FOUND") {
            ++success;
        } else {
            errors << " [" << node.id() << " => " << response << "]";
        }
    }

    std::ostringstream out;
    out << "OK replicas_deleted=" << success << "/" << targets.size();
    if (success != targets.size()) {
        out << " warnings=" << errors.str();
    }
    return out.str();
}

std::string CacheClient::stats() {
    const auto allNodes = nodes();
    if (allNodes.empty()) {
        return "ERROR cluster has no nodes";
    }

    std::ostringstream out;
    for (const auto& node : allNodes) {
        out << node.id() << " => " << sendToNode(node, "STATS") << '\n';
    }
    std::string result = out.str();
    if (!result.empty()) {
        result.pop_back();
    }
    return result;
}

std::string CacheClient::health() {
    const auto allNodes = nodes();
    if (allNodes.empty()) {
        return "ERROR cluster has no nodes";
    }

    std::ostringstream out;
    for (const auto& node : allNodes) {
        out << node.id() << " => " << sendToNode(node, "HEALTH") << '\n';
    }
    std::string result = out.str();
    if (!result.empty()) {
        result.pop_back();
    }
    return result;
}

std::vector<NodeInfo> CacheClient::targetsForKey(const std::string& key) const {
    return ring_.replicasForKey(key, replicationFactor_);
}

void CacheClient::addNode(const NodeInfo& node) {
    ring_.addNode(node);
}

void CacheClient::removeNode(const NodeInfo& node) {
    ring_.removeNode(node);
}

std::vector<NodeInfo> CacheClient::nodes() const {
    return ring_.nodes();
}

std::string CacheClient::sendToNode(const NodeInfo& node, const std::string& command) const {
    try {
        return tcp_.sendRequest(node.host, node.port, command);
    } catch (const std::exception& ex) {
        return std::string("ERROR ") + ex.what();
    }
}
