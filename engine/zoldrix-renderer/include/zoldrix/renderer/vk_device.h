#pragma once

/**
 * Zoldrix Renderer — Vulkan Device
 *
 * Selecciona el GPU físico y crea el dispositivo lógico con las colas.
 */

#include <optional>
#include <vector>
#include <vulkan/vulkan.h>

namespace Zoldrix::Renderer {
struct QueueFamilyIndices {
  std::optional<uint32_t> graphicsFamily;
  std::optional<uint32_t> presentFamily;

  bool IsComplete() const {
    return graphicsFamily.has_value() && presentFamily.has_value();
  }
};

struct SwapchainSupportDetails {
  VkSurfaceCapabilitiesKHR capabilities;
  std::vector<VkSurfaceFormatKHR> formats;
  std::vector<VkPresentModeKHR> presentModes;
};

class VulkanDevice {
public:
  VulkanDevice() = default;
  ~VulkanDevice();

  bool Init(VkInstance instance, VkSurfaceKHR surface);
  void Shutdown();

  // ── Getters ──
  VkPhysicalDevice GetPhysicalDevice() const { return m_PhysicalDevice; }
  VkDevice GetLogicalDevice() const { return m_Device; }
  VkQueue GetGraphicsQueue() const { return m_GraphicsQueue; }
  VkQueue GetPresentQueue() const { return m_PresentQueue; }
  QueueFamilyIndices GetQueueFamilies() const { return m_QueueFamilies; }

  // ── Queries ──
  SwapchainSupportDetails QuerySwapchainSupport() const;
  uint32_t FindMemoryType(uint32_t typeFilter,
                          VkMemoryPropertyFlags properties) const;

private:
  VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
  VkDevice m_Device = VK_NULL_HANDLE;
  VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
  VkQueue m_PresentQueue = VK_NULL_HANDLE;
  VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
  QueueFamilyIndices m_QueueFamilies;

  void PickPhysicalDevice(VkInstance instance);
  bool IsDeviceSuitable(VkPhysicalDevice device);
  QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device);
  bool CheckDeviceExtensionSupport(VkPhysicalDevice device);
};

} // namespace Zoldrix::Renderer
