#include <cstring>
#include <iostream>
#include <zoldrix/renderer/vk_buffer.h>

namespace Zoldrix::Renderer {
bool VulkanBuffer::Init(VkDevice device, VkPhysicalDevice physicalDevice,
                        VkDeviceSize size, VkBufferUsageFlags usage,
                        VkMemoryPropertyFlags memProperties) {
  if (size == 0 || m_Buffer != VK_NULL_HANDLE || m_Memory != VK_NULL_HANDLE)
    return false;
  m_Size = size;

  // ── Crear buffer ──
  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = size;
  bufferInfo.usage = usage;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  VkResult result = vkCreateBuffer(device, &bufferInfo, nullptr, &m_Buffer);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanBuffer] Error al crear buffer\n";
    return false;
  }

  // ── Allocar memoria ──
  VkMemoryRequirements memReqs;
  vkGetBufferMemoryRequirements(device, m_Buffer, &memReqs);

  VkMemoryAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = memReqs.size;
  allocInfo.memoryTypeIndex =
      FindMemoryType(physicalDevice, memReqs.memoryTypeBits, memProperties);

  if (allocInfo.memoryTypeIndex == UINT32_MAX) {
    Shutdown(device);
    return false;
  }
  result = vkAllocateMemory(device, &allocInfo, nullptr, &m_Memory);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanBuffer] Error al allocar memoria\n";
    Shutdown(device);
    return false;
  }

  if (vkBindBufferMemory(device, m_Buffer, m_Memory, 0) != VK_SUCCESS) {
    Shutdown(device);
    return false;
  }
  return true;
}

void VulkanBuffer::Shutdown(VkDevice device) {
  if (m_Buffer != VK_NULL_HANDLE) {
    vkDestroyBuffer(device, m_Buffer, nullptr);
    m_Buffer = VK_NULL_HANDLE;
  }
  if (m_Memory != VK_NULL_HANDLE) {
    vkFreeMemory(device, m_Memory, nullptr);
    m_Memory = VK_NULL_HANDLE;
  }
}

bool VulkanBuffer::Upload(VkDevice device, const void *data,
                          VkDeviceSize size) {
  if (!data || size == 0 || size > m_Size || m_Memory == VK_NULL_HANDLE)
    return false;
  void *mapped = nullptr;
  if (vkMapMemory(device, m_Memory, 0, size, 0, &mapped) != VK_SUCCESS)
    return false;
  std::memcpy(mapped, data, static_cast<size_t>(size));
  vkUnmapMemory(device, m_Memory);
  return true;
}

void VulkanBuffer::CopyBuffer(VkDevice device, VkCommandPool commandPool,
                              VkQueue graphicsQueue, VkBuffer src, VkBuffer dst,
                              VkDeviceSize size) {
  // One-time command buffer
  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = commandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = 1;

  VkCommandBuffer cmd;
  vkAllocateCommandBuffers(device, &allocInfo, &cmd);

  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cmd, &beginInfo);

  VkBufferCopy copyRegion{};
  copyRegion.size = size;
  vkCmdCopyBuffer(cmd, src, dst, 1, &copyRegion);

  vkEndCommandBuffer(cmd);

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &cmd;

  vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
  vkQueueWaitIdle(graphicsQueue);

  vkFreeCommandBuffers(device, commandPool, 1, &cmd);
}

uint32_t VulkanBuffer::FindMemoryType(VkPhysicalDevice physicalDevice,
                                      uint32_t typeFilter,
                                      VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties memProps;
  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);

  for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) &&
        (memProps.memoryTypes[i].propertyFlags & properties) == properties) {
      return i;
    }
  }

  std::cerr << "[VulkanBuffer] No se encontró tipo de memoria compatible\n";
  return UINT32_MAX;
}

} // namespace Zoldrix::Renderer
