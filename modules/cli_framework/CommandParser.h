#pragma once

#include <vector>
#include <string>

class CommandParser {
public:
    CommandParser(int argc, char* argv[]);
    std::string getCommand() const;
    std::vector<std::string> getArguments() const;
private:
    std::string command;
    std::vector<std::string> arguments;
};