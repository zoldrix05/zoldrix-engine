#pragma once

/**
 * Zoldrix Renderer — Debug Renderer
 *
 * Dibuja primitivas de debug (líneas, cajas, rayos, esferas)
 * usando un pipeline separado con VK_PRIMITIVE_TOPOLOGY_LINE_LIST.
 *
 * Uso:
 *   debugRenderer.AddLine(from, to, color);
 *   debugRenderer.AddBox(center, halfExtent, color);
 *   debugRenderer.Flush(cmd, device, viewProj, frame);  // Al final del frame
 */

#include <array>
#include <vector>
#include "vk_buffer.h"
#include "vk_command.h"
#include <vulkan/vulkan.h>
#include <zoldrix/math/types.h>

namespace Zoldrix::Renderer {
struct DebugVertex {
  Math::Vec3 position;
  Math::Vec3 color;
};

// UBO para el debug renderer (solo ViewProjection)
struct DebugUBO {
  Math::Mat4 viewProjection;
};

class DebugRenderer {
public:
  DebugRenderer() = default;
  ~DebugRenderer() = default;

  bool Init(VkDevice device, VkPhysicalDevice physicalDevice,
            VkRenderPass renderPass, uint32_t maxVertices = 65536);
  void Shutdown(VkDevice device);

  // ── Primitivas de debug ──
  void AddLine(const Math::Vec3 &from, const Math::Vec3 &to,
               const Math::Vec3 &color);
  void AddBox(const Math::Vec3 &center, const Math::Vec3 &halfExtent,
              const Math::Vec3 &color);
  void AddRay(const Math::Vec3 &origin, const Math::Vec3 &direction,
              float length, const Math::Vec3 &color);
  void AddSphere(const Math::Vec3 &center, float radius,
                 const Math::Vec3 &color, int segments = 16);
  void AddCapsule(const Math::Vec3 &a, const Math::Vec3 &b, float radius,
                  const Math::Vec3 &color, int segments = 8);
  void AddGrid(float size, int divisions, const Math::Vec3 &color);
  void AddAxis(const Math::Vec3 &origin, float scale = 1.0f);

  // ── Flush: sube vértices y dibuja ──
  void Flush(VkCommandBuffer cmd, VkDevice device,
             const Math::Mat4 &viewProjection, uint32_t frameIndex);

  // ── Estado ──
  uint32_t GetVertexCount() const {
    return static_cast<uint32_t>(m_Vertices.size());
  }
  void Clear() { m_Vertices.clear(); }

private:
  std::vector<DebugVertex> m_Vertices;

  VkPipeline m_Pipeline = VK_NULL_HANDLE;
  VkPipelineLayout m_Layout = VK_NULL_HANDLE;
  VkDescriptorSetLayout m_DescriptorLayout = VK_NULL_HANDLE;
  VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
  struct FrameResources {
    VulkanBuffer vertices;
    VulkanBuffer uniform;
    VkDescriptorSet descriptor = VK_NULL_HANDLE;
  };
  std::array<FrameResources, MAX_FRAMES_IN_FLIGHT> m_Frames{};
  VkDeviceSize m_VertexBufferSize = 0;

  bool CreatePipeline(VkDevice device, VkRenderPass renderPass);
  bool CreateBuffers(VkDevice device, VkPhysicalDevice physicalDevice,
                     uint32_t maxVertices);
  bool CreateDescriptors(VkDevice device, VkPhysicalDevice physicalDevice);

};

} // namespace Zoldrix::Renderer
