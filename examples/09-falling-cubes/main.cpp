/**
 * Example 09 — Falling Cubes (Jolt Physics)
 *
 * 20 cubos caen con gravedad sobre un plano.
 * La posición/rotación viene de Jolt, no de código.
 */

#include <zoldrix/core/core.h>
#include <zoldrix/math/math.h>
#include <zoldrix/physics/physics.h>
#include <zoldrix/renderer/debug_renderer.h>
#include <zoldrix/renderer/mesh.h>
#include <zoldrix/renderer/renderer.h>
#include <zoldrix/renderer/vk_buffer.h>
#include <zoldrix/renderer/vk_descriptors.h>

#include <array>
#include <iomanip>
#include <iostream>
#include <random>

using namespace Zoldrix::Core;
using namespace Zoldrix::Math;
using namespace Zoldrix::Renderer;
using namespace Zoldrix::Physics;

struct ViewProjUBO {
  Mat4 view;
  Mat4 projection;
};
struct PushConstantData {
  Mat4 model;
};

static constexpr int NUM_CUBES = 20;

int main() {
  Window window;
  WindowConfig wc;
  wc.title = "Zoldrix — Falling Cubes (Jolt Physics)";
  wc.width = 1280;
  wc.height = 720;
  if (!window.Init(wc))
    return 1;

  VulkanContext ctx;
  VkContextConfig vc;
  vc.appName = "Falling Cubes";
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

  // ── Jolt Physics ──
  PhysicsWorld physics;
  physics.Init(Vec3(0, -9.81f, 0));

  // Suelo
  physics.AddFloor(0.0f, 0.6f);

  // 20 cubos en posiciones aleatorias arriba
  std::mt19937 rng(42);
  std::uniform_real_distribution<float> posXZ(-3.0f, 3.0f);
  std::uniform_real_distribution<float> posY(5.0f, 15.0f);

  std::vector<BodyID> cubeIDs;
  for (int i = 0; i < NUM_CUBES; i++) {
    Vec3 pos(posXZ(rng), posY(rng), posXZ(rng));
    BodyID id = physics.AddBox(pos, Vec3(0.5f), 1.0f, 0.3f, 0.5f);
    cubeIDs.push_back(id);
  }

  std::cout << "\n╔═════════════════════════════════════════╗\n";
  std::cout << "║  FALLING CUBES — " << NUM_CUBES << " cubos con gravedad  ║\n";
  std::cout << "╚═════════════════════════════════════════╝\n\n";

  TimeStep timeStep;
  float fpsTimer = 0;
  int frameCount = 0;

  auto recreate = [&]() {
    vkDeviceWaitIdle(device);
    framebuffers.Shutdown(device);
    ctx.OnResize((uint32_t)window.GetWidth(), (uint32_t)window.GetHeight());
    extent = ctx.GetSwapchain().GetExtent();
    framebuffers.Init(device, physDev, renderPass.GetHandle(),
                      ctx.GetSwapchain().GetImageViews(), extent);
    window.ResetResizedFlag();
    command.ResetResize();
  };

  while (!window.ShouldClose()) {
    window.PollEvents();
    if (window.ShouldClose())
      break;
    if (window.GetWidth() == 0 || window.GetHeight() == 0) {
      window.WaitEvents();
      timeStep.Reset();
      physics.ResetSimulationClock();
      continue;
    }
    timeStep.Update();
    if (window.WasResized() || command.NeedsResize()) {
      recreate();
      continue;
    }

    float dt = timeStep.DeltaTime();
    float t = timeStep.ElapsedTime();
    float aspect = (float)extent.width / (float)extent.height;

    // ── Actualizar física ──
    physics.Update(dt);

    // Cámara
    float camX = std::sin(t * 0.2f) * 15.0f;
    float camZ = std::cos(t * 0.2f) * 15.0f;
    Mat4 view = glm::lookAt(Vec3(camX, 8.0f, camZ), Vec3(0, 2, 0), UP);
    Mat4 proj = glm::perspective(Radians(55.0f), aspect, 0.1f, 100.0f);
    proj[1][1] *= -1;
    Mat4 viewProj = proj * view;

    uint32_t imgIdx;
    VkCommandBuffer cmd =
        command.BeginFrame(device, ctx.GetSwapchain().GetHandle(), imgIdx);
    if (!cmd)
      continue;

    uint32_t frame = command.GetCurrentFrame();
    ViewProjUBO vpUbo;
    vpUbo.view = view;
    vpUbo.projection = proj;
    uniformBuffers[frame].Upload(device, &vpUbo, sizeof(ViewProjUBO));

    // ── Debug overlays ──
    debug.AddGrid(20.0f, 20, Vec3(0.15f, 0.15f, 0.2f));
    debug.AddAxis(ZERO, 1.5f);

    for (auto id : cubeIDs) {
      Vec3 pos = physics.GetPosition(id);
      Vec3 vel = physics.GetVelocity(id);
      debug.AddBox(pos, Vec3(0.5f), Vec3(0.3f, 1.0f, 0.3f));
      if (glm::length(vel) > 0.5f)
        debug.AddRay(pos, glm::normalize(vel), glm::length(vel) * 0.2f,
                     Vec3(1, 0.5f, 0));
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

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      meshPipeline.GetHandle());
    VkDescriptorSet ds = descriptors.GetSet(frame);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            meshPipeline.GetLayout(), 0, 1, &ds, 0, nullptr);

    // Plano
    PushConstantData pcData;
    pcData.model = Mat4(1.0f);
    vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                       VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstantData),
                       &pcData);
    plane.Bind(cmd);
    plane.Draw(cmd);

    // Cubos — posición/rotación de Jolt
    cube.Bind(cmd);
    for (auto id : cubeIDs) {
      pcData.model = physics.GetTransform(id);
      vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                         VK_SHADER_STAGE_VERTEX_BIT, 0,
                         sizeof(PushConstantData), &pcData);
      cube.Draw(cmd);
    }

    debug.Flush(cmd, device, viewProj, frame);

    vkCmdEndRenderPass(cmd);
    command.EndFrame(device, ctx.GetSwapchain().GetHandle(),
                     ctx.GetDevice().GetGraphicsQueue(),
                     ctx.GetDevice().GetPresentQueue(), imgIdx);

    frameCount++;
    fpsTimer += dt;
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  FPS: " << std::setw(3) << frameCount
                << " | Bodies: " << physics.GetBodyCount()
                << " | Active: " << physics.GetActiveCount() << "     "
                << std::flush;
      frameCount = 0;
      fpsTimer = 0;
    }
  }

  std::cout << "\n";
  vkDeviceWaitIdle(device);
  physics.Shutdown();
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
