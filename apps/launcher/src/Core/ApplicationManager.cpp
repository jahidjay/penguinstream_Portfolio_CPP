#include "ApplicationManager.h"
#include <iostream>
#include <algorithm>
#include <ctime>

/**
 * APPLICATION_MANAGER.CPP
 * =======================
 * 
 * Platform-specific implementations for scanning and launching apps.
 * Uses preprocessor directives to compile different code per platform.
 */

#ifdef _WIN32
    #include <windows.h>
    #include <shellapi.h>
#elif __APPLE__
    #include <unistd.h>
    #include <spawn.h>
    extern char** environ;
#elif __linux__
    #include <unistd.h>
    #include <spawn.h>
    extern char** environ;
#endif

/**
 * EXPLANATION: ScanApplications with Platform-Specific Code
 * 
 * Preprocessor Directives:
 * - #ifdef _WIN32: Code only compiles on Windows
 * - #elif __APPLE__: Code only compiles on macOS
 * - #elif __linux__: Code only compiles on Linux
 * 
 * This is how C++ handles cross-platform differences:
 * - Different APIs on each platform
 * - One source file
 * - Multiple platform-specific binaries
 */
std::vector<Application> ApplicationManager::ScanApplications()
{
#ifdef _WIN32
    return ScanWindowsApplications();
#elif __APPLE__
    return ScanMacApplications();
#elif __linux__
    return ScanLinuxApplications();
#else
    return std::vector<Application>();
#endif
}

/**
 * EXPLANATION: Windows-specific scanning
 * 
 * Windows stores installed apps in Registry:
 * HKEY_LOCAL_MACHINE\Software\Microsoft\Windows\CurrentVersion\Uninstall
 * 
 * Key concepts:
 * - RegOpenKeyEx: Open registry key
 * - RegEnumKeyEx: Iterate registry entries
 * - RegQueryValueEx: Read registry values
 * - Error checking: Each call can fail
 */
