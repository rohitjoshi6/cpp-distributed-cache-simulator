cmake_minimum_required(VERSION 3.16)
project(cpp_distributed_cache_simulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cache_core
    src/CacheClient.cpp
    src/CacheNode.cpp
    src/CommandParser.cpp
    src/ConsistentHashRing.cpp
    src/TcpClient.cpp
    src/TcpServer.cpp
)

target_include_directories(cache_core PUBLIC include)
target_compile_options(cache_core PRIVATE -Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)
target_link_libraries(cache_core PUBLIC Threads::Threads)

add_executable(cache_node src/main_node.cpp)
target_link_libraries(cache_node PRIVATE cache_core)

add_executable(cache_client src/main_client.cpp)
target_link_libraries(cache_client PRIVATE cache_core)

enable_testing()
add_executable(cache_tests tests/test_runner.cpp)
target_link_libraries(cache_tests PRIVATE cache_core)
add_test(NAME cache_tests COMMAND cache_tests)
