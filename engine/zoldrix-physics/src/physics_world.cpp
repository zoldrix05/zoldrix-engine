/**
 * PhysicsWorld — Implementación con Jolt Physics
 */

// Jolt.h DEBE ser el primer include de Jolt (platform detection)
#include <Jolt/Jolt.h>

// Ahora los demás headers de Jolt
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <iostream>
#include <unordered_map>
#include <zoldrix/physics/physics_world.h>

// ══════════════════════════════════════
//  Jolt Callbacks y Layers
// ══════════════════════════════════════

namespace Layers {
static constexpr JPH::ObjectLayer NON_MOVING = 0;
static constexpr JPH::ObjectLayer MOVING = 1;
static constexpr int NUM_LAYERS = 2;
} // namespace Layers

namespace BroadPhaseLayers {
static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
static constexpr JPH::BroadPhaseLayer MOVING(1);
static constexpr uint32_t NUM_LAYERS = 2;
} // namespace BroadPhaseLayers

// Mapea ObjectLayer → BroadPhaseLayer
class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
  BPLayerInterfaceImpl() {
    m_ObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
    m_ObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
  }

  uint32_t GetNumBroadPhaseLayers() const override {
    return BroadPhaseLayers::NUM_LAYERS;
  }

  JPH::BroadPhaseLayer
  GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override {
    return m_ObjectToBroadPhase[inLayer];
  }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
  const char *GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const override {
    return layer == BroadPhaseLayers::NON_MOVING ? "NON_MOVING" : "MOVING";
  }
#endif

private:
  JPH::BroadPhaseLayer m_ObjectToBroadPhase[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseLayerFilterImpl
    : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
  bool ShouldCollide(JPH::ObjectLayer inLayer1,
                     JPH::BroadPhaseLayer inLayer2) const override {
    switch (inLayer1) {
    case Layers::NON_MOVING:
      return inLayer2 == BroadPhaseLayers::MOVING;
    case Layers::MOVING:
      return true;
    default:
      return false;
    }
  }
};

class ObjectLayerPairFilterImpl : public JPH::ObjectLayerPairFilter {
public:
  bool ShouldCollide(JPH::ObjectLayer inObject1,
                     JPH::ObjectLayer inObject2) const override {
    switch (inObject1) {
    case Layers::NON_MOVING:
      return inObject2 == Layers::MOVING;
    case Layers::MOVING:
      return true;
    default:
      return false;
    }
  }
};

// Jolt trace callback
static void TraceImpl(const char *inFMT, ...) {
  va_list list;
  va_start(list, inFMT);
  char buffer[1024];
  vsnprintf(buffer, sizeof(buffer), inFMT, list);
  va_end(list);
  std::cout << "[Jolt] " << buffer << std::endl;
}

// ══════════════════════════════════════
//  PhysicsWorld Implementation
// ══════════════════════════════════════

namespace Zoldrix::Physics {
struct PhysicsWorld::Impl {
  std::unique_ptr<JPH::TempAllocatorImpl> tempAllocator;
  std::unique_ptr<JPH::JobSystemThreadPool> jobSystem;
  std::unique_ptr<JPH::PhysicsSystem> physicsSystem;

  BPLayerInterfaceImpl bpLayerInterface;
  ObjectVsBroadPhaseLayerFilterImpl objectVsBroadPhase;
  ObjectLayerPairFilterImpl objectPairFilter;

