#include "vk_buffers.h"
#include "common.h"


/* --- COMMON FUNC DEFS --- */


void createVertexBuffer(VkCore* core, VkVertexBuffer* vertexBuffer, const void* vertexData, size_t dataSize) {
    /* NOTE:
     * VK_BUFFER_USAGE_TRANSFER_SRC_BIT means buffer can be used as a source for memcpy ops
     * VK_BUFFER_USAGE_TRANSFER_DST_BIT means buffer can be used as a destination for memcpy ops
     */

    VkDeviceSize bufferSize = dataSize;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(core, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);


    /* Copy the vertex data to staging buffer.
     * This is done by mapping the buffer memory into CPU accessible memory with vkMapMemory
     */
    void* data;
    vkMapMemory(core->device, stagingBufferMemory, 0, bufferSize, 0, &data);
    // copy vertex data to mapped memory
    memcpy(data, vertexData, dataSize);
    // unmap memory
    vkUnmapMemory(core->device, stagingBufferMemory);

    createBuffer(core, bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, vertexBuffer->handle, vertexBuffer->memory);

    copyBuffer(core, stagingBuffer, vertexBuffer->handle, bufferSize);

    vkDestroyBuffer(core->device, stagingBuffer, nullptr);
    vkFreeMemory(core->device, stagingBufferMemory, nullptr);
}

void createIndexBuffer(VkCore* core, VkIndexBuffer* indexBuffer, const void* indexData, size_t dataSize) {
    VkDeviceSize bufferSize = dataSize;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(core, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);

    void* data;
    vkMapMemory(core->device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, indexData, dataSize);
    vkUnmapMemory(core->device, stagingBufferMemory);

    createBuffer(core, bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, indexBuffer->handle, indexBuffer->memory);

    copyBuffer(core, stagingBuffer, indexBuffer->handle, bufferSize);

    vkDestroyBuffer(core->device, stagingBuffer, nullptr);
    vkFreeMemory(core->device, stagingBufferMemory, nullptr);
}

void createUniformBuffers(VkCore* core, VkUniformBuffers* uniformBuffers, size_t bufferSize) {

    uniformBuffers->handles.resize(MAX_FRAMES_IN_FLIGHT);
    uniformBuffers->memories.resize(MAX_FRAMES_IN_FLIGHT);
    uniformBuffers->mapped.resize(MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        createBuffer(core, bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, uniformBuffers->handles[i], uniformBuffers->memories[i]);

        vkMapMemory(core->device, uniformBuffers->memories[i], 0, bufferSize, 0, &uniformBuffers->mapped[i]);
    }
}

void createDynamicBuffer(VkCore* core, VkDynamicBuffer* dynamicBuffer, size_t perElementSize) {
    // Query device alignment requirement
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(core->physDevice, &props);
    dynamicBuffer->alignment = props.limits.minUniformBufferOffsetAlignment;

    // A glm::mat4 is 64 bytes. Pad to meet alignment requirement.
    size_t mat4Size = sizeof(glm::mat4);  // = 64 bytes
    dynamicBuffer->alignedSize = (mat4Size + dynamicBuffer->alignment - 1) & ~(dynamicBuffer->alignment - 1);

    // set buffer so that it has enough space to hold transforms for up to MAX_TEXTURES
    VkDeviceSize bufferSize = dynamicBuffer->alignedSize * MAX_TEXTURES;

    VkBuffer handle;
    VkDeviceMemory memory;

    createBuffer(core, bufferSize,
                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 handle, memory);

    dynamicBuffer->handle = handle;
    dynamicBuffer->memory = memory;

    // Persistently map
    vkMapMemory(core->device, dynamicBuffer->memory, 0, bufferSize, 0, &dynamicBuffer->mapped);
}

void updateUniformBuffer(VkUniformBuffers* uniformBuffers, uint32_t frameIndex, const void* data, size_t size) {

    memcpy(uniformBuffers->mapped[frameIndex], data, size);
}

void cleanupVertexBuffer(VkCore* core, VkVertexBuffer* vertexBuffer) {
    vkDestroyBuffer(core->device, vertexBuffer->handle, nullptr);
    vkFreeMemory(core->device, vertexBuffer->memory, nullptr);
}

void cleanupIndexBuffer(VkCore* core, VkIndexBuffer* indexBuffer) {

    vkDestroyBuffer(core->device, indexBuffer->handle, nullptr);
    vkFreeMemory(core->device, indexBuffer->memory, nullptr);

}

void cleanupUniformBuffers(VkCore* core, VkUniformBuffers* uniformBuffers) {
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        vkDestroyBuffer(core->device, uniformBuffers->handles[i], nullptr);
        vkFreeMemory(core->device, uniformBuffers->memories[i], nullptr);
    }
}

void cleanupDynamicBuffer(VkCore* core, VkDynamicBuffer* dynamicBuffer) {
    vkDestroyBuffer(core->device, dynamicBuffer->handle, nullptr);
    vkFreeMemory(core->device, dynamicBuffer->memory, nullptr);
}
