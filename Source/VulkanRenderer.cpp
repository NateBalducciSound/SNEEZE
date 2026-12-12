#include "VulkanRenderer.h"
#include <vulkan/vulkan_metal.h>
#include <stdexcept>
#include <fstream>
#include <iostream>
#include <cstring>
#include <cmath>
#include <chrono>

static constexpr glm::vec4 kChannelColors[NUM_CHANNELS] = {
    { 0.0f, 1.0f, 0.533f, 1.0f },   // ch0 Volume  — mint green  #00ff88
    { 1.0f, 0.4f, 0.4f,   1.0f },   // ch1 Duty    — coral pink  #ff6666
    { 0.6f, 0.5f, 1.0f,   1.0f },   // ch2 Pitch   — lavender    #9980ff
    { 1.0f, 0.75f, 0.2f,  1.0f },   // ch3 Fine    — amber       #ffbf33
};

// Box geometry
static const BarVertex kBoxVerts[] = {
    // Front (z=1)  normal (0,0,1)
    {{0,0,1},{0,0,1}},{{1,0,1},{0,0,1}},{{1,1,1},{0,0,1}},{{0,1,1},{0,0,1}},
    // Back  (z=0)  normal (0,0,-1)
    {{1,0,0},{0,0,-1}},{{0,0,0},{0,0,-1}},{{0,1,0},{0,0,-1}},{{1,1,0},{0,0,-1}},
    // Left  (x=0)  normal (-1,0,0)
    {{0,0,0},{-1,0,0}},{{0,0,1},{-1,0,0}},{{0,1,1},{-1,0,0}},{{0,1,0},{-1,0,0}},
    // Right (x=1)  normal (1,0,0)
    {{1,0,1},{1,0,0}},{{1,0,0},{1,0,0}},{{1,1,0},{1,0,0}},{{1,1,1},{1,0,0}},
    // Bottom(y=0)  normal (0,-1,0)
    {{0,0,0},{0,-1,0}},{{1,0,0},{0,-1,0}},{{1,0,1},{0,-1,0}},{{0,0,1},{0,-1,0}},
    // Top   (y=1)  normal (0,1,0)
    {{0,1,1},{0,1,0}},{{1,1,1},{0,1,0}},{{1,1,0},{0,1,0}},{{0,1,0},{0,1,0}},
};
static const uint16_t kBoxIndices[] = {
     0, 1, 2,  0, 2, 3,
     4, 5, 6,  4, 6, 7,
     8, 9,10,  8,10,11,
    12,13,14, 12,14,15,
    16,17,18, 16,18,19,
    20,21,22, 20,22,23,
};

// ─────────────────────────────────────────────────────────────────────────────
VulkanRenderer::VulkanRenderer (juce::AudioProcessorValueTreeState& a, int channelIndex)
    : juce::Thread ("VulkanRenderThread"), apvts (a), chIndex (channelIndex)
{
    startTime = (float)juce::Time::getMillisecondCounterHiRes() / 1000.0f;
}

VulkanRenderer::~VulkanRenderer()
{
    shutdown();
}

// Public API called by juce instance
void VulkanRenderer::init (void* parentNSView, int editorHeight,
                           juce::Rectangle<int> bounds)
{
    viewW = bounds.getWidth();
    viewH = bounds.getHeight();
    pendingW = viewW;
    pendingH = viewH;

    vulkanInitStarted = true;
    childNSView = createMetalChildView (parentNSView, editorHeight,
                                        bounds.getX(), bounds.getY(),
                                        bounds.getWidth(), bounds.getHeight());
    try {
        initInstance();
        surface = createVulkanSurfaceFromChildView(instance, childNSView);
        initDevice();
        initSwapchain();
        initDepth();
        initRenderPass();
        initFramebuffers();
        initDescriptors();
        initPipeline();
        initGeometry();
        initInstanceBuffer();
        initUniformBuffer();
        initCommandsAndSync();
    } catch (const std::exception& e) {
        std::cerr << "[VulkanRenderer] init failed: " << e.what() << "\n";
        return;
    }
    vulkanReady = true;
    startThread(juce::Thread::Priority::normal);
}

