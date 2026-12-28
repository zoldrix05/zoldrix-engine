#include <iostream>
#include <stdexcept>
#include <zoldrix/renderer/vk_command.h>

namespace Zoldrix::Renderer {
bool VulkanCommand::Init(VkDevice device, uint32_t graphicsQueueFamily) {
  // ── Command Pool ──
  VkCommandPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolInfo.queueFamilyIndex = graphicsQueueFamily;

  VkResult result =
      vkCreateCommandPool(device, &poolInfo, nullptr, &m_CommandPool);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanCommand] Error al crear command pool\n";
    return false;
  }

  // ── Command Buffers ──
  m_CommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = m_CommandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = static_cast<uint32_t>(m_CommandBuffers.size());

  result =
      vkAllocateCommandBuffers(device, &allocInfo, m_CommandBuffers.data());
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanCommand] Error al crear command buffers\n";
    return false;
  }

  // ── Sync Objects ──
  m_ImageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
  m_InFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

  VkSemaphoreCreateInfo semaphoreInfo{};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  VkFenceCreateInfo fenceInfo{};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // Empezar signaled

  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    if (vkCreateSemaphore(device, &semaphoreInfo, nullptr,
                          &m_ImageAvailableSemaphores[i]) != VK_SUCCESS ||
        vkCreateFence(device, &fenceInfo, nullptr, &m_InFlightFences[i]) !=
            VK_SUCCESS) {
      std::cerr << "[VulkanCommand] Error al crear sync objects\n";
      return false;
    }
  }

  return true;
}

void VulkanCommand::Shutdown(VkDevice device) {
  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    if (i < static_cast<int>(m_ImageAvailableSemaphores.size()))
      vkDestroySemaphore(device, m_ImageAvailableSemaphores[i], nullptr);
    if (i < static_cast<int>(m_InFlightFences.size()))
      vkDestroyFence(device, m_InFlightFences[i], nullptr);
  }
  m_ImageAvailableSemaphores.clear();
  for (auto semaphore : m_RenderFinishedSemaphores)
    vkDestroySemaphore(device, semaphore, nullptr);
  m_RenderFinishedSemaphores.clear();
  m_Swapchain = VK_NULL_HANDLE;
  m_CurrentFrame = 0;
  m_NeedsResize = false;
  m_InFlightFences.clear();

  if (m_CommandPool != VK_NULL_HANDLE) {
    vkDestroyCommandPool(device, m_CommandPool, nullptr);
    m_CommandPool = VK_NULL_HANDLE;
  }
}

namespace {
void Require(VkResult result, const char *operation) {
  if (result != VK_SUCCESS)
    throw std::runtime_error(std::string("[VulkanCommand] ") + operation +
                             " failed: " + std::to_string(result));
}
}

void VulkanCommand::PreparePresentSemaphores(VkDevice device, VkSwapchainKHR swapchain) {
  if (m_Swapchain == swapchain)
    return;
  // A render fence does not prove that presentation consumed its semaphore.
  // Reuse presentation semaphores by acquired image, not by frame slot.
  Require(vkDeviceWaitIdle(device), "wait before replacing presentation resources");
  for (auto semaphore : m_RenderFinishedSemaphores)
    vkDestroySemaphore(device, semaphore, nullptr);
  m_RenderFinishedSemaphores.clear();
  uint32_t count = 0;
  Require(vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr), "query images");
  m_RenderFinishedSemaphores.resize(count, VK_NULL_HANDLE);
  VkSemaphoreCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  for (auto &semaphore : m_RenderFinishedSemaphores)
    Require(vkCreateSemaphore(device, &info, nullptr, &semaphore), "create present semaphore");
  m_Swapchain = swapchain;
}

VkCommandBuffer VulkanCommand::BeginFrame(VkDevice device,
                                          VkSwapchainKHR swapchain,
                                          uint32_t &imageIndex) {
  // Esperar a que el frame anterior termine
  PreparePresentSemaphores(device, swapchain);
  Require(vkWaitForFences(device, 1, &m_InFlightFences[m_CurrentFrame], VK_TRUE,
                          UINT64_MAX), "wait for frame");

  // Adquirir imagen del swapchain
  VkResult result = vkAcquireNextImageKHR(
      device, swapchain, UINT64_MAX, m_ImageAvailableSemaphores[m_CurrentFrame],
      VK_NULL_HANDLE, &imageIndex);

  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    m_NeedsResize = true;
    return VK_NULL_HANDLE;
  }

  if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
    Require(result, "acquire image");
  if (result == VK_SUBOPTIMAL_KHR)
    m_NeedsResize = true;

  // Resetear y comenzar command buffer
  VkCommandBuffer cmd = m_CommandBuffers[m_CurrentFrame];
  Require(vkResetCommandBuffer(cmd, 0), "reset commands");

  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

  Require(vkBeginCommandBuffer(cmd, &beginInfo), "begin commands");

  return cmd;
}

void VulkanCommand::EndFrame(VkDevice device, VkSwapchainKHR swapchain,
                             VkQueue graphicsQueue, VkQueue presentQueue,
                             uint32_t imageIndex) {
  VkCommandBuffer cmd = m_CommandBuffers[m_CurrentFrame];
  Require(vkEndCommandBuffer(cmd), "end commands");

  // ── Submit ──
  VkSemaphore waitSemaphores[] = {m_ImageAvailableSemaphores[m_CurrentFrame]};
  VkPipelineStageFlags waitStages[] = {
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
  VkSemaphore signalSemaphores[] = {m_RenderFinishedSemaphores.at(imageIndex)};

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = waitSemaphores;
  submitInfo.pWaitDstStageMask = waitStages;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &cmd;
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = signalSemaphores;

  Require(vkResetFences(device, 1, &m_InFlightFences[m_CurrentFrame]), "reset frame fence");
  Require(vkQueueSubmit(graphicsQueue, 1, &submitInfo,
                        m_InFlightFences[m_CurrentFrame]), "submit frame");

  // ── Present ──
  VkPresentInfoKHR presentInfo{};
  presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = signalSemaphores;
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &swapchain;
  presentInfo.pImageIndices = &imageIndex;

  VkResult result = vkQueuePresentKHR(presentQueue, &presentInfo);
  if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
    m_NeedsResize = true;
  } else {
    Require(result, "present frame");
  }

  m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

} // namespace Zoldrix::Renderer
