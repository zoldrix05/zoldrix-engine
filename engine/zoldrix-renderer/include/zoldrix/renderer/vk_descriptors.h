#pragma once

/**
 * Zoldrix Renderer — Vulkan Descriptors
 *
 * Descriptor pool, set layout, y sets para uniform buffers.
 */

#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
class VulkanDescriptors {
public:
  VulkanDescriptors() = default;
  ~VulkanDescriptors() = default;

  bool Init(VkDevice device, uint32_t frameCount);
  void Shutdown(VkDevice device);

  // Actualizar el descriptor set para un frame específico
  void UpdateUniformBuffer(VkDevice device, uint32_t frameIndex,
                           VkBuffer uniformBuffer, VkDeviceSize size);

  VkDescriptorSetLayout GetLayout() const { return m_Layout; }
  VkDescriptorSet GetSet(uint32_t frameIndex) const {
    return m_Sets[frameIndex];
  }

private:
  VkDescriptorSetLayout m_Layout = VK_NULL_HANDLE;
  VkDescriptorPool m_Pool = VK_NULL_HANDLE;
  std::vector<VkDescriptorSet> m_Sets;
};

} // namespace Zoldrix::Renderer
