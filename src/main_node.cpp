#include "CacheNode.h"

#include <csignal>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {
volatile std::sig_atomic_t keepRunning = 1;

void handleSignal(int) {
    keepRunning = 0;
}
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: cache_node <host> <port>\n";
        return 1;
    }

    const std::string host = argv[1];
    const auto port = static_cast<uint16_t>(std::stoi(argv[2]));

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    try {
        CacheNode node(host, port);
        node.start();
        std::cout << "cache_node listening on " << host << ":" << port << '\n';
        while (keepRunning) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        node.stop();
    } catch (const std::exception& ex) {
        std::cerr << "cache_node failed: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
