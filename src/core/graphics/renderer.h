#pragma once

#include "vk_core.h"
#include "vk_swapchain.h"
#include "vk_pipeline.h"
#include "vk_buffers.h"
#include "vk_descriptors.h"
#include "vk_sync.h"

#include "texture.h"

typedef struct VkRenderer {

    VkCore core;
    VkSwapchain swapchain;
    VkGraphicsPipeline pipeline;
    VkVertexBuffer vertexBuffer;
    VkIndexBuffer indexBuffer;
    VkUniformBuffers uniformBuffers;
    VkDynamicBuffer dynamicBuffer;

    VkDescriptorPool descriptorPool;
    std::vector<VkDescriptorSet> descriptorSets;

    std::vector<VkCommandBuffer> commandBuffers;  // size = MAX_FRAMES_IN_FLIGHT

    /* Texture views is separate from the Texture objects due to the way the descriptors are set up */
    std::vector<Texture*> loadedTextures;
    std::vector<VkImageView> textureViews;
    VkSampler textureSampler; // Sampler is same for all textures & has a maximum capacity of MAX_TEXTURES

    std::vector<VkSemaphore> imageAvailableSemaphores;  // size = swapchain image count
    std::vector<VkSemaphore> renderFinishedSemaphores;  // size = swapchain image count
    std::vector<VkFence> inFlightFences;

    uint32_t currentFrame;

    uint32_t windowWidth;
    uint32_t windowHeight;
    int framebufferResized;

} VkRenderer;

void initVkCore(const uint32_t& widthInitial, const uint32_t& heightInitial, const uint32_t& extensionCount, const char** extensions);
void initRenderer(VkSurfaceKHR surface);
void destroyRenderer();

void drawFrame();
