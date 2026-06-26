#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <vector>

class TcpServer {
public:
    using Handler = std::function<std::string(const std::string&)>;

    TcpServer(std::string host, uint16_t port, Handler handler);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    void start();
    void stop();
    [[nodiscard]] bool running() const;

private:
    void acceptLoop();
    void handleClient(int clientFd);

    std::string host_;
    uint16_t port_;
    Handler handler_;
    std::atomic<bool> running_{false};
    int serverFd_{-1};
    std::thread acceptThread_;
    std::vector<std::thread> workers_;
};
