#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <ctime>

namespace {
std::mutex gLogMutex;
}

void Logger::log(Level level, const std::string& message) {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);

    std::tm localTm {};
#ifdef _WIN32
    localtime_s(&localTm, &time);
#else
    localtime_r(&time, &localTm);
#endif

    std::ostringstream line;
    line << std::put_time(&localTm, "%Y-%m-%d %H:%M:%S") << " ";

    switch (level) {
        case INFO: line << "[INFO] "; break;
        case WARNING: line << "[WARNING] "; break;
        case ERROR: line << "[ERROR] "; break;
    }
    line << message;

    std::lock_guard<std::mutex> lock(gLogMutex);
    std::cout << line.str() << std::endl;
}