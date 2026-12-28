#pragma once

/**
 * Zoldrix Renderer — Mesh
 *
 * Almacena vértices e índices en buffers GPU.
 * Incluye generadores de primitivas (cubo, plano).
 */

#include "vertex.h"
#include "vk_buffer.h"
#include <vector>

namespace Zoldrix::Renderer {
class Mesh {
public:
  Mesh() = default;
  ~Mesh() = default;

  bool Init(VkDevice device, VkPhysicalDevice physicalDevice,
            VkCommandPool commandPool, VkQueue graphicsQueue,
            const std::vector<Vertex> &vertices,
            const std::vector<uint32_t> &indices);
  void Shutdown(VkDevice device);

  void Bind(VkCommandBuffer cmd) const;
  void Draw(VkCommandBuffer cmd) const;

  void SetNodeTransform(const Math::Mat4 &transform) { m_NodeTransform = transform; }
  const Math::Mat4 &GetNodeTransform() const { return m_NodeTransform; }

  uint32_t GetIndexCount() const { return m_IndexCount; }

  // ── Primitivas ──
  static Mesh CreateCube(VkDevice device, VkPhysicalDevice physicalDevice,
                         VkCommandPool commandPool, VkQueue graphicsQueue);
  static Mesh CreatePlane(VkDevice device, VkPhysicalDevice physicalDevice,
                          VkCommandPool commandPool, VkQueue graphicsQueue);
  static Mesh CreateSphere(VkDevice device, VkPhysicalDevice physicalDevice,
                           VkCommandPool commandPool, VkQueue graphicsQueue,
                           int segments = 16, int rings = 12);

private:
  VulkanBuffer m_VertexBuffer;
  VulkanBuffer m_IndexBuffer;
  uint32_t m_IndexCount = 0;
  Math::Mat4 m_NodeTransform{1.0f};
};

} // namespace Zoldrix::Renderer
