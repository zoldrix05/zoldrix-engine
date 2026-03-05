#include <iostream>
#include <zoldrix/renderer/vk_descriptors.h>

namespace Zoldrix::Renderer {
bool VulkanDescriptors::Init(VkDevice device, uint32_t frameCount) {
  // ── Layout: 1 UBO en binding 0 (vertex stage) ──
  VkDescriptorSetLayoutBinding uboBinding{};
  uboBinding.binding = 0;
  uboBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  uboBinding.descriptorCount = 1;
  uboBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
  uboBinding.pImmutableSamplers = nullptr;

  VkDescriptorSetLayoutCreateInfo layoutInfo{};
  layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  layoutInfo.bindingCount = 1;
  layoutInfo.pBindings = &uboBinding;

  VkResult result =
      vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &m_Layout);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanDescriptors] Error al crear layout\n";
    return false;
  }

  // ── Pool ──
  VkDescriptorPoolSize poolSize{};
  poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  poolSize.descriptorCount = frameCount;

  VkDescriptorPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  poolInfo.poolSizeCount = 1;
  poolInfo.pPoolSizes = &poolSize;
  poolInfo.maxSets = frameCount;

  result = vkCreateDescriptorPool(device, &poolInfo, nullptr, &m_Pool);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanDescriptors] Error al crear pool\n";
    return false;
  }

  // ── Allocar sets (uno por frame) ──
  std::vector<VkDescriptorSetLayout> layouts(frameCount, m_Layout);

  VkDescriptorSetAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  allocInfo.descriptorPool = m_Pool;
  allocInfo.descriptorSetCount = frameCount;
  allocInfo.pSetLayouts = layouts.data();

  m_Sets.resize(frameCount);
  result = vkAllocateDescriptorSets(device, &allocInfo, m_Sets.data());
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanDescriptors] Error al allocar descriptor sets\n";
    return false;
  }

  return true;
}

void VulkanDescriptors::Shutdown(VkDevice device) {
  if (m_Pool != VK_NULL_HANDLE) {
    vkDestroyDescriptorPool(device, m_Pool, nullptr);
    m_Pool = VK_NULL_HANDLE;
  }
  if (m_Layout != VK_NULL_HANDLE) {
    vkDestroyDescriptorSetLayout(device, m_Layout, nullptr);
    m_Layout = VK_NULL_HANDLE;
  }
}

void VulkanDescriptors::UpdateUniformBuffer(VkDevice device,
                                            uint32_t frameIndex,
                                            VkBuffer uniformBuffer,
                                            VkDeviceSize size) {
  VkDescriptorBufferInfo bufferInfo{};
  bufferInfo.buffer = uniformBuffer;
  bufferInfo.offset = 0;
  bufferInfo.range = size;

  VkWriteDescriptorSet write{};
  write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet = m_Sets[frameIndex];
  write.dstBinding = 0;
  write.dstArrayElement = 0;
  write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  write.descriptorCount = 1;
  write.pBufferInfo = &bufferInfo;

  vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}

} // namespace Zoldrix::Renderer
