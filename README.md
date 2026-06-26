# cpp-distributed-cache-simulator

A C++17 distributed cache simulator that partitions key-value data across TCP cache nodes with consistent hashing, virtual nodes, replication, concurrent request handling, and read fallback when a primary node is unavailable.

The project is intentionally small enough to run locally in a few terminals, but it models the same routing and failure-handling ideas used by larger distributed cache and storage systems.

## Why This Project Matters

Distributed caches are often the first place engineers encounter the practical tradeoffs of distributed systems: where a key should live, how many copies should exist, what happens when a server disappears, and how clients avoid turning one node failure into a full application outage. This simulator makes those mechanics visible without hiding them behind a framework.

## Core Features

- TCP cache node server with `PUT`, `GET`, `DELETE`, `STATS`, and `HEALTH` commands
- Interactive CLI client for cluster operations
- Consistent hash ring with configurable virtual nodes
- Configurable replication factor, defaulting to 2
- Primary-first reads with replica fallback
- Delete propagation to primary and replica targets
- Multithreaded node server using `std::thread`
- Thread-safe in-memory storage guarded by `std::mutex`
- Health and stats requests for local demos
- Lightweight C++ test runner integrated with CTest

## Distributed Systems Concepts Demonstrated

- Sharding and deterministic key routing
- Consistent hashing
- Virtual nodes for smoother key distribution
- Replication across adjacent ring nodes
- Node join and remove behavior
- Graceful handling of connection failures
- Concurrent request handling
- Separation between storage nodes and routing clients

## Architecture

```mermaid
flowchart LR
    User["CLI user"] --> Client["cache_client<br/>cluster-aware router"]
    Client --> Ring["ConsistentHashRing<br/>virtual nodes"]
    Client --> N1["cache_node<br/>localhost:5001"]
    Client --> N2["cache_node<br/>localhost:5002"]
    Client --> N3["cache_node<br/>localhost:5003"]
    N1 <--> Store1["thread-safe<br/>unordered_map"]
    N2 <--> Store2["thread-safe<br/>unordered_map"]
    N3 <--> Store3["thread-safe<br/>unordered_map"]
```

The cache nodes do not coordinate with each other. The client acts as a simple coordinator: it owns the hash ring, selects the primary and replica targets for a key, and sends TCP commands to the selected nodes.

## Wire Protocol

Each request is a single newline-terminated text command over TCP. Each response is a single newline-terminated text response.

Supported node commands:

```text
PUT <key> <value>
GET <key>
DELETE <key>
STATS
HEALTH
```

Example node responses:

```text
OK STORED
VALUE alice
NOT_FOUND
STATS node=localhost:5001 keys=3
OK
```

## Consistent Hashing

The hash ring maps both virtual node positions and keys into the same hash space. To route a key, the client hashes the key and walks clockwise to the first virtual node. The physical node that owns that virtual node is the primary owner for the key.

When a node is added or removed, only the keys that fall into the affected ring ranges need to move. This is the main benefit over modulo-based sharding, where changing the node count can remap most keys.

This simulator updates the ring immediately for new client operations. It reports that existing data migration is simulated rather than automatically streamed between nodes, keeping the project focused on routing, replication, sockets, and failure behavior.

## Virtual Nodes

Each physical node is represented by many virtual nodes on the ring. Virtual nodes reduce hot spots caused by uneven hash placement because each physical server owns many smaller ranges instead of one large range.

The default is 64 virtual nodes per physical node, configurable in code through `ConsistentHashRing`.

## Replication

The client selects the primary node and then the next unique physical nodes clockwise on the ring until it reaches the configured replication factor.

For a replication factor of 2:

- `PUT` writes to the primary and one replica
- `GET` tries the primary first, then the replica if the primary connection fails or misses
- `DELETE` sends delete commands to both selected targets

If at least one write succeeds, the client returns success with a warning showing any failed replica writes. This makes partial failures visible without making the whole demo brittle.

## Failure Handling

Connection failures are caught and reported as readable `ERROR` responses. The CLI does not crash when a node is down.

