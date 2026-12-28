#pragma once
#include <string>
#include <vulkan/vulkan.h>
namespace Faults {
extern std::string operation;
extern int occurrence, hits, live;
extern bool noMemory, noAnisotropy;
extern float anisotropyLimit;
extern VkSamplerCreateInfo lastSampler;
void Reset(const char *name = "", int nth = 1);
}
