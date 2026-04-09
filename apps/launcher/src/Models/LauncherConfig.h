#pragma once
#include <string>
#include <vector>
#include "Application.h"

/**
 * LAUNCHER_CONFIG.H
 * ==================
 * 
 * EXPLANATION: Configuration Data Model
 * - Holds all launcher settings
 * - Serialized to/from JSON file
 * - Separation of concerns: data structure vs I/O logic
 * 
 * This struct represents the complete launcher state that persists
 * between application sessions.
 */
struct LauncherConfig
{
    // UI Settings
    std::string theme = "dark";           // UI theme: "dark" or "light"
    int window_width = 1280;              // Default window width (pixels)
    int window_height = 720;              // Default window height (pixels)
    std::string language = "en";          // Localization: "en", "es", "fr", etc.
    
    // Application Management
    std::vector<Application> applications;  // All registered applications
    std::vector<std::string> recent_searches;  // User search history
    int max_recent_apps = 10;             // Maximum recent apps to track
    
    // Version (for config file compatibility)
    std::string config_version = "1.0";
};
