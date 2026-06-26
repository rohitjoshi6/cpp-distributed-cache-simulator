#include "TcpServer.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>

TcpServer::TcpServer(std::string host, uint16_t port, Handler handler)
    : host_(std::move(host)), port_(port), handler_(std::move(handler)) {}

TcpServer::~TcpServer() {
    stop();
}

void TcpServer::start() {
    if (running_) {
        return;
    }

    serverFd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd_ < 0) {
        throw std::runtime_error("socket failed: " + std::string(std::strerror(errno)));
    }

    int opt = 1;
    setsockopt(serverFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port_);
    if (host_ == "0.0.0.0" || host_ == "localhost") {
        address.sin_addr.s_addr = host_ == "localhost" ? htonl(INADDR_LOOPBACK) : htonl(INADDR_ANY);
    } else if (inet_pton(AF_INET, host_.c_str(), &address.sin_addr) != 1) {
        close(serverFd_);
        serverFd_ = -1;
        throw std::runtime_error("invalid bind host: " + host_);
    }

    if (bind(serverFd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        close(serverFd_);
        serverFd_ = -1;
        throw std::runtime_error("bind failed on " + host_ + ":" + std::to_string(port_) + ": " +
                                 std::strerror(errno));
    }

    if (listen(serverFd_, 64) < 0) {
        close(serverFd_);
        serverFd_ = -1;
        throw std::runtime_error("listen failed: " + std::string(std::strerror(errno)));
    }

    running_ = true;
    acceptThread_ = std::thread(&TcpServer::acceptLoop, this);
}

void TcpServer::stop() {
    if (!running_ && serverFd_ < 0) {
        return;
    }

    running_ = false;
    if (serverFd_ >= 0) {
        shutdown(serverFd_, SHUT_RDWR);
        close(serverFd_);
        serverFd_ = -1;
    }

    if (acceptThread_.joinable()) {
        acceptThread_.join();
    }
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workers_.clear();
}

bool TcpServer::running() const {
    return running_;
}

void TcpServer::acceptLoop() {
    while (running_) {
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);
        const int clientFd =
            accept(serverFd_, reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (clientFd < 0) {
            if (running_) {
                std::cerr << "accept failed: " << std::strerror(errno) << '\n';
            }
            continue;
        }
        workers_.emplace_back(&TcpServer::handleClient, this, clientFd);
    }
}

void TcpServer::handleClient(int clientFd) {
    std::string request;
    char buffer[1024];
    while (true) {
        const ssize_t received = recv(clientFd, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            break;
        }
        request.append(buffer, static_cast<std::size_t>(received));
        if (request.find('\n') != std::string::npos) {
            break;
        }
    }

    std::string response;
    try {
        response = handler_(request);
    } catch (const std::exception& ex) {
        response = std::string("ERROR ") + ex.what();
    }

    if (response.empty() || response.back() != '\n') {
        response.push_back('\n');
    }
    send(clientFd, response.data(), response.size(), 0);
    shutdown(clientFd, SHUT_RDWR);
    close(clientFd);
}
