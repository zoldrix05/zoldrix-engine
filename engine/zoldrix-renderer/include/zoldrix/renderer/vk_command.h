#pragma once

/**
 * Zoldrix Renderer — Vulkan Command
 *
 * Command pool, command buffers, y objetos de sincronización.
 * Maneja el frame rendering loop.
 */

#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
class VulkanDevice;

static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

class VulkanCommand {
public:
  VulkanCommand() = default;
  ~VulkanCommand() = default;

  bool Init(VkDevice device, uint32_t graphicsQueueFamily);
  void Shutdown(VkDevice device);

  // ── Frame rendering ──
  VkCommandBuffer BeginFrame(VkDevice device, VkSwapchainKHR swapchain,
                             uint32_t &imageIndex);
  void EndFrame(VkDevice device, VkSwapchainKHR swapchain,
                VkQueue graphicsQueue, VkQueue presentQueue,
                uint32_t imageIndex);

  // Estado
  uint32_t GetCurrentFrame() const { return m_CurrentFrame; }
  bool NeedsResize() const { return m_NeedsResize; }
  void ResetResize() { m_NeedsResize = false; m_Swapchain = VK_NULL_HANDLE; }

private:
  VkCommandPool m_CommandPool = VK_NULL_HANDLE;
  std::vector<VkCommandBuffer> m_CommandBuffers;
  std::vector<VkSemaphore> m_ImageAvailableSemaphores;
  std::vector<VkSemaphore> m_RenderFinishedSemaphores;
  std::vector<VkFence> m_InFlightFences;
  uint32_t m_CurrentFrame = 0;
  bool m_NeedsResize = false;
  VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
  void PreparePresentSemaphores(VkDevice device, VkSwapchainKHR swapchain);
};

} // namespace Zoldrix::Renderer
