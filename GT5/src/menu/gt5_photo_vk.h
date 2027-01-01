// gt5_photo_vk.h - [photo] Photo Mode's work on the finished picture with Vulkan: what gt5_photo_dx12.h is for Direct3D 12. Used by
// gt5_menu_vk.cpp only, on whichever thread presents (one at a time); what to do each frame comes from gt5_photo.cpp.
#pragma once
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#include <vulkan/vulkan.h>
#include "gt5_photo_gpu.h"

namespace gt5photovk {

// The renderer's device. False: no photos in this run (the driver lacks a function).
bool init(VkInstance inst, VkPhysicalDevice phys, VkDevice dev, PFN_vkGetInstanceProcAddr gipa);

// The swap chain's pictures from now on, made with `usage`; with the card at rest. False: they can't be read, or not in this format.
// 0 x 0: the ones before go and there are none for the moment; the photo's average is kept for the next ones, if they are like them.
bool swapchain(VkFormat fmt, uint32_t w, uint32_t h, VkImageUsageFlags usage);

// The frame's work on one of its pictures (in TRANSFER_DST_OPTIMAL behind a transfer, and left so). done: for a frame with a save.
// False: nothing was recorded: no photos in this run or no memory now (the log says why), or what the average was made of is gone.
bool record(VkCommandBuffer cb, VkImage img, const gt5photogpu::Frame& f, gt5photogpu::Done done);

// A photo can be read back with the next picture: the one before is written, and no command buffer can still name its buffer.
bool can_save();

// Once for every picture presented, after record(): what isn't used any more goes once no command buffer can still name it.
void presented();

// Waits for a photo being written. The caller has let the card finish.
void shutdown();

}  // namespace gt5photovk
