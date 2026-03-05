#pragma once

/**
 * Zoldrix Math — Utilidades
 *
 * Funciones matemáticas comunes y constantes.
 */

#include "types.h"
#include <algorithm>
#include <cmath>

namespace Zoldrix::Math {
// ── Constantes ──
constexpr float PI = 3.14159265358979323846f;
constexpr float TWO_PI = PI * 2.0f;
constexpr float HALF_PI = PI * 0.5f;
constexpr float EPSILON = 1e-6f;

// ── Conversiones ──
inline float Radians(float degrees) { return glm::radians(degrees); }
inline float Degrees(float radians) { return glm::degrees(radians); }

// ── Interpolación ──
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }

inline Vec3 Lerp(const Vec3 &a, const Vec3 &b, float t) {
  return glm::mix(a, b, t);
}

inline Quat Slerp(const Quat &a, const Quat &b, float t) {
  return glm::slerp(a, b, t);
}

// ── Clamp ──
inline float Clamp(float value, float min, float max) {
  return std::clamp(value, min, max);
}

inline float Clamp01(float value) { return Clamp(value, 0.0f, 1.0f); }

// ── Distancia ──
inline float Distance(const Vec3 &a, const Vec3 &b) {
  return glm::distance(a, b);
}

inline float DistanceSq(const Vec3 &a, const Vec3 &b) {
  Vec3 diff = a - b;
  return glm::dot(diff, diff);
}

// ── Ángulos ──
/**
 * Ángulo entre dos vectores en radianes [0, PI]
 */
inline float AngleBetween(const Vec3 &a, const Vec3 &b) {
  float dot = glm::dot(glm::normalize(a), glm::normalize(b));
  return std::acos(Clamp(dot, -1.0f, 1.0f));
}

// ── Normalización segura ──
inline Vec3 SafeNormalize(const Vec3 &v, const Vec3 &fallback = FORWARD) {
  float lenSq = glm::dot(v, v);
  if (lenSq < EPSILON * EPSILON)
    return fallback;
  return v / std::sqrt(lenSq);
}

} // namespace Zoldrix::Math
