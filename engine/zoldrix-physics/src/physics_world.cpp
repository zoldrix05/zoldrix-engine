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
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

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
  if (!m_Impl)
    return;

  // Subdivide en pasos de ~1/60s para estabilidad
  const float fixedStep = 1.0f / 60.0f;
  int steps = static_cast<int>(std::ceil(deltaTime / fixedStep));
  if (steps < 1)
    steps = 1;
  if (steps > 4)
    steps = 4; // Cap para evitar espiral de muerte

  m_Impl->physicsSystem->Update(deltaTime, steps, m_Impl->tempAllocator.get(),
                                m_Impl->jobSystem.get());
}

void PhysicsWorld::Shutdown() {
  if (!m_Impl)
    return;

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
                            float mass, float restitution, float friction) {
  auto &bi = m_Impl->physicsSystem->GetBodyInterface();

  JPH::BoxShapeSettings boxShape(
      JPH::Vec3(halfExtent.x, halfExtent.y, halfExtent.z));

  JPH::BodyCreationSettings settings(
      boxShape.Create().Get(), JPH::RVec3(position.x, position.y, position.z),
      JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, Layers::MOVING);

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
  auto it = m_Impl->bodyMap.find(id);
  if (it == m_Impl->bodyMap.end())
    return;

  auto &bi = m_Impl->physicsSystem->GetBodyInterface();
  bi.RemoveBody(it->second);
  bi.DestroyBody(it->second);
  m_Impl->bodyMap.erase(it);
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