void VulkanRenderer::shutdown()
{
    vulkanReady = false;
    vulkanInitStarted = false;
    stopThread (3000);

    if (device == VK_NULL_HANDLE) {
        if (childNSView) { destroyMetalChildView(childNSView); childNSView = nullptr; }
        return;
    }
    vkDeviceWaitIdle (device);

    cleanupSwapchain();

    // Helper that destroys a child Vulkan object owned by device
    auto d = [&](auto& h, auto fn) { if (h) { fn(device, h, nullptr); h = VK_NULL_HANDLE; } };

    if (uniformMapped)   vkUnmapMemory(device, uniformMemory);
    if (instanceMapped)  vkUnmapMemory(device, instanceMemory);

    d(uniformBuffer,       vkDestroyBuffer);
    d(uniformMemory,       vkFreeMemory);
    d(instanceBuffer,      vkDestroyBuffer);
    d(instanceMemory,      vkFreeMemory);
    d(indexBuffer,         vkDestroyBuffer);
    d(indexMemory,         vkFreeMemory);
    d(vertexBuffer,        vkDestroyBuffer);
    d(vertexMemory,        vkFreeMemory);
    d(pipeline,            vkDestroyPipeline);
    d(pipelineLayout,      vkDestroyPipelineLayout);
    d(descriptorSetLayout, vkDestroyDescriptorSetLayout);
    d(descriptorPool,      vkDestroyDescriptorPool);
    d(renderPass,          vkDestroyRenderPass);
    d(frameFence,          vkDestroyFence);
    d(imageAvailSem,       vkDestroySemaphore);
    d(renderDoneSem,       vkDestroySemaphore);
    d(commandPool,         vkDestroyCommandPool);
    //destroys device specific child on this line.
    if (device) { vkDestroyDevice(device, nullptr); device = VK_NULL_HANDLE; }

    if (surface)   vkDestroySurfaceKHR(instance, surface, nullptr);
    if (instance)  vkDestroyInstance(instance, nullptr);

    if (childNSView) { destroyMetalChildView(childNSView); childNSView = nullptr; }
}

void VulkanRenderer::resize (void* parentNSView, int editorHeight,
                              juce::Rectangle<int> bounds)
{
    pendingW = bounds.getWidth();
    pendingH = bounds.getHeight();
    needsResize = true;
    resizeMetalChildView (childNSView, editorHeight,
                          bounds.getX(), bounds.getY(),
                          bounds.getWidth(), bounds.getHeight());
}

// Main Render thread
void VulkanRenderer::run()
{
    while (!threadShouldExit())
    {
        if (!vulkanReady) { juce::Thread::sleep(16); continue; }

        if (needsResize.exchange(false))
        {
            viewW = pendingW.load();
            viewH = pendingH.load();
            recreateSwapchain();
        }

        try { renderFrame(); }
        catch (const std::exception& e) {
            std::cerr << "[VulkanRenderer] frame error: " << e.what() << "\n";
            juce::Thread::sleep(16);
        }
    }
}

// Camera helpers
static glm::mat4 buildView (int numSteps)
{
    float cx = numSteps * 0.5f - 0.5f;
    float d  = numSteps * 1.1f + 4.0f;

    glm::vec3 eye    = { cx - d * 0.30f, d * 0.60f, d * 0.90f };
    glm::vec3 target = { cx, 0.0f, 0.0f };
    return glm::lookAt (eye, target, { 0.0f, 1.0f, 0.0f });
}

static glm::mat4 buildProj (int w, int h, int numSteps)
{
    float aspect = (float)w / (float)h;
    // Extra headroom because the bars were clipping
    float orthoH = numSteps * 0.55f + 5.0f;
    auto m = glm::ortho (-orthoH * aspect, orthoH * aspect,
                         -orthoH,           orthoH,
                         -100.0f,           200.0f);
    m[1][1] *= -1;  // Vulkan clip-space Y is flipped
    return m;
}

