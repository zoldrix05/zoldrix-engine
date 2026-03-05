#include <zoldrix/renderer/vk_instance.h>

#include <GLFW/glfw3.h>
#include <cstring>
#include <iostream>

namespace Zoldrix::Renderer {
static const std::vector<const char *> s_ValidationLayers = {
    "VK_LAYER_KHRONOS_validation"};

// ── Debug Callback ──
VKAPI_ATTR VkBool32 VKAPI_CALL VulkanInstance::DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT /*type*/,
    const VkDebugUtilsMessengerCallbackDataEXT *callbackData,
    void * /*userData*/) {
  if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
    std::cerr << "[Vulkan Validation] " << callbackData->pMessage << "\n";
  }
  return VK_FALSE;
}

VulkanInstance::~VulkanInstance() { Shutdown(); }

bool VulkanInstance::Init(const VkInstanceConfig &config) {
  m_ValidationEnabled = config.enableValidation;

  // Verificar validation layers
  if (m_ValidationEnabled && !CheckValidationLayerSupport()) {
    std::cerr
        << "[VulkanInstance] Validation layers no disponibles, desactivando\n";
    m_ValidationEnabled = false;
  }

  // ── App Info ──
  VkApplicationInfo appInfo{};
  appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  appInfo.pApplicationName = config.appName.c_str();
  appInfo.applicationVersion = config.appVersion;
  appInfo.pEngineName = "Zoldrix Engine";
  appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion = VK_API_VERSION_1_3;

  // ── Extensions requeridas (GLFW + debug) ──
  uint32_t glfwExtensionCount = 0;
  const char **glfwExtensions =
      glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

  std::vector<const char *> extensions(glfwExtensions,
                                       glfwExtensions + glfwExtensionCount);

  if (m_ValidationEnabled) {
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  }

  // ── Create Info ──
  VkInstanceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  createInfo.pApplicationInfo = &appInfo;
  createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  createInfo.ppEnabledExtensionNames = extensions.data();

  // Debug messenger para vkCreateInstance/vkDestroyInstance
  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};

  if (m_ValidationEnabled) {
    createInfo.enabledLayerCount =
        static_cast<uint32_t>(s_ValidationLayers.size());
    createInfo.ppEnabledLayerNames = s_ValidationLayers.data();

    debugCreateInfo.sType =
        VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    debugCreateInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    debugCreateInfo.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    debugCreateInfo.pfnUserCallback = DebugCallback;
    createInfo.pNext = &debugCreateInfo;
  } else {
    createInfo.enabledLayerCount = 0;
    createInfo.pNext = nullptr;
  }

  VkResult result = vkCreateInstance(&createInfo, nullptr, &m_Instance);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanInstance] Error al crear VkInstance: " << result
              << "\n";
    return false;
  }

  std::cout << "[VulkanInstance] Creada (API 1.3, validation: "
            << (m_ValidationEnabled ? "ON" : "OFF") << ")\n";

  // Setup debug messenger permanente
  if (m_ValidationEnabled) {
    SetupDebugMessenger();
  }

  return true;
}

void VulkanInstance::Shutdown() {
  if (m_DebugMessenger != VK_NULL_HANDLE) {
    auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(m_Instance, "vkDestroyDebugUtilsMessengerEXT"));
    if (func)
      func(m_Instance, m_DebugMessenger, nullptr);
    m_DebugMessenger = VK_NULL_HANDLE;
  }

  if (m_Instance != VK_NULL_HANDLE) {
    vkDestroyInstance(m_Instance, nullptr);
    m_Instance = VK_NULL_HANDLE;
  }
}

bool VulkanInstance::CheckValidationLayerSupport() {
  uint32_t layerCount;
  vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

  std::vector<VkLayerProperties> available(layerCount);
  vkEnumerateInstanceLayerProperties(&layerCount, available.data());

  for (const char *layerName : s_ValidationLayers) {
    bool found = false;
    for (const auto &props : available) {
      if (std::strcmp(layerName, props.layerName) == 0) {
        found = true;
        break;
      }
    }
    if (!found)
      return false;
  }
  return true;
}

void VulkanInstance::SetupDebugMessenger() {
  VkDebugUtilsMessengerCreateInfoEXT createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
  createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  createInfo.pfnUserCallback = DebugCallback;

  auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
      vkGetInstanceProcAddr(m_Instance, "vkCreateDebugUtilsMessengerEXT"));

  if (func) {
    func(m_Instance, &createInfo, nullptr, &m_DebugMessenger);
    std::cout << "[VulkanInstance] Debug messenger configurado\n";
  }
}

} // namespace Zoldrix::Renderer
