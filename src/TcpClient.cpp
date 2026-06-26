#include "TcpClient.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace {
class FdGuard {
public:
    explicit FdGuard(int fd) : fd_(fd) {}
    ~FdGuard() {
        if (fd_ >= 0) {
            close(fd_);
        }
    }
    int get() const { return fd_; }

private:
    int fd_;
};
}

TcpClient::TcpClient(int timeoutMs) : timeoutMs_(timeoutMs) {}

std::string TcpClient::sendRequest(const std::string& host,
                                   uint16_t port,
                                   const std::string& request) const {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* rawResult = nullptr;
    const std::string service = std::to_string(port);
    const int lookup = getaddrinfo(host.c_str(), service.c_str(), &hints, &rawResult);
    if (lookup != 0) {
        throw std::runtime_error("DNS lookup failed for " + host + ": " + gai_strerror(lookup));
    }

    int fd = -1;
    for (addrinfo* rp = rawResult; rp != nullptr; rp = rp->ai_next) {
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            continue;
        }

        timeval timeout{};
        timeout.tv_sec = timeoutMs_ / 1000;
        timeout.tv_usec = (timeoutMs_ % 1000) * 1000;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        if (connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            break;
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(rawResult);

    if (fd < 0) {
        throw std::runtime_error("connection failed to " + host + ":" + service);
    }

    FdGuard guard(fd);
    std::string payload = request;
    if (payload.empty() || payload.back() != '\n') {
        payload.push_back('\n');
    }

    const char* data = payload.data();
    std::size_t remaining = payload.size();
    while (remaining > 0) {
        const ssize_t sent = send(guard.get(), data, remaining, 0);
        if (sent <= 0) {
            throw std::runtime_error("send failed: " + std::string(std::strerror(errno)));
        }
        data += sent;
        remaining -= static_cast<std::size_t>(sent);
    }

    std::string response;
    char buffer[1024];
    while (true) {
        const ssize_t received = recv(guard.get(), buffer, sizeof(buffer), 0);
        if (received < 0) {
            throw std::runtime_error("receive failed: " + std::string(std::strerror(errno)));
        }
        if (received == 0) {
            break;
        }
        response.append(buffer, static_cast<std::size_t>(received));
        if (response.find('\n') != std::string::npos) {
            break;
        }
    }

    while (!response.empty() && (response.back() == '\n' || response.back() == '\r')) {
        response.pop_back();
    }
    return response;
}
