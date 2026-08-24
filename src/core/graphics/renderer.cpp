#include "renderer.h"
#include "../entity/entity_manager.h"
#include <glm/gtc/matrix_transform.hpp>

VkRenderer* renderer = nullptr; /* Define global renderer */

/* TODO: vertex data must be passed through a re-usable system, preferrably though Entity, Texture or matrix_ops */

// The indices are re-usable for any quad, but vertex data should be dynamic //

const std::vector<Vertex> vertices = {
    {{0.0f, 0.0f}, {0.0f, 1.0f}, 0},        // top-left (UV: 0,1)
    {{192.0f, 0.0f}, {1.0f, 1.0f}, 0},      // top-right (UV: 1,1)
    {{192.0f, 192.0f}, {1.0f, 0.0f}, 0},    // bottom-right (UV: 1,0)
    {{0.0f, 192.0f}, {0.0f, 0.0f}, 0}       // bottom-left (UV: 0,0)
};

const std::vector<uint32_t> indices = {0, 1, 2, 2, 3, 0};

/* TEMP CONSTANTS ABOVE, REMOVE! */
// ----------------------------- //


glm::mat4 getEntityModelMatrix(const Entity* entity) {
    glm::mat4 model = glm::mat4(1.0f);

    // Order: Scale -> Rotate -> Translate
    model = glm::translate(model, entity->position);
    //model = glm::rotate(/* IMPLEMENT */);
    model = glm::scale(model, entity->scale);

    return model;
}


/* TEST */
/* Update per-frame UBO */
void updateUniformBuffer(uint32_t currentFrame) {
    UniformBufferObject ubo{};

    /* glm::ortho(<left edge>, <right edge>, <top>, <bottom>, <z-near>, <z-far>)
     */
    ubo.proj = glm::ortho(0.0f, DISPLAY_RES[0], DISPLAY_RES[1], 0.0f, -1.0f, 1.0f);

    // camera matrix TODO: make position controllable
    ubo.view = glm::mat4(1.0f);

    // Copy to uniform buffer
    memcpy(renderer->uniformBuffers.mapped[currentFrame], &ubo, sizeof(ubo));
}

/* Update dynamic buffer with all entity textures */
void updateDynamicBuffer() {

    const std::vector<Entity*>& entities = getAllEntities();  // IMPLEMENT

    uint32_t spriteCount = 0;
    for (const Entity* entity : entities) {
        if (spriteCount >= MAX_TEXTURES) break;

        /* From Entity.h, calc model matrix from pos & scale stored in Entitiy */
        glm::mat4 model = getEntityModelMatrix(entity);

        /* Copy to dynamic buffer, with offset */
        void* dest = (char*)renderer->dynamicBuffer.mapped + (spriteCount * renderer->dynamicBuffer.alignedSize);
        memcpy(dest, &model, sizeof(glm::mat4));

        ++spriteCount;
    }
}
/* END TEST */

/* There is only ever one texture sampler, used on every loaded texture in the pool,
 * This function has been moved here instead of being in texture.cpp, as the texture .cpp/.h
 * are meant for operations that execute for every new created texture */
void createTextureSampler() {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(renderer->core.physDevice, &properties);

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (vkCreateSampler(renderer->core.device, &samplerInfo, nullptr, &renderer->textureSampler) != VK_SUCCESS) {
        throw std::runtime_error("failed to create texture sampler!");
    }

    std::cout << "Texture sampler created: " << renderer->textureSampler
    << " (anisotropy: " << samplerInfo.maxAnisotropy << ")" << std::endl;
}


