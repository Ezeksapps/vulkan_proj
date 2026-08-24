#pragma once

#include "common.h"

typedef struct Texture {
    VkImage image;
    VkDeviceMemory imageMemory;
    int imageViewIndex; // this being its index in the renderer's textureImageViews
    /* Image sampler is not specific to the texture, global sampler is in renderer */
} Texture;

int loadTexture(const std::string& filename);
void destroyTexture(const int& textureIndex);
void destroyAllTextures();
