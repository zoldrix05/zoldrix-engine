#pragma once
#include "game_session.h"
#include <zoldrix/core/core.h>
#include <zoldrix/renderer/renderer.h>
#include <zoldrix/renderer/mesh.h>
#include <zoldrix/renderer/vk_buffer.h>
#include <zoldrix/renderer/vk_descriptors.h>
#include <array>
namespace RobotGame {
class GameRenderer {
public:
  ~GameRenderer();
  void Init(Core::Window &window, const std::string &resourceDirectory);
  void Render(GameSession &game, Math::Vec3 eye, Math::Vec3 target,
               float time, bool paused, bool started, bool captured);
  void Shutdown();
private:
  void Box(VkCommandBuffer cmd, const Math::Mat4 &transform, Math::Vec3 size,
            Math::Vec3 color, float glow = 0);
  void Box(VkCommandBuffer cmd, Math::Vec3 center, Math::Vec3 size,
            Math::Vec3 color, float glow = 0);
  void Robot(VkCommandBuffer cmd, GameSession &game, float time);
  void Hud(GameSession &game, bool paused, bool started, bool captured);
  void Rect(float x, float y, float width, float height, Math::Vec3 color);
  void Text(float x, float y, const std::string &text, float scale, Math::Vec3 color);
  void Resize();
  Core::Window *m_Window = nullptr;
  Renderer::VulkanContext m_Context;
  Renderer::VulkanRenderPass m_Pass;
  Renderer::VulkanFramebuffers m_Framebuffers;
  Renderer::VulkanDescriptors m_Descriptors;
  Renderer::VulkanPipeline m_WorldPipeline, m_HudPipeline;
  Renderer::VulkanCommand m_Commands;
  Renderer::Mesh m_Cube;
  std::array<Renderer::VulkanBuffer, Renderer::MAX_FRAMES_IN_FLIGHT> m_Cameras, m_HudBuffers;
  std::vector<Renderer::Vertex> m_HudVertices;
  VkExtent2D m_Extent{};
  VkCommandPool m_UploadPool = VK_NULL_HANDLE;
  bool m_Shutdown = false;
};
}