// Per frame render
void VulkanRenderer::updateInstanceBuffer()
{
    auto* inst = static_cast<BarInstance*>(instanceMapped);

    int numSteps = juce::jlimit(1, MAX_STEPS,
        (int)apvts.getRawParameterValue(lfoParam(chIndex, "lfoSteps"))->load());

    {
        std::lock_guard<std::mutex> camLock (mvpMutex);
        viewMat = buildView(numSteps);
        projMat = buildProj(viewW, viewH, numSteps);
    }

    std::lock_guard<std::mutex> selLock (selMutex);
    for (int col = 0; col < MAX_STEPS; ++col)
    {
        float val = (col < numSteps)
            ? apvts.getRawParameterValue(stepParamID(chIndex, col))->load()
            : 0.0f;

        inst[col].posH  = { (float)col, 0.0f, 0.0f, val * 4.0f };
        inst[col].color = kChannelColors[chIndex];
        inst[col].flags = { selection[col] ? 1.0f : 0.0f, 0, 0, 0 };
    }
}

void VulkanRenderer::updateUBO()
{
    float now  = (float)juce::Time::getMillisecondCounterHiRes() / 1000.0f - startTime;

    GridUBO ubo{};
    {
        std::lock_guard<std::mutex> lock (mvpMutex);
        ubo.model    = glm::mat4(1.0f);
        ubo.view     = viewMat;
        ubo.proj     = projMat;
    }
    ubo.lightDir = { 0.6f, 1.0f, 0.5f, 0 };
    ubo.time     = now;

    std::memcpy (uniformMapped, &ubo, sizeof(ubo));
}

