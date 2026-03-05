#pragma once

/**
 * Zoldrix Math — Transform
 *
 * Representa posición, rotación y escala de un objeto.
 * Genera la model matrix para enviar a la GPU.
 */

#include "types.h"

namespace Zoldrix::Math {
struct Transform {
  Vec3 position = ZERO;
  Quat rotation = Quat(1.0f, 0.0f, 0.0f, 0.0f); // identity
  Vec3 scale = ONE;

  /**
   * Genera la model matrix (Translation * Rotation * Scale)
   */
  Mat4 GetModelMatrix() const {
    Mat4 model = Mat4(1.0f);
    model = glm::translate(model, position);
    model *= glm::toMat4(rotation);
    model = glm::scale(model, scale);
    return model;
  }

  /**
   * Devuelve el vector forward local (eje -Z rotado)
   */
  Vec3 GetForward() const { return glm::normalize(rotation * FORWARD); }

  /**
   * Devuelve el vector right local (eje +X rotado)
   */
  Vec3 GetRight() const { return glm::normalize(rotation * RIGHT); }

  /**
   * Devuelve el vector up local (eje +Y rotado)
   */
  Vec3 GetUp() const { return glm::normalize(rotation * UP); }
};

} // namespace Zoldrix::Math
