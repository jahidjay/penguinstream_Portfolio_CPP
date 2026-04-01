#pragma once

#include <string>

class Logger {
public:
    enum Level { INFO, WARNING, ERROR };
    static void log(Level level, const std::string& message);
};