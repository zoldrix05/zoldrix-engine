#pragma once

/**
 * Zoldrix Renderer — Vulkan Render Pass + Framebuffers
 *
 * Render pass con color + depth attachments.
 * Framebuffers con depth image compartido.
 */

#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {

class VulkanRenderPass {
public:
  VulkanRenderPass() = default;
  ~VulkanRenderPass() = default;

  bool Init(VkDevice device, VkFormat swapchainFormat);
  void Shutdown(VkDevice device);

  VkRenderPass GetHandle() const { return m_RenderPass; }

private:
  VkRenderPass m_RenderPass = VK_NULL_HANDLE;
};

class VulkanFramebuffers {
public:
  VulkanFramebuffers() = default;
  ~VulkanFramebuffers() = default;

  bool Init(VkDevice device, VkPhysicalDevice physicalDevice,
            VkRenderPass renderPass, const std::vector<VkImageView> &imageViews,
            VkExtent2D extent);
  void Shutdown(VkDevice device);

  VkFramebuffer operator[](size_t i) const { return m_Framebuffers[i]; }
  size_t Size() const { return m_Framebuffers.size(); }

private:
  std::vector<VkFramebuffer> m_Framebuffers;

  // Depth buffer (compartido entre todos los framebuffers)
  VkImage m_DepthImage = VK_NULL_HANDLE;
  VkDeviceMemory m_DepthMemory = VK_NULL_HANDLE;
  VkImageView m_DepthImageView = VK_NULL_HANDLE;

  bool CreateDepthResources(VkDevice device, VkPhysicalDevice physicalDevice,
                            VkExtent2D extent);
  static uint32_t FindMemoryType(VkPhysicalDevice physDevice,
                                 uint32_t typeFilter,
                                 VkMemoryPropertyFlags properties);
};

} // namespace Zoldrix::Renderer
