#pragma once

#include <string>
#include <vector>

class CommandParser {
public:
    static std::vector<std::string> split(const std::string& line);
    static std::string trim(std::string value);
    static std::string joinTail(const std::vector<std::string>& tokens, std::size_t start);
};
