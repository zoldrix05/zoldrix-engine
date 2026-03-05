/**
 * Example 06 — Debug Renderer
 *
 * Muestra el debug renderer con grid, ejes, cajas, esferas y rayos.
 * Cubo sólido + overlays de debug wireframe.
 */

#include <zoldrix/core/core.h>
#include <zoldrix/math/math.h>
#include <zoldrix/renderer/debug_renderer.h>
#include <zoldrix/renderer/mesh.h>
#include <zoldrix/renderer/renderer.h>
#include <zoldrix/renderer/vk_buffer.h>
#include <zoldrix/renderer/vk_descriptors.h>

#include <array>
#include <iostream>

using namespace Zoldrix::Core;
using namespace Zoldrix::Math;
using namespace Zoldrix::Renderer;

struct MVPUniform {
  Mat4 model;
  Mat4 view;
  Mat4 projection;
};

int main() {
  Window window;
  WindowConfig wc;
  wc.title = "Zoldrix — Debug Renderer";
  wc.width = 1280;
  wc.height = 720;
  if (!window.Init(wc))
    return 1;

  VulkanContext ctx;
  VkContextConfig vc;
  vc.appName = "Debug Renderer";
  if (!ctx.Init(window.GetHandle(), vc))
    return 1;

  VkDevice device = ctx.GetDevice().GetLogicalDevice();
  VkPhysicalDevice physDev = ctx.GetDevice().GetPhysicalDevice();
  VkExtent2D extent = ctx.GetSwapchain().GetExtent();

  VulkanRenderPass renderPass;
  renderPass.Init(device, ctx.GetSwapchain().GetFormat());

  VulkanFramebuffers framebuffers;
  framebuffers.Init(device, renderPass.GetHandle(),
                    ctx.GetSwapchain().GetImageViews(), extent);

  // ── Descriptors + UBOs para el cubo ──
  VulkanDescriptors descriptors;
  descriptors.Init(device, MAX_FRAMES_IN_FLIGHT);

  std::array<VulkanBuffer, MAX_FRAMES_IN_FLIGHT> uniformBuffers;
  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    uniformBuffers[i].Init(device, physDev, sizeof(MVPUniform),
                           VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                               VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    descriptors.UpdateUniformBuffer(device, i, uniformBuffers[i].GetHandle(),
                                    sizeof(MVPUniform));
  }

  // ── Pipeline para el cubo ──
  VulkanPipeline meshPipeline;
  PipelineConfig pc;
  pc.renderPass = renderPass.GetHandle();
  pc.extent = extent;
  pc.vertShaderPath = "shaders/mesh.vert.spv";
  pc.fragShaderPath = "shaders/mesh.frag.spv";
  pc.cullMode = VK_CULL_MODE_BACK_BIT;
  pc.useVertexInput = true;
  pc.descriptorLayout = descriptors.GetLayout();
  meshPipeline.Init(device, pc);

  VulkanCommand command;
  command.Init(device,
               ctx.GetDevice().GetQueueFamilies().graphicsFamily.value());

  // ── Mesh ──
  VkCommandPool tempPool;
  VkCommandPoolCreateInfo cpi{};
  cpi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cpi.queueFamilyIndex =
      ctx.GetDevice().GetQueueFamilies().graphicsFamily.value();
  vkCreateCommandPool(device, &cpi, nullptr, &tempPool);
  Mesh cube = Mesh::CreateCube(device, physDev, tempPool,
                               ctx.GetDevice().GetGraphicsQueue());
  vkDestroyCommandPool(device, tempPool, nullptr);

  // ── Debug Renderer ──
  DebugRenderer debug;
  debug.Init(device, physDev, renderPass.GetHandle());

  std::cout << "\n=== Debug Renderer activo ===\n";

  TimeStep timeStep;
  float fpsTimer = 0;
  int frameCount = 0;

  auto recreate = [&]() {
    vkDeviceWaitIdle(device);
    framebuffers.Shutdown(device);
    ctx.OnResize((uint32_t)window.GetWidth(), (uint32_t)window.GetHeight());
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
      recreate();
      continue;
    }

    float t = timeStep.ElapsedTime();
    float aspect = (float)extent.width / (float)extent.height;

    Mat4 view = glm::lookAt(Vec3(4, 3, 4), ZERO, UP);
    Mat4 proj = glm::perspective(Radians(45.0f), aspect, 0.1f, 100.0f);
    proj[1][1] *= -1;
    Mat4 viewProj = proj * view;

    MVPUniform ubo;
    ubo.model = glm::rotate(Mat4(1), t * Radians(30.0f), Vec3(0, 1, 0));
    ubo.view = view;
    ubo.projection = proj;

    uint32_t frame = command.GetCurrentFrame();
    uniformBuffers[frame].Upload(device, &ubo, sizeof(MVPUniform));

    // ── Agregar debug primitivas ──
    debug.AddGrid(10.0f, 20, Vec3(0.2f, 0.2f, 0.25f));
    debug.AddAxis(ZERO, 2.0f);
    debug.AddBox(Vec3(0, 0.5f, 0), Vec3(0.5f),
                 Vec3(1, 1, 0)); // Wireframe amarillo
    debug.AddSphere(Vec3(2, 1, 0), 0.5f, Vec3(0, 1, 0.5f));   // Esfera cyan
    debug.AddSphere(Vec3(-2, 1, 0), 0.75f, Vec3(1, 0.3f, 0)); // Esfera naranja
    debug.AddRay(Vec3(0, 2, 0), Vec3(0, 1, 0), 2.0f,
                 Vec3(1, 1, 1)); // Rayo blanco
    debug.AddCapsule(Vec3(0, 0.5f, -2), Vec3(0, 2, -2), 0.3f,
                     Vec3(1, 0, 1)); // Cápsula magenta

    // ── Render ──
    uint32_t imgIdx;
    VkCommandBuffer cmd =
        command.BeginFrame(device, ctx.GetSwapchain().GetHandle(), imgIdx);
    if (!cmd)
      continue;

    VkRenderPassBeginInfo rpB{};
    rpB.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpB.renderPass = renderPass.GetHandle();
    rpB.framebuffer = framebuffers[imgIdx];
    rpB.renderArea = {{0, 0}, extent};
    VkClearValue clear = {{{0.02f, 0.02f, 0.05f, 1.0f}}};
    rpB.clearValueCount = 1;
    rpB.pClearValues = &clear;

    vkCmdBeginRenderPass(cmd, &rpB, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp{0, 0, (float)extent.width, (float)extent.height, 0, 1};
    VkRect2D sc{{0, 0}, extent};
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Cubo sólido
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      meshPipeline.GetHandle());
    VkDescriptorSet ds = descriptors.GetSet(frame);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            meshPipeline.GetLayout(), 0, 1, &ds, 0, nullptr);
    cube.Bind(cmd);
    cube.Draw(cmd);

    // Debug overlay
    debug.Flush(cmd, device, viewProj);

    vkCmdEndRenderPass(cmd);

    command.EndFrame(device, ctx.GetSwapchain().GetHandle(),
                     ctx.GetDevice().GetGraphicsQueue(),
                     ctx.GetDevice().GetPresentQueue(), imgIdx);

    frameCount++;
    fpsTimer += timeStep.DeltaTime();
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  FPS: " << frameCount << std::flush;
      frameCount = 0;
      fpsTimer = 0;
    }
  }

  vkDeviceWaitIdle(device);
  debug.Shutdown(device);
  cube.Shutdown(device);
  for (auto &u : uniformBuffers)
    u.Shutdown(device);
  command.Shutdown(device);
  meshPipeline.Shutdown(device);
  descriptors.Shutdown(device);
  framebuffers.Shutdown(device);
  renderPass.Shutdown(device);
  ctx.Shutdown();
  window.Shutdown();

  std::cout << "\nLimpieza completa.\n";
  return 0;
}
