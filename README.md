# cpp-systems-portfolio

A portfolio-grade C++ project demonstrating modular architecture, clean build setup, and cross-platform compatibility.

## Overview

This project showcases:

- Modular C++ architecture with core libraries and modules
- CMake-based build system supporting Windows, macOS, and Linux
- Core systems: Logger, Vector3 math
- CLI framework for command parsing
- Basic job system with thread pool
- Two sample applications: simulation and task runner

## Folder Structure

- `core/`: Core libraries (math, logger, utils)
- `modules/`: Reusable modules (cli_framework, job_system)
- `apps/`: Executable applications (simulation, task_runner)
- `tests/`: Unit tests
- `scripts/`: Build and run scripts
- `unreal_plugins/`: Unreal Engine 5 C++ plugins (built with Unreal, not CMake). See [unreal_plugins/README.md](unreal_plugins/README.md)

## Build Instructions

### Prerequisites

- CMake >= 3.20
- C++17 compatible compiler (MSVC, Clang, GCC)

### Windows

Run `scripts\build.bat`

PowerShell : 
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\apps\simulation.exe
.\build\apps\task_runner.exe run simulation
.\build\apps\tests.exe

### macOS/Linux

Run `scripts/build.sh`

Or 

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/apps/simulation
./build/apps/task_runner run simulation
./build/apps/tests

This will create a `build/` directory, configure with CMake, and build the project.

Executables will be in `build/apps/`

## Run Instructions

### Simulation

Run `scripts/run_simulation.sh` (Linux/macOS) or `scripts/run_simulation.bat` (Windows)

This runs the particle simulation app.

### Task Runner

`./build/apps/task_runner run simulation`

Parses the command and triggers shared simulation logic.

## Testing

### Build + run tests

- Windows (PowerShell):
  - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`
  - `cmake --build build --config Release`
  - `.\build\Release\tests.exe` (multi-config generators) or `.\build\apps\tests.exe`
- macOS/Linux:
  - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`
  - `cmake --build build`
  - `./build/apps/tests`

### Quick manual smoke checks

- `simulation` should print frame-by-frame particle positions.
- `task_runner run simulation` should run the simulation and job-system follow-up log.

## Modules Description

- **Logger**: Console logging with timestamp and levels (INFO, WARNING, ERROR)
- **Vector3**: 3D vector math with basic operations
- **CommandParser**: Parses command-line arguments
- **JobSystem**: Thread pool for executing jobs asynchronously
- **Simulation**: Fixed-timestep particle simulation
- **Task Runner**: CLI tool using the parser and logger