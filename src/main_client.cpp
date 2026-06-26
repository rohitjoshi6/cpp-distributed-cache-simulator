#include "CacheClient.h"
#include "CommandParser.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
std::vector<NodeInfo> parseNodes(int argc, char** argv, int start) {
    std::vector<NodeInfo> nodes;
    for (int i = start; i < argc; ++i) {
        const std::string item = argv[i];
        const auto separator = item.rfind(':');
        if (separator == std::string::npos) {
            throw std::runtime_error("node must be host:port: " + item);
        }
        nodes.push_back({item.substr(0, separator),
                         static_cast<uint16_t>(std::stoi(item.substr(separator + 1)))});
    }
    return nodes;
}

void printHelp() {
    std::cout << "Commands: put <key> <value>, get <key>, delete <key>, stats, health,\n"
              << "          add-node <host> <port>, remove-node <host> <port>, nodes, exit\n";
}
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: cache_client [--replication N] <host:port> [host:port...]\n";
        return 1;
    }

    try {
        std::size_t replicationFactor = 2;
        int nodeStart = 1;
        if (std::string(argv[1]) == "--replication") {
            if (argc < 4) {
                std::cerr << "Usage: cache_client [--replication N] <host:port> [host:port...]\n";
                return 1;
            }
            replicationFactor = static_cast<std::size_t>(std::stoul(argv[2]));
            nodeStart = 3;
        }

        CacheClient client(parseNodes(argc, argv, nodeStart), replicationFactor);
        std::cout << "cpp-distributed-cache-simulator client ready\n";
        printHelp();

        std::string line;
        while (std::cout << "> " && std::getline(std::cin, line)) {
            const auto tokens = CommandParser::split(line);
            if (tokens.empty()) {
                continue;
            }

            const auto& command = tokens[0];
            if (command == "exit" || command == "quit") {
                break;
            }
            if (command == "put") {
                if (tokens.size() < 3) {
                    std::cout << "ERROR usage: put <key> <value>\n";
                    continue;
                }
                std::cout << client.put(tokens[1], CommandParser::joinTail(tokens, 2)) << '\n';
            } else if (command == "get") {
                if (tokens.size() != 2) {
                    std::cout << "ERROR usage: get <key>\n";
                    continue;
                }
                std::cout << client.get(tokens[1]) << '\n';
            } else if (command == "delete") {
                if (tokens.size() != 2) {
                    std::cout << "ERROR usage: delete <key>\n";
                    continue;
                }
                std::cout << client.remove(tokens[1]) << '\n';
            } else if (command == "stats") {
                std::cout << client.stats() << '\n';
            } else if (command == "health") {
                std::cout << client.health() << '\n';
            } else if (command == "add-node") {
                if (tokens.size() != 3) {
                    std::cout << "ERROR usage: add-node <host> <port>\n";
                    continue;
                }
                client.addNode({tokens[1], static_cast<uint16_t>(std::stoi(tokens[2]))});
                std::cout << "OK added " << tokens[1] << ":" << tokens[2]
                          << " (existing keys are not migrated automatically in this simulator)\n";
            } else if (command == "remove-node") {
                if (tokens.size() != 3) {
                    std::cout << "ERROR usage: remove-node <host> <port>\n";
                    continue;
                }
                client.removeNode({tokens[1], static_cast<uint16_t>(std::stoi(tokens[2]))});
                std::cout << "OK removed " << tokens[1] << ":" << tokens[2] << '\n';
            } else if (command == "nodes") {
                for (const auto& node : client.nodes()) {
                    std::cout << node.id() << '\n';
                }
            } else if (command == "help") {
                printHelp();
            } else {
                std::cout << "ERROR unknown command\n";
                printHelp();
            }
        }
    } catch (const std::exception& ex) {
        std::cerr << "cache_client failed: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
