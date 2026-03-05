#include <zoldrix/renderer/vk_device.h>
#include <zoldrix/renderer/vk_swapchain.h>

#include <algorithm>
#include <iostream>

namespace Zoldrix::Renderer {
VulkanSwapchain::~VulkanSwapchain() {
  // Shutdown debe llamarse explícitamente con el device
}

bool VulkanSwapchain::Init(VulkanDevice &device, VkSurfaceKHR surface,
                           uint32_t width, uint32_t height) {
  SwapchainSupportDetails support = device.QuerySwapchainSupport();

  VkSurfaceFormatKHR surfaceFormat = ChooseFormat(support.formats);
  VkPresentModeKHR presentMode = ChoosePresentMode(support.presentModes);
  VkExtent2D extent = ChooseExtent(support.capabilities, width, height);

  // Pedir una imagen extra para triple buffering si es posible
  uint32_t imageCount = support.capabilities.minImageCount + 1;
  if (support.capabilities.maxImageCount > 0 &&
      imageCount > support.capabilities.maxImageCount) {
    imageCount = support.capabilities.maxImageCount;
  }

  VkSwapchainCreateInfoKHR createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  createInfo.surface = surface;
  createInfo.minImageCount = imageCount;
  createInfo.imageFormat = surfaceFormat.format;
  createInfo.imageColorSpace = surfaceFormat.colorSpace;
  createInfo.imageExtent = extent;
  createInfo.imageArrayLayers = 1;
  createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  auto indices = device.GetQueueFamilies();
  uint32_t queueFamilyIndices[] = {indices.graphicsFamily.value(),
                                   indices.presentFamily.value()};

  if (indices.graphicsFamily != indices.presentFamily) {
    createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    createInfo.queueFamilyIndexCount = 2;
    createInfo.pQueueFamilyIndices = queueFamilyIndices;
  } else {
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.queueFamilyIndexCount = 0;
    createInfo.pQueueFamilyIndices = nullptr;
  }

  createInfo.preTransform = support.capabilities.currentTransform;
  createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE;
  createInfo.oldSwapchain = VK_NULL_HANDLE;

  VkResult result = vkCreateSwapchainKHR(device.GetLogicalDevice(), &createInfo,
                                         nullptr, &m_Swapchain);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanSwapchain] Error al crear swapchain: " << result
              << "\n";
    return false;
  }

  m_Format = surfaceFormat.format;
  m_Extent = extent;

  // Obtener imágenes
  vkGetSwapchainImagesKHR(device.GetLogicalDevice(), m_Swapchain, &imageCount,
                          nullptr);
  m_Images.resize(imageCount);
  vkGetSwapchainImagesKHR(device.GetLogicalDevice(), m_Swapchain, &imageCount,
                          m_Images.data());

  CreateImageViews(device.GetLogicalDevice());

  const char *modeStr = "FIFO (V-Sync)";
  if (presentMode == VK_PRESENT_MODE_MAILBOX_KHR)
    modeStr = "Mailbox (Triple Buffer)";
  else if (presentMode == VK_PRESENT_MODE_IMMEDIATE_KHR)
    modeStr = "Immediate (No V-Sync)";

  std::cout << "[VulkanSwapchain] Creada: " << m_Extent.width << "x"
            << m_Extent.height << " (" << imageCount << " imagenes, " << modeStr
            << ")\n";

  return true;
}

void VulkanSwapchain::Shutdown(VkDevice device) {
  for (auto imageView : m_ImageViews) {
    vkDestroyImageView(device, imageView, nullptr);
  }
  m_ImageViews.clear();

  if (m_Swapchain != VK_NULL_HANDLE) {
    vkDestroySwapchainKHR(device, m_Swapchain, nullptr);
    m_Swapchain = VK_NULL_HANDLE;
  }
}

bool VulkanSwapchain::Recreate(VulkanDevice &device, VkSurfaceKHR surface,
                               uint32_t width, uint32_t height) {
  vkDeviceWaitIdle(device.GetLogicalDevice());
  Shutdown(device.GetLogicalDevice());
  return Init(device, surface, width, height);
}

VkSurfaceFormatKHR VulkanSwapchain::ChooseFormat(
    const std::vector<VkSurfaceFormatKHR> &available) {
  // Preferir SRGB + B8G8R8A8
  for (const auto &format : available) {
    if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
        format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      return format;
    }
  }
  return available[0];
}

VkPresentModeKHR VulkanSwapchain::ChoosePresentMode(
    const std::vector<VkPresentModeKHR> &available) {
  // FIFO = V-Sync sincronizado al monitor (60/144 Hz)
  // Más fluido que Mailbox en GPUs integradas
  // Mailbox descarta frames irregularmente, causando micro-stuttering
  return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanSwapchain::ChooseExtent(const VkSurfaceCapabilitiesKHR &caps,
                                         uint32_t w, uint32_t h) {
  if (caps.currentExtent.width != UINT32_MAX) {
    return caps.currentExtent;
  }

  VkExtent2D extent = {w, h};
  extent.width = std::clamp(extent.width, caps.minImageExtent.width,
                            caps.maxImageExtent.width);
  extent.height = std::clamp(extent.height, caps.minImageExtent.height,
                             caps.maxImageExtent.height);
  return extent;
}

void VulkanSwapchain::CreateImageViews(VkDevice device) {
  m_ImageViews.resize(m_Images.size());

  for (size_t i = 0; i < m_Images.size(); i++) {
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = m_Images[i];
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = m_Format;
    viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    VkResult result =
        vkCreateImageView(device, &viewInfo, nullptr, &m_ImageViews[i]);
    if (result != VK_SUCCESS) {
      std::cerr << "[VulkanSwapchain] Error al crear image view " << i << "\n";
    }
  }
}

} // namespace Zoldrix::Renderer
