/**
 * Example 08 — Model Loader (Assimp)
 *
 * Carga modelos OBJ/FBX con Assimp y los renderiza.
 * Prueba el pipeline completo: archivo → Assimp → Vertex → GPU → render.
 */

#include <zoldrix/assets/assets.h>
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
using namespace Zoldrix::Assets;

struct ViewProjUBO {
  Mat4 view;
  Mat4 projection;
};
struct PushConstantData {
  Mat4 model;
};

int main() {
  Window window;
  WindowConfig wc;
  wc.title = "Zoldrix — Model Loader";
  wc.width = 1280;
  wc.height = 720;
  if (!window.Init(wc))
    return 1;

  VulkanContext ctx;
  VkContextConfig vc;
  vc.appName = "Model Loader";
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

  // ── Cargar modelos con Assimp ──
  VkCommandPool tempPool;
  VkCommandPoolCreateInfo cpi{};
  cpi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cpi.queueFamilyIndex =
      ctx.GetDevice().GetQueueFamilies().graphicsFamily.value();
  vkCreateCommandPool(device, &cpi, nullptr, &tempPool);

  std::cout << "\n── Cargando modelos ──\n";

  auto diamondMeshes =
      ModelLoader::LoadToGPU("models/diamond.obj", device, physDev, tempPool,
                             ctx.GetDevice().GetGraphicsQueue());

  auto torusMeshes =
      ModelLoader::LoadToGPU("models/torus.obj", device, physDev, tempPool,
                             ctx.GetDevice().GetGraphicsQueue());

  // Plano de piso
  Mesh plane = Mesh::CreatePlane(device, physDev, tempPool,
                                 ctx.GetDevice().GetGraphicsQueue());

  vkDestroyCommandPool(device, tempPool, nullptr);

  if (diamondMeshes.empty()) {
    std::cerr << "Error: no se pudo cargar diamond.obj\n";
    return 1;
  }
  if (torusMeshes.empty()) {
    std::cerr << "Error: no se pudo cargar torus.obj\n";
    return 1;
  }

  // ── Debug Renderer ──
  DebugRenderer debug;
  debug.Init(device, physDev, renderPass.GetHandle());

  std::cout << "\n=== Modelos cargados — renderizando ===\n";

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
    float camX = std::sin(t * 0.4f) * 6.0f;
    float camZ = std::cos(t * 0.4f) * 6.0f;
    Mat4 view = glm::lookAt(Vec3(camX, 3.0f, camZ), Vec3(0, 0.5f, 0), UP);
    Mat4 proj = glm::perspective(Radians(50.0f), aspect, 0.1f, 100.0f);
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
    debug.AddGrid(10.0f, 20, Vec3(0.15f, 0.15f, 0.2f));
    debug.AddAxis(ZERO, 1.5f);

    // Bounding boxes de los modelos
    debug.AddBox(Vec3(-2.0f, 1.0f, 0), Vec3(1.0f), Vec3(1, 1, 0)); // Diamond
    debug.AddBox(Vec3(2.0f, 1.0f, 0), Vec3(1.2f, 0.5f, 1.2f),
                 Vec3(0, 1, 1)); // Torus

    // ── Render ──
    VkRenderPassBeginInfo rpB{};
    rpB.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpB.renderPass = renderPass.GetHandle();
    rpB.framebuffer = framebuffers[imgIdx];
    rpB.renderArea = {{0, 0}, extent};
    std::array<VkClearValue, 2> clr{};
    clr[0].color = {{0.02f, 0.02f, 0.05f, 1.0f}};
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

    PushConstantData pcData;

    // ── Plano de piso ──
    pcData.model = Mat4(1.0f);
    vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                       VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstantData),
                       &pcData);
    plane.Bind(cmd);
    plane.Draw(cmd);

    // ── Diamond (izquierda, rotando) ──
    pcData.model = glm::translate(Mat4(1), Vec3(-2.0f, 1.0f, 0)) *
                   glm::rotate(Mat4(1), t * Radians(60.0f), Vec3(0, 1, 0)) *
                   glm::scale(Mat4(1), Vec3(0.8f));
    const Mat4 diamondMeshesTransform = pcData.model;
    for (auto &m : diamondMeshes) {
      pcData.model = diamondMeshesTransform * m.GetNodeTransform();
      vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                         VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstantData),
                         &pcData);
      m.Bind(cmd);
      m.Draw(cmd);
    }

    // ── Torus (derecha, rotando en otro eje) ──
    pcData.model = glm::translate(Mat4(1), Vec3(2.0f, 1.0f, 0)) *
                   glm::rotate(Mat4(1), t * Radians(45.0f), Vec3(0, 1, 0)) *
                   glm::rotate(Mat4(1), t * Radians(30.0f), Vec3(1, 0, 0));
    const Mat4 torusMeshesTransform = pcData.model;
    for (auto &m : torusMeshes) {
      pcData.model = torusMeshesTransform * m.GetNodeTransform();
      vkCmdPushConstants(cmd, meshPipeline.GetLayout(),
                         VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstantData),
                         &pcData);
      m.Bind(cmd);
      m.Draw(cmd);
    }

    // ── Debug overlay ──
    debug.Flush(cmd, device, viewProj, frame);

    vkCmdEndRenderPass(cmd);
    command.EndFrame(device, ctx.GetSwapchain().GetHandle(),
                     ctx.GetDevice().GetGraphicsQueue(),
                     ctx.GetDevice().GetPresentQueue(), imgIdx);

    frameCount++;
    fpsTimer += timeStep.DeltaTime();
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  FPS: " << frameCount
                << " | Diamond: " << diamondMeshes[0].GetIndexCount() << " idx"
                << " | Torus: " << torusMeshes[0].GetIndexCount() << " idx"
                << "     " << std::flush;
      frameCount = 0;
      fpsTimer = 0;
    }
  }

  // ── Cleanup ──
  vkDeviceWaitIdle(device);
  debug.Shutdown(device);
  plane.Shutdown(device);
  for (auto &m : diamondMeshes)
    m.Shutdown(device);
  for (auto &m : torusMeshes)
    m.Shutdown(device);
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