  std::unordered_map<uint32_t, JPH::BodyID> bodyMap; // Our ID → Jolt BodyID
  uint32_t nextID = 0;
  double accumulatedTime = 0.0;
  JPH::Ref<JPH::CharacterVirtual> character;
  Math::Vec3 desiredVelocity{0};
  Math::Vec3 previousCharacterPosition{0};
  std::unordered_map<uint32_t, Math::Mat4> previousTransforms;
  CharacterSettings characterSettings;
  bool jumpRequested = false;
  BodyID controlledBody = INVALID_BODY;
  Math::Vec3 bodyTarget{0};
  bool controlledBodyIgnoresCharacter = false;
  bool sprint = false;
  int movementSubstep = 0;
  float movementDrag = .546f;
  int jumpCooldown = 0;
};

PhysicsWorld::PhysicsWorld() = default;

PhysicsWorld::~PhysicsWorld() {
  if (m_Impl)
    Shutdown();
}

bool PhysicsWorld::Init(Math::Vec3 gravity) {
  // Registrar tipos de Jolt (solo una vez)
  static bool joltRegistered = false;
  if (!joltRegistered) {
    JPH::RegisterDefaultAllocator();
    JPH::Trace = TraceImpl;
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();
    joltRegistered = true;
  }

  m_Impl = std::make_unique<Impl>();

  m_Impl->tempAllocator =
      std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024); // 10 MB
  m_Impl->jobSystem = std::make_unique<JPH::JobSystemThreadPool>(
      JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, 1); // 1 thread

  const uint32_t maxBodies = 1024;
  const uint32_t numBodyMutexes = 0; // Default
  const uint32_t maxBodyPairs = 1024;
  const uint32_t maxContacts = 1024;

  m_Impl->physicsSystem = std::make_unique<JPH::PhysicsSystem>();
  m_Impl->physicsSystem->Init(maxBodies, numBodyMutexes, maxBodyPairs,
                              maxContacts, m_Impl->bpLayerInterface,
                              m_Impl->objectVsBroadPhase,
                              m_Impl->objectPairFilter);

  m_Impl->physicsSystem->SetGravity(JPH::Vec3(gravity.x, gravity.y, gravity.z));

  std::cout << "[PhysicsWorld] Inicializado (gravity: " << gravity.y << ")\n";
  return true;
}

