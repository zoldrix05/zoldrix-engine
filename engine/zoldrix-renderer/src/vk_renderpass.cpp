#include <array>
#include <iostream>
#include <zoldrix/renderer/vk_renderpass.h>

namespace Zoldrix::Renderer {

static constexpr VkFormat DEPTH_FORMAT = VK_FORMAT_D32_SFLOAT;

// ══════════════════════════════════════
//  Render Pass (Color + Depth)
// ══════════════════════════════════════

bool VulkanRenderPass::Init(VkDevice device, VkFormat swapchainFormat) {
  // ── Color attachment (index 0) ──
  VkAttachmentDescription colorAttachment{};
  colorAttachment.format = swapchainFormat;
  colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
  colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  // ── Depth attachment (index 1) ──
  VkAttachmentDescription depthAttachment{};
  depthAttachment.format = DEPTH_FORMAT;
  depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
  depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  depthAttachment.finalLayout =
      VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  VkAttachmentReference colorRef{};
  colorRef.attachment = 0;
  colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkAttachmentReference depthRef{};
  depthRef.attachment = 1;
  depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  // ── Subpass ──
  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &colorRef;
  subpass.pDepthStencilAttachment = &depthRef;

  // ── Dependency ──
  VkSubpassDependency dependency{};
  dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
  dependency.dstSubpass = 0;
  dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  dependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
  dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

  std::array<VkAttachmentDescription, 2> attachments = {colorAttachment,
                                                        depthAttachment};

  VkRenderPassCreateInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
  renderPassInfo.pAttachments = attachments.data();
  renderPassInfo.subpassCount = 1;
  renderPassInfo.pSubpasses = &subpass;
  renderPassInfo.dependencyCount = 1;
  renderPassInfo.pDependencies = &dependency;

  VkResult result =
      vkCreateRenderPass(device, &renderPassInfo, nullptr, &m_RenderPass);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanRenderPass] Error al crear render pass\n";
    return false;
  }

  std::cout << "[VulkanRenderPass] Creado con depth attachment (D32_SFLOAT)\n";
  return true;
}

void VulkanRenderPass::Shutdown(VkDevice device) {
  if (m_RenderPass != VK_NULL_HANDLE) {
    vkDestroyRenderPass(device, m_RenderPass, nullptr);
    m_RenderPass = VK_NULL_HANDLE;
  }
}

// ══════════════════════════════════════
//  Framebuffers (con depth image)
// ══════════════════════════════════════

bool VulkanFramebuffers::Init(VkDevice device, VkPhysicalDevice physicalDevice,
                              VkRenderPass renderPass,
                              const std::vector<VkImageView> &imageViews,
                              VkExtent2D extent) {
  if (!CreateDepthResources(device, physicalDevice, extent))
    return false;

  m_Framebuffers.resize(imageViews.size());

  for (size_t i = 0; i < imageViews.size(); i++) {
    std::array<VkImageView, 2> attachments = {imageViews[i], m_DepthImageView};

    VkFramebufferCreateInfo fbInfo{};
    fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbInfo.renderPass = renderPass;
    fbInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    fbInfo.pAttachments = attachments.data();
    fbInfo.width = extent.width;
    fbInfo.height = extent.height;
    fbInfo.layers = 1;

    VkResult result =
        vkCreateFramebuffer(device, &fbInfo, nullptr, &m_Framebuffers[i]);
    if (result != VK_SUCCESS) {
      std::cerr << "[VulkanFramebuffers] Error al crear framebuffer " << i
                << "\n";
      return false;
    }
  }

  return true;
}

void VulkanFramebuffers::Shutdown(VkDevice device) {
  for (auto fb : m_Framebuffers)
    vkDestroyFramebuffer(device, fb, nullptr);
  m_Framebuffers.clear();

  if (m_DepthImageView != VK_NULL_HANDLE)
    vkDestroyImageView(device, m_DepthImageView, nullptr);
  if (m_DepthImage != VK_NULL_HANDLE)
    vkDestroyImage(device, m_DepthImage, nullptr);
  if (m_DepthMemory != VK_NULL_HANDLE)
    vkFreeMemory(device, m_DepthMemory, nullptr);

  m_DepthImageView = VK_NULL_HANDLE;
  m_DepthImage = VK_NULL_HANDLE;
  m_DepthMemory = VK_NULL_HANDLE;
}

bool VulkanFramebuffers::CreateDepthResources(VkDevice device,
                                              VkPhysicalDevice physicalDevice,
                                              VkExtent2D extent) {
  // ── Depth Image ──
  VkImageCreateInfo imageInfo{};
  imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  imageInfo.imageType = VK_IMAGE_TYPE_2D;
  imageInfo.extent = {extent.width, extent.height, 1};
  imageInfo.mipLevels = 1;
  imageInfo.arrayLayers = 1;
  imageInfo.format = DEPTH_FORMAT;
  imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
  imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
  imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;

  vkCreateImage(device, &imageInfo, nullptr, &m_DepthImage);

  VkMemoryRequirements memReqs;
  vkGetImageMemoryRequirements(device, m_DepthImage, &memReqs);

  VkMemoryAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = memReqs.size;
  allocInfo.memoryTypeIndex =
      FindMemoryType(physicalDevice, memReqs.memoryTypeBits,
                     VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  vkAllocateMemory(device, &allocInfo, nullptr, &m_DepthMemory);
  vkBindImageMemory(device, m_DepthImage, m_DepthMemory, 0);

  // ── Depth Image View ──
  VkImageViewCreateInfo viewInfo{};
  viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  viewInfo.image = m_DepthImage;
  viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
  viewInfo.format = DEPTH_FORMAT;
  viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
  viewInfo.subresourceRange.baseMipLevel = 0;
  viewInfo.subresourceRange.levelCount = 1;
  viewInfo.subresourceRange.baseArrayLayer = 0;
  viewInfo.subresourceRange.layerCount = 1;

  vkCreateImageView(device, &viewInfo, nullptr, &m_DepthImageView);

  return true;
}

uint32_t VulkanFramebuffers::FindMemoryType(VkPhysicalDevice physDevice,
                                            uint32_t typeFilter,
                                            VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties memProps;
  vkGetPhysicalDeviceMemoryProperties(physDevice, &memProps);
  for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) &&
        (memProps.memoryTypes[i].propertyFlags & properties) == properties)
      return i;
  }
  return 0;
}

} // namespace Zoldrix::Renderer
