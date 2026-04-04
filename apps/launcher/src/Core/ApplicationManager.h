#pragma once
#include <vector>
#include <string>
#include "../Models/Application.h"

/**
 * APPLICATION_MANAGER.H
 * =====================
 * 
 * EXPLANATION: ApplicationManager
 * - Scans system for installed applications
 * - Searches for specific apps
 * - Launches applications
 * - Manages favorites/recents
 * 
 * Platform-specific code example:
 * - Windows: Registry scanning, CreateProcess
 * - macOS: /Applications directory, posix_spawn
 * - Linux: Desktop files in ~/.local/share/applications
 * 
 * C++ handles platform differences using preprocessor directives:
 *   #ifdef _WIN32       // Windows-specific code
 *   #elif __APPLE__     // macOS-specific code
 *   #elif __linux__     // Linux-specific code
 */
class ApplicationManager
{
public:
    /**
     * Scan system for available applications
     * 
     * Platform-specific implementation:
     * - Windows: Scans Registry
     * - macOS: Scans /Applications directory
     * - Linux: Scans .desktop files
     * 
     * Returns: Vector of found applications
     */
    static std::vector<Application> ScanApplications();

    /**
     * Search applications by name (case-insensitive)
     * 
     * Parameters:
     *   apps: Vector to search in
     *   query: Search term
     * 
     * Returns: Filtered vector of matching applications
     */
    static std::vector<Application> SearchApplications(
        const std::vector<Application>& apps,
        const std::string& query
    );

    /**
     * Launch application
     * 
     * Platform-specific:
     * - Windows: CreateProcessA
     * - macOS/Linux: posix_spawn
     * 
     * Parameters:
     *   executable_path: Full path to executable
     * 
     * Returns: true if successful, false otherwise
     */
    static bool LaunchApplication(const std::string& executable_path);

    /**
     * Add application to favorites
     */
    static void AddToFavorites(Application& app);

    /**
     * Remove from favorites
     */
    static void RemoveFromFavorites(Application& app);

    /**
     * Update last_launched timestamp
     */
    static void UpdateLastLaunched(Application& app);

private:
    // Platform-specific implementations
    static std::vector<Application> ScanWindowsApplications();
    static std::vector<Application> ScanMacApplications();
    static std::vector<Application> ScanLinuxApplications();
};
