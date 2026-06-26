#pragma once

#include "TcpServer.h"

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

class CacheNode {
public:
    CacheNode(std::string host, uint16_t port);

    void start();
    void stop();
    [[nodiscard]] std::string processCommand(const std::string& command);
    [[nodiscard]] std::size_t itemCount() const;

private:
    std::string handlePut(const std::string& key, const std::string& value);
    std::string handleGet(const std::string& key) const;
    std::string handleDelete(const std::string& key);
    std::string stats() const;

    std::string host_;
    uint16_t port_;
    mutable std::mutex mutex_;
    std::unordered_map<std::string, std::string> store_;
    TcpServer server_;
};