For reads, the client tries targets in replica order. If the primary is unavailable but a replica has the key, the response includes the serving replica:

```text
VALUE red (served_by_replica=localhost:5002)
```

`HEALTH` checks are simple request/response probes to each configured node.

## Concurrency Model

Each cache node accepts TCP connections in an accept loop. Every accepted connection is handled by a worker `std::thread`, which processes one command and returns one response. The in-memory key-value map is protected by a `std::mutex`, so concurrent `PUT`, `GET`, and `DELETE` requests do not race.

This is deliberately easy to inspect. A production cache would use a bounded thread pool or async event loop, but one-thread-per-connection keeps the simulator approachable.

## Build Instructions

Requirements:

- CMake 3.16 or newer
- C++17 compiler
- POSIX sockets environment, such as macOS or Linux

Build:

```bash
cmake -S . -B build
cmake --build build
```

## Run Instructions

Start a local 3-node cluster:

```bash
scripts/start_cluster.sh
```

Start the interactive client:

```bash
./build/cache_client localhost:5001 localhost:5002 localhost:5003
```

Stop the local cluster:

```bash
scripts/stop_cluster.sh
```

You can also run a single node manually:

```bash
./build/cache_node localhost 5001
```

## Example Local Cluster Setup

```bash
cmake -S . -B build
cmake --build build
scripts/start_cluster.sh
./build/cache_client localhost:5001 localhost:5002 localhost:5003
```

The cluster script starts:

- Node 1: `localhost:5001`
- Node 2: `localhost:5002`
- Node 3: `localhost:5003`

## Example Commands And Outputs

```text
cpp-distributed-cache-simulator client ready
Commands: put <key> <value>, get <key>, delete <key>, stats, health,
          add-node <host> <port>, remove-node <host> <port>, nodes, exit
> put user:42 Alice
OK replicas_written=2/2
> get user:42
VALUE Alice
> stats
localhost:5001 => STATS node=localhost:5001 keys=1
localhost:5002 => STATS node=localhost:5002 keys=0
localhost:5003 => STATS node=localhost:5003 keys=1
> health
localhost:5001 => OK
localhost:5002 => OK
localhost:5003 => OK
> delete user:42
OK replicas_deleted=2/2
> get user:42
NOT_FOUND [localhost:5003 => NOT_FOUND] [localhost:5001 => NOT_FOUND]
```

Simulate a failed node by stopping one `cache_node` process or using `scripts/stop_cluster.sh` and restarting only selected nodes. Reads will continue to try replicas and report connection failures clearly.

## CLI Commands

```text
put <key> <value>
get <key>
delete <key>
stats
health
add-node <host> <port>
remove-node <host> <port>
nodes
exit
```

`add-node` and `remove-node` update the client's local ring. Existing key migration is not automatically performed; the CLI prints that tradeoff when a node is added.

## Testing Instructions

Run the test binary directly:

```bash
./build/cache_tests
```

Or run through CTest:

```bash
ctest --test-dir build --output-on-failure
```

The tests cover:

- Consistent hash ring key placement
- Node add/remove behavior
- Virtual node distribution
- PUT/GET/DELETE behavior
- Replication target selection
- Fallback read from replica when the primary is unavailable
- Concurrent requests
- Connection failure handling

## Technical Tradeoffs

- The client owns cluster membership, so different clients could disagree if started with different node lists.
- There is no automatic background rebalancer; node add/remove demonstrates routing changes and documents the migration boundary.
- Replication is best-effort. Partial writes are surfaced as warnings rather than retried indefinitely.
- The TCP protocol is intentionally plain text for debuggability.
- The node server uses one thread per connection, which is simple and useful for learning, but not ideal for very high connection counts.
- Values are whitespace-preserving after the key but are not escaped or length-prefixed.

## Future Improvements

- Add a coordinator process that owns membership and exposes it to clients
- Implement data migration after ring changes
- Add quorum reads and writes
- Support length-prefixed binary protocol frames
- Replace one-thread-per-connection with a bounded worker pool
- Add TTL expiration and eviction policies
- Add persistent snapshots for node restart recovery
- Add richer observability metrics
