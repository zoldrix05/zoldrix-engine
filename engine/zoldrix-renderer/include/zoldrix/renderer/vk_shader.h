#pragma once

/**
 * Zoldrix Renderer — Vulkan Shader
 *
 * Carga módulos SPIR-V y crea VkShaderModule.
 */

#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
class VulkanShader {
public:
  VulkanShader() = default;
  ~VulkanShader() = default;

  bool LoadFromFile(VkDevice device, const std::string &filepath);
  void Shutdown(VkDevice device);

  VkShaderModule GetModule() const { return m_Module; }

private:
  VkShaderModule m_Module = VK_NULL_HANDLE;

  static std::vector<char> ReadFile(const std::string &filepath);
};

} // namespace Zoldrix::Renderer
