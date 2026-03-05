#pragma once

/**
 * Zoldrix Assets — Texture Loader
 *
 * Carga texturas desde archivo usando stb_image.
 * Crea VkImage + VkImageView + VkSampler listos para usar.
 */

#include <string>
#include <vulkan/vulkan.h>

namespace Zoldrix::Assets {
struct Texture {
  VkImage image = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  VkImageView view = VK_NULL_HANDLE;
  VkSampler sampler = VK_NULL_HANDLE;
  int width = 0;
  int height = 0;
  int channels = 0;
};

class TextureLoader {
public:
  static bool Load(VkDevice device, VkPhysicalDevice physicalDevice,
                   VkCommandPool commandPool, VkQueue graphicsQueue,
                   const std::string &filepath, Texture &outTexture);

  static void Destroy(VkDevice device, Texture &texture);

private:
  static bool CreateImage(VkDevice device, VkPhysicalDevice physicalDevice,
                          uint32_t width, uint32_t height, VkFormat format,
                          VkImageTiling tiling, VkImageUsageFlags usage,
                          VkMemoryPropertyFlags properties, VkImage &image,
                          VkDeviceMemory &memory);

  static void TransitionImageLayout(VkDevice device, VkCommandPool pool,
                                    VkQueue queue, VkImage image,
                                    VkImageLayout oldLayout,
                                    VkImageLayout newLayout);

  static void CopyBufferToImage(VkDevice device, VkCommandPool pool,
                                VkQueue queue, VkBuffer buffer, VkImage image,
                                uint32_t width, uint32_t height);

  static uint32_t FindMemoryType(VkPhysicalDevice physDevice,
                                 uint32_t typeFilter,
                                 VkMemoryPropertyFlags properties);
};

} // namespace Zoldrix::Assets
