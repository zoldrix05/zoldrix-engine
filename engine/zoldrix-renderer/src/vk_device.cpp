#include <zoldrix/renderer/vk_device.h>

#include <iostream>
#include <set>
#include <string>

namespace Zoldrix::Renderer {
static const std::vector<const char *> s_DeviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME};

VulkanDevice::~VulkanDevice() { Shutdown(); }

bool VulkanDevice::Init(VkInstance instance, VkSurfaceKHR surface) {
  m_Surface = surface;

  // ── Seleccionar GPU ──
  PickPhysicalDevice(instance);
  if (m_PhysicalDevice == VK_NULL_HANDLE) {
    std::cerr << "[VulkanDevice] No se encontró GPU compatible con Vulkan\n";
    return false;
  }

  m_QueueFamilies = FindQueueFamilies(m_PhysicalDevice);

  // ── Crear colas ──
  std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
  std::set<uint32_t> uniqueQueueFamilies = {
      m_QueueFamilies.graphicsFamily.value(),
      m_QueueFamilies.presentFamily.value()};

  float queuePriority = 1.0f;
  for (uint32_t queueFamily : uniqueQueueFamilies) {
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = queueFamily;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;
    queueCreateInfos.push_back(queueCreateInfo);
  }

  // ── Features ──
  VkPhysicalDeviceFeatures deviceFeatures{};
  deviceFeatures.samplerAnisotropy = VK_TRUE;
  deviceFeatures.fillModeNonSolid = VK_TRUE; // Para wireframe (debug renderer)

  // ── Crear Device ──
  VkDeviceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  createInfo.queueCreateInfoCount =
      static_cast<uint32_t>(queueCreateInfos.size());
  createInfo.pQueueCreateInfos = queueCreateInfos.data();
  createInfo.pEnabledFeatures = &deviceFeatures;
  createInfo.enabledExtensionCount =
      static_cast<uint32_t>(s_DeviceExtensions.size());
  createInfo.ppEnabledExtensionNames = s_DeviceExtensions.data();

  VkResult result =
      vkCreateDevice(m_PhysicalDevice, &createInfo, nullptr, &m_Device);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanDevice] Error al crear logical device: " << result
              << "\n";
    return false;
  }

  // ── Obtener colas ──
  vkGetDeviceQueue(m_Device, m_QueueFamilies.graphicsFamily.value(), 0,
                   &m_GraphicsQueue);
  vkGetDeviceQueue(m_Device, m_QueueFamilies.presentFamily.value(), 0,
                   &m_PresentQueue);

  // ── Log GPU info ──
  VkPhysicalDeviceProperties props;
  vkGetPhysicalDeviceProperties(m_PhysicalDevice, &props);
  std::cout << "[VulkanDevice] GPU: " << props.deviceName << "\n";
  std::cout << "[VulkanDevice] API: " << VK_VERSION_MAJOR(props.apiVersion)
            << "." << VK_VERSION_MINOR(props.apiVersion) << "."
            << VK_VERSION_PATCH(props.apiVersion) << "\n";

  return true;
}

void VulkanDevice::Shutdown() {
  if (m_Device != VK_NULL_HANDLE) {
    vkDestroyDevice(m_Device, nullptr);
    m_Device = VK_NULL_HANDLE;
  }
}

void VulkanDevice::PickPhysicalDevice(VkInstance instance) {
  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

  if (deviceCount == 0)
    return;

  std::vector<VkPhysicalDevice> devices(deviceCount);
  vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

  // Preferir GPU discreta
  for (const auto &device : devices) {
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(device, &props);

    if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU &&
        IsDeviceSuitable(device)) {
      m_PhysicalDevice = device;
      return;
    }
  }

  // Fallback a cualquier GPU compatible
  for (const auto &device : devices) {
    if (IsDeviceSuitable(device)) {
      m_PhysicalDevice = device;
      return;
    }
  }
}

bool VulkanDevice::IsDeviceSuitable(VkPhysicalDevice device) {
  QueueFamilyIndices indices = FindQueueFamilies(device);

  bool extensionsSupported = CheckDeviceExtensionSupport(device);

  bool swapchainAdequate = false;
  if (extensionsSupported) {
    auto oldSurface = m_Surface;
    SwapchainSupportDetails details;

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, m_Surface,
                                              &details.capabilities);

    uint32_t formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_Surface, &formatCount,
                                         nullptr);
    if (formatCount > 0) {
      details.formats.resize(formatCount);
      vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_Surface, &formatCount,
                                           details.formats.data());
    }

    uint32_t modeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_Surface, &modeCount,
                                              nullptr);
    if (modeCount > 0) {
      details.presentModes.resize(modeCount);
      vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_Surface, &modeCount,
                                                details.presentModes.data());
    }

    swapchainAdequate =
        !details.formats.empty() && !details.presentModes.empty();
  }

  VkPhysicalDeviceFeatures supportedFeatures;
  vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

  return indices.IsComplete() && extensionsSupported && swapchainAdequate &&
         supportedFeatures.samplerAnisotropy;
}

QueueFamilyIndices VulkanDevice::FindQueueFamilies(VkPhysicalDevice device) {
  QueueFamilyIndices indices;

  uint32_t queueFamilyCount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

  std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                           queueFamilies.data());

  for (uint32_t i = 0; i < queueFamilyCount; i++) {
    if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      indices.graphicsFamily = i;
    }

    VkBool32 presentSupport = false;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_Surface, &presentSupport);
    if (presentSupport) {
      indices.presentFamily = i;
    }

    if (indices.IsComplete())
      break;
  }

  return indices;
}

bool VulkanDevice::CheckDeviceExtensionSupport(VkPhysicalDevice device) {
  uint32_t extensionCount;
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount,
                                       nullptr);

  std::vector<VkExtensionProperties> available(extensionCount);
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount,
                                       available.data());

  std::set<std::string> required(s_DeviceExtensions.begin(),
                                 s_DeviceExtensions.end());
  for (const auto &ext : available) {
    required.erase(ext.extensionName);
  }

  return required.empty();
}

SwapchainSupportDetails VulkanDevice::QuerySwapchainSupport() const {
  SwapchainSupportDetails details;

  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_PhysicalDevice, m_Surface,
                                            &details.capabilities);

  uint32_t formatCount;
  vkGetPhysicalDeviceSurfaceFormatsKHR(m_PhysicalDevice, m_Surface,
                                       &formatCount, nullptr);
  if (formatCount > 0) {
    details.formats.resize(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(m_PhysicalDevice, m_Surface,
                                         &formatCount, details.formats.data());
  }

  uint32_t modeCount;
  vkGetPhysicalDeviceSurfacePresentModesKHR(m_PhysicalDevice, m_Surface,
                                            &modeCount, nullptr);
  if (modeCount > 0) {
    details.presentModes.resize(modeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        m_PhysicalDevice, m_Surface, &modeCount, details.presentModes.data());
  }

  return details;
}

uint32_t VulkanDevice::FindMemoryType(uint32_t typeFilter,
                                      VkMemoryPropertyFlags properties) const {
  VkPhysicalDeviceMemoryProperties memProperties;
  vkGetPhysicalDeviceMemoryProperties(m_PhysicalDevice, &memProperties);

  for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags &
                                    properties) == properties) {
      return i;
    }
  }

  std::cerr << "[VulkanDevice] No se encontró tipo de memoria compatible\n";
  return 0;
}

} // namespace Zoldrix::Renderer
