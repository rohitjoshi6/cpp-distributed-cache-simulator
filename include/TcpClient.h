#pragma once

#include <cstdint>
#include <string>

class TcpClient {
public:
    explicit TcpClient(int timeoutMs = 800);

    [[nodiscard]] std::string sendRequest(const std::string& host,
                                          uint16_t port,
                                          const std::string& request) const;

private:
    int timeoutMs_;
};
