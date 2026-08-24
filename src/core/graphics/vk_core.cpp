#include "vk_core.h"

#ifdef BUILD_DEBUG
const bool enableValidationLayers = true;
#else
const bool enableValidationLayers = false;
#endif

const std::vector<const char*> validationLayers = { // only used if the BUILD_DEBUG macro is defined, defines validation layers to request
    "VK_LAYER_KHRONOS_validation"
};


/* --- DEBUG FUNCS --- */

#ifdef BUILD_DEBUG


// TODO: annotate debug functions (these are currently just copied off the tutorial)

bool checkValidationLayerSupport() {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    for (const char* layerName : validationLayers) {
        bool layerFound = false;
        for (const auto& layerProperties : availableLayers) {
            if (strcmp(layerName, layerProperties.layerName) == 0) {
                layerFound = true;
                break;
            }
        }
        if (!layerFound) {
            return false;
        }
    }
    return true;
}

/* Wrapper function that loads and calls vkCreateDebugUtilsMessengerEXT. Required,
 * since we need to manually load function pointers for Vulkan extenstions at runtime
 */
VkResult CreateDebugUtilsMessengerEXT(VkInstance inst, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
                                      const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger) {

    // check if the requested extenstion is supported by the driver. Returns null if not
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) {
        return func(inst, pCreateInfo, pAllocator, pDebugMessenger); // if extension is supported, run the callback
    } else {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

void DestroyDebugUtilsMessengerEXT(VkInstance inst, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator) {
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT");
    if (func != nullptr) {
        func(inst, debugMessenger, pAllocator);
    }

}

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType,
                                             const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {

    std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;
    return VK_FALSE;
}

void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo) {
    createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = debugCallback;
}

void setupDebugMessenger(VkCore* core) {
    if (!enableValidationLayers) return;

    VkDebugUtilsMessengerCreateInfoEXT createInfo;
    populateDebugMessengerCreateInfo(createInfo);

    if (CreateDebugUtilsMessengerEXT(core->inst, &createInfo, nullptr, &core->debugMessenger) != VK_SUCCESS) {
        throw std::runtime_error("failed to set up debug messenger!");
    }
} // ANNOTATE!

#endif



/* --- HELPER FUNCS --- */




/* Check that all requested device extenstions are supported by a candidate GPU */
bool checkDeviceExtensionSupport(VkPhysicalDevice device) {
    uint32_t extensionCount;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());

    // go through all requested extensions & if they are available, erase them from the request list
    for (const auto& extension : availableExtensions) {
        requiredExtensions.erase(extension.extensionName);
    }

    // if requiredExtensions is empty, then all needed device extensions were found
    return requiredExtensions.empty();
}

/* Confirms suitability of a candidate GPU by checking if all required extensions are present
 * NOTE: surface is also a required param due to the swap chain support checks needing access to it
 */
bool isDeviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface) {

    bool extensionsSupported = checkDeviceExtensionSupport(device);

    bool swapchainAdequate = false;
    if (extensionsSupported) {
        SwapchainSupportDetails swapchainSupport = querySwapchainSupport(device, surface);
        swapchainAdequate = !swapchainSupport.formats.empty() && !swapchainSupport.presentModes.empty();
    }

    VkPhysicalDeviceFeatures supportedFeatures;
    vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

    return extensionsSupported && swapchainAdequate && supportedFeatures.samplerAnisotropy;
}


/*  Look through all GPUs on the hardware & score them in order of capability.
 *  For example, if a system has an integrated GPU & a discrete GPU (dedicated graphics card),
 *  the discrete GPU will recieve a higher score in the final sorted vector.
 *  These scores will be used to determine which GPU is best to use
 *  Credit for this template: https://gamedev.stackexchange.com/questions/124738/
 */
std::vector<int> getPhysDeviceScores(const std::vector<VkPhysicalDevice>& devices) {

    std::vector<int> gpuScores;

    for (const auto& device : devices) {
        /* get the properties of this GPU */
        auto deviceProps = VkPhysicalDeviceProperties{};
        vkGetPhysicalDeviceProperties(device, &deviceProps);

        // NOTE: The scoring system is fairly arbitrary, all it does is assign higher scores to better GPUs
        int gpuScore = 0;

        /* Determine type of GPU */

        if (deviceProps.deviceType == VkPhysicalDeviceType::VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            // Discrete GPU
            gpuScore += 1000;
        }
        else if (deviceProps.deviceType == VkPhysicalDeviceType::VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
            // Integrated GPU
            gpuScore += 500;
        }
        else {
            // Computer ain't computing
        }

        // Determine the available device local memory
        auto memoryProps = VkPhysicalDeviceMemoryProperties{};
        vkGetPhysicalDeviceMemoryProperties(device, &memoryProps);

        // find heaps
        auto heapsPointer = memoryProps.memoryHeaps;
        auto heaps = std::vector<VkMemoryHeap>(heapsPointer, heapsPointer + memoryProps.memoryHeapCount);

        for (const auto& heap : heaps) {
            if (heap.flags & VkMemoryHeapFlagBits::VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                /* Device local heap is equal to the size of total GPU VRAM, this is accessed using the heap.size property.
                 * Although this may in some cases not be accurate, the program will assume that the GPU with the most VRAM is the best
                 * & rate that one higher than all others
                 */

                int vram_gb = heap.size >> 30;  // convert VRAM size to GB
                // add size of VRAM to score
                gpuScore += vram_gb;

                // I'll keep the loop, since that was in the code adapted from stackexchange,
                // though the first heap should be the VRAM in all cases
                break;
            }

        }

        gpuScores.push_back(gpuScore);
    }

    std::sort(gpuScores.begin(), gpuScores.end(), std::greater<int>()); // sort the GPU scores in descending order

    return gpuScores;
}


