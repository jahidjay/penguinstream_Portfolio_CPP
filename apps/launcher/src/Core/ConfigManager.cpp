#include "ConfigManager.h"
#include "FileSystem.h"
#include <sstream>
#include <iostream>

/**
 * CONFIG_MANAGER.CPP
 * ==================
 * 
 * EXPLANATION: Simple Manual JSON Parsing
 * 
 * In production, use a library (nlohmann/json):
 *   #include <nlohmann/json.hpp>
 *   using json = nlohmann::json;
 * 
 * For learning, we demonstrate manual string manipulation:
 * - String find/replace operations
 * - Error handling
 * - Serialization concepts
 * 
 * JSON Format Example:
 * {
 *   "theme": "dark",
 *   "window_width": 1280,
 *   "window_height": 720,
 *   "language": "en",
 *   "config_version": "1.0"
 * }
 */

LauncherConfig ConfigManager::LoadConfig(const std::string& config_path)
{
    // First check if config file exists
    if (!FileSystem::FileExists(config_path))
    {
        std::cout << "Config file not found. Creating default..." << std::endl;
        LauncherConfig config = CreateDefaultConfig();
        SaveConfig(config, config_path);  // Create file
        return config;
    }

    try
    {
        // Read file content
        std::string json_content = FileSystem::ReadFile(config_path);
        // Parse JSON string into config object
        return JsonToConfig(json_content);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error loading config: " << e.what() << std::endl;
        return CreateDefaultConfig();
    }
}

/**
 * EXPLANATION: SaveConfig
 * 
 * Process:
 * 1. Convert LauncherConfig struct to JSON string
 * 2. Write JSON string to file using FileSystem
 * 3. Return success/failure
 */
bool ConfigManager::SaveConfig(const LauncherConfig& config, const std::string& config_path)
{
    try
    {
        std::string json_str = ConfigToJson(config);
        return FileSystem::WriteFile(config_path, json_str);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error saving config: " << e.what() << std::endl;
        return false;
    }
}

/**
 * EXPLANATION: CreateDefaultConfig
 * 
 * Called when:
 * - First launch (no config exists)
 * - User resets settings
 * - Config file is corrupted
 */
LauncherConfig ConfigManager::CreateDefaultConfig()
{
    LauncherConfig config;
    config.theme = "dark";
    config.window_width = 1280;
    config.window_height = 720;
    config.language = "en";
    config.config_version = "1.0";
    
    // Add default applications (empty for now)
    return config;
}

/**
 * EXPLANATION: ConfigToJson - Serialization
 * 
 * Process:
 * 1. Create stringstream for efficient string building
 * 2. Write JSON properties manually
 * 3. Note: Real projects use nlohmann/json library
 * 
 * JSON is text format:
 * - Key-value pairs: "name": "value"
 * - Braces: { ... }
 * - Commas: separator between pairs
 * - Quotes: around string values
 */
std::string ConfigManager::ConfigToJson(const LauncherConfig& config)
{
    std::stringstream ss;
    
    ss << "{\n";
    ss << "  \"theme\": \"" << config.theme << "\",\n";
    ss << "  \"window_width\": " << config.window_width << ",\n";
    ss << "  \"window_height\": " << config.window_height << ",\n";
    ss << "  \"language\": \"" << config.language << "\",\n";
    ss << "  \"config_version\": \"" << config.config_version << "\"\n";
    ss << "}\n";
    
    return ss.str();
}

/**
 * EXPLANATION: JsonToConfig - Deserialization
 * 
 * Process:
 * 1. Search for JSON key names
 * 2. Extract values between quotes
 * 3. Convert string values to appropriate types
 * 4. Set defaults if parsing fails
 * 
 * This is simplified for learning. Real code would use:
 *   json j = json::parse(json_str);
 *   config.theme = j["theme"].get<std::string>();
 */
LauncherConfig ConfigManager::JsonToConfig(const std::string& json_str)
{
    LauncherConfig config;
    
    // Helper lambda to extract string value
    auto extractString = [&json_str](const std::string& key) -> std::string {
        size_t key_pos = json_str.find("\"" + key + "\"");
        if (key_pos == std::string::npos)
            return "";
        
        size_t colon_pos = json_str.find(":", key_pos);
        size_t value_start = json_str.find("\"", colon_pos);
        if (value_start == std::string::npos)
            return "";
        
        size_t value_end = json_str.find("\"", value_start + 1);
        if (value_end == std::string::npos)
            return "";
        
        return json_str.substr(value_start + 1, value_end - value_start - 1);
    };

    // Helper lambda to extract numeric value
    auto extractNumber = [&json_str](const std::string& key) -> int {
        size_t key_pos = json_str.find("\"" + key + "\"");
        if (key_pos == std::string::npos)
            return 0;
        
        size_t colon_pos = json_str.find(":", key_pos);
        size_t value_start = colon_pos + 1;
        
        // Skip whitespace
        while (value_start < json_str.length() && 
               (json_str[value_start] == ' ' || json_str[value_start] == '\n'))
            value_start++;
        
        size_t value_end = value_start;
        while (value_end < json_str.length() && 
               json_str[value_end] >= '0' && json_str[value_end] <= '9')
            value_end++;
        
        return std::stoi(json_str.substr(value_start, value_end - value_start));
    };

    try
    {
        config.theme = extractString("theme");
        config.window_width = extractNumber("window_width");
        config.window_height = extractNumber("window_height");
        config.language = extractString("language");
        config.config_version = extractString("config_version");
    }
    catch (const std::exception& e)
    {
        std::cerr << "JSON parse error: " << e.what() << std::endl;
    }
    
    return config;
}
