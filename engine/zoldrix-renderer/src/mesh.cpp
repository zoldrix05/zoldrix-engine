#include <cmath>
#include <iostream>
#include <zoldrix/math/math.h>
#include <zoldrix/renderer/mesh.h>

namespace Zoldrix::Renderer {
bool Mesh::Init(VkDevice device, VkPhysicalDevice physicalDevice,
                VkCommandPool commandPool, VkQueue graphicsQueue,
                const std::vector<Vertex> &vertices,
                const std::vector<uint32_t> &indices) {
  m_IndexCount = static_cast<uint32_t>(indices.size());
  VkDeviceSize vertexSize = sizeof(Vertex) * vertices.size();
  VkDeviceSize indexSize = sizeof(uint32_t) * indices.size();

  // ── Staging buffer para vértices ──
  VulkanBuffer stagingVert;
  stagingVert.Init(device, physicalDevice, vertexSize,
                   VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                       VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  stagingVert.Upload(device, vertices.data(), vertexSize);

  m_VertexBuffer.Init(device, physicalDevice, vertexSize,
                      VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  VulkanBuffer::CopyBuffer(device, commandPool, graphicsQueue,
                           stagingVert.GetHandle(), m_VertexBuffer.GetHandle(),
                           vertexSize);
  stagingVert.Shutdown(device);

  // ── Staging buffer para índices ──
  VulkanBuffer stagingIdx;
  stagingIdx.Init(device, physicalDevice, indexSize,
                  VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  stagingIdx.Upload(device, indices.data(), indexSize);

  m_IndexBuffer.Init(device, physicalDevice, indexSize,
                     VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                         VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  VulkanBuffer::CopyBuffer(device, commandPool, graphicsQueue,
                           stagingIdx.GetHandle(), m_IndexBuffer.GetHandle(),
                           indexSize);
  stagingIdx.Shutdown(device);

  return true;
}

void Mesh::Shutdown(VkDevice device) {
  m_VertexBuffer.Shutdown(device);
  m_IndexBuffer.Shutdown(device);
}

void Mesh::Bind(VkCommandBuffer cmd) const {
  VkBuffer buffers[] = {m_VertexBuffer.GetHandle()};
  VkDeviceSize offsets[] = {0};
  vkCmdBindVertexBuffers(cmd, 0, 1, buffers, offsets);
  vkCmdBindIndexBuffer(cmd, m_IndexBuffer.GetHandle(), 0, VK_INDEX_TYPE_UINT32);
}

void Mesh::Draw(VkCommandBuffer cmd) const {
  vkCmdDrawIndexed(cmd, m_IndexCount, 1, 0, 0, 0);
}

// ══════════════════════════════════════
//  Primitivas
// ══════════════════════════════════════

Mesh Mesh::CreateCube(VkDevice device, VkPhysicalDevice physicalDevice,
                      VkCommandPool commandPool, VkQueue graphicsQueue) {
  using namespace Math;

  // 24 vértices (4 por cara para normales correctas)
  std::vector<Vertex> vertices = {
      // Front (Z+)
      {{-0.5f, -0.5f, 0.5f}, {1, 0, 0}, {0, 0, 1}, {0, 0}},
      {{0.5f, -0.5f, 0.5f}, {0, 1, 0}, {0, 0, 1}, {1, 0}},
      {{0.5f, 0.5f, 0.5f}, {0, 0, 1}, {0, 0, 1}, {1, 1}},
      {{-0.5f, 0.5f, 0.5f}, {1, 1, 0}, {0, 0, 1}, {0, 1}},

      // Back (Z-)
      {{0.5f, -0.5f, -0.5f}, {1, 0, 1}, {0, 0, -1}, {0, 0}},
      {{-0.5f, -0.5f, -0.5f}, {0, 1, 1}, {0, 0, -1}, {1, 0}},
      {{-0.5f, 0.5f, -0.5f}, {1, 1, 1}, {0, 0, -1}, {1, 1}},
      {{0.5f, 0.5f, -0.5f}, {0.5f, 0, 0}, {0, 0, -1}, {0, 1}},

      // Top (Y+)
      {{-0.5f, 0.5f, 0.5f}, {1, 0.5f, 0}, {0, 1, 0}, {0, 0}},
      {{0.5f, 0.5f, 0.5f}, {0, 0.5f, 1}, {0, 1, 0}, {1, 0}},
      {{0.5f, 0.5f, -0.5f}, {0.5f, 1, 0}, {0, 1, 0}, {1, 1}},
      {{-0.5f, 0.5f, -0.5f}, {0, 1, 0.5f}, {0, 1, 0}, {0, 1}},

      // Bottom (Y-)
      {{-0.5f, -0.5f, -0.5f}, {1, 0, 0.5f}, {0, -1, 0}, {0, 0}},
      {{0.5f, -0.5f, -0.5f}, {0.5f, 0, 1}, {0, -1, 0}, {1, 0}},
      {{0.5f, -0.5f, 0.5f}, {0, 0.5f, 0}, {0, -1, 0}, {1, 1}},
      {{-0.5f, -0.5f, 0.5f}, {1, 1, 0.5f}, {0, -1, 0}, {0, 1}},

      // Right (X+)
      {{0.5f, -0.5f, 0.5f}, {0.5f, 1, 1}, {1, 0, 0}, {0, 0}},
      {{0.5f, -0.5f, -0.5f}, {1, 0.5f, 1}, {1, 0, 0}, {1, 0}},
      {{0.5f, 0.5f, -0.5f}, {1, 1, 0.5f}, {1, 0, 0}, {1, 1}},
      {{0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 1}, {1, 0, 0}, {0, 1}},

      // Left (X-)
      {{-0.5f, -0.5f, -0.5f}, {1, 0.5f, 0.5f}, {-1, 0, 0}, {0, 0}},
      {{-0.5f, -0.5f, 0.5f}, {0.5f, 1, 0.5f}, {-1, 0, 0}, {1, 0}},
      {{-0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {-1, 0, 0}, {1, 1}},
      {{-0.5f, 0.5f, -0.5f}, {1, 1, 1}, {-1, 0, 0}, {0, 1}},
  };

  std::vector<uint32_t> indices = {
      0,  1,  2,  2,  3,  0,  // Front
      4,  5,  6,  6,  7,  4,  // Back
      8,  9,  10, 10, 11, 8,  // Top
      12, 13, 14, 14, 15, 12, // Bottom
      16, 17, 18, 18, 19, 16, // Right
      20, 21, 22, 22, 23, 20  // Left
  };

  Mesh mesh;
  mesh.Init(device, physicalDevice, commandPool, graphicsQueue, vertices,
            indices);
  return mesh;
}

Mesh Mesh::CreatePlane(VkDevice device, VkPhysicalDevice physicalDevice,
                       VkCommandPool commandPool, VkQueue graphicsQueue) {
  using namespace Math;

  std::vector<Vertex> vertices = {
      {{-5.0f, 0.0f, -5.0f}, {0.3f, 0.3f, 0.3f}, {0, 1, 0}, {0, 0}},
      {{5.0f, 0.0f, -5.0f}, {0.4f, 0.4f, 0.4f}, {0, 1, 0}, {1, 0}},
      {{5.0f, 0.0f, 5.0f}, {0.5f, 0.5f, 0.5f}, {0, 1, 0}, {1, 1}},
      {{-5.0f, 0.0f, 5.0f}, {0.6f, 0.6f, 0.6f}, {0, 1, 0}, {0, 1}},
  };

  std::vector<uint32_t> indices = {0, 1, 2, 2, 3, 0};

  Mesh mesh;
  mesh.Init(device, physicalDevice, commandPool, graphicsQueue, vertices,
            indices);
  return mesh;
}

Mesh Mesh::CreateSphere(VkDevice device, VkPhysicalDevice physicalDevice,
                        VkCommandPool commandPool, VkQueue graphicsQueue,
                        int segments, int rings) {
  using namespace Math;

  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;

  // Generar vértices de la esfera UV
  for (int r = 0; r <= rings; r++) {
    float phi = PI * static_cast<float>(r) / static_cast<float>(rings);
    float sinPh = std::sin(phi);
    float cosPh = std::cos(phi);

    for (int s = 0; s <= segments; s++) {
      float theta =
          TWO_PI * static_cast<float>(s) / static_cast<float>(segments);
      float sinTh = std::sin(theta);
      float cosTh = std::cos(theta);

      Vec3 normal(sinPh * cosTh, cosPh, sinPh * sinTh);
      Vec3 pos = normal * 0.5f; // Radio 0.5 (escala 1.0 = diámetro 1)

      // Color basado en normal para variedad visual
      Vec3 color = glm::abs(normal) * 0.6f + Vec3(0.3f);

      Vec2 uv(static_cast<float>(s) / segments, static_cast<float>(r) / rings);

      vertices.push_back({pos, color, normal, uv});
    }
  }

  // Generar índices
  for (int r = 0; r < rings; r++) {
    for (int s = 0; s < segments; s++) {
      uint32_t a = r * (segments + 1) + s;
      uint32_t b = a + segments + 1;

      indices.push_back(a);
      indices.push_back(b);
      indices.push_back(a + 1);

      indices.push_back(a + 1);
      indices.push_back(b);
      indices.push_back(b + 1);
    }
  }

  Mesh mesh;
  mesh.Init(device, physicalDevice, commandPool, graphicsQueue, vertices,
            indices);
  return mesh;
}

} // namespace Zoldrix::Renderer
