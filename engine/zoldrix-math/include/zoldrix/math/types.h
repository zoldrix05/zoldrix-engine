#pragma once

/**
 * Zoldrix Math — Tipos base
 *
 * Type aliases sobre GLM para uso consistente en todo el engine.
 */

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

namespace Zoldrix::Math {
// ── Vectores ──
using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;

using IVec2 = glm::ivec2;
using IVec3 = glm::ivec3;
using IVec4 = glm::ivec4;

using UVec2 = glm::uvec2;
using UVec3 = glm::uvec3;

// ── Matrices ──
using Mat3 = glm::mat3;
using Mat4 = glm::mat4;

// ── Quaternion ──
using Quat = glm::quat;

// ── Constantes de dirección ──
constexpr Vec3 UP = Vec3(0.0f, 1.0f, 0.0f);
constexpr Vec3 DOWN = Vec3(0.0f, -1.0f, 0.0f);
constexpr Vec3 RIGHT = Vec3(1.0f, 0.0f, 0.0f);
constexpr Vec3 LEFT = Vec3(-1.0f, 0.0f, 0.0f);
constexpr Vec3 FORWARD = Vec3(0.0f, 0.0f, -1.0f);
constexpr Vec3 BACKWARD = Vec3(0.0f, 0.0f, 1.0f);
constexpr Vec3 ZERO = Vec3(0.0f);
constexpr Vec3 ONE = Vec3(1.0f);

} // namespace Zoldrix::Math
