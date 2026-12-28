#pragma once

/**
 * Zoldrix Assets — Model Loader
 *
 * Carga modelos 3D (FBX, OBJ, glTF) usando Assimp.
 * Convierte a Mesh del renderer.
 */

#include <string>
#include <vector>
#include <zoldrix/renderer/mesh.h>

namespace Zoldrix::Assets {
struct ModelData {
  std::vector<Zoldrix::Renderer::Vertex> vertices;
  std::vector<uint32_t> indices;
  std::string name;
  Math::Mat4 nodeTransform{1.0f};
};

class ModelLoader {
public:
  /**
   * Carga un modelo desde archivo.
   * Retorna una lista de sub-meshes (un modelo puede tener varios).
   */
  static std::vector<ModelData> Load(const std::string &filepath);

  /**
   * Carga y crea Meshes directamente en GPU.
   */
  static std::vector<Zoldrix::Renderer::Mesh>
  LoadToGPU(const std::string &filepath, VkDevice device,
            VkPhysicalDevice physicalDevice, VkCommandPool commandPool,
            VkQueue graphicsQueue);
};

} // namespace Zoldrix::Assets
