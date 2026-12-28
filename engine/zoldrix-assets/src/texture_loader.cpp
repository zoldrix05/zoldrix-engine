#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <zoldrix/assets/texture_loader.h>

namespace Zoldrix::Assets {
namespace {
bool Check(VkResult result, const char *operation) {
  if (result == VK_SUCCESS)
    return true;
  std::cerr << "[TextureLoader] " << operation << " failed: " << result << '\n';
  return false;
}

// Upload and both layout transitions share a single checked submission.
bool UploadImage(VkDevice device, VkCommandPool pool, VkQueue queue,
                 VkBuffer staging, VkImage image, uint32_t width, uint32_t height) {
  VkCommandBufferAllocateInfo allocation{};
  allocation.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocation.commandPool = pool;
  allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocation.commandBufferCount = 1;
  VkCommandBuffer cmd = VK_NULL_HANDLE;
  if (!Check(vkAllocateCommandBuffers(device, &allocation, &cmd), "allocate commands"))
    return false;

  VkFence fence = VK_NULL_HANDLE;
  auto cleanup = [&]() {
    if (fence != VK_NULL_HANDLE)
      vkDestroyFence(device, fence, nullptr);
    vkFreeCommandBuffers(device, pool, 1, &cmd);
  };
  VkCommandBufferBeginInfo begin{};
  begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  if (!Check(vkBeginCommandBuffer(cmd, &begin), "begin upload")) {
    cleanup();
    return false;
  }

  VkImageMemoryBarrier barrier{};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.image = image;
  barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                       VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr,
                       1, &barrier);
  VkBufferImageCopy region{};
  region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  region.imageExtent = {width, height, 1};
  vkCmdCopyBufferToImage(cmd, staging, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        1, &region);
  barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
                       VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0,
                       nullptr, 1, &barrier);
  if (!Check(vkEndCommandBuffer(cmd), "end upload")) {
    cleanup();
    return false;
  }
  VkFenceCreateInfo fenceInfo{};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  if (!Check(vkCreateFence(device, &fenceInfo, nullptr, &fence), "create upload fence")) {
    cleanup();
    return false;
  }
  VkSubmitInfo submit{};
  submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &cmd;
  if (!Check(vkQueueSubmit(queue, 1, &submit, fence), "submit upload")) {
    cleanup();
    return false;
  }
  const bool completed = Check(vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX),
                               "wait for upload");
  if (!completed)
    vkDeviceWaitIdle(device); // Drain submitted work before releasing resources.
  cleanup();
  return completed;
}
} // namespace