void VulkanRenderer::recordCommands (uint32_t imageIndex)
{
    int numSteps = juce::jlimit(1, MAX_STEPS,
        (int)apvts.getRawParameterValue(lfoParam(chIndex, "lfoSteps"))->load());

    vkResetCommandBuffer (commandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer (commandBuffer, &beginInfo);

    std::array<VkClearValue, 2> clearVals{};
    clearVals[0].color        = {{ 0.05f, 0.05f, 0.07f, 1.0f }};
    clearVals[1].depthStencil = { 1.0f, 0 };

    VkRenderPassBeginInfo rpInfo{};
    rpInfo.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpInfo.renderPass        = renderPass;
    rpInfo.framebuffer       = framebuffers[imageIndex];
    rpInfo.renderArea.extent = swapExtent;
    rpInfo.clearValueCount   = (uint32_t)clearVals.size();
    rpInfo.pClearValues      = clearVals.data();

    vkCmdBeginRenderPass (commandBuffer, &rpInfo, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline    (commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdBindDescriptorSets (commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                             pipelineLayout, 0, 1, &descriptorSet, 0, nullptr);

    VkBuffer     vbufs[] = { vertexBuffer, instanceBuffer };
    VkDeviceSize offsets[] = { 0, 0 };
    vkCmdBindVertexBuffers (commandBuffer, 0, 2, vbufs, offsets);
    vkCmdBindIndexBuffer   (commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT16);

    vkCmdDrawIndexed (commandBuffer, indexCount, (uint32_t)numSteps, 0, 0, 0);
    vkCmdEndRenderPass (commandBuffer);
    vkEndCommandBuffer (commandBuffer);
}

void VulkanRenderer::renderFrame()
{
    vkWaitForFences  (device, 1, &frameFence, VK_TRUE, UINT64_MAX);

    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR (device, swapchain, UINT64_MAX,
                                              imageAvailSem, VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapchain(); return; }
    vkResetFences (device, 1, &frameFence);

    updateInstanceBuffer();
    updateUBO();
    recordCommands (imageIndex);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submitInfo{};
    submitInfo.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount   = 1;
    submitInfo.pWaitSemaphores      = &imageAvailSem;
    submitInfo.pWaitDstStageMask    = &waitStage;
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &commandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &renderDoneSem;
    vkQueueSubmit (graphicsQueue, 1, &submitInfo, frameFence);

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores    = &renderDoneSem;
    presentInfo.swapchainCount     = 1;
    presentInfo.pSwapchains        = &swapchain;
    presentInfo.pImageIndices      = &imageIndex;
    result = vkQueuePresentKHR (graphicsQueue, &presentInfo);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        recreateSwapchain();
}

//  Mouse interaction
static constexpr float kBarWorldHeight = 4.0f;  // max world-space height

// Project a world space point to screen pixels using stored MVP.
glm::vec2 VulkanRenderer::project (glm::vec3 world) const
{
    glm::mat4 mvp;
    { std::lock_guard<std::mutex> l(mvpMutex); mvp = projMat * viewMat; }
    glm::vec4 clip = mvp * glm::vec4(world, 1.0f);
    if (clip.w == 0) return { -1e9f, -1e9f };
    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    return { (ndc.x * 0.5f + 0.5f) * viewW,
             (ndc.y * 0.5f + 0.5f) * viewH };
}

// Returns col index
int VulkanRenderer::hitBar (int mx, int my) const
{
    int   bestIdx  = -1;
    float bestDist = 32.0f * 32.0f;

    int numSteps = juce::jlimit(1, MAX_STEPS,
        (int)apvts.getRawParameterValue(lfoParam(chIndex, "lfoSteps"))->load());

    for (int col = 0; col < numSteps; ++col)
    {
        float val = apvts.getRawParameterValue(stepParamID(chIndex, col))->load();
        glm::vec3 topCentre = { (float)col + 0.5f, val * kBarWorldHeight, 0.5f };
        auto sc = project(topCentre);
        float dx = sc.x - mx, dy = sc.y - my;
        float d2 = dx*dx + dy*dy;
        if (d2 < bestDist) { bestDist = d2; bestIdx = col; }
    }
    return bestIdx;
}

void VulkanRenderer::mouseDown (int x, int y)
{
    int hit = hitBar(x, y);
    if (hit >= 0)
    {
        std::lock_guard<std::mutex> lock(selMutex);
        std::memset(selection, 0, sizeof(selection));
        selection[hit] = true;
        dragFirstHit = hit;
        dragLastY    = y;
        dragging     = true;
        return;
    }

    std::lock_guard<std::mutex> lock(selMutex);
    std::memset(selection, 0, sizeof(selection));
    dragging = false;
}

void VulkanRenderer::mouseDrag (int /*x*/, int y)
{
    if (!dragging) return;

    int   deltaY = dragLastY - y;
    dragLastY    = y;
    float delta  = deltaY / (float)viewH;

    int numSteps = juce::jlimit(1, MAX_STEPS,
        (int)apvts.getRawParameterValue(lfoParam(chIndex, "lfoSteps"))->load());

    std::lock_guard<std::mutex> lock(selMutex);
    for (int col = 0; col < numSteps; ++col)
    {
        if (!selection[col]) continue;
        auto* param = apvts.getParameter(stepParamID(chIndex, col));
        if (!param) continue;
        param->setValueNotifyingHost (juce::jlimit(0.0f, 1.0f, param->getValue() + delta));
    }
}

void VulkanRenderer::mouseUp()
{
    dragging = false;
}

void VulkanRenderer::selectCol (int col)
{
    std::lock_guard<std::mutex> lock(selMutex);
    std::memset(selection, 0, sizeof(selection));
    selection[col] = true;
    dragging  = true;
    dragLastY = 0;
}

float VulkanRenderer::getColScreenX (int col) const
{
    return project({ (float)col + 0.5f, 0.5f, 0.5f }).x;
}

// Vulkan init
void VulkanRenderer::initInstance()
{
    VkApplicationInfo appInfo{};
    appInfo.sType            = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "SNEEZE";
    appInfo.apiVersion       = VK_API_VERSION_1_0;

    std::vector<const char*> exts = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        "VK_EXT_metal_surface",
        VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME,
    };

    VkInstanceCreateInfo info{};
    info.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo        = &appInfo;
    info.flags                   = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    info.enabledExtensionCount   = (uint32_t)exts.size();
    info.ppEnabledExtensionNames = exts.data();

    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS)
        throw std::runtime_error("vkCreateInstance failed");
}

void VulkanRenderer::initDevice()
{
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (count == 0) throw std::runtime_error("no Vulkan GPU");
    std::vector<VkPhysicalDevice> devs(count);
    vkEnumeratePhysicalDevices(instance, &count, devs.data());
    physicalDevice = devs[0];

    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
    std::vector<VkQueueFamilyProperties> fams(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, fams.data());
    for (int i = 0; i < (int)count; ++i)
        if (fams[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { graphicsFamily = i; break; }
    if (graphicsFamily < 0) throw std::runtime_error("no graphics queue");

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qInfo{};
    qInfo.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qInfo.queueFamilyIndex = graphicsFamily;
    qInfo.queueCount       = 1;
    qInfo.pQueuePriorities = &prio;

    std::vector<const char*> dexts = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
        "VK_KHR_portability_subset",
    };
    VkPhysicalDeviceFeatures feat{};
    VkDeviceCreateInfo dInfo{};
    dInfo.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dInfo.pQueueCreateInfos       = &qInfo;
    dInfo.queueCreateInfoCount    = 1;
    dInfo.pEnabledFeatures        = &feat;
    dInfo.enabledExtensionCount   = (uint32_t)dexts.size();
    dInfo.ppEnabledExtensionNames = dexts.data();

    if (vkCreateDevice(physicalDevice, &dInfo, nullptr, &device) != VK_SUCCESS)
        throw std::runtime_error("vkCreateDevice failed");
    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
}

void VulkanRenderer::initSwapchain()
{
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &caps);

    uint32_t fmtCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &fmtCount, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(fmtCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &fmtCount, fmts.data());
    swapFormat = fmts[0];
    for (auto& f : fmts)
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        { swapFormat = f; break; }

    swapExtent = caps.currentExtent;
    if (swapExtent.width == 0xffffffff)
        swapExtent = { (uint32_t)viewW, (uint32_t)viewH };

    VkSwapchainCreateInfoKHR sInfo{};
    sInfo.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sInfo.surface          = surface;
    sInfo.minImageCount    = caps.minImageCount + 1;
    sInfo.imageFormat      = swapFormat.format;
    sInfo.imageColorSpace  = swapFormat.colorSpace;
    sInfo.imageExtent      = swapExtent;
    sInfo.imageArrayLayers = 1;
    sInfo.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sInfo.preTransform     = caps.currentTransform;
    sInfo.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sInfo.presentMode      = VK_PRESENT_MODE_FIFO_KHR;
    sInfo.clipped          = VK_TRUE;

    if (vkCreateSwapchainKHR(device, &sInfo, nullptr, &swapchain) != VK_SUCCESS)
        throw std::runtime_error("vkCreateSwapchainKHR failed");

    vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr);
    swapImages.resize(imageCount);
    vkGetSwapchainImagesKHR(device, swapchain, &imageCount, swapImages.data());

    swapImageViews.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; ++i)
    {
        VkImageViewCreateInfo vInfo{};
        vInfo.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vInfo.image                           = swapImages[i];
        vInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        vInfo.format                          = swapFormat.format;
        vInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        vInfo.subresourceRange.levelCount     = 1;
        vInfo.subresourceRange.layerCount     = 1;
        vkCreateImageView(device, &vInfo, nullptr, &swapImageViews[i]);
    }
}

