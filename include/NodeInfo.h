#pragma once

#include <cstdint>
#include <string>

struct NodeInfo {
    std::string host;
    uint16_t port{};

    [[nodiscard]] std::string id() const {
        return host + ":" + std::to_string(port);
    }

    bool operator==(const NodeInfo& other) const {
        return host == other.host && port == other.port;
    }

    bool operator<(const NodeInfo& other) const {
        return id() < other.id();
    }
};
