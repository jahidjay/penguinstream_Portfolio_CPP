/**
 * NIMRALUMMAH.CPP
 * ===============
 * 
 * Main entry point for the Nimralummah Launcher
 * 
 * EXPLANATION: Application Entry Point
 * 
 * The main() function is where every C++ program starts.
 * 
 * Execution flow:
 * 1. OS calls main()
 * 2. main() initializes application
 * 3. main() runs main loop
 * 4. main() cleans up
 * 5. main() returns exit code to OS
 * 
 * Exit codes:
 * - 0: Success
 * - Non-zero: Error (what value indicates what error)
 */

#include "src/UI/LauncherWindow.h"
#include <iostream>

int main()
{
    try
    {
        std::cout << "=== Nimralummah Launcher ===" << std::endl;
        std::cout << "Starting launcher application..." << std::endl;
        std::cout << "" << std::endl;

        /**
         * EXPLANATION: Creating Launcher Window Object
         * 
         * LauncherWindow is defined as a class
         * window is a stack-allocated variable
         * 
         * Stack vs Heap allocation:
         * - Stack: Automatic cleanup when going out of scope
         * - Heap (new/delete): Manual cleanup required
         * 
         * Stack is preferred when size is known: LauncherWindow launcher;
         * Heap useful for unknown sizes or long-lived objects
         * 
         * RAII Pattern:
         * - Constructor: Acquire resources (no resources yet)
         * - Initialize(): Actually acquire resources
         * - Destructor: Release resources (automatic)
         */
        LauncherWindow launcher;

        /**
         * EXPLANATION: Initialize Application
         * 
         * This creates:
         * - GLFW Windows Context
         * - Vulkan Instance, Device, Swapchain
         * - ImGui Context and Backends
         */
        if (!launcher.Initialize())
        {
            std::cerr << "Failed to initialize launcher" << std::endl;
            return 1;  // Return error code
        }

        std::cout << "Launcher initialized successfully" << std::endl;
        std::cout << "" << std::endl;

        /**
         * EXPLANATION: Main Event Loop
         * 
         * This is the core of the application:
         * 1. Read user input (keyboard, mouse, window events)
         * 2. Update game state / UI
         * 3. Render graphics
         * 4. Repeat until user closes window
         * 
         * Loop Behavior:
         * - launcher.Update() returns true: Continue looping
         * - launcher.Update() returns false: Exit loop (window closed)
         * - while loop keeps running until false
         * 
         * Performance:
         * - Loop runs as fast as possible
         * - Vulkan frame rate control: vsync, present mode
         * - ~60 FPS on most systems with FIFO present mode
         */
        while (launcher.Update())
        {
            // One frame rendered here
            // This loop typically runs 16-60 times per second
        }

        std::cout << "" << std::endl;
        std::cout << "Window closed, shutting down..." << std::endl;

        /**
         * EXPLANATION: Cleanup
         * 
         * launcher.Shutdown() explicitly cleans up resources
         * 
         * When launcher goes out of scope:
         * - Destructor ~LauncherWindow() is called
         * - Destructor calls Shutdown() again (safe - idempotent)
         * - All RAII objects clean themselves up
         * 
         * This ensures no resource leaks:
         * - Vulkan objects destroyed
         * - GLFW window destroyed
         * - ImGui cleaned up
         */
        launcher.Shutdown();

        std::cout << "Launcher shut down successfully" << std::endl;
        std::cout << "=== END ===" << std::endl;

        return 0;  // Success exit code
    }
    catch (const std::exception& e)
    {
        /**
         * EXPLANATION: Exception Handling
         * 
         * try/catch: Handle unexpected errors
         * 
         * If any exception is thrown:
         * - Execution jumps to catch block
         * - std::exception provides message
         * - We log and exit gracefully
         */
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;  // Return error code
    }
    catch (...)
    {
        /**
         * EXPLANATION: Catch-all Exception Handler
         * 
         * catch(...) handles ANY exception
         * Even exceptions that don't derive from std::exception
         * (rare, but good practice to be safe)
         */
        std::cerr << "Unknown exception occurred" << std::endl;
        return 1;
    }
}
