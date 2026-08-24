#include "vk_pipeline.h"

/* A Render Pass is a collection of rendering commands defining how images are rendered to a framebuffer.
 * Specifically, it defines the framebuffer attachments used while rendering,
 * the number of colour & depth buffers, how many samples to use for each of them & how their contents should be handled
 */
void createRenderPass(VkCore* core, VkSwapchain* swapchain, VkGraphicsPipeline* pipeline) {

    /* Attachment describes a framebuffer image that will be used for rendering.
     * In this case, it's a colour attachment (the final image for display)
     */
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = swapchain->imageFormat;                           // pixel format of the attachment (matches swap chain images)
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;                           // specifies number of samples in image (use 1 sample per pixel)
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;                      // clear attachment before rendering (to black)
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;                    // store rendered contents after rendering
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;           // no stencil buffer, so don't care
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;         // no stencil buffer, so don't care
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;                 // layout the attachment image subresource will be in when a render pass instance begins
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;             // final layout for presentation to screen

    /* Attachment Reference references an attachment by index and specifies what layout it should be in
     * during a subpass. This tells Vulkan how to transition the image between layouts.
     */
    VkAttachmentReference colorAttachmentRef{};
    colorAttachmentRef.attachment = 0;                                         // index of attachment in attachment list
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;      // optimal layout for colour attachment operations

    /* A subpass is a single phase of rendering within the render pass.
     * This subpass will draw to the colour attachment using a graphics pipeline
     */
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;               // pipeline type for this subpass, which is graphics
    subpass.colorAttachmentCount = 1;                                          // number of colour attachments used
    subpass.pColorAttachments = &colorAttachmentRef;                           // pointer to colour attachment ref

    // inputAttachments, resolveAttachments, depthStencilAttachment aren't used for now //

    /* struct combining attachments & subpasses into a complete render pass.
     * Additional dependencies between subpasses can be added here, but are omitted for single subpass
     */
    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;          // struct type, assigned to an enum constant from VkStructureType
    renderPassInfo.attachmentCount = 1;                                        // number of attachments in pAttachments array
    renderPassInfo.pAttachments = &colorAttachment;                            // pointer to array of attachment descriptions
    renderPassInfo.subpassCount = 1;                                           // number of subpasses in pSubpasses array
    renderPassInfo.pSubpasses = &subpass;                                      // pointer to array of subpass descriptions

    // create the render pass
    if (vkCreateRenderPass(core->device, &renderPassInfo, nullptr, &pipeline->renderPass) != VK_SUCCESS) {
        throw std::runtime_error("failed to create render pass!");
    }
}

/* From docs.vulkan.org:
 *
 * "A descriptor is an opaque data structure used to access shader resources such as buffers, images, or samplers.
 * Rather than existing as distinct objects, descriptors are handled as opaque data,
 * which can be accessed by a shader through descriptor heaps, descriptor buffers, or descriptor sets."
 *
 * "A descriptor set layout object is defined by an array of zero or more descriptor bindings."
 */
void createDescriptorSetLayout(VkCore* core, VkGraphicsPipeline* pipeline) {

    /* Per-frame UBO (proj & view matrices) */
    VkDescriptorSetLayoutBinding perFrameBinding{};
    perFrameBinding.binding = 0;
    perFrameBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    perFrameBinding.descriptorCount = 1;
    perFrameBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    perFrameBinding.pImmutableSamplers = nullptr;

    /* Per-sprite dynamic buf (model matrices) */
    VkDescriptorSetLayoutBinding perSpriteBinding{};
    perSpriteBinding.binding = 1;
    perSpriteBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    perSpriteBinding.descriptorCount = 1;
    perSpriteBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    perSpriteBinding.pImmutableSamplers = nullptr;

    /* shared sampler for all array textures */
    VkDescriptorSetLayoutBinding samplerBinding{};
    samplerBinding.binding = 2;
    samplerBinding.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
    samplerBinding.descriptorCount = 1;
    samplerBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    samplerBinding.pImmutableSamplers = nullptr;

    /* texture array of sampled images */
    VkDescriptorSetLayoutBinding textureArrayBinding{};
    textureArrayBinding.binding = 3;
    textureArrayBinding.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    textureArrayBinding.descriptorCount = MAX_TEXTURES;  // Array of textures
    textureArrayBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    textureArrayBinding.pImmutableSamplers = nullptr;

    std::array<VkDescriptorSetLayoutBinding, 4> bindings = {
        perFrameBinding, perSpriteBinding, samplerBinding, textureArrayBinding
    };

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
    layoutInfo.pBindings = bindings.data();

    if (vkCreateDescriptorSetLayout(core->device, &layoutInfo, nullptr, &pipeline->descriptorSetLayout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create descriptor set layout!");
    }
}

VkShaderModule createShaderModule(const VkDevice& device, const std::vector<uint8_t>& code) {
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule;
    if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
        throw std::runtime_error("failed to create shader module!");
    }

    return shaderModule;
}

