#include "JobSystem.h"
#include "logger/Logger.h"

JobSystem::JobSystem(size_t numThreads) : stop(false) {
    for (size_t i = 0; i < numThreads; ++i) {
        workers.emplace_back([this]() { worker(); });
    }
}

JobSystem::~JobSystem() {
    shutdown();
}

void JobSystem::enqueue(std::function<void()> job) {
    {
        std::unique_lock<std::mutex> lock(queueMutex);
        if (stop) {
            return;
        }
        jobs.push(job);
    }
    condition.notify_one();
}

void JobSystem::shutdown() {
    {
        std::unique_lock<std::mutex> lock(queueMutex);
        stop = true;
    }
    condition.notify_all();
    for (std::thread& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workers.clear();
}

void JobSystem::worker() {
    while (true) {
        std::function<void()> job;
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            condition.wait(lock, [this]() { return !jobs.empty() || stop; });
            if (stop && jobs.empty()) return;
            job = jobs.front();
            jobs.pop();
        }
        job();
    }
}