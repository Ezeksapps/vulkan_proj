#include "vk_swapchain.h"


/* The swap chain is the queue for rendering & displaying frames.
 * This is the structure images are rendered into before being passed to the framebuffer
 * This function will get the required information & create the frame buffer
 */
void createSwapchain(VkCore* core, VkSwapchain* swapchain, uint32_t width, uint32_t height) {
    SwapchainSupportDetails swapchainSupport = querySwapchainSupport(core->physDevice, core->surface);

    VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapchainSupport.formats);
    VkPresentModeKHR presentMode = chooseSwapPresentMode(swapchainSupport.presentModes);
    VkExtent2D extent = chooseSwapExtent(swapchainSupport.capabilities, width, height);

    uint32_t imageCount = swapchainSupport.capabilities.minImageCount + 1;
    if (swapchainSupport.capabilities.maxImageCount > 0 && imageCount > swapchainSupport.capabilities.maxImageCount) {
        imageCount = swapchainSupport.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = core->surface;

    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    QueueFamilyIndices indices = findQueueFamilies(core);
    uint32_t queueFamilyIndices[] = {indices.graphicsFamily.value(), indices.presentFamily.value()};

    if (indices.graphicsFamily != indices.presentFamily) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    createInfo.preTransform = swapchainSupport.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;

    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(core->device, &createInfo, nullptr, &swapchain->handle) != VK_SUCCESS) {
        throw std::runtime_error("failed to create swap chain!");
    }

    vkGetSwapchainImagesKHR(core->device, swapchain->handle, &imageCount, nullptr);
    swapchain->images.resize(imageCount);
    vkGetSwapchainImagesKHR(core->device, swapchain->handle, &imageCount, swapchain->images.data());

    swapchain->imageFormat = surfaceFormat.format;
    swapchain->extent = extent;
}


/* An image view's function is in its name. It acts as a 'view' into the image,
 * defining how to access the image & which parts to access.
 * This function will create needed image views
 */
void createImageViews(VkCore* core, VkSwapchain* swapchain) {

    swapchain->imageViews.resize(swapchain->images.size());

    for (uint32_t i = 0; i < swapchain->images.size(); ++i) {
        swapchain->imageViews[i] = createImageView(core->device, swapchain->images[i], swapchain->imageFormat);
    }
}



/* A framebuffer is an object that holds references to image views used as attachments for rendering.
 * Each framebuffer corresponds to a specific image in the swap chain
 */
void createFrameBuffers(VkCore* core, VkSwapchain* swapchain, VkRenderPass renderPass) {
    // Set the dimensions of all framebuffers to match those of the swap chain images
    swapchain->framebuffers.resize(swapchain->imageViews.size());

    /* Create a framebuffer for all swap chain images */
    for (size_t i = 0; i < swapchain->imageViews.size(); ++i) {
        VkImageView attachments[] = { // attach the corresponding image views
           swapchain->imageViews[i]
        };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO; // struct type, assigned to an enum constant from VkStructureType
        framebufferInfo.renderPass = renderPass;                           // render pass defining what render passes the framebuffer will be compatible with
        framebufferInfo.attachmentCount = 1;                               // number of attachments
        framebufferInfo.pAttachments = attachments;                        // attachments array
        framebufferInfo.width = swapchain->extent.width;                   // framebuffer width
        framebufferInfo.height = swapchain->extent.height;                 // framebuffer height
        framebufferInfo.layers = 1;                                        // layers for framebuffer (single-layer image)

        // create frame buffer
        if (vkCreateFramebuffer(core->device, &framebufferInfo, nullptr, &swapchain->framebuffers[i]) != VK_SUCCESS) {
            throw std::runtime_error("failed to create framebuffer!");
        }
    }
}


void recreateSwapchain(VkCore* core, VkSwapchain* swapchain, VkRenderPass renderPass, uint32_t width, uint32_t height) {
    vkDeviceWaitIdle(core->device);

    cleanupSwapchain(core, swapchain);

    createSwapchain(core, swapchain, width, height);
    createImageViews(core, swapchain);
    createFrameBuffers(core, swapchain, renderPass);
}


void cleanupSwapchain(VkCore* core, VkSwapchain* swapchain) {
    for (auto framebuffer : swapchain->framebuffers) {
        vkDestroyFramebuffer(core->device, framebuffer, nullptr);
    }

    for (auto imageView : swapchain->imageViews) {
        vkDestroyImageView(core->device, imageView, nullptr);
    }


    vkDestroySwapchainKHR(core->device, swapchain->handle, nullptr);
}