/* Define & create graphics pipeline used by program
 * The graphics pipeline is made up of these steps:
 * - Input assembler  (gather vertex data from buffers)
 * - Vertex shader    (transforms vertext positions)
 * - Tesselation      (subdivides geometry)
 * - Geometry shader  (generate/modify primitives)
 * - Rasterisation    (converts vertices to fragments, meaning pixels)
 * - Fragment shader  (determine colour of each fragment)
 * - Colour blending  (combine fragments with existing framebuffer contents)
 */
void createGraphicsPipeline(VkCore* core, VkGraphicsPipeline* pipeline, const char* vertPath, const char* fragPath) {

    std::vector<uint8_t> vertShaderCode = readAsset(vertPath);
    std::vector<uint8_t> fragShaderCode = readAsset(fragPath);

    VkShaderModule vertShaderModule = createShaderModule(core->device, vertShaderCode);
    VkShaderModule fragShaderModule = createShaderModule(core->device, fragShaderCode);

    /* Shader modules must be assigned to the specific stage of the graphics pipeline they belong to */

    /* ---- Assign vertex shaders ---- */

    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    /* ---- Assign fragment shaders ---- */

    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    /* Wrap all assiged shaders in a shader stages array */
    VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

    /* Define format for vertex data that'll be passed to vertext shader */
    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO; // struct type, assigned to an enum constant from VkStructureType

    auto bindingDescription = Vertex::getBindingDescription();
    auto attributeDescriptions = Vertex::getAttributeDescriptions();

    vertexInputInfo.vertexBindingDescriptionCount = 1;                                                     // number of vertex binding descriptions provided in pVertexBindingDescriptions
    vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()); // number of vertex attribute descriptions provided in pVertexAttributeDescriptions
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;                                      // pointer to an array of VkVertexInputBindingDescription structs
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();                           // pointer to an array of VkVertexInputAttributeDescription structs

    /* struct defining two things:
     * - what kind of geometry will be drawn from the vertices
     * - if primitive restart should be enabled
     */
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO; // struct type, assigned to an enum constant from VkStructureType
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;                      // defines the primitive topology
    inputAssembly.primitiveRestartEnable = VK_FALSE;                                   // controls whether a special vertex index value is treated as restarting the assembly of primitives

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_FRONT_BIT;
    rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE; // flip depending on y orientation
    //rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.logicOp = VK_LOGIC_OP_COPY;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;
    colorBlending.blendConstants[0] = 0.0f;
    colorBlending.blendConstants[1] = 0.0f;
    colorBlending.blendConstants[2] = 0.0f;
    colorBlending.blendConstants[3] = 0.0f;

    std::vector<VkDynamicState> dynamicStates = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
    dynamicState.pDynamicStates = dynamicStates.data();

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pushConstantRangeCount = 0;
    pipelineLayoutInfo.pSetLayouts = &pipeline->descriptorSetLayout;

    if (vkCreatePipelineLayout(core->device, &pipelineLayoutInfo, nullptr, &pipeline->layout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout!");
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = pipeline->layout;
    pipelineInfo.renderPass = pipeline->renderPass;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;

    if (vkCreateGraphicsPipelines(core->device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline->handle) != VK_SUCCESS) {
        throw std::runtime_error("failed to create graphics pipeline!");
    }

    vkDestroyShaderModule(core->device, fragShaderModule, nullptr);
    vkDestroyShaderModule(core->device, vertShaderModule, nullptr);
}

void cleanupPipeline(VkCore* core, VkGraphicsPipeline* pipeline) {
    vkDestroyPipeline(core->device, pipeline->handle, nullptr);
    vkDestroyPipelineLayout(core->device, pipeline->layout, nullptr);
    vkDestroyRenderPass(core->device, pipeline->renderPass, nullptr);
}