void VulkanRenderer::initDepth()
{
    VkImageCreateInfo iInfo{};
    iInfo.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    iInfo.imageType     = VK_IMAGE_TYPE_2D;
    iInfo.format        = depthFormat;
    iInfo.extent        = { swapExtent.width, swapExtent.height, 1 };
    iInfo.mipLevels     = 1;
    iInfo.arrayLayers   = 1;
    iInfo.samples       = VK_SAMPLE_COUNT_1_BIT;
    iInfo.tiling        = VK_IMAGE_TILING_OPTIMAL;
    iInfo.usage         = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    vkCreateImage(device, &iInfo, nullptr, &depthImage);

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(device, depthImage, &req);
    VkMemoryAllocateInfo aInfo{};
    aInfo.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    aInfo.allocationSize  = req.size;
    aInfo.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(device, &aInfo, nullptr, &depthMemory);
    vkBindImageMemory(device, depthImage, depthMemory, 0);

    VkImageViewCreateInfo vInfo{};
    vInfo.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vInfo.image                           = depthImage;
    vInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    vInfo.format                          = depthFormat;
    vInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_DEPTH_BIT;
    vInfo.subresourceRange.levelCount     = 1;
    vInfo.subresourceRange.layerCount     = 1;
    vkCreateImageView(device, &vInfo, nullptr, &depthView);
}

