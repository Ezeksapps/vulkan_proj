#pragma once

#include "vk_common.h"
#include "vk_swapchain.h"

/* VkPipeline is already the name of an internal macro, so use VkGraphicsPipeline */
typedef struct VkGraphicsPipeline {
    VkRenderPass renderPass;
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout layout;
    VkPipeline handle;
} VkGraphicsPipeline;

void createRenderPass(VkCore* core, VkSwapchain* swapchain, VkGraphicsPipeline* pipeline);
void createDescriptorSetLayout(VkCore* core, VkGraphicsPipeline* pipeline);
void createGraphicsPipeline(VkCore* core, VkGraphicsPipeline* pipeline, const char* vertPath, const char* fragPath);
void cleanupPipeline(VkCore* core, VkGraphicsPipeline* pipeline);
