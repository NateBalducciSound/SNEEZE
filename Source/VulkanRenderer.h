#pragma once

#include <JuceHeader.h>
#include <vulkan/vulkan.h>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

//   Declared in VulkanSurface.mm
void*        createMetalChildView        (void* parent, int parentH, int x, int y, int w, int h);
VkSurfaceKHR createVulkanSurfaceFromChildView(VkInstance, void* childView);
void         resizeMetalChildView        (void* childView, int parentH, int x, int y, int w, int h);
void         destroyMetalChildView       (void* childView);

//  Per vertex data for box geometry
struct BarVertex {
    glm::vec3 pos;
    glm::vec3 normal;
};

//  Per instance data
struct BarInstance {
    glm::vec4 posH;      // xyz = base world pos, w = bar height
    glm::vec4 color;     // rgba
    glm::vec4 flags;     // x = selected, 0 or 1, kinda like a bool but dumb and stupid
};

//  UBO
struct GridUBO {
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
    glm::vec4 lightDir;
    float     time;
    float     _pad[3];
};

//  LFO channel indices
// ch0=Volume, ch1=Duty, ch2=Pitch, ch3=Fine
static constexpr int NUM_CHANNELS = 4;
static constexpr const char* kChPrefix[NUM_CHANNELS] = { "v", "d", "p", "f" };
static constexpr const char* kChName[NUM_CHANNELS]   = { "Volume", "Duty", "Pitch", "Fine" };


class VulkanRenderer : public juce::Thread
{
public:
    static constexpr int MAX_STEPS = 16;

    VulkanRenderer (juce::AudioProcessorValueTreeState& apvts, int channelIndex);
    ~VulkanRenderer() override;

    void init   (void* parentNSView, int editorHeight, juce::Rectangle<int> editorBounds);
    void shutdown();
    void resize (void* parentNSView, int editorHeight, juce::Rectangle<int> editorBounds);

    // Mouse events | coords relative to the Metal view top left corner.
    void mouseDown (int x, int y);
    void mouseDrag (int x, int y);
    void mouseUp   ();

    // Select a whole column within this channel
    void selectCol (int col);

    // Projected screen X of a column centre for this channel in metal view pixels
    float getColScreenX (int col) const;

    // juce::Thread
    void run() override;

    bool isReady()        const { return vulkanReady.load(); }
    bool isInitialising() const { return vulkanInitStarted.load(); }

private:
    //  Init helpers
    void initInstance();
    void initDevice();
    void initSwapchain();
    void initDepth();
    void initRenderPass();
    void initFramebuffers();
    void initDescriptors();
    void initPipeline();
    void initGeometry();
    void initInstanceBuffer();
    void initUniformBuffer();
    void initCommandsAndSync();

    void recreateSwapchain();
    void cleanupSwapchain();

    //   Per frame
    void updateInstanceBuffer();
    void updateUBO();
    void recordCommands (uint32_t imageIndex);
    void renderFrame();

    //   Hit testing
    // Returns col index
    int       hitBar  (int x, int y) const;
    glm::vec2 project (glm::vec3 world) const;

    std::string stepParamID (int ch, int col) const
    { return std::string(kChPrefix[ch]) + "step" + std::to_string(col); }

    std::string lfoParam (int ch, const char* suffix) const
    { return std::string(kChPrefix[ch]) + suffix; }

    uint32_t findMemoryType (uint32_t filter, VkMemoryPropertyFlags props) const;
    void     createBuffer   (VkDeviceSize size,
                              VkBufferUsageFlags usage,
                              VkMemoryPropertyFlags props,
                              VkBuffer& buf, VkDeviceMemory& mem);
    std::vector<char> readSpv (const std::string& path) const;
    VkShaderModule    createShaderModule (const std::vector<char>& code);

    //   Vulkan objects
    VkInstance               instance           = VK_NULL_HANDLE;
    VkPhysicalDevice         physicalDevice      = VK_NULL_HANDLE;
    VkDevice                 device              = VK_NULL_HANDLE;
    VkQueue                  graphicsQueue       = VK_NULL_HANDLE;
    int                      graphicsFamily      = -1;
    VkSurfaceKHR             surface             = VK_NULL_HANDLE;
    VkSurfaceFormatKHR       swapFormat          = {};
    VkExtent2D               swapExtent          = {};
    VkSwapchainKHR           swapchain           = VK_NULL_HANDLE;
    uint32_t                 imageCount          = 0;
    std::vector<VkImage>     swapImages;
    std::vector<VkImageView> swapImageViews;
    std::vector<VkFramebuffer> framebuffers;

    VkImage        depthImage        = VK_NULL_HANDLE;
    VkDeviceMemory depthMemory       = VK_NULL_HANDLE;
    VkImageView    depthView         = VK_NULL_HANDLE;
    VkFormat       depthFormat       = VK_FORMAT_D32_SFLOAT;

    VkRenderPass          renderPass          = VK_NULL_HANDLE;
    VkDescriptorPool      descriptorPool      = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
    VkDescriptorSet       descriptorSet       = VK_NULL_HANDLE;
    VkPipelineLayout      pipelineLayout      = VK_NULL_HANDLE;
    VkPipeline            pipeline            = VK_NULL_HANDLE;
    VkCommandPool         commandPool         = VK_NULL_HANDLE;
    VkCommandBuffer       commandBuffer       = VK_NULL_HANDLE;
    VkSemaphore           imageAvailSem       = VK_NULL_HANDLE;
    VkSemaphore           renderDoneSem       = VK_NULL_HANDLE;
    VkFence               frameFence          = VK_NULL_HANDLE;

    VkBuffer       vertexBuffer      = VK_NULL_HANDLE;
    VkDeviceMemory vertexMemory      = VK_NULL_HANDLE;
    VkBuffer       indexBuffer       = VK_NULL_HANDLE;
    VkDeviceMemory indexMemory       = VK_NULL_HANDLE;
    uint32_t       indexCount        = 0;

    VkBuffer       instanceBuffer    = VK_NULL_HANDLE;
    VkDeviceMemory instanceMemory    = VK_NULL_HANDLE;
    void*          instanceMapped    = nullptr;

    VkBuffer       uniformBuffer     = VK_NULL_HANDLE;
    VkDeviceMemory uniformMemory     = VK_NULL_HANDLE;
    void*          uniformMapped     = nullptr;

    //   Camera
    mutable std::mutex  mvpMutex;
    glm::mat4           viewMat { 1 };
    glm::mat4           projMat { 1 };
    int                 viewW = 270, viewH = 140;

    //  Selection / drag
    bool selection[MAX_STEPS] = {};
    mutable std::mutex selMutex;

    bool  dragging     = false;
    int   dragLastY    = 0;
    int   dragFirstHit = -1;   // col index

    //   Resize | shutdown signaling
    std::atomic<bool> vulkanReady        { false };
    std::atomic<bool> vulkanInitStarted  { false };
    std::atomic<bool> needsResize { false };
    std::atomic<int>  pendingW    { 270 };
    std::atomic<int>  pendingH    { 140 };

    //   Misc
    void*        childNSView = nullptr;
    float        startTime   = 0.0f;

    juce::AudioProcessorValueTreeState& apvts;
    int chIndex;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VulkanRenderer)
};
