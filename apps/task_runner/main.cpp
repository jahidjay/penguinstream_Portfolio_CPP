#include "CommandParser.h"
#include "logger/Logger.h"
#include "JobSystem.h"
#include "utils/Simulation.h"

#include <thread>
#include <chrono>

int main(int argc, char* argv[]) {
    CommandParser parser(argc, argv);
    std::string cmd = parser.getCommand();
    auto args = parser.getArguments();

    if (cmd == "run" && !args.empty() && args[0] == "simulation") {
        Logger::log(Logger::INFO, "Running simulation via task runner");
        Simulation::runParticleSimulation(30, 60);

        Logger::log(Logger::INFO, "Dispatching follow-up jobs");
        JobSystem js(2);
        js.enqueue([]() { Logger::log(Logger::INFO, "Job executed"); });
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        js.shutdown();
    } else {
        Logger::log(Logger::ERROR, "Unknown command. Usage: task_runner run simulation");
    }
    return 0;
}