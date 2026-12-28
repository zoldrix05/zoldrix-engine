#pragma once

/**
 * Zoldrix Renderer — Vulkan Buffer
 *
 * Abstracción de VkBuffer para vertex, index, uniform, y staging.
 * Maneja allocación de memoria y transferencias GPU.
 */

#include <cstddef>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
class VulkanDevice;

enum class BufferUsage { Vertex, Index, Uniform, Staging };

class VulkanBuffer {
public:
  VulkanBuffer() = default;
  ~VulkanBuffer() = default;

  bool Init(VkDevice device, VkPhysicalDevice physicalDevice, VkDeviceSize size,
            VkBufferUsageFlags usage, VkMemoryPropertyFlags memProperties);
  void Shutdown(VkDevice device);

  // Subir datos a la memoria (solo para buffers HOST_VISIBLE)
  bool Upload(VkDevice device, const void *data, VkDeviceSize size);

  // Copiar de un staging buffer a este buffer (via command buffer)
  static void CopyBuffer(VkDevice device, VkCommandPool commandPool,
                         VkQueue graphicsQueue, VkBuffer src, VkBuffer dst,
                         VkDeviceSize size);

  VkBuffer GetHandle() const { return m_Buffer; }
  VkDeviceSize GetSize() const { return m_Size; }

private:
  VkBuffer m_Buffer = VK_NULL_HANDLE;
  VkDeviceMemory m_Memory = VK_NULL_HANDLE;
  VkDeviceSize m_Size = 0;

  static uint32_t FindMemoryType(VkPhysicalDevice physicalDevice,
                                 uint32_t typeFilter,
                                 VkMemoryPropertyFlags properties);
};

} // namespace Zoldrix::Renderer
