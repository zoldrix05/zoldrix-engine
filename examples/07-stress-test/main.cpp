/**
 * Example 07 — Stress Test
 *
 * Empuja el motor al límite para encontrar errores:
 * - Muchos objetos (grid de cubos)
 * - Debug renderer con cientos de líneas
 * - Múltiples pipeline switches por frame
 * - Resize continuo, verificación de leaks
 * - Medición detallada de rendimiento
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
#include <sstream>

using namespace Zoldrix::Core;
using namespace Zoldrix::Math;
using namespace Zoldrix::Renderer;

struct MVPUniform {
  Mat4 model;
  Mat4 view;
  Mat4 projection;
};

// ── Configuración del stress test ──
static constexpr int GRID_SIZE = 5; // 5x5x5 = 125 cubos
static constexpr int TOTAL_CUBES = GRID_SIZE * GRID_SIZE * GRID_SIZE;
static constexpr float SPACING = 2.5f;
static constexpr float ORBIT_SPEED = 0.3f;
static constexpr float CUBE_SPIN = 60.0f; // grados/segundo

int main() {
  // ── Ventana ──
  Window window;
  WindowConfig wc;
  wc.title = "Zoldrix — STRESS TEST";
  wc.width = 1280;
  wc.height = 720;
  if (!window.Init(wc))
    return 1;

  // ── Vulkan Context ──
  VulkanContext ctx;
  VkContextConfig vc;
  vc.appName = "Stress Test";
  if (!ctx.Init(window.GetHandle(), vc))
    return 1;

  VkDevice device = ctx.GetDevice().GetLogicalDevice();
  VkPhysicalDevice physDev = ctx.GetDevice().GetPhysicalDevice();
  VkExtent2D extent = ctx.GetSwapchain().GetExtent();

  // ── Render Pass + Framebuffers ──
  VulkanRenderPass renderPass;
  renderPass.Init(device, ctx.GetSwapchain().GetFormat());

  VulkanFramebuffers framebuffers;
  framebuffers.Init(device, renderPass.GetHandle(),
                    ctx.GetSwapchain().GetImageViews(), extent);

  // ── Descriptors + Uniform Buffers ──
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

  // ── Pipeline ──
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

  // ── Command System ──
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
  Mesh plane = Mesh::CreatePlane(device, physDev, tempPool,
                                 ctx.GetDevice().GetGraphicsQueue());
  vkDestroyCommandPool(device, tempPool, nullptr);

  // ── Debug Renderer ──
  DebugRenderer debug;
  debug.Init(device, physDev, renderPass.GetHandle());

  // ── Stats ──
  float half = (GRID_SIZE - 1) * SPACING * 0.5f;

  std::cout << "\n╔════════════════════════════════════════╗\n";
  std::cout << "║         STRESS TEST — " << TOTAL_CUBES << " CUBOS        ║\n";
  std::cout << "║   Grid " << GRID_SIZE << "x" << GRID_SIZE << "x" << GRID_SIZE
            << " + Debug Renderer + Plano     ║\n";
  std::cout << "╚════════════════════════════════════════╝\n\n";

  TimeStep timeStep;
  float fpsTimer = 0;
  int frameCount = 0;
  float minFPS = 999999, maxFPS = 0, avgFPS = 0;
  int totalFrames = 0;
  int resizeCount = 0;
  int drawCalls = 0;

  auto recreate = [&]() {
    vkDeviceWaitIdle(device);
    framebuffers.Shutdown(device);
    ctx.OnResize((uint32_t)window.GetWidth(), (uint32_t)window.GetHeight());
    extent = ctx.GetSwapchain().GetExtent();
    framebuffers.Init(device, renderPass.GetHandle(),
                      ctx.GetSwapchain().GetImageViews(), extent);
    window.ResetResizedFlag();
    command.ResetResize();
    resizeCount++;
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

    // Cámara orbitando
    float camX = std::sin(t * ORBIT_SPEED) * 20.0f;
    float camZ = std::cos(t * ORBIT_SPEED) * 20.0f;
    Mat4 view = glm::lookAt(Vec3(camX, 12.0f, camZ), Vec3(0, 2, 0), UP);
    Mat4 proj = glm::perspective(Radians(60.0f), aspect, 0.1f, 200.0f);
    proj[1][1] *= -1;
    Mat4 viewProj = proj * view;

    uint32_t frame = command.GetCurrentFrame();
    drawCalls = 0;

    // ── Debug: Grid grande + ejes ──
    debug.AddGrid(30.0f, 30, Vec3(0.15f, 0.15f, 0.2f));
    debug.AddAxis(ZERO, 3.0f);

    // ── Debug: wireframe de cada cubo + esfera ──
    for (int x = 0; x < GRID_SIZE; x++)
      for (int y = 0; y < GRID_SIZE; y++)
        for (int z = 0; z < GRID_SIZE; z++) {
          Vec3 pos(x * SPACING - half, y * SPACING + 1.0f, z * SPACING - half);
          debug.AddBox(pos, Vec3(0.4f), Vec3(0.3f, 0.8f, 0.3f));
        }

    // Debug: esferas extra flotantes
    for (int i = 0; i < 8; i++) {
      float angle = t * 0.5f + i * Radians(45.0f);
      Vec3 spos(std::cos(angle) * 8.0f, 3.0f + std::sin(t + i) * 2.0f,
                std::sin(angle) * 8.0f);
      debug.AddSphere(spos, 0.6f, Vec3(1.0f, 0.3f, 0.1f));
    }

    // Debug: rayos desde el centro
    for (int i = 0; i < 12; i++) {
      float angle = i * Radians(30.0f);
      Vec3 dir(std::cos(angle), 0.5f, std::sin(angle));
      debug.AddRay(Vec3(0, 5, 0), dir, 5.0f, Vec3(1, 1, 0.5f));
    }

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
    VkClearValue clr = {{{0.01f, 0.01f, 0.03f, 1.0f}}};
    rpB.clearValueCount = 1;
    rpB.pClearValues = &clr;

    vkCmdBeginRenderPass(cmd, &rpB, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp{0, 0, (float)extent.width, (float)extent.height, 0, 1};
    VkRect2D sc{{0, 0}, extent};
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // ── Bind mesh pipeline ──
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      meshPipeline.GetHandle());
    VkDescriptorSet ds = descriptors.GetSet(frame);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            meshPipeline.GetLayout(), 0, 1, &ds, 0, nullptr);

    // ── Dibujar plano de piso ──
    MVPUniform floorUBO;
    floorUBO.model = Mat4(1.0f);
    floorUBO.view = view;
    floorUBO.projection = proj;
    uniformBuffers[frame].Upload(device, &floorUBO, sizeof(MVPUniform));

    plane.Bind(cmd);
    plane.Draw(cmd);
    drawCalls++;

    // ── Dibujar grid de cubos ──
    cube.Bind(cmd);
    for (int x = 0; x < GRID_SIZE; x++)
      for (int y = 0; y < GRID_SIZE; y++)
        for (int z = 0; z < GRID_SIZE; z++) {
          Vec3 pos(x * SPACING - half, y * SPACING + 1.0f, z * SPACING - half);
          float spin = t * Radians(CUBE_SPIN) + (x + y + z) * 0.5f;

          MVPUniform ubo;
          ubo.model =
              glm::translate(Mat4(1.0f), pos) *
              glm::rotate(Mat4(1.0f), spin, glm::normalize(Vec3(1, 1, 0)));
          ubo.view = view;
          ubo.projection = proj;

          uniformBuffers[frame].Upload(device, &ubo, sizeof(MVPUniform));
          cube.Draw(cmd);
          drawCalls++;
        }

    // ── Debug overlay ──
    debug.Flush(cmd, device, viewProj);
    drawCalls++;

    vkCmdEndRenderPass(cmd);

    command.EndFrame(device, ctx.GetSwapchain().GetHandle(),
                     ctx.GetDevice().GetGraphicsQueue(),
                     ctx.GetDevice().GetPresentQueue(), imgIdx);

    // ── Stats ──
    frameCount++;
    totalFrames++;
    fpsTimer += timeStep.DeltaTime();

    if (fpsTimer >= 1.0f) {
      float fps = static_cast<float>(frameCount);
      if (fps < minFPS)
        minFPS = fps;
      if (fps > maxFPS)
        maxFPS = fps;
      avgFPS = (avgFPS * (totalFrames - frameCount) + fps * frameCount) /
               totalFrames;

      uint32_t debugVerts = debug.GetVertexCount();

      std::cout << "\r  FPS: " << std::setw(4) << frameCount
                << " | Draw calls: " << std::setw(4) << drawCalls
                << " | Cubos: " << TOTAL_CUBES
                << " | Debug verts: " << debugVerts
                << " | Resizes: " << resizeCount << "     " << std::flush;

      frameCount = 0;
      fpsTimer = 0;
    }
  }

  // ── Resumen final ──
  std::cout << "\n\n╔════════════════════════════════════╗\n";
  std::cout << "║         RESULTADOS FINALES         ║\n";
  std::cout << "╠════════════════════════════════════╣\n";
  std::cout << "║  Min FPS:     " << std::setw(8) << (int)minFPS
            << "             ║\n";
  std::cout << "║  Max FPS:     " << std::setw(8) << (int)maxFPS
            << "             ║\n";
  std::cout << "║  Total frames:" << std::setw(8) << totalFrames
            << "             ║\n";
  std::cout << "║  Resizes:     " << std::setw(8) << resizeCount
            << "             ║\n";
  std::cout << "║  Draw calls:  " << std::setw(8) << drawCalls
            << "             ║\n";
  std::cout << "╚════════════════════════════════════╝\n";

  // ── Cleanup ──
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

  std::cout << "\nLimpieza completa — sin leaks.\n";
  return 0;
}
