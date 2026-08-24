#pragma once

#include "vk_common.h"
#include "vk_buffers.h"

void createDescriptorPool(VkCore* core, VkDescriptorPool* pool);
void createDescriptorSets(VkCore* core, VkDescriptorPool pool, VkDescriptorSetLayout layout, std::vector<VkDescriptorSet>& descriptorSets);
void updateDescriptorSets(VkCore* core, VkUniformBuffers* uniformBuffers, VkDynamicBuffer* dynamicBuffer,
                          std::vector<VkImageView>& textureViews, VkSampler textureSampler,
                          std::vector<VkDescriptorSet>& descriptorSets);
void cleanupDescriptorPool(VkCore* core, VkDescriptorPool pool);
