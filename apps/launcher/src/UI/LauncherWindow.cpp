#include "LauncherWindow.h"
#include <iostream>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

/**
 * LAUNCHER_WINDOW.CPP
 * ===================
 * 
 * Main launcher window implementation.
 * Combines Vulkan, ImGui, and application management.
 */

LauncherWindow::LauncherWindow()
{
}

LauncherWindow::~LauncherWindow()
{
    Shutdown();
}

bool LauncherWindow::Initialize()
{
    if (initialized_)
        return true;

    // Step 1: Create GLFW window context
    if (!CreateWindowContext())
    {
        std::cerr << "Failed to create window" << std::endl;
        return false;
    }

    // Step 2: Initialize Vulkan
    if (!InitializeVulkan())
    {
        std::cerr << "Failed to initialize Vulkan" << std::endl;
        return false;
    }

    // Step 3: Initialize ImGui
    if (!InitializeImGui())
    {
        std::cerr << "Failed to initialize ImGui" << std::endl;
        return false;
    }

    // Step 4: Load configuration
    std::string config_path = "configs/launcher_config.json";
    config_ = ConfigManager::LoadConfig(config_path);

    std::cout << "Launcher window initialized" << std::endl;
    initialized_ = true;
    return true;
}

bool LauncherWindow::CreateWindowContext()
{
    /**
     * EXPLANATION: GLFW Window Creation
     * 
     * glfwInit(): Initialize GLFW library
     * glfwWindowHint(): Set window creation hints
     * glfwCreateWindow(): Create window and OpenGL context
     * 
     * Hints we set:
     * - GLFW_CLIENT_API GLFW_NO_API: No OpenGL, we use Vulkan
     * - GLFW_RESIZABLE: Allow window resize
     */
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    // Tell GLFW not to create OpenGL context (we use Vulkan)
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    // Create window: title, width, height, monitor (nullptr = windowed), share context
    window_ = glfwCreateWindow(config_.window_width, config_.window_height, 
                               "Nimralummah Launcher", nullptr, nullptr);

    if (!window_)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    std::cout << "GLFW window created: " << config_.window_width << "x" << config_.window_height << std::endl;
    return true;
}

bool LauncherWindow::InitializeVulkan()
{
    /**
     * EXPLANATION: Initialize Vulkan Renderer
     * 
     * This sets up the entire Vulkan pipeline:
     * - Instance, Physical Device, Logical Device
     * - Swapchain, RenderPass, Framebuffers
     * - Command Buffers, Synchronization
     */
    vulkan_ = std::make_unique<VulkanRenderer>();
    
    if (!vulkan_->Initialize(window_))
    {
        std::cerr << "Failed to initialize Vulkan" << std::endl;
        return false;
    }

    return true;
}

bool LauncherWindow::InitializeImGui()
{
    /**
     * EXPLANATION: Initialize Dear ImGui
     * 
     * ImGui is an Immediate Mode GUI library
     * - Immediate mode: No retained state, draw every frame
     * - Easy to use: Call ImGui functions to create UI
     * - Works with any renderer: We use Vulkan
     * 
     * Setup process:
     * 1. Create ImGui context
     * 2. Setup platform backend (GLFW handles input)
     * 3. Setup renderer backend (Vulkan handles rendering)
     * 4. Load fonts
     * 5. Configure style
     */

    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup platform backend (GLFW)
    if (!ImGui_ImplGlfw_InitForVulkan(window_, true))
    {
        std::cerr << "Failed to initialize ImGui GLFW backend" << std::endl;
        return false;
    }

    // Setup renderer backend (Vulkan)
    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = vulkan_->GetInstance();
    init_info.PhysicalDevice = vulkan_->GetPhysicalDevice();
    init_info.Device = vulkan_->GetDevice();
    init_info.QueueFamily = 0; // TODO: Get correct queue family
    init_info.Queue = vulkan_->GetGraphicsQueue();
    init_info.PipelineCache = VK_NULL_HANDLE;
    init_info.DescriptorPool = VK_NULL_HANDLE; // TODO: Create descriptor pool
    init_info.Subpass = 0;
    init_info.MinImageCount = 2;
    init_info.ImageCount = vulkan_->GetImageCount();
    init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.Allocator = nullptr;
    init_info.CheckVkResultFn = nullptr;

    if (!ImGui_ImplVulkan_Init(&init_info, vulkan_->GetRenderPass()))
    {
        std::cerr << "Failed to initialize ImGui Vulkan backend" << std::endl;
        return false;
    }

    std::cout << "ImGui initialized" << std::endl;
    return true;
}