void PhysicsWorld::Update(float deltaTime) {
  if (!m_Impl || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
    return;

  constexpr double fixedStep = 1.0 / 60.0;
  constexpr int maxSteps = 4;
  m_Impl->accumulatedTime += std::min(static_cast<double>(deltaTime), 0.25);
  int steps = 0;
  while (m_Impl->accumulatedTime + 1e-8 >= fixedStep && steps < maxSteps) {
    for (const auto &[id, body] : m_Impl->bodyMap)
      m_Impl->previousTransforms[id] = GetTransform(id);
    m_Impl->previousCharacterPosition = GetCharacterPosition();
    if (m_Impl->character) {
      auto &character = *m_Impl->character;
      character.UpdateGroundVelocity();
      const bool grounded = character.GetGroundState() == JPH::CharacterBase::EGroundState::OnGround;
      float vertical = character.GetLinearVelocity().GetY();
      Math::Vec3 horizontal(character.GetLinearVelocity().GetX(), 0,
                            character.GetLinearVelocity().GetZ());
      if (m_Impl->characterSettings.minecraftMovement) {
        // Units are metres/second. One Java tick is three collision substeps.
        // Reference: prismarine-physics normal movement, with 1 block = 1 metre.
        if (m_Impl->jumpCooldown > 0) --m_Impl->jumpCooldown;
        if (grounded && vertical <= .1f) vertical = character.GetGroundVelocity().GetY();
        if (m_Impl->movementSubstep == 0) {
          const float sprintScale = m_Impl->sprint ? m_Impl->characterSettings.sprintMultiplier : 1.f;
          const float speed = 4.317181f * sprintScale;
          const auto input = m_Impl->desiredVelocity / speed;
          if (grounded && vertical <= .1f && m_Impl->jumpRequested && m_Impl->jumpCooldown == 0) {
            vertical = 8.4f;
            m_Impl->jumpCooldown = 30; // Held-space repeat interval: 0.5 seconds.
            if (m_Impl->sprint && glm::length(input) > .01f)
              horizontal += glm::normalize(input) * 4.0f;
          }
          const float acceleration = (grounded ? 1.96f : .392f) * sprintScale;
          horizontal += input * acceleration;
          m_Impl->movementDrag = grounded ? .546f : .91f;
          m_Impl->jumpRequested = false;
        }
        // Braking is evaluated at every collision substep, including key release
        // between 20 Hz movement ticks. Airborne momentum is left intact.
        if (grounded && vertical <= .1f && glm::length(m_Impl->desiredVelocity) < .01f) {
          const float speed = glm::length(horizontal);
          const float reduction = m_Impl->characterSettings.groundBraking * static_cast<float>(fixedStep);
          if (speed > 0) horizontal *= std::max(0.f, speed - reduction) / speed;
        }
      } else {
        const float gravity = m_Impl->physicsSystem->GetGravity().GetY() *
                              m_Impl->characterSettings.gravityScale;
        if (grounded && vertical <= 0.1f)
          vertical = m_Impl->jumpRequested ?
              std::sqrt(2.0f * std::abs(gravity) *
                        m_Impl->characterSettings.jumpHeight) : character.GetGroundVelocity().GetY();
        m_Impl->jumpRequested = false;
        const float fallScale = vertical < 0 ? m_Impl->characterSettings.fallGravityMultiplier : 1.0f;
        vertical += gravity * fallScale * static_cast<float>(fixedStep);
        const auto difference = m_Impl->desiredVelocity - horizontal;
        const float acceleration = glm::length(m_Impl->desiredVelocity) > 0.01f ?
            m_Impl->characterSettings.acceleration : m_Impl->characterSettings.braking;
        const float change = acceleration * static_cast<float>(fixedStep);
        horizontal += glm::length(difference) <= change ? difference : glm::normalize(difference) * change;
      }
      character.SetLinearVelocity(JPH::Vec3(horizontal.x, vertical, horizontal.z));
      JPH::CharacterVirtual::ExtendedUpdateSettings settings;
      settings.mWalkStairsStepUp = JPH::Vec3(0, 0.25f, 0);
      settings.mStickToFloorStepDown = JPH::Vec3(0, -0.3f, 0);
      JPH::BodyID ignoredBody;
      const auto controlled = m_Impl->bodyMap.find(m_Impl->controlledBody);
      if (m_Impl->controlledBodyIgnoresCharacter && controlled != m_Impl->bodyMap.end())
        ignoredBody = controlled->second;
      const JPH::IgnoreSingleBodyFilter carryFilter(ignoredBody);
      character.ExtendedUpdate(static_cast<float>(fixedStep), m_Impl->physicsSystem->GetGravity(),
          settings, m_Impl->physicsSystem->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
          m_Impl->physicsSystem->GetDefaultLayerFilter(Layers::MOVING), carryFilter, {},
          *m_Impl->tempAllocator);
      if (m_Impl->characterSettings.minecraftMovement && ++m_Impl->movementSubstep == 3) {
        m_Impl->movementSubstep = 0;
        const auto velocity = character.GetLinearVelocity();
        character.SetLinearVelocity(JPH::Vec3(velocity.GetX() * m_Impl->movementDrag,
            (velocity.GetY() - 1.6f) * .98f, velocity.GetZ() * m_Impl->movementDrag));
      }
    }
    if (m_Impl->controlledBody != INVALID_BODY) {
      auto it = m_Impl->bodyMap.find(m_Impl->controlledBody);
      if (it != m_Impl->bodyMap.end()) {
        auto &bodies = m_Impl->physicsSystem->GetBodyInterface();
        Math::Vec3 velocity = (m_Impl->bodyTarget - GetPosition(m_Impl->controlledBody)) * 12.f;
        const float speed = glm::length(velocity);
        if (speed > 8.f) velocity *= 8.f / speed;
        const auto gravity = m_Impl->physicsSystem->GetGravity();
        velocity -= Math::Vec3(gravity.GetX(), gravity.GetY(), gravity.GetZ()) * static_cast<float>(fixedStep);
        bodies.ActivateBody(it->second);
        SetVelocity(m_Impl->controlledBody, velocity);
        bodies.SetAngularVelocity(it->second, JPH::Vec3::sZero());
      }
    }
    m_Impl->physicsSystem->Update(static_cast<float>(fixedStep), 1,
                                  m_Impl->tempAllocator.get(),
                                  m_Impl->jobSystem.get());
    m_Impl->accumulatedTime =
        std::max(0.0, m_Impl->accumulatedTime - fixedStep);
    ++steps;
  }
  // Drop whole overdue ticks after a stall; retain only the fractional tick.
  if (m_Impl->accumulatedTime + 1e-8 >= fixedStep) {
    const double overdueTicks = std::floor((m_Impl->accumulatedTime + 1e-8) / fixedStep);
    m_Impl->accumulatedTime =
        std::max(0.0, m_Impl->accumulatedTime - overdueTicks * fixedStep);
  }
}

void PhysicsWorld::ResetSimulationClock() {
  if (m_Impl) {
    m_Impl->accumulatedTime = 0.0;
    m_Impl->previousCharacterPosition = GetCharacterPosition();
    for (const auto &[id, body] : m_Impl->bodyMap)
      m_Impl->previousTransforms[id] = GetTransform(id);
  }
}

void PhysicsWorld::Shutdown() {
  if (!m_Impl)
    return;

  m_Impl->character = nullptr;

  // Remover todos los bodies
  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  for (auto &[ourID, joltID] : m_Impl->bodyMap) {
    bi.RemoveBody(joltID);
    bi.DestroyBody(joltID);
  }
  m_Impl->bodyMap.clear();
  m_Impl.reset();

  std::cout << "[PhysicsWorld] Shutdown\n";
}

// ──────────────────────────────────
//  Body Creation
// ──────────────────────────────────

BodyID PhysicsWorld::AddFloor(float yPos, float friction) {
  auto &bi = m_Impl->physicsSystem->GetBodyInterface();

  JPH::BoxShapeSettings floorShape(JPH::Vec3(50.0f, 0.5f, 50.0f));
  floorShape.mDensity = 1000.0f;

  JPH::BodyCreationSettings settings(
      floorShape.Create().Get(),
      JPH::RVec3(0, yPos - 0.5f, 0), // Centrar en yPos
      JPH::Quat::sIdentity(), JPH::EMotionType::Static, Layers::NON_MOVING);

  settings.mFriction = friction;

  JPH::BodyID joltID =
      bi.CreateAndAddBody(settings, JPH::EActivation::DontActivate);

  uint32_t ourID = m_Impl->nextID++;
  m_Impl->bodyMap[ourID] = joltID;

  return ourID;
}

BodyID PhysicsWorld::AddBox(Math::Vec3 position, Math::Vec3 halfExtent,
                            float mass, float restitution, float friction,
                            float linearDamping, float angularDamping) {
  auto &bi = m_Impl->physicsSystem->GetBodyInterface();

  JPH::BoxShapeSettings boxShape(
      JPH::Vec3(halfExtent.x, halfExtent.y, halfExtent.z));

  JPH::BodyCreationSettings settings(
      boxShape.Create().Get(), JPH::RVec3(position.x, position.y, position.z),
      JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, Layers::MOVING);

  settings.mRestitution = restitution;
  settings.mFriction = friction;
  settings.mLinearDamping = std::clamp(linearDamping, 0.0f, 1.0f);
  settings.mAngularDamping = std::clamp(angularDamping, 0.0f, 1.0f);
  settings.mOverrideMassProperties =
      JPH::EOverrideMassProperties::CalculateInertia;
  settings.mMassPropertiesOverride.mMass = mass;

  JPH::BodyID joltID =
      bi.CreateAndAddBody(settings, JPH::EActivation::Activate);

  uint32_t ourID = m_Impl->nextID++;
  m_Impl->bodyMap[ourID] = joltID;

  return ourID;
}

BodyID PhysicsWorld::AddSphere(Math::Vec3 position, float radius, float mass,
                               float restitution, float friction) {
  auto &bi = m_Impl->physicsSystem->GetBodyInterface();

  JPH::SphereShapeSettings sphereShape(radius);

  JPH::BodyCreationSettings settings(
      sphereShape.Create().Get(),
      JPH::RVec3(position.x, position.y, position.z), JPH::Quat::sIdentity(),
      JPH::EMotionType::Dynamic, Layers::MOVING);

  settings.mRestitution = restitution;
  settings.mFriction = friction;
  settings.mOverrideMassProperties =
      JPH::EOverrideMassProperties::CalculateInertia;
  settings.mMassPropertiesOverride.mMass = mass;

  JPH::BodyID joltID =
      bi.CreateAndAddBody(settings, JPH::EActivation::Activate);

  uint32_t ourID = m_Impl->nextID++;
  m_Impl->bodyMap[ourID] = joltID;

  return ourID;
}

BodyID PhysicsWorld::AddStaticBox(Math::Vec3 position, Math::Vec3 halfExtent,
                                   Math::Quat rotation, float friction) {
  if (!m_Impl || glm::any(glm::lessThanEqual(halfExtent, Math::Vec3(0))))
    return INVALID_BODY;
  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  JPH::BodyCreationSettings settings(new JPH::BoxShape(JPH::Vec3(halfExtent.x, halfExtent.y, halfExtent.z)),
      JPH::RVec3(position.x, position.y, position.z),
      JPH::Quat(rotation.x, rotation.y, rotation.z, rotation.w),
      JPH::EMotionType::Static, Layers::NON_MOVING);
  settings.mFriction = std::clamp(friction, 0.0f, 1.0f);
  const auto id = bi.CreateAndAddBody(settings, JPH::EActivation::DontActivate);
  if (id.IsInvalid()) return INVALID_BODY;
  const auto key = m_Impl->nextID++;
  m_Impl->bodyMap[key] = id;
  return key;
}

bool PhysicsWorld::CreateCharacter(Math::Vec3 position, const CharacterSettings &config) {
  if (!m_Impl) return false;
  JPH::CharacterVirtualSettings settings;
  settings.mShape = JPH::RotatedTranslatedShapeSettings(JPH::Vec3(0, 0.75f, 0),
      JPH::Quat::sIdentity(), new JPH::CapsuleShape(0.45f, 0.3f)).Create().Get();
  settings.mMaxSlopeAngle = JPH::DegreesToRadians(45.0f);
  settings.mMaxStrength = std::max(0.0f, config.maxPushForce);
  settings.mMass = std::max(0.1f, config.mass);
  m_Impl->characterSettings = config;
  m_Impl->characterSettings.sprintMultiplier = std::max(1.f, config.sprintMultiplier);
  m_Impl->characterSettings.groundBraking = std::max(0.f, config.groundBraking);
  m_Impl->characterSettings.jumpHeight = std::max(0.0f, config.jumpHeight);
  m_Impl->characterSettings.gravityScale = std::max(0.01f, config.gravityScale);
  m_Impl->characterSettings.fallGravityMultiplier = std::max(1.0f, config.fallGravityMultiplier);
  m_Impl->previousCharacterPosition = position;
  settings.mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -0.3f);
  m_Impl->character = new JPH::CharacterVirtual(&settings,
      JPH::RVec3(position.x, position.y, position.z), JPH::Quat::sIdentity(), 0,
      m_Impl->physicsSystem.get());
  m_Impl->desiredVelocity = Math::Vec3(0);
  m_Impl->jumpRequested = false;
  m_Impl->movementSubstep = 0;
  m_Impl->jumpCooldown = 0;
  m_Impl->sprint = false;
  return true;
}

