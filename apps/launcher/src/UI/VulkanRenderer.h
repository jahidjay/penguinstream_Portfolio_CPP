#pragma once
#include <vulkan/vulkan.h>
#include <glfw3.h>
#include <vector>
#include <memory>
#include <cstring>

/**
 * VULKAN_RENDERER.H
 * =================
 * 
 * EXPLANATION: What is Vulkan?
 * 
 * Vulkan is a low-level graphics API that gives direct GPU control.
 * 
 * Key Differences from OpenGL:
 * ==========================================
 * 
 * OpenGL (High-level):
 * - State machine: Set state, draw
 * - Driver handles optimization
 * - Simpler but less control
 * - Can be slower (overhead)
 * 
 * Vulkan (Low-level):
 * - Explicit: YOU manage everything
 * - YOU optimize for your hardware
 * - More code, better performance potential
 * - YOU handle synchronization
 * 
 * Vulkan Components:
 * ==========================================
 * 1. VkInstance - Connection to Vulkan system
 * 2. VkPhysicalDevice - GPU on the system
 * 3. VkDevice - Logical device (GPU context)
 * 4. VkQueue - Command queue (submit work to GPU)
 * 5. VkSwapchain - Buffers to display on screen
 * 6. VkCommandBuffer - Commands to execute on GPU
 * 7. VkRenderPass - Description of rendering operations
 * 8. VkPipeline - GPU program (vertex/fragment shaders)
 */

class VulkanRenderer
{
public:
    /**
     * Initialize Vulkan
     * Call once during startup
     */
    bool Initialize(GLFWwindow* window);

    /**
     * Clean up Vulkan resources
     * Call once during shutdown
     */
    void Shutdown();

    /**
     * Begin rendering frame
     */
    bool BeginFrame();

    /**
     * End rendering frame and present to screen
     */
    bool EndFrame();

    /**
     * Accessors for ImGui and other systems
     */
    VkInstance GetInstance() const { return instance_; }
    VkPhysicalDevice GetPhysicalDevice() const { return physical_device_; }
    VkDevice GetDevice() const { return device_; }
    VkQueue GetGraphicsQueue() const { return graphics_queue_; }
    VkCommandPool GetCommandPool() const { return command_pool_; }
    VkRenderPass GetRenderPass() const { return render_pass_; }
    VkExtent2D GetSwapchainExtent() const { return swapchain_extent_; }
    uint32_t GetImageCount() const { return static_cast<uint32_t>(swapchain_images_.size()); }

private:
    /**
     * EXPLANATION: Resolution of Vulkan concepts
     * Each function handles one part of initialization
     */
    
    bool CreateInstance();
    bool SelectPhysicalDevice();
    bool CreateLogicalDevice();
    bool CreateSurface();
    bool CreateSwapchain();
    bool CreateRenderPass();
    bool CreateFramebuffers();
    bool CreateCommandPool();
    bool AllocateCommandBuffers();
    bool CreateSynchronizationPrimitives();
    bool RecordCommandBuffers();

    // Handle window resize
    void RecreateSwapchain();

    // Vulkan resources
    VkInstance instance_ = VK_NULL_HANDLE;
    VkPhysicalDevice physical_device_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;

    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkQueue graphics_queue_ = VK_NULL_HANDLE;
    VkQueue present_queue_ = VK_NULL_HANDLE;

    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    std::vector<VkImage> swapchain_images_;
    std::vector<VkImageView> swapchain_image_views_;
    VkFormat swapchain_image_format_;
    VkExtent2D swapchain_extent_;

    VkRenderPass render_pass_ = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers_;

    VkCommandPool command_pool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> command_buffers_;

    // Synchronization: Control GPU timing
    std::vector<VkSemaphore> image_available_semaphores_;
    std::vector<VkSemaphore> render_finished_semaphores_;
    std::vector<VkFence> in_flight_fences_;

    uint32_t current_frame_ = 0;
    const int MAX_FRAMES_IN_FLIGHT = 2;

    GLFWwindow* window_ = nullptr;

    // Validation layers (for debugging)
    bool enable_validation_layers_ = true;
};
