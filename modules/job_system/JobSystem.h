#pragma once

#include <functional>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>

class JobSystem {
public:
    JobSystem(size_t numThreads);
    ~JobSystem();
    void enqueue(std::function<void()> job);
    void shutdown();
private:
    void worker();
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> jobs;
    std::mutex queueMutex;
    std::condition_variable condition;
    bool stop;
};