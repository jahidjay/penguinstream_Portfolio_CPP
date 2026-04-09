#pragma once
#include <string>
#include "../Models/LauncherConfig.h"

/**
 * CONFIG_MANAGER.H
 * ================
 * 
 * EXPLANATION: ConfigManager
 * - Handles serialization (C++ object -> JSON file)
 * - Handles deserialization (JSON file -> C++ object)
 * - Manages launcher configuration file
 * 
 * Separation of Concerns:
 * - Models (LauncherConfig): Data structure
 * - ConfigManager: Save/Load logic
 * - FileSystem: Low-level file I/O
 * 
 * This pattern makes code maintainable and testable.
 */
class ConfigManager
{
public:
    /**
     * Load configuration from JSON file
     * If file doesn't exist, creates default config
     * 
     * Returns: LauncherConfig struct with settings
     */
    static LauncherConfig LoadConfig(const std::string& config_path);

    /**
     * Save configuration to JSON file
     * 
     * Returns: bool indicating success
     */
    static bool SaveConfig(const LauncherConfig& config, const std::string& config_path);

    /**
     * Create default configuration
     * Used when no config file exists
     * 
     * Returns: LauncherConfig with default values
     */
    static LauncherConfig CreateDefaultConfig();

private:
    /**
     * Convert LauncherConfig -> JSON string
     * Serialization: C++ object to file format
     */
    static std::string ConfigToJson(const LauncherConfig& config);

    /**
     * Convert JSON string -> LauncherConfig
     * Deserialization: File format to C++ object
     */
    static LauncherConfig JsonToConfig(const std::string& json_str);
};