void VulkanRenderer::initRenderPass()
{
    VkAttachmentDescription color{};
    color.format         = swapFormat.format;
    color.samples        = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    color.finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depth{};
    depth.format         = depthFormat;
    depth.samples        = VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorRef{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkAttachmentReference depthRef{ 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };

    VkSubpassDescription sub{};
    sub.colorAttachmentCount    = 1;
    sub.pColorAttachments       = &colorRef;
    sub.pDepthStencilAttachment = &depthRef;

    VkSubpassDependency dep{};
    dep.srcSubpass    = VK_SUBPASS_EXTERNAL;
    dep.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                      | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                      | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
                      | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkAttachmentDescription atts[] = { color, depth };
    VkRenderPassCreateInfo rpInfo{};
    rpInfo.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpInfo.attachmentCount = 2;
    rpInfo.pAttachments    = atts;
    rpInfo.subpassCount    = 1;
    rpInfo.pSubpasses      = &sub;
    rpInfo.dependencyCount = 1;
    rpInfo.pDependencies   = &dep;

    vkCreateRenderPass(device, &rpInfo, nullptr, &renderPass);
}

void VulkanRenderer::initFramebuffers()
{
    framebuffers.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; ++i)
    {
        VkImageView atts[] = { swapImageViews[i], depthView };
        VkFramebufferCreateInfo fbInfo{};
        fbInfo.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fbInfo.renderPass      = renderPass;
        fbInfo.attachmentCount = 2;
        fbInfo.pAttachments    = atts;
        fbInfo.width           = swapExtent.width;
        fbInfo.height          = swapExtent.height;
        fbInfo.layers          = 1;
        vkCreateFramebuffer(device, &fbInfo, nullptr, &framebuffers[i]);
    }
}

void VulkanRenderer::initDescriptors()
{
    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo lInfo{};
    lInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lInfo.bindingCount = 1;
    lInfo.pBindings    = &binding;
    vkCreateDescriptorSetLayout(device, &lInfo, nullptr, &descriptorSetLayout);

    VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1 };
    VkDescriptorPoolCreateInfo pInfo{};
    pInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pInfo.maxSets       = 1;
    pInfo.poolSizeCount = 1;
    pInfo.pPoolSizes    = &poolSize;
    vkCreateDescriptorPool(device, &pInfo, nullptr, &descriptorPool);

    VkDescriptorSetAllocateInfo aInfo{};
    aInfo.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    aInfo.descriptorPool     = descriptorPool;
    aInfo.descriptorSetCount = 1;
    aInfo.pSetLayouts        = &descriptorSetLayout;
    vkAllocateDescriptorSets(device, &aInfo, &descriptorSet);
}

