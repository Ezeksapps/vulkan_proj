#pragma once

#include "vk_common.h"

void createSyncObjects(VkCore* core, uint32_t imageCount,
                         std::vector<VkSemaphore>& imageAvailableSemaphores,
                         std::vector<VkSemaphore>& renderFinishedSemaphores,
                         std::vector<VkFence>& inFlightFences, uint32_t maxFramesInFlight);
void cleanupSyncObjects(VkCore* core, std::vector<VkSemaphore>& imageAvailableSemaphores,
                          std::vector<VkSemaphore>& renderFinishedSemaphores,
                          std::vector<VkFence>& inFlightFences);