bool LauncherWindow::Update()
{
    /**
     * EXPLANATION: Main Loop One Frame
     * 
     * Typical frame cycle:
     * 1. Poll input events (keyboard, mouse)
     * 2. Start ImGui frame
     * 3. Render UI
     * 4. End ImGui frame
     * 5. Begin Vulkan frame
     * 6. Render Vulkan content
     * 7. End Vulkan frame (present)
     */

    // Poll window events (close, resize, input)
    glfwPollEvents();

    if (glfwWindowShouldClose(window_))
        return false;

    // Start ImGui frame
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Render UI
    RenderUI();

    // Render ImGui drawlist
    ImGui::Render();

    // Begin Vulkan frame
    vulkan_->BeginFrame();

    // End Vulkan frame
    vulkan_->EndFrame();

    return true;
}

void LauncherWindow::RenderUI()
{
    /**
     * EXPLANATION: ImGui UI Rendering
     * 
     * This is where you build the launcher UI
     * ImGui works immediately-mode style:
     * - Call functions to set up UI
     * - ImGui returns user interactions
     * 
     * Layout:
     * - Menu bar at top
     * - Search bar
     * - Application grid/list
     * - Favorites sidebar
     */

    // Demo window (for testing)
    bool show_demo = true;
    ImGui::ShowDemoWindow(&show_demo);

    // Main launcher window
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(1280, 720), ImGuiCond_FirstUseEver);

    ImGui::Begin("Nimralummah Launcher", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);

    // Title
    ImGui::Text("Jahid Window");
    ImGui::SameLine();
    if (ImGui::Button("Scan Applications"))
    {
        applications_ =  ApplicationManager::ScanApplications();
        std::cout << "Scanned and found " << applications_.size() << " applications" << std::endl;
    }

    ImGui::Separator();

    // Search bar
    static char search_buffer[256] = {};
    ImGui::InputTextWithHint("##search", "Search applications...", search_buffer, IM_ARRAYSIZE(search_buffer));

    ImGui::Separator();

    // Applications list
    ImGui::Text("Applications (%zu loaded)", applications_.size());
    
    if (ImGui::BeginTable("##apps_table", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
    {
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Path");
        ImGui::TableSetupColumn("Action");
        ImGui::TableHeadersRow();

        for (auto& app : applications_)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%s", app.name.c_str());
            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", app.executable_path.c_str());
            ImGui::TableNextColumn();
            
            std::string button_id = "Launch##" + app.name;
            if (ImGui::Button(button_id.c_str()))
            {
                ApplicationManager::LaunchApplication(app.executable_path);
                ApplicationManager::UpdateLastLaunched(app);
            }
        }

        ImGui::EndTable();
    }

    ImGui::End();
}

void LauncherWindow::CleanupImGui()
{
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void LauncherWindow::Shutdown()
{
    if (!initialized_)
        return;

    CleanupImGui();
    vulkan_->Shutdown();

    if (window_)
    {
        glfwDestroyWindow(window_);
        glfwTerminate();
    }

    initialized_ = false;
    std::cout << "Launcher shutdown" << std::endl;
}

bool LauncherWindow::ShouldClose() const
{
    return !window_ || glfwWindowShouldClose(window_);
}
