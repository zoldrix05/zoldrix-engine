#pragma once

/**
 * Zoldrix Renderer — Vulkan Context
 *
 * Agrupa Instance + Device + Surface + Swapchain en un solo objeto.
 * Punto de entrada principal para inicializar Vulkan.
 */

#include "vk_device.h"
#include "vk_instance.h"
#include "vk_swapchain.h"

struct GLFWwindow;

namespace Zoldrix::Renderer {
struct VkContextConfig {
  std::string appName = "Zoldrix App";
  bool enableValidation = true;
};

class VulkanContext {
public:
  VulkanContext() = default;
  ~VulkanContext();

  bool Init(GLFWwindow *window, const VkContextConfig &config = {});
  void Shutdown();

  // Llamar cuando la ventana cambia de tamaño
  void OnResize(uint32_t width, uint32_t height);

  // ── Acceso a componentes ──
  VulkanInstance &GetInstance() { return m_Instance; }
  VulkanDevice &GetDevice() { return m_Device; }
  VulkanSwapchain &GetSwapchain() { return m_Swapchain; }

  VkSurfaceKHR GetSurface() const { return m_Surface; }

private:
  VulkanInstance m_Instance;
  VulkanDevice m_Device;
  VulkanSwapchain m_Swapchain;
  VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
  GLFWwindow *m_Window = nullptr;
};

} // namespace Zoldrix::Renderer
