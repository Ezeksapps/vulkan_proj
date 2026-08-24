#pragma once

#include "vk_common.h"

typedef struct VkVertexBuffer {
    VkBuffer handle;
    VkDeviceMemory memory;
} VkVertexBuffer;

typedef struct VkIndexBuffer {
    VkBuffer handle;
    VkDeviceMemory memory;
} VkIndexBuffer;

typedef struct VkUniformBuffers {
    std::vector<VkBuffer> handles;
    std::vector<VkDeviceMemory> memories;
    std::vector<void*> mapped;
    uint32_t count;
} VkUniformBuffers;

typedef struct VkDynamicBuffer {
    VkBuffer handle;
    VkDeviceMemory memory;
    void* mapped;
    size_t alignment;
    size_t alignedSize;
    uint32_t maxSprites;
} VkDynamicBuffer;

void createVertexBuffer(VkCore* core, VkVertexBuffer* vertexBuffer, const void* vertexData, size_t dataSize);
void createIndexBuffer(VkCore* core, VkIndexBuffer* indexBuffer, const void* indexData, size_t dataSize);
void createUniformBuffers(VkCore* core, VkUniformBuffers* uniformBuffers, size_t bufferSize);
void createDynamicBuffer(VkCore* core, VkDynamicBuffer* dynamicBuffer, size_t perElementSize);
void updateUniformBuffer(VkUniformBuffers* uniformBuffers, uint32_t frameIndex, const void* data, size_t size);
void cleanupVertexBuffer(VkCore* core, VkVertexBuffer* vertexBuffer);
void cleanupIndexBuffer(VkCore* core, VkIndexBuffer* indexBuffer);
void cleanupUniformBuffers(VkCore* core, VkUniformBuffers* uniformBuffers);
void cleanupDynamicBuffer(VkCore* core, VkDynamicBuffer* dynamicBuffer);