void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = 0;
    beginInfo.pInheritanceInfo = nullptr;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        throw std::runtime_error("failed to begin recording command buffer!");
    }

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = renderer->pipeline.renderPass;
    renderPassInfo.framebuffer = renderer->swapchain.framebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = renderer->swapchain.extent;

    VkClearValue clearColor = {{{0.0f, 0.0f, 0.0f, 1.0f}}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, renderer->pipeline.handle);

    /* DRAW COMMANDS */

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)renderer->swapchain.extent.width;
    viewport.height = (float)renderer->swapchain.extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = renderer->swapchain.extent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    // bind vertex buffers
    VkBuffer vertexBuffers[] = {renderer->vertexBuffer.handle};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
    // bind index buffer
    vkCmdBindIndexBuffer(commandBuffer, renderer->indexBuffer.handle, 0, VK_INDEX_TYPE_UINT32);

    // Temporary indices (from global, or pass as parameter)
    extern const std::vector<uint32_t> indices;

    /* NEW IMPL */
    uint32_t activeSpriteCount = getEntityCount();

    for (uint32_t spriteIndex = 0; spriteIndex < activeSpriteCount; ++spriteIndex) {
        // matrix calcs already in buffer
        uint32_t dynamicOffset = spriteIndex * renderer->dynamicBuffer.alignedSize;

        // bind descriptor sets with offset
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                renderer->pipeline.layout, 0, 1,
                                &renderer->descriptorSets[renderer->currentFrame],
                                1, &dynamicOffset);

        /* DRAW QUAD */
        vkCmdDrawIndexed(commandBuffer, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
    }



    /* END DRAW COMMANDS */

    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to record command buffer!");
    }
}

void drawFrame() {
    uint32_t currentFrame = renderer->currentFrame;

    vkWaitForFences(renderer->core.device, 1, &renderer->inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);
    vkResetFences(renderer->core.device, 1, &renderer->inFlightFences[currentFrame]);

    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(renderer->core.device, renderer->swapchain.handle,
                                            UINT64_MAX,
                                            renderer->imageAvailableSemaphores[currentFrame],
                                            VK_NULL_HANDLE, &imageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        // TODO: recreate swapchain
        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        throw std::runtime_error("failed to acquire swap chain image!");
    }

    /* update UBO matrices & per-entity model matrices */
    updateUniformBuffer(currentFrame);
    updateDynamicBuffer();
    /* ----------------------------------------------- */

    vkResetCommandBuffer(renderer->commandBuffers[currentFrame], 0);
    recordCommandBuffer(renderer->commandBuffers[currentFrame], imageIndex);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[] = {renderer->imageAvailableSemaphores[currentFrame]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;

    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &renderer->commandBuffers[currentFrame];

    VkSemaphore signalSemaphores[] = {renderer->renderFinishedSemaphores[imageIndex]};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(renderer->core.graphicsQueue, 1, &submitInfo, renderer->inFlightFences[currentFrame]) != VK_SUCCESS) {
        throw std::runtime_error("failed to submit draw command buffer!");
    }

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderer->renderFinishedSemaphores[imageIndex];

    VkSwapchainKHR swapChains[] = {renderer->swapchain.handle};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;

    presentInfo.pImageIndices = &imageIndex;

    result = vkQueuePresentKHR(renderer->core.presentQueue, &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || renderer->framebufferResized) {
        renderer->framebufferResized = false;
        recreateSwapchain(&renderer->core, &renderer->swapchain, renderer->pipeline.renderPass, renderer->windowWidth, renderer->windowHeight);
    } else if (result != VK_SUCCESS) {
        throw std::runtime_error("failed to present swap chain image!");
    }

    renderer->currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}




void createCommandBuffers(VkCore* core, std::vector<VkCommandBuffer>& commandBuffers, uint32_t maxFramesInFlight) {
    commandBuffers.resize(maxFramesInFlight);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;         // struct type, assigned to an enum constant from VkStructureType
    allocInfo.commandPool = core->commandPool;                                // command pool managing this command buffer
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;                        // buffer level
    allocInfo.commandBufferCount = maxFramesInFlight;                         // number of buffers to allocate from pool

    // create command buffers
    if (vkAllocateCommandBuffers(core->device, &allocInfo, commandBuffers.data()) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate command buffers!");
    }
}

/* surface creation first requires an active Vulkan instance, but the details of the creation of this surface are platform-specific
 * & cannot be done here, since the intended architecture is that all platform-specific details are handled by the platform entry points.
 * The solution is to split up renderer init into first initialising the Vulkan instance, then allowing the platform entry point to
 * use that instance to create the surface, then complete renderer init with this newly created surface
 */
