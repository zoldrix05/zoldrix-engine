#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <zoldrix/assets/texture_loader.h>
#include <zoldrix/renderer/vk_buffer.h>
#ifdef ZOLDRIX_FAULT_TESTS
#include "vulkan_faults.h"
#endif
using namespace Zoldrix;
static void Require(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}
int main(int argc, char **argv) {
  if (argc != 2) return 1;
  VkInstance instance = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;
  VkCommandPool pool = VK_NULL_HANDLE;
  auto cleanup = [&]() {
    if (device) {
      vkDeviceWaitIdle(device);
      if (pool) vkDestroyCommandPool(device, pool, nullptr);
      vkDestroyDevice(device, nullptr);
    }
    if (instance) vkDestroyInstance(instance, nullptr);
  };
  try {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return 77;
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (!count) { cleanup(); return 77; }
    std::vector<VkPhysicalDevice> physicals(count);
    vkEnumeratePhysicalDevices(instance, &count, physicals.data());
    VkPhysicalDevice physical = physicals.front();
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    std::vector<VkQueueFamilyProperties> queues(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, queues.data());
    uint32_t family = 0;
    while (family < count && !(queues[family].queueFlags & VK_QUEUE_GRAPHICS_BIT)) ++family;
    Require(family < count, "no graphics queue");
    float priority = 1;
    VkDeviceQueueCreateInfo queueInfo{};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = family;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;
    VkPhysicalDeviceFeatures supported{};
    vkGetPhysicalDeviceFeatures(physical, &supported);
    VkPhysicalDeviceFeatures features{};
    features.samplerAnisotropy = supported.samplerAnisotropy;
    VkDeviceCreateInfo deviceInfo{};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.pEnabledFeatures = &features;
    Require(vkCreateDevice(physical, &deviceInfo, nullptr, &device) == VK_SUCCESS, "device creation");
    VkQueue queue;
    vkGetDeviceQueue(device, family, 0, &queue);
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = family;
    Require(vkCreateCommandPool(device, &poolInfo, nullptr, &pool) == VK_SUCCESS, "command pool");
    Assets::Texture texture;
    Require(!Assets::TextureLoader::Load(device, physical, pool, queue, "/nonexistent/texture.png", texture), "missing texture accepted");
    Require(Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture), "texture upload");
    Require(texture.width == 1 && texture.height == 1 && texture.image && texture.view && texture.sampler, "incomplete texture");
    const auto oldImage = texture.image;
    Require(!Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture), "overwrote owned texture");
    Require(texture.image == oldImage, "failed reload modified output");
    Assets::TextureLoader::Destroy(device, texture);
    Assets::TextureLoader::Destroy(device, texture);
#ifdef ZOLDRIX_FAULT_TESTS
    Require(Faults::live == 0, "successful upload leaked resources");
    const char *failures[] = {"vkCreateBuffer", "vkAllocateMemory", "vkBindBufferMemory",
      "vkMapMemory", "vkCreateImage", "vkBindImageMemory", "vkAllocateCommandBuffers",
      "vkBeginCommandBuffer", "vkEndCommandBuffer", "vkCreateFence", "vkQueueSubmit",
      "vkWaitForFences", "vkCreateImageView", "vkCreateSampler"};
    for (const char *failure : failures) {
      Faults::Reset(failure);
      Require(!Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture), failure);
      Require(!texture.image && !texture.memory && !texture.view && !texture.sampler && !texture.width, "failure modified output");
      Require(Faults::live == 0, "failed upload leaked resources");
    }
    Faults::Reset("vkAllocateMemory", 2);
    Require(!Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture), "image allocation fault missed");
    Require(Faults::live == 0, "image allocation failure leaked");
    Faults::Reset(); Faults::noMemory = true;
    Require(!Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture), "unsupported memory accepted");
    Require(Faults::live == 0, "unsupported memory leaked");
    Faults::Reset(); Faults::noAnisotropy = true;
    Require(Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture, true), "anisotropy fallback failed");
    Require(!Faults::lastSampler.anisotropyEnable, "unsupported anisotropy enabled");
    Assets::TextureLoader::Destroy(device, texture);
    Faults::Reset();
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(physical, &props);
    if (supported.samplerAnisotropy) {
      Faults::anisotropyLimit = std::min(4.0f, props.limits.maxSamplerAnisotropy);
      Require(Assets::TextureLoader::Load(device, physical, pool, queue, argv[1], texture, true), "clamped sampler failed");
      Require(Faults::lastSampler.maxAnisotropy == Faults::anisotropyLimit, "sampler ignored limit");
      Assets::TextureLoader::Destroy(device, texture);
    }
    Faults::Reset();
    // The same checked buffer path supplies each debug frame's resources.
    for (const char *failure : {"vkCreateBuffer", "vkAllocateMemory", "vkBindBufferMemory"}) {
      Renderer::VulkanBuffer buffer;
      Faults::Reset(failure);
      Require(!buffer.Init(device, physical, 64, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT), failure);
      buffer.Shutdown(device);
      Require(Faults::live == 0, "buffer rollback leaked");
    }
    Faults::Reset();
    Require(Faults::live == 0, "Vulkan regression leaked resources");
#endif
    cleanup();
    std::cout << "Vulkan upload, limits and failure rollback passed\n";
  } catch (const std::exception &e) { std::cerr << e.what() << '\n'; cleanup(); return 1; }
}
