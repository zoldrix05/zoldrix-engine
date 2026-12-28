#include <cmath>
#include <iostream>
#include <stdexcept>
#include <zoldrix/assets/model_loader.h>
#include <zoldrix/math/math.h>
using namespace Zoldrix;
int main(int argc, char **argv) {
  try {
    if (argc != 2) return 1;
    auto meshes = Assets::ModelLoader::Load(argv[1]);
    if (meshes.size() != 2) throw std::runtime_error("expected two mesh instances");
    auto parent = glm::translate(Math::Mat4(1), Math::Vec3(10, 2, -3)) *
                  glm::rotate(Math::Mat4(1), Math::Radians(90), Math::Vec3(0, 0, 1)) *
                  glm::scale(Math::Mat4(1), Math::Vec3(2, 3, 4));
    Math::Mat4 expected[] = {
      parent * glm::translate(Math::Mat4(1), Math::Vec3(1, 2, 3)) *
               glm::scale(Math::Mat4(1), Math::Vec3(.5f, 2, 1)),
      parent * glm::translate(Math::Mat4(1), Math::Vec3(-2, 0, 0))
    };
    for (int i = 0; i < 2; ++i) {
      if (meshes[i].vertices.size() != 3 || meshes[i].indices.size() != 3)
        throw std::runtime_error("mesh geometry changed");
      for (int col = 0; col < 4; ++col)
        if (glm::length(meshes[i].nodeTransform[col] - expected[i][col]) > 1e-4f)
          throw std::runtime_error("nested translation/rotation/scale lost");
    }
    const auto origin = meshes[0].nodeTransform * Math::Vec4(0, 0, 0, 1);
    if (glm::distance(Math::Vec3(origin), Math::Vec3(4, 4, 9)) > 1e-4f)
      throw std::runtime_error("row/column conversion is incorrect");
    if (!Assets::ModelLoader::Load("/nonexistent/model.gltf").empty())
      throw std::runtime_error("missing asset should fail");
    std::cout << "Model hierarchy regression passed\n";
  } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
