#include "vk_descriptors.h"
#include "common.h"

void createDescriptorPool(VkCore* core, VkDescriptorPool* pool) {
    // Pool size for static UBO
    VkDescriptorPoolSize staticPoolSize{};
    staticPoolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    staticPoolSize.descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

    // Pool size for dynamic UBO
    VkDescriptorPoolSize dynamicPoolSize{};
    dynamicPoolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    dynamicPoolSize.descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

    VkDescriptorPoolSize samplerPoolSize{};
    samplerPoolSize.type = VK_DESCRIPTOR_TYPE_SAMPLER;
    samplerPoolSize.descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

    VkDescriptorPoolSize textureArrayPoolSize{};
    textureArrayPoolSize.type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    textureArrayPoolSize.descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT * MAX_TEXTURES);

    std::array<VkDescriptorPoolSize, 4> poolSizes = {staticPoolSize, dynamicPoolSize, samplerPoolSize, textureArrayPoolSize};

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
    poolInfo.pPoolSizes = poolSizes.data();
    poolInfo.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

    if (vkCreateDescriptorPool(core->device, &poolInfo, nullptr, pool) != VK_SUCCESS) {
        throw std::runtime_error("failed to create descriptor pool!");
    }
}

/* allocate the descriptor sets */
void createDescriptorSets(VkCore* core, VkDescriptorPool pool, VkDescriptorSetLayout layout, std::vector<VkDescriptorSet>& descriptorSets) {


    /* Allocate memory for the descriptor sets */
    std::vector<VkDescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, layout);
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = pool;
    allocInfo.descriptorSetCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);
    allocInfo.pSetLayouts = layouts.data();

    descriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
    if (vkAllocateDescriptorSets(core->device, &allocInfo, descriptorSets.data()) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate descriptor sets!");
    }
}

/* Update descriptor sets */
void updateDescriptorSets(VkCore* core, VkUniformBuffers* uniformBuffers, VkDynamicBuffer* dynamicBuffer,
                          std::vector<VkImageView>& textureViews, VkSampler textureSampler,
                          std::vector<VkDescriptorSet>& descriptorSets) {

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        /* per-frame UBO */
        VkDescriptorBufferInfo perFrameInfo{};
        perFrameInfo.buffer = uniformBuffers->handles[i];
        perFrameInfo.offset = 0;
        perFrameInfo.range = sizeof(UniformBufferObject);

        /* per-sprite dynamic buf */
        VkDescriptorBufferInfo perSpriteInfo{};
        perSpriteInfo.buffer = dynamicBuffer->handle;
        perSpriteInfo.offset = 0;
        perSpriteInfo.range = dynamicBuffer->alignedSize;

        /* texture array (sampled images) */
        size_t numTextures = textureViews.size();
        std::vector<VkDescriptorImageInfo> imageInfos(numTextures);
        for (uint32_t texture = 0; texture < numTextures; ++texture) {
            imageInfos[texture].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[texture].imageView = textureViews[texture];
            imageInfos[texture].sampler = VK_NULL_HANDLE;  // Sampler is separate
        }

        /* shared sampler */
        VkDescriptorImageInfo samplerInfo{};
        samplerInfo.sampler = textureSampler;
        samplerInfo.imageView = VK_NULL_HANDLE;
        samplerInfo.imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        /* prepare writes */
        std::vector<VkWriteDescriptorSet> descriptorWrites;
        descriptorWrites.reserve(4);

        /* Write binding 0 (UBO) */
        VkWriteDescriptorSet writeFrame{};
        writeFrame.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeFrame.dstSet = descriptorSets[i];
        writeFrame.dstBinding = 0;
        writeFrame.descriptorCount = 1;
        writeFrame.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writeFrame.pBufferInfo = &perFrameInfo;
        descriptorWrites.push_back(writeFrame);

        /* Write binding 1 (per-sprite dymanic buf) */
        VkWriteDescriptorSet writeSprite{};
        writeSprite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeSprite.dstSet = descriptorSets[i];
        writeSprite.dstBinding = 1;
        writeSprite.descriptorCount = 1;
        writeSprite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        writeSprite.pBufferInfo = &perSpriteInfo;
        descriptorWrites.push_back(writeSprite);

        /* Write binding 2 (sampler) */
        VkWriteDescriptorSet writeSampler{};
        writeSampler.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeSampler.dstSet = descriptorSets[i];
        writeSampler.dstBinding = 2;
        writeSampler.descriptorCount = 1;
        writeSampler.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
        writeSampler.pImageInfo = &samplerInfo;
        descriptorWrites.push_back(writeSampler);

        /* Write binding 3 (texture array) */
        VkWriteDescriptorSet writeTextureArray{};
        writeTextureArray.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writeTextureArray.dstSet = descriptorSets[i];
        writeTextureArray.dstBinding = 3;
        writeTextureArray.descriptorCount = static_cast<uint32_t>(imageInfos.size());
        writeTextureArray.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        writeTextureArray.pImageInfo = imageInfos.data();
        descriptorWrites.push_back(writeTextureArray);

        /* Update sets */
        vkUpdateDescriptorSets(core->device, static_cast<uint32_t>(descriptorWrites.size()),
                               descriptorWrites.data(), 0, nullptr);
    }
}

void cleanupDescriptorPool(VkCore* core, VkDescriptorPool pool) {
    if (pool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(core->device, pool, nullptr);
    }
}