void VulkanRenderer::initPipeline()
{
    auto vertSpv = readSpv(std::string(SNEEZE_SHADER_DIR) + "/grid3d.vert.spv");
    auto fragSpv = readSpv(std::string(SNEEZE_SHADER_DIR) + "/grid3d.frag.spv");
    VkShaderModule vert = createShaderModule(vertSpv);
    VkShaderModule frag = createShaderModule(fragSpv);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    // Vertex binding, particular for the low pixel aesthetic.
    VkVertexInputBindingDescription bindings[2]{};
    bindings[0] = { 0, sizeof(BarVertex),   VK_VERTEX_INPUT_RATE_VERTEX };
    bindings[1] = { 1, sizeof(BarInstance), VK_VERTEX_INPUT_RATE_INSTANCE };

    VkVertexInputAttributeDescription attrs[5]{};
    attrs[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(BarVertex,   pos)   };
    attrs[1] = { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(BarVertex,   normal)};
    attrs[2] = { 2, 1, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(BarInstance, posH) };
    attrs[3] = { 3, 1, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(BarInstance, color)};
    attrs[4] = { 4, 1, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(BarInstance, flags)};

    VkPipelineVertexInputStateCreateInfo viInfo{};
    viInfo.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    viInfo.vertexBindingDescriptionCount   = 2;
    viInfo.pVertexBindingDescriptions      = bindings;
    viInfo.vertexAttributeDescriptionCount = 5;
    viInfo.pVertexAttributeDescriptions    = attrs;

    VkPipelineInputAssemblyStateCreateInfo iaInfo{};
    iaInfo.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    iaInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{ 0, 0, (float)swapExtent.width, (float)swapExtent.height, 0, 1 };
    VkRect2D   scissor { {0,0}, swapExtent };

    VkPipelineViewportStateCreateInfo vpInfo{};
    vpInfo.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vpInfo.viewportCount = 1; vpInfo.pViewports = &viewport;
    vpInfo.scissorCount  = 1; vpInfo.pScissors  = &scissor;

    VkPipelineRasterizationStateCreateInfo rsInfo{};
    rsInfo.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rsInfo.polygonMode = VK_POLYGON_MODE_FILL;
    rsInfo.cullMode    = VK_CULL_MODE_BACK_BIT;
    rsInfo.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rsInfo.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo msInfo{};
    msInfo.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    msInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo dsInfo{};
    dsInfo.sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    dsInfo.depthTestEnable  = VK_TRUE;
    dsInfo.depthWriteEnable = VK_TRUE;
    dsInfo.depthCompareOp   = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT
                         | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo cbInfo{};
    cbInfo.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cbInfo.attachmentCount = 1;
    cbInfo.pAttachments    = &blend;

    VkPipelineLayoutCreateInfo plInfo{};
    plInfo.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plInfo.setLayoutCount = 1;
    plInfo.pSetLayouts    = &descriptorSetLayout;
    vkCreatePipelineLayout(device, &plInfo, nullptr, &pipelineLayout);

    VkGraphicsPipelineCreateInfo gpInfo{};
    gpInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    gpInfo.stageCount          = 2;
    gpInfo.pStages             = stages;
    gpInfo.pVertexInputState   = &viInfo;
    gpInfo.pInputAssemblyState = &iaInfo;
    gpInfo.pViewportState      = &vpInfo;
    gpInfo.pRasterizationState = &rsInfo;
    gpInfo.pMultisampleState   = &msInfo;
    gpInfo.pDepthStencilState  = &dsInfo;
    gpInfo.pColorBlendState    = &cbInfo;
    gpInfo.layout              = pipelineLayout;
    gpInfo.renderPass          = renderPass;
    vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gpInfo, nullptr, &pipeline);

    vkDestroyShaderModule(device, vert, nullptr);
    vkDestroyShaderModule(device, frag, nullptr);
}

// geoemetry of all the column boxes, simple box structs
void VulkanRenderer::initGeometry()
{
    VkDeviceSize vSize = sizeof(kBoxVerts);
    VkDeviceSize iSize = sizeof(kBoxIndices);
    indexCount = (uint32_t)(iSize / sizeof(uint16_t));

    createBuffer(vSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 vertexBuffer, vertexMemory);
    void* vData; vkMapMemory(device, vertexMemory, 0, vSize, 0, &vData);
    std::memcpy(vData, kBoxVerts, vSize);
    vkUnmapMemory(device, vertexMemory);

    createBuffer(iSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 indexBuffer, indexMemory);
    void* iData; vkMapMemory(device, indexMemory, 0, iSize, 0, &iData);
    std::memcpy(iData, kBoxIndices, iSize);
    vkUnmapMemory(device, indexMemory);
}