std::vector<Application> ApplicationManager::ScanWindowsApplications()
{
    std::vector<Application> apps;

#ifdef _WIN32
    HKEY hKey;
    LONG result = RegOpenKeyExA(
        HKEY_LOCAL_MACHINE,
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall",
        0,
        KEY_READ,
        &hKey
    );

    if (result == ERROR_SUCCESS)
    {
        DWORD index = 0;
        char subkey[256];
        DWORD subkey_size = sizeof(subkey);

        // Iterate through installed applications
        while (RegEnumKeyExA(hKey, index, subkey, &subkey_size, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
        {
            HKEY subkey_handle;
            if (RegOpenKeyExA(hKey, subkey, 0, KEY_READ, &subkey_handle) == ERROR_SUCCESS)
            {
                char display_name[256] = {};
                char install_location[256] = {};
                DWORD name_size = sizeof(display_name);
                DWORD location_size = sizeof(install_location);

                // Query DisplayName
                RegQueryValueExA(subkey_handle, "DisplayName", NULL, NULL,
                                 (LPBYTE)display_name, &name_size);

                // Query InstallLocation
                RegQueryValueExA(subkey_handle, "InstallLocation", NULL, NULL,
                                 (LPBYTE)install_location, &location_size);

                // Only add if we have a name
                if (strlen(display_name) > 0)
                {
                    Application app;
                    app.name = display_name;
                    app.executable_path = install_location;
                    apps.push_back(app);
                }

                RegCloseKey(subkey_handle);
            }

            index++;
            subkey_size = sizeof(subkey);
        }

        RegCloseKey(hKey);
    }
#endif

    std::cout << "Found " << apps.size() << " applications on Windows" << std::endl;
    return apps;
}

/**
 * EXPLANATION: macOS-specific scanning
 * 
 * macOS stores applications in /Applications directory
 * Each app is a "bundle" with .app extension
 * 
 * Key concepts:
 * - Directory iteration
 * - Path manipulation
 * - Info.plist parsing (application metadata)
 */
std::vector<Application> ApplicationManager::ScanMacApplications()
{
    std::vector<Application> apps;

#ifdef __APPLE__
    // Simplified: Just scan /Applications directory
    // In production, would parse .app bundles and Info.plist files
    const char* app_dirs[] = { "/Applications", "/System/Applications" };
    
    for (const auto* dir : app_dirs)
    {
        // Implementation would use opendir/readdir to iterate
        // Filter for .app directories
        // Parse Info.plist or use file system queries
    }
#endif

    std::cout << "Found " << apps.size() << " applications on macOS" << std::endl;
    return apps;
}

/**
 * EXPLANATION: Linux-specific scanning
 * 
 * Linux uses .desktop files for applications:
 * ~/.local/share/applications/
 * /usr/share/applications/
 * 
 * .desktop file format:
 * [Desktop Entry]
 * Name=Application Name
 * Exec=/path/to/executable
 * Icon=application-icon
 * Categories=Development;
 */
std::vector<Application> ApplicationManager::ScanLinuxApplications()
{
    std::vector<Application> apps;

    // Simplified: Would scan ~/.local/share/applications/ and /usr/share/applications/
    // Parse .desktop files and extract Name, Exec, Icon fields
    // Filter for applications with valid executables

    std::cout << "Found " << apps.size() << " applications on Linux" << std::endl;
    return apps;
}

/**
 * EXPLANATION: LaunchApplication - Cross-platform execution
 * 
 * Windows: CreateProcessA - Creates new process
 * macOS/Linux: posix_spawn - POSIX standard
 * 
 * Key concepts:
 * - Different APIs required per-platform
 * - Detach from launcher (child process runs independently)
 * - Error handling critical (app might not exist)
 */
bool ApplicationManager::LaunchApplication(const std::string& executable_path)
{
#ifdef _WIN32
    // EXPLANATION: Windows Process Creation
    // STARTUPINFOA: Describes process startup (window style, etc.)
    // PROCESS_INFORMATION: Receives info about created process
    // CreateProcessA: Creates child process
    
    STARTUPINFOA startup_info = {};
    PROCESS_INFORMATION process_info = {};
    startup_info.cb = sizeof(startup_info);

    BOOL success = CreateProcessA(
        executable_path.c_str(),
        NULL,                    // Command line arguments
        NULL,                    // Process attributes (security)
        NULL,                    // Thread attributes
        FALSE,                   // Inherit handles from parent
        0,                       // Creation flags
        NULL,                    // Environment variables
        NULL,                    // Working directory
        &startup_info,
        &process_info
    );

    if (success)
    {
        // Close handles to avoid resource leak
        CloseHandle(process_info.hProcess);
        CloseHandle(process_info.hThread);
        std::cout << "Launched application: " << executable_path << std::endl;
        return true;
    }
    else
    {
        std::cerr << "Failed to launch: " << executable_path << " (Error: " << GetLastError() << ")" << std::endl;
        return false;
    }

#elif __APPLE__ || __linux__
    // EXPLANATION: POSIX Process Spawning
    // posix_spawn: Standard POSIX way to create process
    // fork/exec: More low-level alternative
    
    pid_t pid;
    char* argv[] = { (char*)executable_path.c_str(), NULL };
    
    int status = posix_spawn(
        &pid,
        executable_path.c_str(),
        NULL,        // File actions (redirects, etc.)
        NULL,        // Spawn attributes
        argv,        // Arguments
        environ      // Environment variables
    );

    if (status == 0)
    {
        std::cout << "Launched application: " << executable_path << std::endl;
        return true;
    }
    else
    {
        std::cerr << "Failed to launch: " << executable_path << " (Error: " << status << ")" << std::endl;
        return false;
    }
#else
    return false;
#endif
}

/**
 * EXPLANATION: SearchApplications - String Search Algorithm
 * 
 * Concepts:
 * - std::find_if: Find elements matching predicate
 * - std::transform: Transform characters (to lowercase)
 * - Case-insensitive search
 * - Substring matching (find() != npos)
 */
std::vector<Application> ApplicationManager::SearchApplications(
    const std::vector<Application>& apps,
    const std::string& query)
{
    std::vector<Application> results;

    // Convert query to lowercase for case-insensitive search
    std::string query_lower = query;
    std::transform(query_lower.begin(), query_lower.end(), query_lower.begin(), ::tolower);

    for (const auto& app : apps)
    {
        std::string name_lower = app.name;
        std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);

        // Check if app name contains search query
        if (name_lower.find(query_lower) != std::string::npos)
        {
            results.push_back(app);
        }
    }

    return results;
}

/**
 * EXPLANATION: AddToFavorites
 * 
 * Simple setter - marks app as favorite
 * Would typically also save to config file
 */
void ApplicationManager::AddToFavorites(Application& app)
{
    app.is_favorite = true;
}

/**
 * EXPLANATION: RemoveFromFavorites
 */
void ApplicationManager::RemoveFromFavorites(Application& app)
{
    app.is_favorite = false;
}

/**
 * EXPLANATION: UpdateLastLaunched
 * 
 * std::time(nullptr): Get current time as timestamp
 * Used for "Recently Launched" sorting
 */
void ApplicationManager::UpdateLastLaunched(Application& app)
{
    app.last_launched = std::time(nullptr);
}
