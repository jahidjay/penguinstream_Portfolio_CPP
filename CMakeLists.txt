cmake_minimum_required(VERSION 3.20)
project(cpp-systems-portfolio VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set output directory for executables
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

# Add subdirectories
add_subdirectory(core)
add_subdirectory(modules)
add_subdirectory(apps)
add_subdirectory(tests)