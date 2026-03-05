#pragma once

/**
 * Zoldrix Renderer — Vulkan Render Pass
 *
 * Define cómo se estructura un frame de renderizado:
 * attachments (color, depth), subpasses, y dependencias.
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

  bool Init(VkDevice device, VkRenderPass renderPass,
            const std::vector<VkImageView> &imageViews, VkExtent2D extent);
  void Shutdown(VkDevice device);

  VkFramebuffer operator[](size_t i) const { return m_Framebuffers[i]; }
  size_t Size() const { return m_Framebuffers.size(); }

private:
  std::vector<VkFramebuffer> m_Framebuffers;
};

} // namespace Zoldrix::Renderer
