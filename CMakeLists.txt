cmake_minimum_required(VERSION 3.20)
project(cpp-systems-portfolio VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set output directory for executables
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

# ============================================================================
# CONFIGURATION OPTIONS
# ============================================================================

option(BUILD_CORE "Build core library" ON)
option(BUILD_CLI_FRAMEWORK "Build CLI framework module" ON)
option(BUILD_JOB_SYSTEM "Build job system module" ON)
option(BUILD_SIMULATION "Build simulation app" ON)
option(BUILD_TASK_RUNNER "Build task runner app" ON)
option(BUILD_LAUNCHER "Build launcher app" ON)
option(BUILD_TESTS "Build tests" ON)

# ============================================================================
# CORE LIBRARY
# ============================================================================

if(BUILD_CORE)
    add_library(core STATIC)

    target_sources(core PRIVATE
        core/math/Vector3.cpp
        core/logger/Logger.cpp
        core/utils/Simulation.cpp
    )

    target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
endif()

# ============================================================================
# MODULES
# ============================================================================

if(BUILD_CLI_FRAMEWORK)
    add_library(cli_framework STATIC)

    target_sources(cli_framework PRIVATE modules/cli_framework/CommandParser.cpp)

    target_include_directories(cli_framework PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/modules/cli_framework)

    target_link_libraries(cli_framework PUBLIC core)
endif()

if(BUILD_JOB_SYSTEM)
    add_library(job_system STATIC)

    target_sources(job_system PRIVATE modules/job_system/JobSystem.cpp)

    target_include_directories(job_system PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/modules/job_system)

    target_link_libraries(job_system PUBLIC core)
endif()

# ============================================================================
# APPLICATIONS
# ============================================================================

if(BUILD_SIMULATION)
    add_executable(simulation apps/simulation/main.cpp)

    target_link_libraries(simulation PRIVATE core job_system)
endif()

if(BUILD_TASK_RUNNER)
    add_executable(task_runner apps/task_runner/main.cpp)

    target_link_libraries(task_runner PRIVATE core cli_framework job_system)
endif()

if(BUILD_LAUNCHER)
    # FIND REQUIRED PACKAGES
    find_package(glfw3 REQUIRED)
    find_package(Vulkan REQUIRED)

    # IMGUI SETUP
    set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/imgui" CACHE PATH "ImGui directory")

    if(NOT EXISTS "${IMGUI_DIR}/imgui.h")
        message(FATAL_ERROR "ImGui not found at ${IMGUI_DIR}. Please download from https://github.com/ocornut/imgui")
    endif()

    # SOURCE FILES
    set(LAUNCHER_SOURCES
        apps/launcher/Nimralummah.cpp
        apps/launcher/src/UI/LauncherWindow.cpp
        apps/launcher/src/UI/VulkanRenderer.cpp
        apps/launcher/src/Core/ApplicationManager.cpp
        apps/launcher/src/Core/ConfigManager.cpp
        apps/launcher/src/Core/FileSystem.cpp
        apps/launcher/src/Models/Application.h
        apps/launcher/src/Models/LauncherConfig.h
    )

    # ImGui sources
    set(IMGUI_SOURCES
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_demo.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
    )

    # CREATE EXECUTABLE
    add_executable(NimralummahLauncher ${LAUNCHER_SOURCES} ${IMGUI_SOURCES})

    # LINK LIBRARIES
    target_link_libraries(NimralummahLauncher
        PRIVATE
            glfw
            Vulkan::Vulkan
    )

    # INCLUDE DIRECTORIES
    target_include_directories(NimralummahLauncher
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/apps/launcher
            ${CMAKE_CURRENT_SOURCE_DIR}/apps/launcher/src
            ${IMGUI_DIR}
            ${IMGUI_DIR}/backends
            ${Vulkan_INCLUDE_DIRS}
    )
endif()

# ============================================================================
# TESTS
# ============================================================================

if(BUILD_TESTS)
    add_executable(tests tests/test_vector3.cpp)

    target_link_libraries(tests PRIVATE core)
endif()