void selectPhysDevice(VkCore* core) {
    core->physDevice = VK_NULL_HANDLE;

    uint32_t deviceCount = 0;

    /* Check & enumerate GPUs on this system that support Vulkan, returns 0 if no devices with Vulkan support exist
     *  NOTE: Vulkan 1.0 released feb 2016, meaning that most devices made prior to 2017 won't have Vulkan support
     */
    vkEnumeratePhysicalDevices(core->inst, &deviceCount, nullptr);

    if (deviceCount == 0) {
        throw std::runtime_error("Could not find a GPU supporting Vulkan. The program doesn't currently support OpenGL, but might in future");
    }

    /* Load all enumerated GPUs into a vector */
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(core->inst, &deviceCount, devices.data());

    const std::vector<int>& deviceScores = getPhysDeviceScores(devices);

    /* The best GPU found by the checks will be at the top & should, in most cases, be the one that ends up selected.
     * If for some reason, that GPU was found unsuitable by the validator function, loop through the other candidates until
     * A suitable GPU is found
     */
    for (int deviceIndex = 0; deviceIndex < deviceScores.size(); ++deviceIndex) {
        if (isDeviceSuitable(devices[deviceIndex], core->surface)) {
            core->physDevice = devices[deviceIndex];
            break;
        }
    }

    if (core->physDevice == VK_NULL_HANDLE) {
        throw std::runtime_error("failed to find a suitable GPU!");
    }
}

/* A Logical Device acts as an interface to the physical device (the GPU).
 * It is responsibe for handling the queue families, enabled device features and enabled device extentions
 */
void createLogicalDevice(VkCore* core) {

    // get required queue families & return their indices
    QueueFamilyIndices indices = findQueueFamilies(core);

    // stores all the queue family creation structures for every unique queue family used by the program
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    // defines the unique queue families used by the program
    std::set<uint32_t> uniqueQueueFamilies = {
        indices.graphicsFamily.value(),
        indices.presentFamily.value()
    };

    /* The queue priority system assigns each queue a normalised floating-point value between 0.0 & 1.0
     * The higher the priority a queue has, the more processing time should be allocated to it
     */
    float queuePriority = 1.0f;

    for (uint32_t queueFamily : uniqueQueueFamilies) {

        /* This struct provides the number of queues needed for a single queue family */
        VkDeviceQueueCreateInfo queueCreateInfo{};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;   // struct type, assigned to an enum constant from VkStructureType
        queueCreateInfo.queueFamilyIndex = queueFamily;                       // the index of the queue family in which to create the queues on this device
        queueCreateInfo.queueCount = 1;                                       // number of queues desired
        queueCreateInfo.pQueuePriorities = &queuePriority;                    // The queue priority for this device queue, which is 1.0f (highest)

        queueCreateInfos.push_back(queueCreateInfo); // add the newly-created structure to the vector
    }

    /* Physical device features. Allows us to request specific GPU features like geometry shaders */
    VkPhysicalDeviceFeatures deviceFeatures{};
    deviceFeatures.samplerAnisotropy = VK_TRUE; // for image sampling
    /* -------------------------------------- */

    /* Provides information for the creation of the logical device.
     * Combines queue creation info, device features, extension & validation layers
     */
    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;                          // struct type, assigned to an enum constant from VkStructureType
    createInfo.pQueueCreateInfos = queueCreateInfos.data();                           // points to an array of VkDeviceQueueCreateInfo structs describing the queues requested for creation
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()); // integer size of the pQueueCreateInfos array
    createInfo.pEnabledFeatures = &deviceFeatures;                                    // points to a VkPhysicalDeviceFeatures struct containing boolean indicators of all the features to be enabled
    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());// number of device extenstions to enale
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();                     // names of device extenstions to enable
    createInfo.enabledLayerCount = 0;                                                 // unused legacy field, keep as 0 at all times

    /* Only used if the BUILD_DEBUG macro is defined */
    if (enableValidationLayers) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    } else {
        createInfo.enabledLayerCount = 0;
    }


    // create the virtual device
    if (vkCreateDevice(core->physDevice, &createInfo, nullptr, &core->device) != VK_SUCCESS) {
        throw std::runtime_error("failed to create logical device!");
    }

    // get queue handles so commands can actually be submitted
    vkGetDeviceQueue(core->device, indices.graphicsFamily.value(), 0, &core->graphicsQueue);
    vkGetDeviceQueue(core->device, indices.presentFamily.value(), 0, &core->presentQueue);
}

