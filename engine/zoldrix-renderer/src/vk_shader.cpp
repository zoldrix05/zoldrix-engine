#include <fstream>
#include <iostream>
#include <zoldrix/renderer/vk_shader.h>

namespace Zoldrix::Renderer {
bool VulkanShader::LoadFromFile(VkDevice device, const std::string &filepath) {
  auto code = ReadFile(filepath);
  if (code.empty()) {
    std::cerr << "[VulkanShader] No se pudo leer: " << filepath << "\n";
    return false;
  }

  VkShaderModuleCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  createInfo.codeSize = code.size();
  createInfo.pCode = reinterpret_cast<const uint32_t *>(code.data());

  VkResult result =
      vkCreateShaderModule(device, &createInfo, nullptr, &m_Module);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanShader] Error al crear shader module: " << filepath
              << "\n";
    return false;
  }

  return true;
}

void VulkanShader::Shutdown(VkDevice device) {
  if (m_Module != VK_NULL_HANDLE) {
    vkDestroyShaderModule(device, m_Module, nullptr);
    m_Module = VK_NULL_HANDLE;
  }
}

std::vector<char> VulkanShader::ReadFile(const std::string &filepath) {
  std::ifstream file(filepath, std::ios::ate | std::ios::binary);
  if (!file.is_open())
    return {};

  size_t fileSize = static_cast<size_t>(file.tellg());
  std::vector<char> buffer(fileSize);
  file.seekg(0);
  file.read(buffer.data(), static_cast<std::streamsize>(fileSize));
  return buffer;
}

} // namespace Zoldrix::Renderer
