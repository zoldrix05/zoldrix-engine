#pragma once

/**
 * Zoldrix Renderer — Vulkan Instance
 *
 * Crea el VkInstance con validation layers y debug messenger.
 */

#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
struct VkInstanceConfig {
  std::string appName = "Zoldrix App";
  uint32_t appVersion = VK_MAKE_VERSION(1, 0, 0);
  bool enableValidation = true;
};

class VulkanInstance {
public:
  VulkanInstance() = default;
  ~VulkanInstance();

  bool Init(const VkInstanceConfig &config = {});
  void Shutdown();

  VkInstance GetHandle() const { return m_Instance; }
  bool ValidationEnabled() const { return m_ValidationEnabled; }

private:
  VkInstance m_Instance = VK_NULL_HANDLE;
  VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE;
  bool m_ValidationEnabled = false;

  bool CheckValidationLayerSupport();
  void SetupDebugMessenger();

  static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
      VkDebugUtilsMessageSeverityFlagBitsEXT severity,
      VkDebugUtilsMessageTypeFlagsEXT type,
      const VkDebugUtilsMessengerCallbackDataEXT *callbackData, void *userData);
};

} // namespace Zoldrix::Renderer
