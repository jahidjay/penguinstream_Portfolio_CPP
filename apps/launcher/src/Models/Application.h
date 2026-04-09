#pragma once
#include <string>
#include <ctime>

/**
 * APPLICATION.H
 * ==============
 * 
 * EXPLANATION: struct vs class
 * - struct: members default to public
 * - Used when data structure is simple
 * - No inheritance or virtual functions needed here
 * 
 * This struct represents a single application that can be launched
 * from the Nimralummah launcher.
 */
struct Application
{
    std::string name;              // Application display name (e.g., "Visual Studio")
    std::string executable_path;   // Full path to executable (e.g., "C:\\Program Files\\VS\\Code.exe")
    std::string icon_path;         // Path to icon image for UI display
    std::string description;       // Short description displayed in launcher
    bool is_favorite = false;      // User-bookmarked applications
    
    // Timestamp for recent apps tracking
    // Used to sort "Recently Launched" section
    time_t last_launched = 0;      
};
