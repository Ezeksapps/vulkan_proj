#pragma once

#include "vk_common.h"

typedef struct VkFrameSync {
    VkSemaphore imageAvailable;
    VkSemaphore renderFinished;
    VkFence inFlight;
} VkFrameSync;

typedef struct VkSyncObjects {
    VkFrameSync* perFrame;  // array sized to swapchain image count
    VkFence* inFlightFences;  // array sized to MAX_FRAMES_IN_FLIGHT
    uint32_t currentFrame;
} VkSyncObjects;

typedef struct VkSwapchain {
    VkSwapchainKHR handle;
    VkFormat imageFormat;
    VkExtent2D extent;
    std::vector<VkImage> images;
    std::vector<VkImageView> imageViews;
    std::vector<VkFramebuffer> framebuffers;
} VkSwapchain;

void createSwapchain(VkCore* core, VkSwapchain* swapchain, uint32_t width, uint32_t height);
void createImageViews(VkCore* core, VkSwapchain* swapchain);
void createFrameBuffers(VkCore* core, VkSwapchain* swapchain, VkRenderPass renderPass);
void recreateSwapchain(VkCore* core, VkSwapchain* swapchain, VkRenderPass renderPass, uint32_t width, uint32_t height);
void cleanupSwapchain(VkCore* core, VkSwapchain* swapchain);
