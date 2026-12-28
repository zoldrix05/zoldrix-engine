/**
 * Example 07 — Stress Test (Optimizado con Push Constants)
 *
 * Empuja el motor al límite:
 * - 125 cubos (5x5x5 grid) cada uno rotando independientemente
 * - View/Projection en UBO (1 upload/frame)
 * - Model matrix en push constant (cero overhead por draw call)
 * - Debug renderer con cientos de líneas
 * - Cámara orbitando automáticamente
 */

#include <zoldrix/core/core.h>
#include <zoldrix/math/math.h>
#include <zoldrix/renderer/debug_renderer.h>
#include <zoldrix/renderer/mesh.h>
#include <zoldrix/renderer/renderer.h>
#include <zoldrix/renderer/vk_buffer.h>
#include <zoldrix/renderer/vk_descriptors.h>

#include <array>
#include <iomanip>
#include <iostream>

using namespace Zoldrix::Core;
using namespace Zoldrix::Math;
using namespace Zoldrix::Renderer;

// UBO: solo View + Projection (actualizado 1 vez por frame)
struct ViewProjUBO {
  Mat4 view;
  Mat4 projection;
};

// Push Constant: Model matrix (actualizado por draw call, cero overhead)
struct PushConstantData {
  Mat4 model;
};

static constexpr int GRID_SIZE = 5;
static constexpr int TOTAL_CUBES = GRID_SIZE * GRID_SIZE * GRID_SIZE;
static constexpr float SPACING = 2.5f;