void PhysicsWorld::SetCharacterInput(Math::Vec3 velocity, bool jump, bool sprint) {
  if (!m_Impl) return;
  m_Impl->sprint = sprint;
  m_Impl->desiredVelocity = Math::Vec3(velocity.x, 0, velocity.z);
  m_Impl->jumpRequested = m_Impl->jumpRequested || jump;
}

Math::Vec3 PhysicsWorld::GetCharacterPosition() const {
  if (!m_Impl || !m_Impl->character) return Math::Vec3(0);
  const auto p = m_Impl->character->GetPosition();
  return Math::Vec3(p.GetX(), p.GetY(), p.GetZ());
}

Math::Vec3 PhysicsWorld::GetRenderCharacterPosition() const {
  if (!m_Impl || !m_Impl->character) return Math::Vec3(0);
  const float alpha = std::clamp(static_cast<float>(m_Impl->accumulatedTime * 60), 0.0f, 1.0f);
  return glm::mix(m_Impl->previousCharacterPosition, GetCharacterPosition(), alpha);
}

Math::Mat4 PhysicsWorld::GetRenderTransform(BodyID id) const {
  if (!m_Impl) return Math::Mat4(1);
  const Math::Mat4 current = GetTransform(id);
  const auto previous = m_Impl->previousTransforms.find(id);
  if (previous == m_Impl->previousTransforms.end()) return current;
  const float alpha = std::clamp(static_cast<float>(m_Impl->accumulatedTime * 60), 0.0f, 1.0f);
  const auto position = glm::mix(Math::Vec3(previous->second[3]), Math::Vec3(current[3]), alpha);
  const auto rotation = glm::slerp(glm::quat_cast(previous->second), glm::quat_cast(current), alpha);
  return glm::translate(Math::Mat4(1), position) * glm::mat4_cast(rotation);
}

