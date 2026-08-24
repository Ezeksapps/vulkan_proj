#include "vk_sync.h"

/* A semaphore controls async GPU-to-GPu work across different queues.
 * A fence controls async CPU-to-GPU work.
 * The name is a metaphor which is supposed to imply that the CPU 'waits on a fence' to know when GPU ops are completed
 */
void createSyncObjects(VkCore* core, uint32_t imageCount,
                       std::vector<VkSemaphore>& imageAvailableSemaphores,
                       std::vector<VkSemaphore>& renderFinishedSemaphores,
                       std::vector<VkFence>& inFlightFences, uint32_t maxFramesInFlight) {

    imageAvailableSemaphores.resize(imageCount);
    renderFinishedSemaphores.resize(imageCount);
    inFlightFences.resize(maxFramesInFlight);

    /* Creating a semaphore requires an info struct, despite no other fields apart from sType currently existing.
     * According to Vulkan docs: "Future versions of the Vulkan API or extensions may add functionality ... like it does for the other structures"
     * Since this program uses, at minimum, Vulkan 1.0, even if these features are added, they will not be used
     */
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    /* A fence can either be marked as signalled or unsignalled, signalled meaning that GPU ops are complete.
     * The initial state of the fence is set to signalled. If it were unsignalled, it would hang the program, as the CPU
     * has been instructed to wait indefinitely for some async GPU op to complete, when none yet exist
     */
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;           // initial state & behaviour


    // create semaphores for each image (validation layers complain if you do it by frame)
    for (size_t i = 0; i < imageCount; ++i) {
        if (vkCreateSemaphore(core->device, &semaphoreInfo, nullptr, &imageAvailableSemaphores[i]) != VK_SUCCESS ||
            vkCreateSemaphore(core->device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS) {

            throw std::runtime_error("failed to create sync objects for a frame!");
            }
    }
    // create fences per frame
    for (size_t i = 0; i < maxFramesInFlight; ++i) {
        vkCreateFence(core->device, &fenceInfo, nullptr, &inFlightFences[i]);
    }

}

void cleanupSyncObjects(VkCore* core, std::vector<VkSemaphore>& imageAvailableSemaphores,
                          std::vector<VkSemaphore>& renderFinishedSemaphores,
                          std::vector<VkFence>& inFlightFences) {

    for (auto& semaphore : imageAvailableSemaphores) {
        if (semaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(core->device, semaphore, nullptr);
        }
    }
    for (auto& semaphore : renderFinishedSemaphores) {
        if (semaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(core->device, semaphore, nullptr);
        }
    }
    for (auto& fence : inFlightFences) {
        if (fence != VK_NULL_HANDLE) {
            vkDestroyFence(core->device, fence, nullptr);
        }
    }

    imageAvailableSemaphores.clear();
    renderFinishedSemaphores.clear();
    inFlightFences.clear();

}
