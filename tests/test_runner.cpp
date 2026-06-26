#include "CacheClient.h"
#include "CacheNode.h"
#include "ConsistentHashRing.h"
#include "TcpClient.h"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
struct TestFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw TestFailure(message);
    }
}

void expectContains(const std::string& value, const std::string& needle) {
    expect(value.find(needle) != std::string::npos,
           "expected '" + value + "' to contain '" + needle + "'");
}

void runTest(const std::string& name, const std::function<void()>& test) {
    try {
        test();
        std::cout << "[PASS] " << name << '\n';
    } catch (const std::exception& ex) {
        std::cout << "[FAIL] " << name << ": " << ex.what() << '\n';
        std::exit(1);
    }
}

void waitForServer() {
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
}

void hashRingPlacementIsStable() {
    ConsistentHashRing ring(32);
    ring.addNode({"localhost", 5001});
    ring.addNode({"localhost", 5002});
    ring.addNode({"localhost", 5003});

    const auto first = ring.primaryForKey("user:42");
    for (int i = 0; i < 20; ++i) {
        expect(ring.primaryForKey("user:42") == first, "primary should be stable");
    }
}

void addRemoveBehavior() {
    ConsistentHashRing ring(16);
    const NodeInfo a{"localhost", 5001};
    const NodeInfo b{"localhost", 5002};
    ring.addNode(a);
    expect(ring.primaryForKey("alpha") == a, "single node should own every key");
    ring.addNode(b);
    expect(ring.size() == 2, "ring should contain two nodes");
    ring.removeNode(a);
    expect(ring.size() == 1, "ring should contain one node after removal");
    expect(ring.primaryForKey("alpha") == b, "remaining node should own key");
}

void virtualNodeDistribution() {
    ConsistentHashRing ring(128);
    ring.addNode({"localhost", 5001});
    ring.addNode({"localhost", 5002});
    ring.addNode({"localhost", 5003});

    std::map<std::string, int> counts;
    for (int i = 0; i < 900; ++i) {
        counts[ring.primaryForKey("key-" + std::to_string(i)).id()]++;
    }

    expect(counts.size() == 3, "all nodes should receive keys");
    for (const auto& [_, count] : counts) {
        expect(count > 150, "virtual nodes should avoid extreme imbalance");
    }
}

void replicationTargetSelection() {
    ConsistentHashRing ring(64);
    ring.addNode({"localhost", 5001});
    ring.addNode({"localhost", 5002});
    ring.addNode({"localhost", 5003});

    const auto replicas = ring.replicasForKey("checkout:1", 2);
    expect(replicas.size() == 2, "replication factor two should select two nodes");
    expect(!(replicas[0] == replicas[1]), "replicas should be unique physical nodes");
}

void nodePutGetDelete() {
    CacheNode node("localhost", 6201);
    node.start();
    waitForServer();

    TcpClient tcp;
    expectContains(tcp.sendRequest("localhost", 6201, "PUT a 1"), "OK");
    expect(tcp.sendRequest("localhost", 6201, "GET a") == "VALUE 1", "GET should return stored value");
    expectContains(tcp.sendRequest("localhost", 6201, "DELETE a"), "OK");
    expect(tcp.sendRequest("localhost", 6201, "GET a") == "NOT_FOUND", "deleted key should miss");

    node.stop();
}

void fallbackReadFromReplica() {
    CacheClient client({{"localhost", 6202}, {"localhost", 6203}}, 2, 32);
    const auto targets = client.targetsForKey("fallback-key");
    expect(targets.size() == 2, "test requires two targets");

    CacheNode replica(targets[1].host, targets[1].port);
    replica.start();
    waitForServer();

    TcpClient tcp;
    expectContains(tcp.sendRequest(targets[1].host, targets[1].port, "PUT fallback-key replica-value"), "OK");
    const auto response = client.get("fallback-key");
    expectContains(response, "VALUE replica-value");
    expectContains(response, "served_by_replica");

    replica.stop();
}

void connectionFailureHandling() {
    CacheClient client({{"localhost", 6299}}, 1);
    const auto response = client.get("missing");
    expectContains(response, "ERROR connection failed");
}

void concurrentRequests() {
    CacheNode node("localhost", 6204);
    node.start();
    waitForServer();

    std::atomic<int> ok{0};
    std::vector<std::thread> threads;
    for (int i = 0; i < 24; ++i) {
        threads.emplace_back([i, &ok]() {
            TcpClient tcp;
            const auto key = "k" + std::to_string(i);
            if (tcp.sendRequest("localhost", 6204, "PUT " + key + " v").rfind("OK", 0) == 0 &&
                tcp.sendRequest("localhost", 6204, "GET " + key) == "VALUE v") {
                ++ok;
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    expect(ok == 24, "all concurrent PUT/GET requests should succeed");
    expect(node.itemCount() == 24, "node should contain all inserted keys");
    node.stop();
}
}

int main() {
    runTest("consistent hash ring key placement", hashRingPlacementIsStable);
    runTest("node add/remove behavior", addRemoveBehavior);
    runTest("virtual node distribution", virtualNodeDistribution);
    runTest("replication target selection", replicationTargetSelection);
    runTest("PUT/GET/DELETE behavior", nodePutGetDelete);
    runTest("fallback read from replica when primary is unavailable", fallbackReadFromReplica);
    runTest("connection failure handling", connectionFailureHandling);
    runTest("concurrent requests", concurrentRequests);
    return 0;
}
