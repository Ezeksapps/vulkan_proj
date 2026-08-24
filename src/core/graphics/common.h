#pragma once

/* Common includes & types for all graphics src code */

#include <vulkan/vulkan.h>

#include <stdexcept>
#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "../fsio/fsiocpp.hpp"

struct VkRenderer;

/* Global Renderer struct */
extern VkRenderer* renderer;

/* Global graphic constants */

/* In a basic setup, the host (CPU) is required to wait on a previous frame to finish before rendering the next,
 * this causes the host to spend most of its time idle while the GPU catches up. Frames in flight means processing multiple
 * frames at once in order to maximise available performance. This constant sets the number of frames that can be processed at any
 * one time
 * NOTE: having too high a value can introduce an opposite issue where the CPU can get too far ahead of the GPU, causing latency
 */
const int MAX_FRAMES_IN_FLIGHT = 2;

const int MAX_TEXTURES = 128; // alter if needed

/* DISPLAY RESOLUTION */
const std::array<float, 2> DISPLAY_RES = {512.0f, 384.0f};

/* Resolutions:
 * - 240 * 160 GBA screen resolution
 * - 256 * 192 DS screens resolution
 * - 400 * 240 3DS top screen resolution
 * - 320 * 240 3DS bottom screen resolution
 * - 384 * 216 CG50 (best calculator) screen resolution
 *
 * - 512 * 384 double the DS's resolution
 */
