/**
 * Example 05 — 3D Rotating Cube
 *
 * Renderiza un cubo 3D con vertex buffers, uniform buffers (MVP),
 * y iluminación direccional básica.
 */

#include <zoldrix/core/core.h>
#include <zoldrix/math/math.h>
#include <zoldrix/renderer/mesh.h>
#include <zoldrix/renderer/renderer.h>
#include <zoldrix/renderer/vk_buffer.h>
#include <zoldrix/renderer/vk_descriptors.h>

#include <array>
#include <iostream>

using namespace Zoldrix::Core;
using namespace Zoldrix::Math;
using namespace Zoldrix::Renderer;

// ── UBO que enviaremos a la GPU cada frame ──
struct MVPUniform {
  Mat4 model;
  Mat4 view;
  Mat4 projection;
};

int main() {
  // ── Ventana ──
  Window window;
  WindowConfig winConfig;
  winConfig.title = "Zoldrix — 3D Cube";
  winConfig.width = 1280;
  winConfig.height = 720;

  if (!window.Init(winConfig))
    return 1;

  // ── Vulkan Context ──
  VulkanContext ctx;
  VkContextConfig vkConfig;
  vkConfig.appName = "3D Cube";
  vkConfig.enableValidation = true;

  if (!ctx.Init(window.GetHandle(), vkConfig))
    return 1;

  VkDevice device = ctx.GetDevice().GetLogicalDevice();
  VkPhysicalDevice physDev = ctx.GetDevice().GetPhysicalDevice();
  VkExtent2D extent = ctx.GetSwapchain().GetExtent();

  // ── Render Pass ──
  VulkanRenderPass renderPass;
  renderPass.Init(device, ctx.GetSwapchain().GetFormat());

  // ── Framebuffers ──
  VulkanFramebuffers framebuffers;
  framebuffers.Init(device, renderPass.GetHandle(),
                    ctx.GetSwapchain().GetImageViews(), extent);

  // ── Descriptors ──
  VulkanDescriptors descriptors;
  descriptors.Init(device, MAX_FRAMES_IN_FLIGHT);

  // ── Uniform Buffers (uno por frame in flight) ──
  std::array<VulkanBuffer, MAX_FRAMES_IN_FLIGHT> uniformBuffers;
  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    uniformBuffers[i].Init(device, physDev, sizeof(MVPUniform),
                           VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                               VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    descriptors.UpdateUniformBuffer(device, i, uniformBuffers[i].GetHandle(),
                                    sizeof(MVPUniform));
  }

  // ── Pipeline (con vertex input y descriptor layout) ──
  VulkanPipeline pipeline;
  PipelineConfig pipeConfig;
  pipeConfig.renderPass = renderPass.GetHandle();
  pipeConfig.extent = extent;
  pipeConfig.vertShaderPath = "shaders/mesh.vert.spv";
  pipeConfig.fragShaderPath = "shaders/mesh.frag.spv";
  pipeConfig.cullMode = VK_CULL_MODE_BACK_BIT;
  pipeConfig.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  pipeConfig.useVertexInput = true;
  pipeConfig.descriptorLayout = descriptors.GetLayout();

  if (!pipeline.Init(device, pipeConfig))
    return 1;

  // ── Command System ──
  VulkanCommand command;
  command.Init(device,
               ctx.GetDevice().GetQueueFamilies().graphicsFamily.value());

  // ── Mesh: Cubo ──
  // Necesitamos un command pool para staging — usamos uno temporal
  VkCommandPool tempPool;
  VkCommandPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.queueFamilyIndex =
      ctx.GetDevice().GetQueueFamilies().graphicsFamily.value();
  vkCreateCommandPool(device, &poolInfo, nullptr, &tempPool);

  Mesh cube = Mesh::CreateCube(device, physDev, tempPool,
                               ctx.GetDevice().GetGraphicsQueue());
  vkDestroyCommandPool(device, tempPool, nullptr);

  std::cout << "\n=== Cubo 3D renderizando ===\n";

  // ── Loop ──
  TimeStep timeStep;
  float fpsTimer = 0.0f;
  int frameCount = 0;

  auto recreateSwapchain = [&]() {
    vkDeviceWaitIdle(device);
    framebuffers.Shutdown(device);
    ctx.OnResize(static_cast<uint32_t>(window.GetWidth()),
                 static_cast<uint32_t>(window.GetHeight()));
    extent = ctx.GetSwapchain().GetExtent();
    framebuffers.Init(device, renderPass.GetHandle(),
                      ctx.GetSwapchain().GetImageViews(), extent);
    window.ResetResizedFlag();
    command.ResetResize();
  };

  while (!window.ShouldClose()) {
    window.PollEvents();
    timeStep.Update();

    if (window.WasResized() || command.NeedsResize()) {
      recreateSwapchain();
      continue;
    }

    // ── Actualizar UBO ──
    float time = timeStep.ElapsedTime();
    float aspect =
        static_cast<float>(extent.width) / static_cast<float>(extent.height);

    MVPUniform ubo;
    ubo.model = glm::rotate(Mat4(1.0f), time * Radians(45.0f), Vec3(0, 1, 0)) *
                glm::rotate(Mat4(1.0f), time * Radians(25.0f), Vec3(1, 0, 0));
    ubo.view = glm::lookAt(Vec3(2.0f, 2.0f, 2.0f), ZERO, UP);
    ubo.projection = glm::perspective(Radians(45.0f), aspect, 0.1f, 100.0f);
    ubo.projection[1][1] *= -1; // Vulkan Y flip

    uint32_t frame = command.GetCurrentFrame();
    uniformBuffers[frame].Upload(device, &ubo, sizeof(MVPUniform));

    // ── Render ──
    uint32_t imageIndex;
    VkCommandBuffer cmd =
        command.BeginFrame(device, ctx.GetSwapchain().GetHandle(), imageIndex);
    if (cmd == VK_NULL_HANDLE)
      continue;

    VkRenderPassBeginInfo rpBegin{};
    rpBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpBegin.renderPass = renderPass.GetHandle();
    rpBegin.framebuffer = framebuffers[imageIndex];
    rpBegin.renderArea.offset = {0, 0};
    rpBegin.renderArea.extent = extent;

    VkClearValue clearColor = {{{0.02f, 0.02f, 0.05f, 1.0f}}};
    rpBegin.clearValueCount = 1;
    rpBegin.pClearValues = &clearColor;

    vkCmdBeginRenderPass(cmd, &rpBegin, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      pipeline.GetHandle());

    // Viewport dinámico
    VkViewport viewport{0, 0, (float)extent.width, (float)extent.height, 0, 1};
    VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    // Bind descriptor set (UBO)
    VkDescriptorSet ds = descriptors.GetSet(frame);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipeline.GetLayout(), 0, 1, &ds, 0, nullptr);

    // Dibujar cubo
    cube.Bind(cmd);
    cube.Draw(cmd);

    vkCmdEndRenderPass(cmd);

    command.EndFrame(device, ctx.GetSwapchain().GetHandle(),
                     ctx.GetDevice().GetGraphicsQueue(),
                     ctx.GetDevice().GetPresentQueue(), imageIndex);

    frameCount++;
    fpsTimer += timeStep.DeltaTime();
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  FPS: " << frameCount << std::flush;
      frameCount = 0;
      fpsTimer = 0.0f;
    }
  }

  // ── Cleanup ──
  vkDeviceWaitIdle(device);
  cube.Shutdown(device);
  for (auto &ub : uniformBuffers)
    ub.Shutdown(device);
  command.Shutdown(device);
  pipeline.Shutdown(device);
  descriptors.Shutdown(device);
  framebuffers.Shutdown(device);
  renderPass.Shutdown(device);
  ctx.Shutdown();
  window.Shutdown();

  std::cout << "\nLimpieza completa.\n";
  return 0;
}