int main() {
  Window window;
  WindowConfig wc;
  wc.title = "Zoldrix — STRESS TEST (Push Constants)";
  wc.width = 1280;
  wc.height = 720;
  if (!window.Init(wc))
    return 1;

  VulkanContext ctx;
  VkContextConfig vc;
  vc.appName = "Stress Test";
  if (!ctx.Init(window.GetHandle(), vc))
    return 1;

  VkDevice device = ctx.GetDevice().GetLogicalDevice();
  VkPhysicalDevice physDev = ctx.GetDevice().GetPhysicalDevice();
  VkExtent2D extent = ctx.GetSwapchain().GetExtent();

  VulkanRenderPass renderPass;
  renderPass.Init(device, ctx.GetSwapchain().GetFormat());

  VulkanFramebuffers framebuffers;
  framebuffers.Init(device, physDev, renderPass.GetHandle(),
                    ctx.GetSwapchain().GetImageViews(), extent);

  // ── Descriptors + UBOs (solo ViewProj ahora) ──
  VulkanDescriptors descriptors;
  descriptors.Init(device, MAX_FRAMES_IN_FLIGHT);

  std::array<VulkanBuffer, MAX_FRAMES_IN_FLIGHT> uniformBuffers;
  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    uniformBuffers[i].Init(device, physDev, sizeof(ViewProjUBO),
                           VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                               VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    descriptors.UpdateUniformBuffer(device, i, uniformBuffers[i].GetHandle(),
                                    sizeof(ViewProjUBO));
  }

  // ── Pipeline con push constants ──
  VulkanPipeline meshPipeline;
  PipelineConfig pc;
  pc.renderPass = renderPass.GetHandle();
  pc.extent = extent;
  pc.vertShaderPath = "shaders/mesh.vert.spv";
  pc.fragShaderPath = "shaders/mesh.frag.spv";
  pc.cullMode = VK_CULL_MODE_BACK_BIT;
  pc.useVertexInput = true;
  pc.descriptorLayout = descriptors.GetLayout();
  pc.pushConstantSize = sizeof(PushConstantData);
  meshPipeline.Init(device, pc);

  VulkanCommand command;
  command.Init(device,
               ctx.GetDevice().GetQueueFamilies().graphicsFamily.value());

  // ── Meshes ──
  VkCommandPool tempPool;
  VkCommandPoolCreateInfo cpi{};
  cpi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cpi.queueFamilyIndex =
      ctx.GetDevice().GetQueueFamilies().graphicsFamily.value();
  vkCreateCommandPool(device, &cpi, nullptr, &tempPool);
  Mesh cube = Mesh::CreateCube(device, physDev, tempPool,
                               ctx.GetDevice().GetGraphicsQueue());
  Mesh plane = Mesh::CreatePlane(device, physDev, tempPool,
                                 ctx.GetDevice().GetGraphicsQueue());
  vkDestroyCommandPool(device, tempPool, nullptr);

  DebugRenderer debug;
  debug.Init(device, physDev, renderPass.GetHandle());

  float half = (GRID_SIZE - 1) * SPACING * 0.5f;

  std::cout << "\n╔════════════════════════════════════════════╗\n";
  std::cout << "║  STRESS TEST — " << TOTAL_CUBES
            << " CUBOS (Push Constants)  ║\n";
  std::cout << "╚════════════════════════════════════════════╝\n\n";

  TimeStep timeStep;
  float fpsTimer = 0;
  int frameCount = 0;
  float minFPS = 999999, maxFPS = 0;
  int totalFrames = 0, resizeCount = 0;

  auto recreate = [&]() {
    vkDeviceWaitIdle(device);
    framebuffers.Shutdown(device);
    ctx.OnResize((uint32_t)window.GetWidth(), (uint32_t)window.GetHeight());
    extent = ctx.GetSwapchain().GetExtent();
    framebuffers.Init(device, physDev, renderPass.GetHandle(),
                      ctx.GetSwapchain().GetImageViews(), extent);
    window.ResetResizedFlag();
    command.ResetResize();
    resizeCount++;
  };

  while (!window.ShouldClose()) {
    window.PollEvents();
    if (window.ShouldClose())
      break;
    if (window.GetWidth() == 0 || window.GetHeight() == 0) {
      window.WaitEvents();
      timeStep.Reset();
      continue;
    }
    timeStep.Update();
    if (window.WasResized() || command.NeedsResize()) {
      recreate();
      continue;
    }

    float t = timeStep.ElapsedTime();
    float aspect = (float)extent.width / (float)extent.height;

    // Cámara orbitando
    float camX = std::sin(t * 0.3f) * 20.0f;
    float camZ = std::cos(t * 0.3f) * 20.0f;
    Mat4 view = glm::lookAt(Vec3(camX, 12.0f, camZ), Vec3(0, 2, 0), UP);
    Mat4 proj = glm::perspective(Radians(60.0f), aspect, 0.1f, 200.0f);
    proj[1][1] *= -1;
    Mat4 viewProj = proj * view;

    uint32_t imgIdx;
    VkCommandBuffer cmd =
        command.BeginFrame(device, ctx.GetSwapchain().GetHandle(), imgIdx);
    if (!cmd)
      continue;

    uint32_t frame = command.GetCurrentFrame();

    // ── UBO: 1 sola subida por frame ──
    ViewProjUBO vpUbo;
    vpUbo.view = view;
    vpUbo.projection = proj;
    uniformBuffers[frame].Upload(device, &vpUbo, sizeof(ViewProjUBO));

    // ── Debug overlays ──
    debug.AddGrid(30.0f, 30, Vec3(0.15f, 0.15f, 0.2f));
    debug.AddAxis(ZERO, 3.0f);

    for (int x = 0; x < GRID_SIZE; x++)
      for (int y = 0; y < GRID_SIZE; y++)
        for (int z = 0; z < GRID_SIZE; z++) {
          Vec3 pos(x * SPACING - half, y * SPACING + 1.0f, z * SPACING - half);
          debug.AddBox(pos, Vec3(0.4f), Vec3(0.3f, 0.8f, 0.3f));
        }

    for (int i = 0; i < 8; i++) {
      float angle = t * 0.5f + i * Radians(45.0f);
      Vec3 spos(std::cos(angle) * 8.0f, 3.0f + std::sin(t + i) * 2.0f,
                std::sin(angle) * 8.0f);
      debug.AddSphere(spos, 0.6f, Vec3(1.0f, 0.3f, 0.1f));
    }

    for (int i = 0; i < 12; i++) {
      float angle = i * Radians(30.0f);
      Vec3 dir(std::cos(angle), 0.5f, std::sin(angle));
      debug.AddRay(Vec3(0, 5, 0), dir, 5.0f, Vec3(1, 1, 0.5f));
    }

    // ── Render ──
    VkRenderPassBeginInfo rpB{};
    rpB.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpB.renderPass = renderPass.GetHandle();
    rpB.framebuffer = framebuffers[imgIdx];
    rpB.renderArea = {{0, 0}, extent};
    std::array<VkClearValue, 2> clr{};
    clr[0].color = {{0.01f, 0.01f, 0.03f, 1.0f}};
    clr[1].depthStencil = {1.0f, 0};
    rpB.clearValueCount = static_cast<uint32_t>(clr.size());
    rpB.pClearValues = clr.data();

    vkCmdBeginRenderPass(cmd, &rpB, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp{0, 0, (float)extent.width, (float)extent.height, 0, 1};
    VkRect2D sc{{0, 0}, extent};
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // ── Mesh pipeline ──
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      meshPipeline.GetHandle());
    VkDescriptorSet ds = descriptors.GetSet(frame);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            meshPipeline.GetLayout(), 0, 1, &ds, 0, nullptr);

    // Plano — push constant con identidad
    PushConstantData pcData;
    pcData.model = Mat4(1.0f);
    vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                       VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstantData),
                       &pcData);
    plane.Bind(cmd);
    plane.Draw(cmd);

    // 125 cubos — cada uno con su propia model matrix via push constant
    cube.Bind(cmd);
    for (int x = 0; x < GRID_SIZE; x++)
      for (int y = 0; y < GRID_SIZE; y++)
        for (int z = 0; z < GRID_SIZE; z++) {
          Vec3 pos(x * SPACING - half, y * SPACING + 1.0f, z * SPACING - half);
          float spin = t * Radians(60.0f) + (x + y + z) * 0.5f;

          pcData.model =
              glm::translate(Mat4(1.0f), pos) *
              glm::rotate(Mat4(1.0f), spin, glm::normalize(Vec3(1, 1, 0)));
          vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                             VK_SHADER_STAGE_VERTEX_BIT, 0,
                             sizeof(PushConstantData), &pcData);
          cube.Draw(cmd);
        }

    // ── Debug overlay ──
    debug.Flush(cmd, device, viewProj, frame);

    vkCmdEndRenderPass(cmd);

    command.EndFrame(device, ctx.GetSwapchain().GetHandle(),
                     ctx.GetDevice().GetGraphicsQueue(),
                     ctx.GetDevice().GetPresentQueue(), imgIdx);

    frameCount++;
    totalFrames++;
    fpsTimer += timeStep.DeltaTime();

    if (fpsTimer >= 1.0f) {
      float fps = (float)frameCount;
      if (fps < minFPS)
        minFPS = fps;
      if (fps > maxFPS)
        maxFPS = fps;

      std::cout << "\r  FPS: " << std::setw(4) << frameCount
                << " | Cubos: " << TOTAL_CUBES << " | Resizes: " << resizeCount
                << " | Min: " << (int)minFPS << " | Max: " << (int)maxFPS
                << "     " << std::flush;
      frameCount = 0;
      fpsTimer = 0;
    }
  }

  std::cout << "\n\n  Resultados: Min=" << (int)minFPS << " Max=" << (int)maxFPS
            << " Frames=" << totalFrames << " Resizes=" << resizeCount << "\n";

  vkDeviceWaitIdle(device);
  debug.Shutdown(device);
  cube.Shutdown(device);
  plane.Shutdown(device);
  for (auto &u : uniformBuffers)
    u.Shutdown(device);
  command.Shutdown(device);
  meshPipeline.Shutdown(device);
  descriptors.Shutdown(device);
  framebuffers.Shutdown(device);
  renderPass.Shutdown(device);
  ctx.Shutdown();
  window.Shutdown();

  std::cout << "Limpieza completa.\n";
  return 0;
}
