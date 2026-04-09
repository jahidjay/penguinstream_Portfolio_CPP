# Nimralummah Launcher

A modern cross-platform application launcher built with C++, Vulkan, and ImGui.

**Nihid Window** - Your portal to applications

## Architecture

This launcher demonstrates advanced C++ concepts:

### File Structure
```
launcher/
├── Nimralummah.cpp              # Main entry point
├── CMakeLists.txt              # Build configuration
├── src/
│   ├── Models/
│   │   ├── Application.h        # Application data structure
│   │   └── LauncherConfig.h     # Configuration data model
│   ├── Core/
│   │   ├── FileSystem.h/cpp     # Cross-platform file I/O
│   │   ├── ConfigManager.h/cpp  # Configuration management
│   │   └── ApplicationManager.h/cpp # Application scanning & launching
│   └── UI/
│       ├── LauncherWindow.h/cpp # Main window class
│       └── VulkanRenderer.h/cpp # Vulkan rendering
└── configs/
    └── launcher_config.json     # Default configuration
```

## C++ Concepts Demonstrated

### 1. **FileSystem.h/cpp** - File I/O
- `std::ifstream` - Reading files
- `std::ofstream` - Writing files
- `std::filesystem` - Cross-platform file operations
- RAII pattern - Resource management
- Exception handling

### 2. **ConfigManager.h/cpp** - Configuration
- Serialization (C++ → JSON)
- Deserialization (JSON → C++)
- File persistence
- Default value handling

### 3. **ApplicationManager.h/cpp** - Application Management
- Preprocessor directives for platform-specific code
- Windows Registry scanning (Windows)
- Directory iteration (.app bundles on macOS)
- Desktop file parsing (Linux)
- Process creation and execution
- String manipulation and searching

### 4. **VulkanRenderer.h/cpp** - Graphics
- Vulkan instance creation
- Physical device selection
- Logical device creation
- Swapchain management
- Render passes and framebufers
- Command buffer recording
- Synchronization primitives

### 5. **LauncherWindow.h/cpp** - UI Integration
- GLFW window management
- ImGui integration with Vulkan
- Event loop architecture
- RAII object lifecycle

## Building

### Prerequisites

#### Windows
```bash
# Install Vulkan SDK
# Download from: https://www.lunarg.com/vulkan-sdk/

# Install dependencies with vcpkg
vcpkg install glfw3:x64-windows vulkan:x64-windows

# Download ImGui
git clone https://github.com/ocornut/imgui.git ../../../vendor/imgui
```

#### macOS
```bash
# Install dependencies
brew install glfw3 vulkan-loader

# Download ImGui
git clone https://github.com/ocornut/imgui.git ../../../vendor/imgui
```

#### Linux
```bash
# Install dependencies
sudo apt-get install libglfw3-dev vulkan-tools libvulkan-dev

# Download ImGui
git clone https://github.com/ocornut/imgui.git ../../../vendor/imgui
```

### Build Commands

#### Windows (Visual Studio)
```bash
cd c:\Users\Penguinstream\Documents\My_Cpp_Portfolio\cpp-systems-portfolio

cmake -G "Visual Studio 17 2022" -B build `
      -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake"

cmake --build build --config Release

# Run
./build/bin/NimralummahLauncher.exe
```

#### macOS (Xcode)
```bash
cd ~/path/to/cpp-systems-portfolio

cmake -G Xcode -B build
cmake --build build --config Release

# Run
./build/bin/NimralummahLauncher
```

#### Linux (Make)
```bash
cd ~/path/to/cpp-systems-portfolio

cmake -B build
cmake --build build --config Release

# Run
./build/bin/NimralummahLauncher
```

## Features

### Current Features
- ✅ Cross-platform window creation (Windows, macOS, Linux)
- ✅ Vulkan rendering backend
- ✅ ImGui-based UI
- ✅ Configuration file management
- ✅ File I/O utilities

### Planned Features
- 🔄 Application scanning and listing
- 🔄 Application launching
- 🔄 Search functionality
- 🔄 Favorites system
- 🔄 Recent applications tracking
- 🔄 Custom themes
- 🔄 Application categories

## Key C++ Learning Points

1. **Data Structures**: `struct` for simple data
2. **File I/O**: `ifstream`, `ofstream`, `std::filesystem`
3. **String Handling**: `std::string`, string parsing
4. **Collections**: `std::vector`, `std::set`
5. **Memory Management**: RAII, smart pointers
6. **Exception Handling**: `try/catch`
7. **Cross-platform Code**: Preprocessor directives
8. **API Bindings**: Vulkan, GLFW, ImGui
9. **Build Systems**: CMake, platform-specific configuration
10. **Design Patterns**: RAII, separation of concerns

## Configuration

Configuration is stored in `configs/launcher_config.json`:

```json
{
  "theme": "dark",
  "window_width": 1280,
  "window_height": 720,
  "language": "en",
  "config_version": "1.0"
}
```

## Architecture Decisions

### Why Vulkan?
- Modern graphics API
- Cross-platform (Windows, macOS, Linux)
- Educational value
- Performance
- Direct GPU control

### Why ImGui?
- Immediate-mode GUI
- Easy to use for tool applications
- Fast rendering
- Minimal dependencies
- Perfect for launcher UI

### Why Modular Structure?
- Separation of concerns
- Easy to test individual components
- Reusable modules
- Clear organization

## Future Enhancements

1. **JSON Library**: Replace manual JSON parsing with nlohmann/json
2. **Threading**: Async application scanning
3. **Plugin System**: Load third-party plugins
4. **Advanced Themes**: Custom color schemes
5. **Drag and Drop**: Reorder applications
6. **Linux Desktop Integration**: Better .desktop file support
7. **Keyboard Navigation**: Full keyboard UI control

## Development Notes

### Adding New Features

1. Add data to appropriate `Model` struct
2. Implement logic in `Core` module
3. Update `UI` to display/interact
4. Update config if needed

### Testing

```bash
# Create test file
cmake -B build_test -DCMAKE_BUILD_TYPE=Debug
cmake --build build_test

# Run tests
ctest --output-on-failure
```

## License

This project is part of a C++ portfolio. Free to use for educational purposes.

## Author

Jahid - C++ Enthusiast

---

**Nimralummah**: "Jahid Window" - Your gateway to applications