bool TextureLoader::Load(VkDevice device, VkPhysicalDevice physicalDevice,
                         VkCommandPool commandPool, VkQueue graphicsQueue,
                         const std::string &filepath, Texture &outTexture,
                         bool anisotropyEnabled) {
  if (outTexture.image || outTexture.memory || outTexture.view || outTexture.sampler) {
    std::cerr << "[TextureLoader] Output must be empty; destroy the old texture first\n";
    return false;
  }
  int width = 0, height = 0, channels = 0;
  std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
      stbi_load(filepath.c_str(), &width, &height, &channels, STBI_rgb_alpha),
      stbi_image_free);
  if (!pixels || width <= 0 || height <= 0) {
    std::cerr << "[TextureLoader] Cannot load: " << filepath << '\n';
    return false;
  }
  VkPhysicalDeviceProperties properties{};
  vkGetPhysicalDeviceProperties(physicalDevice, &properties);
  if (static_cast<uint32_t>(width) > properties.limits.maxImageDimension2D ||
      static_cast<uint32_t>(height) > properties.limits.maxImageDimension2D ||
      static_cast<VkDeviceSize>(width) >
          std::numeric_limits<VkDeviceSize>::max() / 4 / static_cast<VkDeviceSize>(height)) {
    std::cerr << "[TextureLoader] Image dimensions exceed device limits\n";
    return false;
  }
  VkFormatProperties format{};
  vkGetPhysicalDeviceFormatProperties(physicalDevice, VK_FORMAT_R8G8B8A8_SRGB, &format);
  const auto required = VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT |
                        VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT |
                        VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
  if ((format.optimalTilingFeatures & required) != required)
    return false;

  const VkDeviceSize imageSize = static_cast<VkDeviceSize>(width) * height * 4;
  Texture texture{};
  VkBuffer staging = VK_NULL_HANDLE;
  VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
  auto cleanup = [&]() {
    if (staging) vkDestroyBuffer(device, staging, nullptr);
    if (stagingMemory) vkFreeMemory(device, stagingMemory, nullptr);
    Destroy(device, texture);
  };
  auto fail = [&]() { cleanup(); return false; };

  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = imageSize;
  bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  if (!Check(vkCreateBuffer(device, &bufferInfo, nullptr, &staging), "create staging"))
    return fail();
  VkMemoryRequirements requirements{};
  vkGetBufferMemoryRequirements(device, staging, &requirements);
  VkMemoryAllocateInfo allocation{};
  allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocation.allocationSize = requirements.size;
  allocation.memoryTypeIndex = FindMemoryType(physicalDevice, requirements.memoryTypeBits,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  if (allocation.memoryTypeIndex == UINT32_MAX)
    return fail();
  if (!Check(vkAllocateMemory(device, &allocation, nullptr, &stagingMemory), "allocate staging") ||
      !Check(vkBindBufferMemory(device, staging, stagingMemory, 0), "bind staging"))
    return fail();
  void *mapped = nullptr;
  if (!Check(vkMapMemory(device, stagingMemory, 0, imageSize, 0, &mapped), "map staging"))
    return fail();
  std::memcpy(mapped, pixels.get(), static_cast<size_t>(imageSize));
  vkUnmapMemory(device, stagingMemory);
  pixels.reset();

  if (!CreateImage(device, physicalDevice, width, height, VK_FORMAT_R8G8B8A8_SRGB,
                    VK_IMAGE_TILING_OPTIMAL,
                    VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, texture.image, texture.memory) ||
      !UploadImage(device, commandPool, graphicsQueue, staging, texture.image, width, height))
    return fail();

  VkImageViewCreateInfo viewInfo{};
  viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  viewInfo.image = texture.image;
  viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
  viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
  viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  if (!Check(vkCreateImageView(device, &viewInfo, nullptr, &texture.view), "create image view"))
    return fail();

  VkPhysicalDeviceFeatures features{};
  vkGetPhysicalDeviceFeatures(physicalDevice, &features);
  VkSamplerCreateInfo samplerInfo{};
  samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  samplerInfo.magFilter = samplerInfo.minFilter = VK_FILTER_LINEAR;
  samplerInfo.addressModeU = samplerInfo.addressModeV = samplerInfo.addressModeW =
      VK_SAMPLER_ADDRESS_MODE_REPEAT;
  samplerInfo.anisotropyEnable = anisotropyEnabled && features.samplerAnisotropy;
  samplerInfo.maxAnisotropy = samplerInfo.anisotropyEnable ?
      std::min(16.0f, properties.limits.maxSamplerAnisotropy) : 1.0f;
  samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  if (!Check(vkCreateSampler(device, &samplerInfo, nullptr, &texture.sampler), "create sampler"))
    return fail();

  texture.width = width;
  texture.height = height;
  texture.channels = 4;
  outTexture = texture;
  texture = {}; // Commit only after all operations succeed.
  cleanup();
  return true;
}

void TextureLoader::Destroy(VkDevice device, Texture &texture) {
  if (texture.sampler) vkDestroySampler(device, texture.sampler, nullptr);
  if (texture.view) vkDestroyImageView(device, texture.view, nullptr);
  if (texture.image) vkDestroyImage(device, texture.image, nullptr);
  if (texture.memory) vkFreeMemory(device, texture.memory, nullptr);
  texture = {};
}

bool TextureLoader::CreateImage(VkDevice device, VkPhysicalDevice physicalDevice,
    uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling,
    VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage &image,
    VkDeviceMemory &memory) {
  VkImageCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  info.imageType = VK_IMAGE_TYPE_2D;
  info.extent = {width, height, 1};
  info.mipLevels = info.arrayLayers = 1;
  info.format = format;
  info.tiling = tiling;
  info.usage = usage;
  info.samples = VK_SAMPLE_COUNT_1_BIT;
  info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  if (!Check(vkCreateImage(device, &info, nullptr, &image), "create image"))
    return false;
  VkMemoryRequirements requirements{};
  vkGetImageMemoryRequirements(device, image, &requirements);
  VkMemoryAllocateInfo allocation{};
  allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocation.allocationSize = requirements.size;
  allocation.memoryTypeIndex = FindMemoryType(physicalDevice, requirements.memoryTypeBits, properties);
  if (allocation.memoryTypeIndex == UINT32_MAX)
    return false;
  return Check(vkAllocateMemory(device, &allocation, nullptr, &memory), "allocate image") &&
         Check(vkBindImageMemory(device, image, memory, 0), "bind image");
}

uint32_t TextureLoader::FindMemoryType(VkPhysicalDevice physicalDevice,
    uint32_t typeFilter, VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties memory{};
  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memory);
  for (uint32_t i = 0; i < memory.memoryTypeCount; ++i)
    if ((typeFilter & (1u << i)) &&
        (memory.memoryTypes[i].propertyFlags & properties) == properties)
      return i;
  std::cerr << "[TextureLoader] No compatible memory type\n";
  return UINT32_MAX;
}
} // namespace Zoldrix::Assets
