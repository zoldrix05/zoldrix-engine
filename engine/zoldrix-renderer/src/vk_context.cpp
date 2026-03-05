#include <zoldrix/renderer/vk_context.h>

#include <GLFW/glfw3.h>
#include <iostream>

namespace Zoldrix::Renderer {
VulkanContext::~VulkanContext() { Shutdown(); }

bool VulkanContext::Init(GLFWwindow *window, const VkContextConfig &config) {
  m_Window = window;

  // ── 1. Instance ──
  VkInstanceConfig instanceConfig;
  instanceConfig.appName = config.appName;
  instanceConfig.enableValidation = config.enableValidation;

  if (!m_Instance.Init(instanceConfig)) {
    std::cerr << "[VulkanContext] Fallo al crear la instancia\n";
    return false;
  }

  // ── 2. Surface (GLFW) ──
  VkResult result = glfwCreateWindowSurface(m_Instance.GetHandle(), m_Window,
                                            nullptr, &m_Surface);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanContext] Fallo al crear la surface: " << result
              << "\n";
    return false;
  }
  std::cout << "[VulkanContext] Surface creada\n";

  // ── 3. Device ──
  if (!m_Device.Init(m_Instance.GetHandle(), m_Surface)) {
    std::cerr << "[VulkanContext] Fallo al crear el device\n";
    return false;
  }

  // ── 4. Swapchain ──
  int w, h;
  glfwGetFramebufferSize(m_Window, &w, &h);

  if (!m_Swapchain.Init(m_Device, m_Surface, static_cast<uint32_t>(w),
                        static_cast<uint32_t>(h))) {
    std::cerr << "[VulkanContext] Fallo al crear el swapchain\n";
    return false;
  }

  std::cout << "[VulkanContext] Inicializado correctamente\n";
  return true;
}

void VulkanContext::Shutdown() {
  if (m_Device.GetLogicalDevice() != VK_NULL_HANDLE) {
    vkDeviceWaitIdle(m_Device.GetLogicalDevice());
  }

  m_Swapchain.Shutdown(m_Device.GetLogicalDevice());

  if (m_Surface != VK_NULL_HANDLE) {
    vkDestroySurfaceKHR(m_Instance.GetHandle(), m_Surface, nullptr);
    m_Surface = VK_NULL_HANDLE;
  }

  m_Device.Shutdown();
  m_Instance.Shutdown();
}

void VulkanContext::OnResize(uint32_t width, uint32_t height) {
  m_Swapchain.Recreate(m_Device, m_Surface, width, height);
}

} // namespace Zoldrix::Renderer
