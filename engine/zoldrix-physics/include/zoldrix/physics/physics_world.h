#pragma once

/**
 * Zoldrix Physics — PhysicsWorld
 *
 * Wrapper simplificado de Jolt Physics.
 * Maneja la simulación, creación de bodies, y consulta de transforms.
 */

#include <cstdint>
#include <memory>
#include <vector>
#include <zoldrix/math/types.h>

// Forward declarations de Jolt
namespace JPH {
class PhysicsSystem;
class TempAllocatorImpl;
class JobSystemThreadPool;
class BodyInterface;
class Body;
} // namespace JPH

namespace Zoldrix::Physics {
using BodyID = uint32_t;
static constexpr BodyID INVALID_BODY = 0xFFFFFFFF;

struct BodyInfo {
  BodyID id;
  bool isStatic;
  Math::Vec3 halfExtent; // Para cajas
  float radius;          // Para esferas
};

class PhysicsWorld {
public:
  PhysicsWorld();
  ~PhysicsWorld();

  bool Init(Math::Vec3 gravity = Math::Vec3(0, -9.81f, 0));
  void Update(float deltaTime);
  void Shutdown();

  // ── Crear bodies ──
  BodyID AddFloor(float yPos = 0.0f, float friction = 0.5f);
  BodyID AddBox(Math::Vec3 position, Math::Vec3 halfExtent, float mass = 1.0f,
                float restitution = 0.3f, float friction = 0.5f);
  BodyID AddSphere(Math::Vec3 position, float radius, float mass = 1.0f,
                   float restitution = 0.5f, float friction = 0.5f);

  // ── Consultas ──
  Math::Mat4 GetTransform(BodyID id) const;
  Math::Vec3 GetPosition(BodyID id) const;
  Math::Vec3 GetVelocity(BodyID id) const;
  bool IsActive(BodyID id) const;

  // ── Acciones ──
  void SetVelocity(BodyID id, Math::Vec3 velocity);
  void AddForce(BodyID id, Math::Vec3 force);
  void AddImpulse(BodyID id, Math::Vec3 impulse);
  void RemoveBody(BodyID id);

  // ── Stats ──
  uint32_t GetBodyCount() const;
  uint32_t GetActiveCount() const;

private:
  struct Impl;
  std::unique_ptr<Impl> m_Impl;
};

} // namespace Zoldrix::Physics
