#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <iostream>
#include <zoldrix/assets/model_loader.h>
#include <zoldrix/renderer/vertex.h>

namespace Zoldrix::Assets {
static void ProcessMesh(aiMesh *mesh, ModelData &outData) {
  outData.name = mesh->mName.C_Str();

  // ── Vértices ──
  for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
    Renderer::Vertex vertex{};

    vertex.position = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                       mesh->mVertices[i].z};

    if (mesh->HasNormals())
      vertex.normal = {mesh->mNormals[i].x, mesh->mNormals[i].y,
                       mesh->mNormals[i].z};

    if (mesh->mTextureCoords[0])
      vertex.texCoord = {mesh->mTextureCoords[0][i].x,
                         mesh->mTextureCoords[0][i].y};

    if (mesh->HasVertexColors(0)) {
      vertex.color = {mesh->mColors[0][i].r, mesh->mColors[0][i].g,
                      mesh->mColors[0][i].b};
    } else {
      vertex.color = {0.8f, 0.8f, 0.8f}; // Gris por defecto
    }

    outData.vertices.push_back(vertex);
  }

  // ── Índices ──
  for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
    aiFace &face = mesh->mFaces[i];
    for (unsigned int j = 0; j < face.mNumIndices; j++)
      outData.indices.push_back(face.mIndices[j]);
  }
}

static Math::Mat4 ToMatrix(const aiMatrix4x4 &m) {
  // Assimp indexes rows; GLM indexes columns.
  Math::Mat4 result;
  for (int row = 0; row < 4; ++row)
    for (int col = 0; col < 4; ++col)
      result[col][row] = m[row][col];
  return result;
}

static void ProcessNode(aiNode *node, const aiScene *scene,
                        const Math::Mat4 &parentTransform,
                        std::vector<ModelData> &meshes) {
  const Math::Mat4 transform = parentTransform * ToMatrix(node->mTransformation);
  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
    meshes.emplace_back();
    ProcessMesh(mesh, meshes.back());
    meshes.back().nodeTransform = transform;
  }
  for (unsigned int i = 0; i < node->mNumChildren; i++)
    ProcessNode(node->mChildren[i], scene, transform, meshes);
}

std::vector<ModelData> ModelLoader::Load(const std::string &filepath) {
  Assimp::Importer importer;

  const aiScene *scene = importer.ReadFile(
      filepath, aiProcess_Triangulate | aiProcess_FlipUVs |
                    aiProcess_GenNormals | aiProcess_JoinIdenticalVertices |
                    aiProcess_OptimizeMeshes);

  if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
      !scene->mRootNode) {
    std::cerr << "[ModelLoader] Error: " << importer.GetErrorString() << "\n";
    return {};
  }

  std::vector<ModelData> meshes;
  ProcessNode(scene->mRootNode, scene, Math::Mat4(1.0f), meshes);

  uint32_t totalVerts = 0, totalIdx = 0;
  for (auto &m : meshes) {
    totalVerts += static_cast<uint32_t>(m.vertices.size());
    totalIdx += static_cast<uint32_t>(m.indices.size());
  }

  std::cout << "[ModelLoader] Cargado: " << filepath << " (" << meshes.size()
            << " meshes, " << totalVerts << " vertices, " << totalIdx
            << " indices)\n";

  return meshes;
}

std::vector<Renderer::Mesh>
ModelLoader::LoadToGPU(const std::string &filepath, VkDevice device,
                       VkPhysicalDevice physicalDevice,
                       VkCommandPool commandPool, VkQueue graphicsQueue) {
  auto modelData = Load(filepath);
  std::vector<Renderer::Mesh> meshes;

  for (auto &data : modelData) {
    if (data.vertices.empty() || data.indices.empty())
      continue;

    Renderer::Mesh mesh;
    mesh.Init(device, physicalDevice, commandPool, graphicsQueue, data.vertices,
              data.indices);
    mesh.SetNodeTransform(data.nodeTransform);
    meshes.push_back(std::move(mesh));
  }

  return meshes;
}

} // namespace Zoldrix::Assets
