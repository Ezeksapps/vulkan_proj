#include "texture.h"
#include "common.h"
#include "renderer.h"
#include "vk_descriptors.h"
#include <spng/spng.h>

/* --- INTERNAL STRUCTS --- */

struct Sprite {
    std::vector<uint8_t> pixels; // RGBA8 PNG data
    uint32_t width;               // sprite width
    uint32_t height;              // sprite height
};

/* --- HELPER FUNCS --- */

Sprite loadSpritePNG(const std::string& file) {
    std::vector<uint8_t> buf = readAsset("assets/sprites/" + file);

    // Create SPNG context
    spng_ctx* ctx = spng_ctx_new(0);

    spng_set_png_buffer(ctx, buf.data(), buf.size());

    // Get image info
    struct spng_ihdr ihdr;
    spng_get_ihdr(ctx, &ihdr);

    size_t outSize = ihdr.width * ihdr.height * 4; // 4 bytes for RGBA8
    std::vector<uint8_t> out(outSize);

    int ret = spng_decode_image(ctx, out.data(), outSize, SPNG_FMT_RGBA8, 0);

    // Free context
    spng_ctx_free(ctx);

    Sprite sprite = {
        std::move(out),
        ihdr.width,
        ihdr.height
    };

    return sprite;
}

void copyBufferToImage(VkCore* core, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
    VkCommandBuffer commandBuffer = beginSingleTimeCommands(core);

    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;

    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;

    region.imageOffset = {0, 0, 0};
    region.imageExtent = {width, height, 1};

    vkCmdCopyBufferToImage(commandBuffer, buffer, image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    endSingleTimeCommands(core, commandBuffer);
}

void createTextureImage(Texture* texture, const std::string& png) {
    Sprite sprite = loadSpritePNG(png);

    // Debug output
    std::cout << "Loaded texture: " << sprite.width << "x" << sprite.height
    << ", pixels size: " << sprite.pixels.size() << std::endl;

    VkDeviceSize imageSize = sprite.pixels.size();
    uint32_t texWidth = sprite.width;
    uint32_t texHeight = sprite.height;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(&renderer->core, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);

    void* data;
    vkMapMemory(renderer->core.device, stagingBufferMemory, 0, imageSize, 0, &data);
    memcpy(data, sprite.pixels.data(), static_cast<size_t>(imageSize));

    vkUnmapMemory(renderer->core.device, stagingBufferMemory);

    createImage(&renderer->core, texWidth, texHeight,  VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, texture->image, texture->imageMemory);

    std::cout << "Texture image created: " << texture->image << std::endl;
    std::cout << "Texture image memory: " << texture->imageMemory << std::endl;

    transitionImageLayout(&renderer->core, texture->image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(&renderer->core, stagingBuffer, texture->image, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));
    transitionImageLayout(&renderer->core, texture->image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkDestroyBuffer(renderer->core.device, stagingBuffer, nullptr);
    vkFreeMemory(renderer->core.device, stagingBufferMemory, nullptr);
}

VkImageView createTextureImageView(Texture* texture) {
    return createImageView(renderer->core.device, texture->image, VK_FORMAT_R8G8B8A8_SRGB);
}


/* --- HEADER FUNC DEFS --- */



int loadTexture(const std::string& filename) {
    Texture* texture = new Texture();
    createTextureImage(texture, filename);

    // add new texture's image view to the renderer's pool
    texture->imageViewIndex = renderer->textureViews.size();
    renderer->textureViews.push_back(createTextureImageView(texture));

    int textureIndex = renderer->loadedTextures.size();
    renderer->loadedTextures.push_back(texture);

    /* Update descriptors with new texture */
    updateDescriptorSets(&renderer->core, &renderer->uniformBuffers, &renderer->dynamicBuffer, renderer->textureViews, renderer->textureSampler, renderer->descriptorSets);

    return textureIndex;
}

/* NOTE: this leaves the index empty, & is therefore wasted space, don't use this too much! */
void destroyTexture(const int& textureIndex) {
    Texture* texture = renderer->loadedTextures[textureIndex];
    vkDestroyImageView(renderer->core.device, renderer->textureViews[texture->imageViewIndex], nullptr);
    vkDestroyImage(renderer->core.device, texture->image, nullptr);
    vkFreeMemory(renderer->core.device, texture->imageMemory, nullptr);
    delete texture;
}

/* More commonly used, destroy all currently loaded textures */
void destroyAllTextures() {
    // clear all textures
    for (Texture* texture : renderer->loadedTextures) {
        vkDestroyImageView(renderer->core.device, renderer->textureViews[texture->imageViewIndex], nullptr);
        vkDestroyImage(renderer->core.device, texture->image, nullptr);
        vkFreeMemory(renderer->core.device, texture->imageMemory, nullptr);
        delete texture;
    }
}
