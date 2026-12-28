#pragma once

/**
 * Zoldrix Renderer — Vulkan Pipeline
 *
 * Crea el pipeline gráfico con todas sus etapas.
 */

#include <string>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
struct PipelineConfig {
  VkRenderPass renderPass = VK_NULL_HANDLE;
  VkExtent2D extent = {0, 0};
  std::string vertShaderPath;
  std::string fragShaderPath;
  VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
  VkCullModeFlags cullMode = VK_CULL_MODE_BACK_BIT;
  VkFrontFace frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  bool useVertexInput = false;
  bool depthTest = true;
  bool depthWrite = true;
  VkCompareOp depthCompare = VK_COMPARE_OP_LESS;
  VkDescriptorSetLayout descriptorLayout = VK_NULL_HANDLE;
  uint32_t pushConstantSize = 0; // bytes, 0 = sin push constants
};

class VulkanPipeline {
public:
  VulkanPipeline() = default;
  ~VulkanPipeline() = default;

  bool Init(VkDevice device, const PipelineConfig &config);
  void Shutdown(VkDevice device);

  VkPipeline GetHandle() const { return m_Pipeline; }
  VkPipelineLayout GetLayout() const { return m_Layout; }

private:
  VkPipeline m_Pipeline = VK_NULL_HANDLE;
  VkPipelineLayout m_Layout = VK_NULL_HANDLE;
};

} // namespace Zoldrix::Renderer
