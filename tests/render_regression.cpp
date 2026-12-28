#include <GLFW/glfw3.h>
#include <array>
#include <iostream>
#include <stdexcept>
#include <zoldrix/core/core.h>
#include <zoldrix/renderer/renderer.h>
#include <zoldrix/renderer/debug_renderer.h>
#include <zoldrix/assets/model_loader.h>
using namespace Zoldrix;
using namespace Zoldrix::Renderer;
static void Require(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}
int main() {
  Core::Window window;
  VulkanContext context;
  VulkanRenderPass pass;
  VulkanFramebuffers framebuffers;
  VulkanCommand commands;
  DebugRenderer debug;
  auto cleanup = [&]() {
    const auto device = context.GetDevice().GetLogicalDevice();
    if (device) {
      vkDeviceWaitIdle(device);
      debug.Shutdown(device);
      commands.Shutdown(device);
      framebuffers.Shutdown(device);
      pass.Shutdown(device);
    }
    context.Shutdown();
    window.Shutdown();
  };
  try {
    Require(glfwInit(), "GLFW initialization");
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    Core::WindowConfig windowConfig;
    windowConfig.title = "Zoldrix regression";
    windowConfig.width = 640; windowConfig.height = 480;
    Require(window.Init(windowConfig), "window initialization");
    Require(context.Init(window.GetHandle()), "Vulkan context");
    const auto device = context.GetDevice().GetLogicalDevice();
    const auto physical = context.GetDevice().GetPhysicalDevice();
    auto extent = context.GetSwapchain().GetExtent();
    Require(pass.Init(device, context.GetSwapchain().GetFormat()), "render pass");
    Require(framebuffers.Init(device, physical, pass.GetHandle(), context.GetSwapchain().GetImageViews(), extent), "framebuffers");
    Require(commands.Init(device, context.GetDevice().GetQueueFamilies().graphicsFamily.value()), "commands");
    Require(debug.Init(device, physical, pass.GetHandle()), "debug renderer");
    int rendered = 0, recreated = 0;
    for (int iteration = 0; iteration < 240 && rendered < 120; ++iteration) {
      if (iteration == 35 || iteration == 75) {
        glfwSetWindowSize(window.GetHandle(), iteration == 35 ? 800 : 640,
                          iteration == 35 ? 600 : 480);
        // Force the same recreation path even on desktops deferring hidden-window events.
        vkDeviceWaitIdle(device);
        framebuffers.Shutdown(device);
        context.OnResize(iteration == 35 ? 800 : 640, iteration == 35 ? 600 : 480);
        extent = context.GetSwapchain().GetExtent();
        Require(framebuffers.Init(device, physical, pass.GetHandle(), context.GetSwapchain().GetImageViews(), extent), "resized framebuffers");
        commands.ResetResize();
        window.ResetResizedFlag();
        ++recreated;
      }
      window.PollEvents();
      if (commands.NeedsResize() || window.WasResized()) {
        vkDeviceWaitIdle(device);
        framebuffers.Shutdown(device);
        context.OnResize(window.GetWidth(), window.GetHeight());
        extent = context.GetSwapchain().GetExtent();
        Require(framebuffers.Init(device, physical, pass.GetHandle(), context.GetSwapchain().GetImageViews(), extent), "recreated framebuffers");
        commands.ResetResize(); window.ResetResizedFlag();
      }
      uint32_t image = 0;
      const auto cmd = commands.BeginFrame(device, context.GetSwapchain().GetHandle(), image);
      if (!cmd) continue;
      std::array<VkClearValue, 2> clear{};
      clear[0].color = {{0.1f, 0.2f, 0.3f, 1}};
      clear[1].depthStencil = {1, 0};
      VkRenderPassBeginInfo begin{};
      begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
      begin.renderPass = pass.GetHandle();
      begin.framebuffer = framebuffers[image];
      begin.renderArea.extent = extent;
      begin.clearValueCount = clear.size(); begin.pClearValues = clear.data();
      vkCmdBeginRenderPass(cmd, &begin, VK_SUBPASS_CONTENTS_INLINE);
      VkViewport viewport{0, 0, float(extent.width), float(extent.height), 0, 1};
      VkRect2D scissor{{0, 0}, extent};
      vkCmdSetViewport(cmd, 0, 1, &viewport); vkCmdSetScissor(cmd, 0, 1, &scissor);
      debug.AddLine({-0.5f, float(rendered % 10) / 20, .5f}, {.5f, .5f, .5f}, {1, 0, 0});
      debug.Flush(cmd, device, Math::Mat4(1), commands.GetCurrentFrame());
      vkCmdEndRenderPass(cmd);
      commands.EndFrame(device, context.GetSwapchain().GetHandle(),
          context.GetDevice().GetGraphicsQueue(), context.GetDevice().GetPresentQueue(), image);
      ++rendered;
    }
    Require(rendered == 120 && recreated == 2, "frames or resize regression");
    cleanup();
    std::cout << "120 frames and two swapchain recreations passed\n";
  } catch (const std::exception &e) { std::cerr << e.what() << '\n'; cleanup(); return 1; }
}
