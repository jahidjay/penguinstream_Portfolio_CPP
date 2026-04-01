#include "CommandParser.h"

CommandParser::CommandParser(int argc, char* argv[]) {
    if (argc > 1) {
        command = argv[1];
    }
    for (int i = 2; i < argc; ++i) {
        arguments.push_back(argv[i]);
    }
}

std::string CommandParser::getCommand() const {
    return command;
}

std::vector<std::string> CommandParser::getArguments() const {
    return arguments;
}