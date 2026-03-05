#include <iostream>
#include <zoldrix/renderer/vk_renderpass.h>

namespace Zoldrix::Renderer {
// ══════════════════════════════════════
//  Render Pass
// ══════════════════════════════════════

bool VulkanRenderPass::Init(VkDevice device, VkFormat swapchainFormat) {
  // Color attachment
  VkAttachmentDescription colorAttachment{};
  colorAttachment.format = swapchainFormat;
  colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
  colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  VkAttachmentReference colorRef{};
  colorRef.attachment = 0;
  colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  // Subpass
  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &colorRef;

  // Dependency — esperar a que la imagen esté disponible
  VkSubpassDependency dependency{};
  dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
  dependency.dstSubpass = 0;
  dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dependency.srcAccessMask = 0;
  dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

  VkRenderPassCreateInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  renderPassInfo.attachmentCount = 1;
  renderPassInfo.pAttachments = &colorAttachment;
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

  return true;
}

void VulkanRenderPass::Shutdown(VkDevice device) {
  if (m_RenderPass != VK_NULL_HANDLE) {
    vkDestroyRenderPass(device, m_RenderPass, nullptr);
    m_RenderPass = VK_NULL_HANDLE;
  }
}

// ══════════════════════════════════════
//  Framebuffers
// ══════════════════════════════════════

bool VulkanFramebuffers::Init(VkDevice device, VkRenderPass renderPass,
                              const std::vector<VkImageView> &imageViews,
                              VkExtent2D extent) {
  m_Framebuffers.resize(imageViews.size());

  for (size_t i = 0; i < imageViews.size(); i++) {
    VkImageView attachments[] = {imageViews[i]};

    VkFramebufferCreateInfo fbInfo{};
    fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbInfo.renderPass = renderPass;
    fbInfo.attachmentCount = 1;
    fbInfo.pAttachments = attachments;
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
  for (auto fb : m_Framebuffers) {
    vkDestroyFramebuffer(device, fb, nullptr);
  }
  m_Framebuffers.clear();
}

} // namespace Zoldrix::Renderer
