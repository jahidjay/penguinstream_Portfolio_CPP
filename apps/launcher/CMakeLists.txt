cmake_minimum_required(VERSION 3.20)
project(NimralummahLauncher)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ============================================================================
# FIND REQUIRED PACKAGES
# ============================================================================

# GLFW3 - Cross-platform windowing
find_package(glfw3 REQUIRED)

# Vulkan - Modern graphics API
find_package(Vulkan REQUIRED)

# ============================================================================
# IMGUI SETUP
# ============================================================================
# 
# IMPORTANT: You need to have ImGui headers available
# 
# Installation instructions:
# 
# Windows (using vcpkg):
#   vcpkg install imgui:x64-windows glfw3:x64-windows vulkan:x64-windows
#
# macOS (using Homebrew):
#   brew install glfw3 vulkan-loader
#   # Download ImGui from https://github.com/ocornut/imgui and place in vendor/imgui
#
# Linux (using apt):
#   sudo apt-get install libglfw3-dev vulkan-tools libvulkan-dev
#   # Download ImGui from https://github.com/ocornut/imgui and place in vendor/imgui
#

set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/../../../vendor/imgui" CACHE PATH "ImGui directory")

# Check if ImGui directory exists
if(NOT EXISTS "${IMGUI_DIR}/imgui.h")
    message(FATAL_ERROR "ImGui not found at ${IMGUI_DIR}. Please download from https://github.com/ocornut/imgui")
endif()

# ============================================================================
# SOURCE FILES
# ============================================================================

set(LAUNCHER_SOURCES
    Nimralummah.cpp
    src/UI/LauncherWindow.cpp
    src/UI/VulkanRenderer.cpp
    src/Core/ApplicationManager.cpp
    src/Core/ConfigManager.cpp
    src/Core/FileSystem.cpp
    src/Models/Application.h
    src/Models/LauncherConfig.h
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

# ============================================================================
# CREATE EXECUTABLE
# ============================================================================

add_executable(NimralummahLauncher ${LAUNCHER_SOURCES} ${IMGUI_SOURCES})

# ============================================================================
# LINK LIBRARIES
# ============================================================================

target_link_libraries(NimralummahLauncher
    PRIVATE
        glfw
        Vulkan::Vulkan
)

# ============================================================================
# INCLUDE DIRECTORIES
# ============================================================================

target_include_directories(NimralummahLauncher
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
        ${Vulkan_INCLUDE_DIRS}
)

# ============================================================================
# PLATFORM-SPECIFIC SETTINGS
# ============================================================================

if(MSVC)
    # Windows with Visual Studio
    set_target_properties(NimralummahLauncher PROPERTIES
        WIN32_EXECUTABLE ON
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    target_compile_options(NimralummahLauncher PRIVATE /W4 /permissive-)
    
elseif(APPLE)
    # macOS
    set_target_properties(NimralummahLauncher PROPERTIES
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.jahid.launcher"
        MACOSX_BUNDLE_BUNDLE_NAME "Nimralummah"
    )
    target_link_libraries(NimralummahLauncher PRIVATE 
        "-framework Cocoa" 
        "-framework Foundation"
        "-framework QuartzCore"
    )
    target_compile_options(NimralummahLauncher PRIVATE -Wall -Wextra -Wpedantic)
    
elseif(UNIX)
    # Linux
    target_compile_options(NimralummahLauncher PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================================
# POST-BUILD CONFIGURATION
# ============================================================================

# Copy config files to build output directory
add_custom_command(TARGET NimralummahLauncher POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/configs"
    "${CMAKE_BINARY_DIR}/bin/configs"
    COMMENT "Copying configuration files..."
)

# ============================================================================
# BUILD COMMANDS
# ============================================================================
#
# Windows (Visual Studio):
#   cmake -G "Visual Studio 17 2022" -B build ^
#         -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake"
#   cmake --build build --config Release
#
# macOS (Xcode):
#   cmake -G Xcode -B build
#   cmake --build build --config Release
#
# Linux (Makefile):
#   cmake -B build
#   cmake --build build --config Release
#
# ============================================================================