/*
* Drawing commands in Vulkan are not directly executed through function calls. Instead,
* all desired commands to execute are stored in command buffer objects. This approach allows
* all commands to be submitted together for more efficient processing.
* Before command buffers can be created, we need a command pool to manage memory allocation for the buffers
*/
void createCommandPool(VkCore* core) {
    QueueFamilyIndices queueFamilyIndices = findQueueFamilies(core);

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;           // struct type, assigned to an enum constant from VkStructureType
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;      // bitmask indicating usage behavior for the pool and command buffers allocated from it
    poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value(); // designates a queue family that all allocated buffers will be submitted to

    // create command pool
    if (vkCreateCommandPool(core->device, &poolInfo, nullptr, &core->commandPool) != VK_SUCCESS) {
        throw std::runtime_error("failed to create command pool!");
    }
}



/* --- HEADER FUNC DEFS --- */


void createInst(VkCore* core, uint32_t extensionCount, const char** extensions) {

    /*
     * This provides information regarding the program to Vulkan. It's not technically required, but allows
     * Vulkan to apply optimisations based on this information if it finds them.
     *
     * According to the Vulkan Tutorial:
     * "This data is technically optional, but it may provide some useful information to the driver in order to optimise our specific application"
     *
     */

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;    // struct type, assigned to an enum constant from VkStructureType
    appInfo.pApplicationName = "Program";                  // Name that Vulkan should identify this program with
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0); // Version number of this program used by vulkan
    appInfo.pEngineName = "No Engine";                     // Informs Vulkan of the engine used to create this program, which is none in this case
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);      // Version number of program engine
    appInfo.apiVersion = VK_API_VERSION_1_0;               // using Vulkan 1.0 (2016) as minumum

    // ----------------------------------------------

    // The provided extensions are the platform specific ones given by the entry points, but we also may need to add some universally-needed
    // extenstions. For example, the debug utils extenstion for a debug build. So, extend the extensions provided to the function
    std::vector<const char*> enabledExtensions(extensions, extensions + extensionCount);

    /* struct specifying information for the creation of a debug layer, unused in release builds */
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};

    if (enableValidationLayers) {
        if (!checkValidationLayerSupport()) {
            throw std::runtime_error("Validation layers requested but not available!");
        }
        enabledExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME); // add debug utils to extension list
        populateDebugMessengerCreateInfo(debugCreateInfo);
    }

    /* Required struct. Provides Vulkan information on how to generate the new Vulkan Instance */

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;                          // struct type, assigned to an enum constant from VkStructureType
    createInfo.pApplicationInfo = &appInfo;                                             // Relevant VkApplicationInfo struct for this instance
    createInfo.enabledExtensionCount = static_cast<uint32_t>(enabledExtensions.size()); // Number of Vulkan extenstions to enable
    createInfo.ppEnabledExtensionNames = enabledExtensions.data();                      // Names of these extenstions

    if (enableValidationLayers) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());  // Number of global layers to enable
        createInfo.ppEnabledLayerNames = validationLayers.data();                       // Names of these layers
        createInfo.pNext = &debugCreateInfo;                                            // points to a struct extending this one (the debug layer creation info struct)
    } else {
        createInfo.enabledLayerCount = 0;   // Number of global layers to enable
        createInfo.pNext = nullptr;         // NULL, as no struct extends this one in the case of a release build
    }

    if (vkCreateInstance(&createInfo, nullptr, &core->inst) != VK_SUCCESS) { // create new Vulkan inst
        throw std::runtime_error("Could not create a Vulkan instance");
    }

    if (enableValidationLayers) {
        setupDebugMessenger(core);
    }
}



void setupGraphics(VkCore* core) {
    selectPhysDevice(core);
    createLogicalDevice(core);
    createCommandPool(core);
}

void cleanupCore(VkCore* core) {

    vkDestroyCommandPool(core->device, core->commandPool, nullptr);

    vkDestroyDevice(core->device, nullptr);

    if (enableValidationLayers && core->debugMessenger != VK_NULL_HANDLE) { // only applies to debug builds
        DestroyDebugUtilsMessengerEXT(core->inst, core->debugMessenger, nullptr);
    }

    vkDestroySurfaceKHR(core->inst, core->surface, nullptr);
    vkDestroyInstance(core->inst, nullptr);
}
