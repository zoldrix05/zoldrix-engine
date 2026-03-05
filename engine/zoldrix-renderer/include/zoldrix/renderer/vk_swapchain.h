#pragma once

/**
 * Zoldrix Renderer — Vulkan Swapchain
 *
 * Maneja la cadena de intercambio: imágenes, image views, formato, recreación.
 */

#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
struct SwapchainSupportDetails;
class VulkanDevice;

class VulkanSwapchain {
public:
  VulkanSwapchain() = default;
  ~VulkanSwapchain();

  bool Init(VulkanDevice &device, VkSurfaceKHR surface, uint32_t width,
            uint32_t height);
  void Shutdown(VkDevice device);

  // Recrear al hacer resize
  bool Recreate(VulkanDevice &device, VkSurfaceKHR surface, uint32_t width,
                uint32_t height);

  // ── Getters ──
  VkSwapchainKHR GetHandle() const { return m_Swapchain; }
  VkFormat GetFormat() const { return m_Format; }
  VkExtent2D GetExtent() const { return m_Extent; }
  const std::vector<VkImageView> &GetImageViews() const { return m_ImageViews; }
  uint32_t GetImageCount() const {
    return static_cast<uint32_t>(m_Images.size());
  }

private:
  VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
  VkFormat m_Format = VK_FORMAT_UNDEFINED;
  VkExtent2D m_Extent = {0, 0};
  std::vector<VkImage> m_Images;
  std::vector<VkImageView> m_ImageViews;

  VkSurfaceFormatKHR
  ChooseFormat(const std::vector<VkSurfaceFormatKHR> &available);
  VkPresentModeKHR
  ChoosePresentMode(const std::vector<VkPresentModeKHR> &available);
  VkExtent2D ChooseExtent(const VkSurfaceCapabilitiesKHR &caps, uint32_t w,
                          uint32_t h);
  void CreateImageViews(VkDevice device);
};

} // namespace Zoldrix::Renderer
