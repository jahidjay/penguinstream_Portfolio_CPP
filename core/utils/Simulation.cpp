#include "Simulation.h"
#include "logger/Logger.h"
#include "math/Vector3.h"

#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace {
struct Particle {
    Vector3 position;
    Vector3 velocity;
};
}

void Simulation::runParticleSimulation(int frames, int fps) {
    Logger::log(Logger::INFO, "Starting simulation");

    std::vector<Particle> particles = {
        {Vector3(0.0f, 0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(1.0f, 1.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f)}
    };

    const float deltaTime = 1.0f / static_cast<float>(fps);
    const std::chrono::milliseconds frameTime(1000 / fps);

    for (int frame = 0; frame < frames; ++frame) {
        const auto start = std::chrono::high_resolution_clock::now();

        for (auto& particle : particles) {
            particle.position = particle.position + particle.velocity * deltaTime;
        }

        for (size_t i = 0; i < particles.size(); ++i) {
            const auto& p = particles[i];
            Logger::log(
                Logger::INFO,
                "Frame " + std::to_string(frame) + " Particle " + std::to_string(i) + " at (" +
                    std::to_string(p.position.x) + ", " + std::to_string(p.position.y) + ", " +
                    std::to_string(p.position.z) + ")");
        }

        const auto end = std::chrono::high_resolution_clock::now();
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        if (elapsed < frameTime) {
            std::this_thread::sleep_for(frameTime - elapsed);
        }
    }

    Logger::log(Logger::INFO, "Simulation ended");
}
