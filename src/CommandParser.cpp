#include "CommandParser.h"

#include <sstream>

std::vector<std::string> CommandParser::split(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string CommandParser::trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string CommandParser::joinTail(const std::vector<std::string>& tokens, std::size_t start) {
    std::ostringstream out;
    for (std::size_t i = start; i < tokens.size(); ++i) {
        if (i != start) {
            out << ' ';
        }
        out << tokens[i];
    }
    return out.str();
}