void VulkanRenderer::initInstanceBuffer()
{
    VkDeviceSize size = sizeof(BarInstance) * MAX_STEPS;
    createBuffer(size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 instanceBuffer, instanceMemory);
    vkMapMemory(device, instanceMemory, 0, size, 0, &instanceMapped);
}

void VulkanRenderer::initUniformBuffer()
{
    VkDeviceSize size = sizeof(GridUBO);
    createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 uniformBuffer, uniformMemory);
    vkMapMemory(device, uniformMemory, 0, size, 0, &uniformMapped);

    // Wire descriptor set to the UBO
    VkDescriptorBufferInfo bufInfo{ uniformBuffer, 0, sizeof(GridUBO) };
    VkWriteDescriptorSet   write{};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = descriptorSet;
    write.dstBinding      = 0;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    write.pBufferInfo     = &bufInfo;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}

void VulkanRenderer::initCommandsAndSync()
{
    VkCommandPoolCreateInfo cpInfo{};
    cpInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpInfo.queueFamilyIndex = graphicsFamily;
    vkCreateCommandPool(device, &cpInfo, nullptr, &commandPool);

    VkCommandBufferAllocateInfo cbInfo{};
    cbInfo.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbInfo.commandPool        = commandPool;
    cbInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbInfo.commandBufferCount = 1;
    vkAllocateCommandBuffers(device, &cbInfo, &commandBuffer);

    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailSem);
    vkCreateSemaphore(device, &semInfo, nullptr, &renderDoneSem);
    vkCreateFence    (device, &fenceInfo, nullptr, &frameFence);
}

void VulkanRenderer::cleanupSwapchain()
{
    if (depthView)   vkDestroyImageView(device, depthView,   nullptr);
    if (depthImage)  vkDestroyImage    (device, depthImage,  nullptr);
    if (depthMemory) vkFreeMemory      (device, depthMemory, nullptr);
    depthView = VK_NULL_HANDLE; depthImage = VK_NULL_HANDLE; depthMemory = VK_NULL_HANDLE;

    for (auto fb : framebuffers) vkDestroyFramebuffer(device, fb, nullptr);
    framebuffers.clear();
    for (auto iv : swapImageViews) vkDestroyImageView(device, iv, nullptr);
    swapImageViews.clear();
    if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
}

void VulkanRenderer::recreateSwapchain()
{
    vkDeviceWaitIdle(device);
    cleanupSwapchain();
    initSwapchain();
    initDepth();
    initFramebuffers();
}

// Helpers for basic runtime rendering instances, particular mem type search, and device select
uint32_t VulkanRenderer::findMemoryType (uint32_t filter,
                                          VkMemoryPropertyFlags props) const
{
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i)
        if ((filter & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & props) == props)
            return i;
    throw std::runtime_error("no suitable memory type");
}

void VulkanRenderer::createBuffer (VkDeviceSize size,
                                    VkBufferUsageFlags usage,
                                    VkMemoryPropertyFlags props,
                                    VkBuffer& buf, VkDeviceMemory& mem)
{
    VkBufferCreateInfo bInfo{};
    bInfo.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bInfo.size        = size;
    bInfo.usage       = usage;
    bInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(device, &bInfo, nullptr, &buf);

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(device, buf, &req);
    VkMemoryAllocateInfo aInfo{};
    aInfo.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    aInfo.allocationSize  = req.size;
    aInfo.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
    vkAllocateMemory(device, &aInfo, nullptr, &mem);
    vkBindBufferMemory(device, buf, mem, 0);
}

std::vector<char> VulkanRenderer::readSpv (const std::string& path) const
{
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f.is_open()) throw std::runtime_error("cannot open shader: " + path);
    size_t size = f.tellg();
    std::vector<char> buf(size);
    f.seekg(0); f.read(buf.data(), size);
    return buf;
}

VkShaderModule VulkanRenderer::createShaderModule (const std::vector<char>& code)
{
    VkShaderModuleCreateInfo info{};
    info.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = code.size();
    info.pCode    = reinterpret_cast<const uint32_t*>(code.data());
    VkShaderModule mod;
    vkCreateShaderModule(device, &info, nullptr, &mod);
    return mod;
}
