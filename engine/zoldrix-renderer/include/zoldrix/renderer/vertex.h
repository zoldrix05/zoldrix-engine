#pragma once

/**
 * Zoldrix Renderer — Vertex
 *
 * Define el formato de vértice y cómo Vulkan lo interpreta.
 */

#include <array>
#include <vulkan/vulkan.h>
#include <zoldrix/math/types.h>

namespace Zoldrix::Renderer {
struct Vertex {
  Math::Vec3 position;
  Math::Vec3 color;
  Math::Vec3 normal;
  Math::Vec2 texCoord;

  static VkVertexInputBindingDescription GetBindingDescription() {
    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    return binding;
  }

  static std::array<VkVertexInputAttributeDescription, 4>
  GetAttributeDescriptions() {
    std::array<VkVertexInputAttributeDescription, 4> attrs{};

    // Position (location = 0)
    attrs[0].binding = 0;
    attrs[0].location = 0;
    attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset = offsetof(Vertex, position);

    // Color (location = 1)
    attrs[1].binding = 0;
    attrs[1].location = 1;
    attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset = offsetof(Vertex, color);

    // Normal (location = 2)
    attrs[2].binding = 0;
    attrs[2].location = 2;
    attrs[2].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[2].offset = offsetof(Vertex, normal);

    // TexCoord (location = 3)
    attrs[3].binding = 0;
    attrs[3].location = 3;
    attrs[3].format = VK_FORMAT_R32G32_SFLOAT;
    attrs[3].offset = offsetof(Vertex, texCoord);

    return attrs;
  }
};

} // namespace Zoldrix::Renderer