bool PhysicsWorld::IsCharacterGrounded() const {
  return m_Impl && m_Impl->character &&
      m_Impl->character->GetGroundState() == JPH::CharacterBase::EGroundState::OnGround;
}

void PhysicsWorld::TeleportCharacter(Math::Vec3 position) {
  if (!m_Impl || !m_Impl->character) return;
  m_Impl->character->SetPosition(JPH::RVec3(position.x, position.y, position.z));
  m_Impl->character->SetLinearVelocity(JPH::Vec3::sZero());
  m_Impl->character->RefreshContacts(
      m_Impl->physicsSystem->GetDefaultBroadPhaseLayerFilter(Layers::MOVING),
      m_Impl->physicsSystem->GetDefaultLayerFilter(Layers::MOVING), {}, {}, *m_Impl->tempAllocator);
  m_Impl->jumpRequested = false;
  m_Impl->desiredVelocity = Math::Vec3(0);
  m_Impl->movementSubstep = 0;
  m_Impl->jumpCooldown = 0;
  ResetSimulationClock();
}

float PhysicsWorld::CastRayFraction(Math::Vec3 start, Math::Vec3 displacement) const {
  if (!m_Impl || glm::length(displacement) < 1e-5f) return 1.0f;
  JPH::RayCastResult hit;
  const JPH::RRayCast ray(JPH::RVec3(start.x, start.y, start.z),
                          JPH::Vec3(displacement.x, displacement.y, displacement.z));
  return m_Impl->physicsSystem->GetNarrowPhaseQuery().CastRay(ray, hit) ? hit.mFraction : 1.0f;
}

