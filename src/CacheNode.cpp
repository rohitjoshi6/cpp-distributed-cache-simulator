#include "CacheNode.h"

#include "CommandParser.h"

#include <sstream>
#include <utility>

CacheNode::CacheNode(std::string host, uint16_t port)
    : host_(std::move(host)),
      port_(port),
      server_(host_, port_, [this](const std::string& command) { return processCommand(command); }) {}

void CacheNode::start() {
    server_.start();
}

void CacheNode::stop() {
    server_.stop();
}

std::string CacheNode::processCommand(const std::string& command) {
    const auto tokens = CommandParser::split(CommandParser::trim(command));
    if (tokens.empty()) {
        return "ERROR empty command";
    }

    const std::string& op = tokens[0];
    if (op == "PUT") {
        if (tokens.size() < 3) {
            return "ERROR usage: PUT <key> <value>";
        }
        return handlePut(tokens[1], CommandParser::joinTail(tokens, 2));
    }
    if (op == "GET") {
        if (tokens.size() != 2) {
            return "ERROR usage: GET <key>";
        }
        return handleGet(tokens[1]);
    }
    if (op == "DELETE") {
        if (tokens.size() != 2) {
            return "ERROR usage: DELETE <key>";
        }
        return handleDelete(tokens[1]);
    }
    if (op == "STATS") {
        return stats();
    }
    if (op == "HEALTH") {
        return "OK";
    }
    return "ERROR unknown command: " + op;
}

std::size_t CacheNode::itemCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return store_.size();
}

std::string CacheNode::handlePut(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    store_[key] = value;
    return "OK STORED";
}

std::string CacheNode::handleGet(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = store_.find(key);
    if (it == store_.end()) {
        return "NOT_FOUND";
    }
    return "VALUE " + it->second;
}

std::string CacheNode::handleDelete(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto erased = store_.erase(key);
    return erased == 0 ? "NOT_FOUND" : "OK DELETED";
}

std::string CacheNode::stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ostringstream out;
    out << "STATS node=" << host_ << ":" << port_ << " keys=" << store_.size();
    return out.str();
}
