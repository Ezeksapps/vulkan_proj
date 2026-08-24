/* Program entry point for GNU/Linux & Windows builds */

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "graphics/renderer.h"
#include "audio/audio.h"
#include "input/input_handler.h"
#include "../game.h"

#include <iostream>
#include <stdexcept>

GLFWwindow* window;

/* size at which initial window is created */
const uint32_t WIDTH_INITIAL = 800;
const uint32_t HEIGHT_INITIAL = 600;


void framebufferResizeCallback(GLFWwindow* window, int width, int height) {
    renderer->windowWidth = width;
    renderer->windowHeight = height;
    renderer->framebufferResized = true;
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        engineHandleInput(&key);  // Send raw keycode
    }
}

void initWindow() {
    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // signal no OpenGL context, since program uses Vulkan
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    window = glfwCreateWindow(WIDTH_INITIAL, HEIGHT_INITIAL, "Vulkan", nullptr, nullptr);
    glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);

    glfwShowWindow(window);
    glfwSetKeyCallback(window, keyCallback);
}

/* Window event loop. Events are handled by GLFW */
void mainLoop() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        gameUpdate();
        drawFrame();
    }

    vkDeviceWaitIdle(renderer->core.device);
}

/* Entry point */
int main() {
    try {
        initWindow();

        // Query Vulkan extenstions required by GLFW for window creation
        uint32_t glfwExtensionCount = 0;
        const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        std::cout << "about to initlaise Vulkan";

        initVkCore(WIDTH_INITIAL, HEIGHT_INITIAL, glfwExtensionCount, glfwExtensions);

        std::cout << "Vulkan instance successfully created\n";

        /* surface must be created before finishing renderer init */
        VkSurfaceKHR surface;
        if (glfwCreateWindowSurface(renderer->core.inst, window, nullptr, &surface) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create GLFW window surface");
        }

        initRenderer(surface);
        std::cout << "Renderer initialised successfully\n";

        initInputHandler();
        initAudio();
        initGame();

        mainLoop();

        // gameCleanup();
        destroyRenderer();

        glfwDestroyWindow(window);
        glfwTerminate();

    } catch (const std::exception& e) {
        std::cout << "----\n[!] Program About to exit, exception caught!";
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}


