#pragma once

#include "vk_common.h"

void createInst(VkCore* core, uint32_t extensionCount, const char** extensions);
void setupGraphics(VkCore* core);
void cleanupCore(VkCore* core);
