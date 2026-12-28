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

struct CharacterSettings {
  // Normal dry-ground Java-style movement; 20 Hz rules with 60 Hz collision substeps.
  bool minecraftMovement = false;
  float sprintMultiplier = 1.3f;
  // Additional ground braking in m/s²; zero preserves the reference inertia.
  float groundBraking = 0.0f;
  float jumpHeight = 1.0f;
  float gravityScale = 1.4f;
  float fallGravityMultiplier = 1.7f;
  float mass = 30.0f;
  float maxPushForce = 220.0f;
  float acceleration = 24.0f;
  float braking = 30.0f;
};

class PhysicsWorld {
public:
  PhysicsWorld();
  ~PhysicsWorld();

  bool Init(Math::Vec3 gravity = Math::Vec3(0, -9.81f, 0));
  // Fixed 60 Hz simulation; at most four ticks per rendered frame.
  void Update(float deltaTime);
  // Call when resuming after an explicit pause.
  void ResetSimulationClock();
  void Shutdown();

  // ── Crear bodies ──
  BodyID AddFloor(float yPos = 0.0f, float friction = 0.5f);
  BodyID AddBox(Math::Vec3 position, Math::Vec3 halfExtent, float mass = 1.0f,
                float restitution = 0.3f, float friction = 0.5f,
                float linearDamping = 0.05f, float angularDamping = 0.05f);
  BodyID AddSphere(Math::Vec3 position, float radius, float mass = 1.0f,
                   float restitution = 0.5f, float friction = 0.5f);

  // Static level geometry; rotation is a unit quaternion.
  BodyID AddStaticBox(Math::Vec3 position, Math::Vec3 halfExtent,
                      Math::Quat rotation = Math::Quat(1, 0, 0, 0), float friction = 0.6f);

  // One virtual capsule character per world. Position is at the feet.
  bool CreateCharacter(Math::Vec3 feetPosition, const CharacterSettings &settings = {});
  void SetCharacterInput(Math::Vec3 horizontalVelocity, bool jump, bool sprint = false);
  Math::Vec3 GetCharacterPosition() const;
  // Presentation poses interpolate the previous and current fixed ticks.
  Math::Vec3 GetRenderCharacterPosition() const;
  Math::Mat4 GetRenderTransform(BodyID id) const;
  bool IsCharacterGrounded() const;
  void TeleportCharacter(Math::Vec3 feetPosition);
  // Returns a fraction [0,1] of a segment, or 1 when unobstructed.
  float CastRayFraction(Math::Vec3 start, Math::Vec3 displacement) const;

  float CastSphereFraction(Math::Vec3 start, Math::Vec3 displacement, float radius,
                           bool includeDynamicBodies = true) const;

  // ── Consultas ──
  Math::Mat4 GetTransform(BodyID id) const;
  Math::Vec3 GetPosition(BodyID id) const;
  Math::Vec3 GetVelocity(BodyID id) const;
  bool IsActive(BodyID id) const;

  // ── Acciones ──
  void SetVelocity(BodyID id, Math::Vec3 velocity);
  // One optional dynamic-body hold controller, evaluated at the fixed 60 Hz step.
  // Uses bounded velocity and ordinary collision response, never teleports bodies.
  void SetBodyPositionTarget(BodyID id, Math::Vec3 target, bool ignoreCharacter = false);
  void ClearBodyPositionTarget();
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
