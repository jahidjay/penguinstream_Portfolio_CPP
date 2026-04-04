#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

/**
 * FILESYSTEM.H
 * =============
 * 
 * EXPLANATION: FileSystem class demonstrates C++ file operations
 * 
 * This utility class provides cross-platform file I/O operations:
 * 1. File Paths - std::filesystem (C++17)
 * 2. Reading Files - std::ifstream
 * 3. Writing Files - std::ofstream
 * 4. File Existence Checks
 * 5. Directory Operations
 * 
 * All methods are static - no instance needed
 */
class FileSystem
{
public:
    /**
     * EXPLANATION: Reading a File
     * 
     * Process:
     * 1. Open file using std::ifstream (input file stream)
     * 2. Check if file opened successfully
     * 3. Read content line by line or all at once
     * 4. File automatically closes when object destroyed (RAII)
     * 
     * RAII = Resource Acquisition Is Initialization
     * - Resources acquired in constructor
     * - Resources released in destructor
     * - Exception-safe
     * 
     * Parameters:
     *   filepath: Path to file to read
     * 
     * Returns:
     *   std::string containing file contents
     * 
     * Throws:
     *   std::runtime_error if file cannot be opened
     */
    static std::string ReadFile(const std::string& filepath);

    /**
     * EXPLANATION: Writing/Creating a File
     * 
     * Process:
     * 1. Open file using std::ofstream (output file stream)
     *    - If file doesn't exist: creates it
     *    - If file exists: truncates it (overwrites!)
     * 2. Write content using << operator
     * 3. File automatically closes (RAII)
     * 4. No need to manually close()
     * 
     * Parameters:
     *   filepath: Path where file will be created/overwritten
     *   content: Data to write
     * 
     * Returns:
     *   bool indicating success
     */
    static bool WriteFile(const std::string& filepath, const std::string& content);

    /**
     * EXPLANATION: Appending to File
     * 
     * Process:
     * 1. Open file with append mode (std::ios::app)
     * 2. Writes go to end of file without overwriting
     * 3. Useful for logs
     * 
     * Parameters:
     *   filepath: File to append to
     *   content: Data to add to end
     * 
     * Returns:
     *   bool indicating success
     */
    static bool AppendToFile(const std::string& filepath, const std::string& content);

    /**
     * EXPLANATION: Deleting a File
     * 
     * Process:
     * 1. Check if file exists (safety)
     * 2. Use std::filesystem::remove() to delete
     * 3. Returns number of files deleted
     * 
     * Parameters:
     *   filepath: File to delete
     * 
     * Returns:
     *   bool indicating success
     */
    static bool DeleteFile(const std::string& filepath);

    /**
     * EXPLANATION: List Files in Directory
     * 
     * Process:
     * 1. Open directory using std::filesystem::directory_iterator
     * 2. Iterate through all entries
     * 3. Filter by file type (regular_file, is_directory, etc.)
     * 4. Collect matching paths
     * 
     * Parameters:
     *   directory_path: Path to directory to scan
     * 
     * Returns:
     *   Vector of file paths in directory
     */
    static std::vector<std::string> ListFilesInDirectory(const std::string& directory_path);

    /**
     * EXPLANATION: Check File Existence
     * 
     * Returns: true if file exists, false otherwise
     */
    static bool FileExists(const std::string& filepath);

    /**
     * EXPLANATION: Get Parent Directory
     * 
     * Example: "/home/user/file.txt" -> "/home/user"
     */
    static std::string GetParentDirectory(const std::string& filepath);

    /**
     * EXPLANATION: Get File Extension
     * 
     * Example: "launcher.exe" -> ".exe"
     */
    static std::string GetFileExtension(const std::string& filepath);

    /**
     * Get file name without directory path
     * Example: "/home/user/file.txt" -> "file.txt"
     */
    static std::string GetFileName(const std::string& filepath);

    /**
     * Create directory if it doesn't exist
     */
    static bool CreateDirectory(const std::string& directory_path);
};