void initVkCore(const uint32_t& widthInitial, const uint32_t& heightInitial, const uint32_t& extensionCount, const char** extensions) {
    renderer = new VkRenderer(); /* allocate mem for global renderer */

    renderer->windowWidth = widthInitial;
    renderer->windowHeight = heightInitial;

    createInst(&renderer->core, extensionCount, extensions);
}

void initRenderer(VkSurfaceKHR surface) {

    renderer->core.surface = surface; /* platform entry point has now passed surface, use it */
    setupGraphics(&renderer->core);

    createSwapchain(&renderer->core, &renderer->swapchain, renderer->windowWidth, renderer->windowHeight);
    createImageViews(&renderer->core, &renderer->swapchain);

    std::cout << "swapchain & image views created\n";

    createRenderPass(&renderer->core, &renderer->swapchain, &renderer->pipeline);
    createFrameBuffers(&renderer->core, &renderer->swapchain, renderer->pipeline.renderPass);
    createDescriptorSetLayout(&renderer->core, &renderer->pipeline);
    createGraphicsPipeline(&renderer->core, &renderer->pipeline, "assets/shaders/vert.spv", "assets/shaders/frag.spv");

    std::cout << "pipeline initialised\n";

    /* VK_BUFFERS SETUP */
    createVertexBuffer(&renderer->core, &renderer->vertexBuffer, vertices.data(), vertices.size() * sizeof(Vertex));
    createIndexBuffer(&renderer->core, &renderer->indexBuffer, indices.data(), indices.size() * sizeof(uint32_t));
    createUniformBuffers(&renderer->core, &renderer->uniformBuffers, sizeof(UniformBufferObject));
    createDynamicBuffer(&renderer->core, &renderer->dynamicBuffer, sizeof(glm::mat4));

    std::cout << "buffers initialised\n";

    createTextureSampler(); // Create global sampler for the textures' image views

    /* VK_DESCRIPTORS SETUP */
    createDescriptorPool(&renderer->core, &renderer->descriptorPool);
    createDescriptorSets(&renderer->core, renderer->descriptorPool,
                         renderer->pipeline.descriptorSetLayout,
                         renderer->descriptorSets);

    std::cout << "descriptors initliased\n";

    createCommandBuffers(&renderer->core, renderer->commandBuffers, MAX_FRAMES_IN_FLIGHT);

    /* VK_SYNC SETUP */
    uint32_t imageCount = static_cast<uint32_t>(renderer->swapchain.images.size());
    renderer->imageAvailableSemaphores.resize(imageCount);
    renderer->renderFinishedSemaphores.resize(imageCount);
    renderer->inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t i = 0; i < imageCount; ++i) {
        vkCreateSemaphore(renderer->core.device, &semaphoreInfo, nullptr, &renderer->imageAvailableSemaphores[i]);
        vkCreateSemaphore(renderer->core.device, &semaphoreInfo, nullptr, &renderer->renderFinishedSemaphores[i]);
    }
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        vkCreateFence(renderer->core.device, &fenceInfo, nullptr, &renderer->inFlightFences[i]);
    }

    std::cout << "sync objects created\n";

    renderer->currentFrame = 0;
    renderer->framebufferResized = 0;
}

void destroyRenderer() { /* TODO: change internal vulkan funcs to use destroy<> instead of cleanup<> */
    vkDeviceWaitIdle(renderer->core.device);

    // Cleanup sync objects
    cleanupSyncObjects(&renderer->core, renderer->imageAvailableSemaphores,
                       renderer->renderFinishedSemaphores, renderer->inFlightFences);

    // Cleanup buffers
    cleanupVertexBuffer(&renderer->core, &renderer->vertexBuffer);
    cleanupIndexBuffer(&renderer->core, &renderer->indexBuffer);
    cleanupUniformBuffers(&renderer->core, &renderer->uniformBuffers);
    cleanupDynamicBuffer(&renderer->core, &renderer->dynamicBuffer);

    // Cleanup descriptor pool
    cleanupDescriptorPool(&renderer->core, renderer->descriptorPool);

    // Cleanup pipeline & swapchain
    cleanupPipeline(&renderer->core, &renderer->pipeline);
    cleanupSwapchain(&renderer->core, &renderer->swapchain);

    // Cleanup core
    cleanupCore(&renderer->core);
}
