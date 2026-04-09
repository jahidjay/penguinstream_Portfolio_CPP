#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../Core/ConfigManager.h"
#include "../Core/ApplicationManager.h"

class VulkanRenderer;
struct GLFWwindow;

/**
 * LAUNCHER_WINDOW.H
 * =================
 * 
 * EXPLANATION: LauncherWindow - Main Application Class
 * 
 * This class orchestrates:
 * - GLFW window creation
 * - Vulkan rendering initialization
 * - ImGui UI setup
 * - Application lifecycle
 * 
 * Pattern: RAII (Resource Acquisition Is Initialization)
 * - Constructor: Acquire resources
 * - Destructor: Release resources
 * - No manual cleanup needed
 */
class LauncherWindow
{
public:
    LauncherWindow();
    ~LauncherWindow();

    /**
     * Initialize window, Vulkan, ImGui
     * Returns: true if successful
     */
    bool Initialize();

    /**
     * Main render loop
     * Call repeatedly until returns false (window closed)
     */
    bool Update();

    /**
     * Shutdown and cleanup
     */
    void Shutdown();

    /**
     * Check if window should close
     */
    bool ShouldClose() const;

private:
    // Vulkan rendering
    std::unique_ptr<VulkanRenderer> vulkan_;

    // Configuration
    LauncherConfig config_;

    // Applications list
    std::vector<Application> applications_;

    // GLFW window
    GLFWwindow* window_ = nullptr;

    // State
    bool initialized_ = false;

    // Helper functions
    bool CreateWindowContext();
    bool InitializeVulkan();
    bool InitializeImGui();
    void RenderUI();
    void CleanupImGui();
};
