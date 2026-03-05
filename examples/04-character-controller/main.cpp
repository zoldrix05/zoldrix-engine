/**
 * Example 04 — Vulkan Triangle
 *
 * Renderiza un triángulo de colores usando la pipeline gráfica completa.
 * Primer resultado visual del motor Zoldrix.
 */

#include <zoldrix/core/core.h>
#include <zoldrix/renderer/renderer.h>

#include <array>
#include <iomanip>
#include <iostream>

using namespace Zoldrix::Core;
using namespace Zoldrix::Renderer;

// ── Estado global del renderer ──
struct RendererState {
  VulkanContext ctx;
  VulkanRenderPass renderPass;
  VulkanFramebuffers framebuffers;
  VulkanPipeline pipeline;
  VulkanCommand command;
};

bool InitRenderer(RendererState &state, Window &window) {
  VkDevice device = state.ctx.GetDevice().GetLogicalDevice();

  // Render pass
  if (!state.renderPass.Init(device, state.ctx.GetSwapchain().GetFormat())) {
    std::cerr << "Error al crear render pass\n";
    return false;
  }

  // Framebuffers
  if (!state.framebuffers.Init(device,
                               state.ctx.GetDevice().GetPhysicalDevice(),
                               state.renderPass.GetHandle(),
                               state.ctx.GetSwapchain().GetImageViews(),
                               state.ctx.GetSwapchain().GetExtent())) {
    std::cerr << "Error al crear framebuffers\n";
    return false;
  }

  // Pipeline
  PipelineConfig pipeConfig;
  pipeConfig.renderPass = state.renderPass.GetHandle();
  pipeConfig.extent = state.ctx.GetSwapchain().GetExtent();
  pipeConfig.vertShaderPath = "shaders/triangle.vert.spv";
  pipeConfig.fragShaderPath = "shaders/triangle.frag.spv";
  pipeConfig.cullMode = VK_CULL_MODE_NONE; // No culling para el triángulo

  if (!state.pipeline.Init(device, pipeConfig)) {
    std::cerr << "Error al crear pipeline\n";
    return false;
  }

  // Command buffers + sync
  if (!state.command.Init(
          device,
          state.ctx.GetDevice().GetQueueFamilies().graphicsFamily.value())) {
    std::cerr << "Error al crear command system\n";
    return false;
  }

  return true;
}

void RecreateSwapchain(RendererState &state, Window &window) {
  VkDevice device = state.ctx.GetDevice().GetLogicalDevice();
  vkDeviceWaitIdle(device);

  state.framebuffers.Shutdown(device);

  state.ctx.OnResize(static_cast<uint32_t>(window.GetWidth()),
                     static_cast<uint32_t>(window.GetHeight()));

  state.framebuffers.Init(device, state.ctx.GetDevice().GetPhysicalDevice(),
                          state.renderPass.GetHandle(),
                          state.ctx.GetSwapchain().GetImageViews(),
                          state.ctx.GetSwapchain().GetExtent());

  window.ResetResizedFlag();
  state.command.ResetResize();
}

void RenderFrame(RendererState &state) {
  VkDevice device = state.ctx.GetDevice().GetLogicalDevice();
  VkSwapchainKHR swapchain = state.ctx.GetSwapchain().GetHandle();
  VkExtent2D extent = state.ctx.GetSwapchain().GetExtent();

  uint32_t imageIndex;
  VkCommandBuffer cmd = state.command.BeginFrame(device, swapchain, imageIndex);

  if (cmd == VK_NULL_HANDLE)
    return; // Needs resize

  // ── Begin Render Pass ──
  VkRenderPassBeginInfo rpBegin{};
  rpBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  rpBegin.renderPass = state.renderPass.GetHandle();
  rpBegin.framebuffer = state.framebuffers[imageIndex];
  rpBegin.renderArea.offset = {0, 0};
  rpBegin.renderArea.extent = extent;

  std::array<VkClearValue, 2> clearValues{};
  clearValues[0].color = {{0.05f, 0.05f, 0.1f, 1.0f}};
  clearValues[1].depthStencil = {1.0f, 0};
  rpBegin.clearValueCount = static_cast<uint32_t>(clearValues.size());
  rpBegin.pClearValues = clearValues.data();

  vkCmdBeginRenderPass(cmd, &rpBegin, VK_SUBPASS_CONTENTS_INLINE);

  // ── Bind pipeline ──
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                    state.pipeline.GetHandle());

  // ── Dynamic viewport ──
  VkViewport viewport{};
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = static_cast<float>(extent.width);
  viewport.height = static_cast<float>(extent.height);
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  vkCmdSetViewport(cmd, 0, 1, &viewport);

  VkRect2D scissor{};
  scissor.offset = {0, 0};
  scissor.extent = extent;
  vkCmdSetScissor(cmd, 0, 1, &scissor);

  // ── DIBUJAR el triángulo (3 vértices, hardcoded en el shader) ──
  vkCmdDraw(cmd, 3, 1, 0, 0);

  // ── End ──
  vkCmdEndRenderPass(cmd);

  state.command.EndFrame(device, swapchain,
                         state.ctx.GetDevice().GetGraphicsQueue(),
                         state.ctx.GetDevice().GetPresentQueue(), imageIndex);
}

void ShutdownRenderer(RendererState &state) {
  VkDevice device = state.ctx.GetDevice().GetLogicalDevice();
  vkDeviceWaitIdle(device);

  state.command.Shutdown(device);
  state.pipeline.Shutdown(device);
  state.framebuffers.Shutdown(device);
  state.renderPass.Shutdown(device);
  state.ctx.Shutdown();
}

int main() {
  // ── Ventana ──
  Window window;
  WindowConfig winConfig;
  winConfig.title = "Zoldrix — Vulkan Triangle";
  winConfig.width = 1280;
  winConfig.height = 720;

  if (!window.Init(winConfig))
    return 1;

  // ── Vulkan Context ──
  RendererState state;
  VkContextConfig vkConfig;
  vkConfig.appName = "Vulkan Triangle";
  vkConfig.enableValidation = true;

  if (!state.ctx.Init(window.GetHandle(), vkConfig))
    return 1;
  if (!InitRenderer(state, window))
    return 1;

  std::cout << "\n=== Triangulo Vulkan renderizando ===\n";

  // ── Loop ──
  TimeStep time;
  float fpsTimer = 0.0f;
  int frameCount = 0;

  while (!window.ShouldClose()) {
    window.PollEvents();
    time.Update();

    // Resize si es necesario
    if (window.WasResized() || state.command.NeedsResize()) {
      RecreateSwapchain(state, window);
      continue;
    }

    RenderFrame(state);

    frameCount++;
    fpsTimer += time.DeltaTime();
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  FPS: " << frameCount << std::flush;
      frameCount = 0;
      fpsTimer = 0.0f;
    }
  }

  // ── Cleanup ──
  ShutdownRenderer(state);
  window.Shutdown();

  std::cout << "\nLimpieza completa.\n";
  return 0;
}