float PhysicsWorld::CastSphereFraction(Math::Vec3 start, Math::Vec3 displacement, float radius,
                                       bool includeDynamicBodies) const {
  if (!m_Impl || radius <= 0 || glm::length(displacement) < 1e-5f) return 1.0f;
  JPH::SphereShape sphere(radius);
  const JPH::RShapeCast cast(&sphere, JPH::Vec3::sReplicate(1),
      JPH::RMat44::sTranslation(JPH::RVec3(start.x, start.y, start.z)),
      JPH::Vec3(displacement.x, displacement.y, displacement.z));
  JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;
  if (includeDynamicBodies) {
    m_Impl->physicsSystem->GetNarrowPhaseQuery().CastShape(cast, {},
        JPH::RVec3(start.x, start.y, start.z), collector);
  } else {
    m_Impl->physicsSystem->GetNarrowPhaseQuery().CastShape(cast, {},
        JPH::RVec3(start.x, start.y, start.z), collector,
        JPH::SpecifiedBroadPhaseLayerFilter(BroadPhaseLayers::NON_MOVING));
  }
  return collector.HadHit() ? std::clamp(collector.mHit.mFraction, 0.0f, 1.0f) : 1.0f;
}

// ──────────────────────────────────
//  Queries
// ──────────────────────────────────

