#pragma once

// IMPORTANT! Comment out for release builds //
// The validation layers cannot be launched without them being installed manually, if you build with debug for general publishing, the program
// will immediately crash for any system that doesn't have the development packages for vulkan installed (which will be most people)
#define BUILD_DEBUG

#define GLM_FORCE_RADIANS

/* Defines common vulkan functions used across any source files whose names are prefixed with vk_
 */

/* TODO: C files use 'buf', but all VkRenderer code uses 'buffer' (that being what was used in the tutorial), make this consistent */

#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <limits>
#include <optional>
#include <ostream>
#include <set>
#include <stdexcept>
#include <vector>

#include <glm/gtc/matrix_transform.hpp> // matrix ops

#include "common.h"

struct QueueFamilyIndices {
    // technically, a GPU supporting Vulkan is not required to support these features,
    // which is why these have been declared as optional
    // (I highly doubt this would ever happen, but to keep the robustness suggested by the tutorial, I'll keep this setup)
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() { // check if all needed queue families are present
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

const std::vector<const char*> deviceExtensions = { // defines all device extenstions to request
    VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

struct Vertex {
    glm::vec2 pos;    // x, y position
    glm::vec2 uv;     // UV mappings for texture
    uint32_t textureIndex; // Index of texture in renderer's loaded textures

    static VkVertexInputBindingDescription getBindingDescription() {
        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;                             // binding number that this struct describes
        bindingDescription.stride = sizeof(Vertex);                 // byte stride between consecutive elements within the buffer
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX; // specifies whether vertex attribute addressing is a function of the vertex index or the instance index

        return bindingDescription;
    }

    static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions{};

        /* Members are:
         * binding  - binding number which this attribute takes its data from
         * location -  shader input location number for this attribute
         * format   - size and type of the vertex attribute data
         * offset   - byte offset of this attribute relative to the start of an element in the vertex input binding
         */

        attributeDescriptions[0].binding = 0;
        attributeDescriptions[0].location = 0;
        attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
        attributeDescriptions[0].offset = offsetof(Vertex, pos);

        attributeDescriptions[1].binding = 0;
        attributeDescriptions[1].location = 1;
        attributeDescriptions[1].format = VK_FORMAT_R32G32_SFLOAT;
        attributeDescriptions[1].offset = offsetof(Vertex, uv);

        attributeDescriptions[2].binding = 0;
        attributeDescriptions[2].location = 2;
        attributeDescriptions[2].format = VK_FORMAT_R32_UINT;
        attributeDescriptions[2].offset = offsetof(Vertex, textureIndex);

        return attributeDescriptions;
    }
};

/* NOTE: matrix data is binary, can just be memcpy'd to a VkBuffer */
struct UniformBufferObject {
    glm::mat4 proj;  // projection matrix, handles perspective & orthographic view
    glm::mat4 view;  // view matrix, handles camera pos/orientation
};



// defines a container to store the details that must be considered when creating a swap chain
// (the existance of a swap chain does not immediately mean that it is compatible with the window)
typedef struct SwapchainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
} SwapchainSupportDetails;

typedef struct VkCore {
    VkInstance inst;
    VkPhysicalDevice physDevice;
    VkDevice device;
    VkSurfaceKHR surface;
    VkQueue graphicsQueue;
    VkQueue presentQueue;

    uint32_t graphicsFamily;
    uint32_t presentFamily;

    VkCommandPool commandPool;

    #ifdef BUILD_DEBUG
    VkDebugUtilsMessengerEXT debugMessenger;
    #endif
} VkCore;

VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, const uint32_t& windowWidth, const uint32_t& windowHeight);
QueueFamilyIndices findQueueFamilies(VkCore* core);
SwapchainSupportDetails querySwapchainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);
void transitionImageLayout(VkCore* core, VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout);
void createImage(VkCore* core, uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage,
                 VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory);
void copyBuffer(VkCore* core, VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
void createBuffer(VkCore* core, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
uint32_t findMemoryType(VkPhysicalDevice physDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties);
void endSingleTimeCommands(VkCore* core, VkCommandBuffer commandBuffer);
VkCommandBuffer beginSingleTimeCommands(VkCore* core);
VkImageView createImageView(VkDevice device, VkImage image, VkFormat format);

