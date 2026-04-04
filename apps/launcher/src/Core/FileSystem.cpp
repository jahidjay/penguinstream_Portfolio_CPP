#include "FileSystem.h"
#include <iostream>

/**
 * FILESYSTEM.CPP
 * ==============
 * 
 * Complete implementations of file operations with detailed comments
 * explaining C++ concepts.
 */

/**
 * EXPLANATION: ReadFile Implementation
 * 
 * Key Points:
 * - std::ifstream: Input File Stream (reads data FROM file)
 * - ifs.is_open(): Check if file opened successfully
 * - std::getline(): Read entire line including spaces
 * - Loop until EOF (end of file)
 * - Automatic cleanup when ifs goes out of scope (RAII)
 */
std::string FileSystem::ReadFile(const std::string& filepath)
{
    std::ifstream ifs(filepath);  // Open file for reading
    
    // Check if file opened successfully
    if (!ifs.is_open())
    {
        throw std::runtime_error("Cannot open file: " + filepath);
    }
    
    std::stringstream buffer;  // Efficient string building
    buffer << ifs.rdbuf();     // Read entire file at once
    
    // ifs automatically closes here (RAII destructor called)
    return buffer.str();       // Convert stream to string
}

/**
 * EXPLANATION: WriteFile Implementation
 * 
 * Key Points:
 * - std::ofstream: Output File Stream (writes data TO file)
 * - Default mode: Creates new or truncates existing (overwrites!)
 * - Important: Check before writing to not lose data!
 * - << operator: Stream insertion (write to file)
 * - Exception handling: Try-catch for safety
 */
bool FileSystem::WriteFile(const std::string& filepath, const std::string& content)
{
    try
    {
        std::ofstream ofs(filepath);  // Open for writing (creates/truncates)
        
        if (!ofs.is_open())
        {
            std::cerr << "Error: Cannot create file: " << filepath << std::endl;
            return false;
        }
        
        ofs << content;  // Write string to file
        // ofs automatically closes here (good for data integrity)
        
        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during file write: " << e.what() << std::endl;
        return false;
    }
}

/**
 * EXPLANATION: AppendToFile Implementation
 * 
 * Key Points:
 * - std::ios::app: Append mode flag
 * - Seeks to end of file before writing
 * - Safe for multiple writes (logging)
 * - File must exist for append to work
 */
bool FileSystem::AppendToFile(const std::string& filepath, const std::string& content)
{
    try
    {
        // std::ios::app = append mode (write at end without truncating)
        std::ofstream ofs(filepath, std::ios::app);
        
        if (!ofs.is_open())
        {
            std::cerr << "Error: Cannot open file for append: " << filepath << std::endl;
            return false;
        }
        
        ofs << content << "\n";  // Add newline for clarity
        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during file append: " << e.what() << std::endl;
        return false;
    }
}

/**
 * EXPLANATION: DeleteFile Implementation
 * 
 * Key Points:
 * - std::filesystem::remove(): Deletes file or empty directory
 * - Returns number deleted (0 or 1)
 * - Irreversible! No trash/recycle
 * - Check exists() before delete for safety
 */
bool FileSystem::DeleteFile(const std::string& filepath)
{
    try
    {
        if (!fs::exists(filepath))
        {
            std::cerr << "File does not exist: " << filepath << std::endl;
            return false;
        }
        
        // Remove file, returns number of files deleted
        size_t removed = fs::remove(filepath);
        return removed > 0;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        std::cerr << "Filesystem error: " << e.what() << std::endl;
        return false;
    }
}

/**
 * EXPLANATION: ListFilesInDirectory Implementation
 * 
 * Key Points:
 * - std::filesystem::directory_iterator: Iterate directory contents
 * - entry.is_regular_file(): Check if regular file (not directory)
 * - path.string(): Convert path object to string
 * - Recursive option available with recursive_directory_iterator
 */
std::vector<std::string> FileSystem::ListFilesInDirectory(const std::string& directory_path)
{
    std::vector<std::string> files;
    
    try
    {
        // Iterate all entries in directory
        for (const auto& entry : fs::directory_iterator(directory_path))
        {
            // Only include regular files, not subdirectories
            if (entry.is_regular_file())
            {
                files.push_back(entry.path().string());
            }
        }
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        std::cerr << "Error listing directory: " << e.what() << std::endl;
    }
    
    return files;
}

/**
 * EXPLANATION: FileExists Implementation
 * 
 * Key Points:
 * - std::filesystem::exists(): Cross-platform file existence check
 * - Works for both files and directories
 * - Returns bool (true/false)
 */
bool FileSystem::FileExists(const std::string& filepath)
{
    try
    {
        return fs::exists(filepath);
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        std::cerr << "Error checking file existence: " << e.what() << std::endl;
        return false;
    }
}

/**
 * EXPLANATION: GetParentDirectory Implementation
 * 
 * Key Points:
 * - path.parent_path(): Gets parent directory
 * - Cross-platform (handles / and \ automatically)
 * - Use when organizing file structures
 */
std::string FileSystem::GetParentDirectory(const std::string& filepath)
{
    fs::path p(filepath);
    return p.parent_path().string();
}

/**
 * EXPLANATION: GetFileExtension Implementation
 * 
 * Key Points:
 * - path.extension(): Returns file extension as ".ext"
 * - Use for filtering files by type
 * - Case-sensitive on Linux, case-insensitive on Windows
 */
std::string FileSystem::GetFileExtension(const std::string& filepath)
{
    fs::path p(filepath);
    return p.extension().string();
}

/**
 * EXPLANATION: GetFileName Implementation
 * 
 * Key Points:
 * - path.filename(): Returns just the file name
 * - Removes all directory components
 */
std::string FileSystem::GetFileName(const std::string& filepath)
{
    fs::path p(filepath);
    return p.filename().string();
}

/**
 * EXPLANATION: CreateDirectory Implementation
 * 
 * Key Points:
 * - std::filesystem::create_directories(): Create directories recursively
 * - Similar to mkdir -p on Unix
 * - Does not fail if directory already exists
 */
bool FileSystem::CreateDirectory(const std::string& directory_path)
{
    try
    {
        return fs::create_directories(directory_path);
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        std::cerr << "Error creating directory: " << e.what() << std::endl;
        return false;
    }
}