Math::Mat4 PhysicsWorld::GetTransform(BodyID id) const {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return Math::Mat4(1.0f);

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  JPH::RMat44 joltMat = bi.GetWorldTransform(it->second);

  // Convertir JPH::RMat44 → glm::mat4
  Math::Mat4 result;
  for (int col = 0; col < 4; col++) {
    JPH::Vec4 c = joltMat.GetColumn4(col);
    result[col] = Math::Vec4(c.GetX(), c.GetY(), c.GetZ(), c.GetW());
  }
  return result;
}

Math::Vec3 PhysicsWorld::GetPosition(BodyID id) const {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return Math::ZERO;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  JPH::RVec3 pos = bi.GetPosition(it->second);
  return Math::Vec3(pos.GetX(), pos.GetY(), pos.GetZ());
}

Math::Vec3 PhysicsWorld::GetVelocity(BodyID id) const {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return Math::ZERO;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  JPH::Vec3 vel = bi.GetLinearVelocity(it->second);
  return Math::Vec3(vel.GetX(), vel.GetY(), vel.GetZ());
}

bool PhysicsWorld::IsActive(BodyID id) const {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return false;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  return bi.IsActive(it->second);
}

// ──────────────────────────────────
//  Actions
// ──────────────────────────────────

void PhysicsWorld::SetVelocity(BodyID id, Math::Vec3 velocity) {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  bi.SetLinearVelocity(it->second,
                       JPH::Vec3(velocity.x, velocity.y, velocity.z));
}

void PhysicsWorld::SetBodyPositionTarget(BodyID id, Math::Vec3 target, bool ignoreCharacter) {
  if (!m_Impl || !std::isfinite(target.x) || !std::isfinite(target.y) || !std::isfinite(target.z)) return;
  const auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end() ||
      m_Impl->physicsSystem->GetBodyInterface().GetMotionType(it->second) != JPH::EMotionType::Dynamic) return;
  m_Impl->controlledBody = id;
  m_Impl->bodyTarget = target;
  m_Impl->controlledBodyIgnoresCharacter = ignoreCharacter;
}

void PhysicsWorld::ClearBodyPositionTarget() {
  if (m_Impl) m_Impl->controlledBody = INVALID_BODY;
}

void PhysicsWorld::AddForce(BodyID id, Math::Vec3 force) {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  bi.AddForce(it->second, JPH::Vec3(force.x, force.y, force.z));
}

void PhysicsWorld::AddImpulse(BodyID id, Math::Vec3 impulse) {
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  bi.AddImpulse(it->second, JPH::Vec3(impulse.x, impulse.y, impulse.z));
}

void PhysicsWorld::RemoveBody(BodyID id) {
  if (m_Impl->controlledBody == id) ClearBodyPositionTarget();
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  bi.RemoveBody(it->second);
  bi.DestroyBody(it->second);
  m_Impl->bodyMap.erase(it);
  m_Impl->previousTransforms.erase(id);
}

// ──────────────────────────────────
//  Stats
// ──────────────────────────────────

uint32_t PhysicsWorld::GetBodyCount() const {
  return static_cast<uint32_t>(m_Impl->bodyMap.size());
}

uint32_t PhysicsWorld::GetActiveCount() const {
  return m_Impl->physicsSystem->GetNumActiveBodies(JPH::EBodyType::RigidBody);
}

} // namespace Zoldrix::Physics
