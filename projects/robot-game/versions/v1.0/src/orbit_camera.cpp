#include "orbit_camera.h"
#include <zoldrix/math/math.h>
#include <algorithm>
#include <cmath>
namespace RobotGame {
using namespace Zoldrix::Math;
namespace {
Vec3 Offset(float yaw, float pitch) {
  return {std::sin(yaw)*std::cos(pitch), std::sin(pitch), std::cos(yaw)*std::cos(pitch)};
}
}
void OrbitCamera::Reset(Vec3 feet) {
  m_Yaw = m_DesiredYaw = 0;
  m_Pitch = m_DesiredPitch = .38f;
  m_Distance = 6; m_RecoveryDelay = 0; m_Lift = 0;
  m_Target = feet + Vec3(0,.95f,0);
  m_BoomDirection = Offset(m_Yaw,m_Pitch);
  m_Eye = m_Target + m_BoomDirection * m_Distance;
}
void OrbitCamera::Rotate(float mouseX, float mouseY) {
  if (!std::isfinite(mouseX) || !std::isfinite(mouseY)) return;
  // Mouse displacement already includes all motion since the previous poll.
  // Do not multiply by frame time; that would make sensitivity depend on FPS.
  m_DesiredYaw = std::remainder(m_DesiredYaw - mouseX * .0025f, TWO_PI);
  m_DesiredPitch = Clamp(m_DesiredPitch + mouseY * .0022f, .12f, 1.05f);
}
Vec3 OrbitCamera::Forward() const { return {-std::sin(m_Yaw),0,-std::cos(m_Yaw)}; }
Vec3 OrbitCamera::Right() const { return {std::cos(m_Yaw),0,-std::sin(m_Yaw)}; }
void OrbitCamera::Update(const Zoldrix::Physics::PhysicsWorld &world, Vec3 feet, float dt) {
  if (!std::isfinite(dt) || dt <= 0) return;
  dt = std::min(dt,.1f);
  const float aimWeight = 1-std::exp(-40*dt);
  m_Yaw += std::remainder(m_DesiredYaw-m_Yaw,TWO_PI)*aimWeight;
  m_Yaw = std::remainder(m_Yaw,TWO_PI);
  m_Pitch += (m_DesiredPitch-m_Pitch)*aimWeight;
  // Follow an interpolated anchor, not the instantaneous fixed-step position.
  // Only damp height. A horizontally lagging anchor can enter the box/wall
  // the player has just touched and make a sweep report an immediate overlap.
  m_Target.x = feet.x;
  m_Target.z = feet.z;
  m_Target.y += (feet.y + .95f - m_Target.y) * (1-std::exp(-14*dt));
  auto clearance = [&](Vec3 direction) {
    const float fraction = world.CastSphereFraction(m_Target,direction*6.0f,.20f,false);
    return fraction < 1 ? std::max(.05f,6*fraction-.08f) : 6.0f;
  };
  constexpr float minimumFraming = 1.8f;
  Vec3 wantedDirection = Offset(m_Yaw,m_Pitch);
  if (clearance(wantedDirection) < minimumFraming) {
    // Find room above/beside the obstruction rather than zooming into the torso.
    float bestCost = 1000;
    for (float turn : {0.f,-.4f,.4f,-.8f,.8f,-1.2f,1.2f,-1.57f,1.57f}) {
      for (float rise : {0.f,.25f,.55f,.85f,1.2f}) {
        const float pitch = std::min(1.48f,m_Pitch+rise);
        const Vec3 candidate = Offset(m_Yaw+turn,pitch);
        const float room = clearance(candidate);
        const float cost = std::abs(turn)*1.15f + (pitch-m_Pitch) + (6-room)*.12f;
        if (room >= minimumFraming && cost < bestCost) {
          wantedDirection = candidate;
          bestCost = cost;
        }
      }
    }
  }
  Vec3 direction = glm::normalize(glm::mix(m_BoomDirection,wantedDirection,1-std::exp(-18*dt)));
  // An intermediate angle must not put the camera inside the very same wall.
  if (clearance(direction) < minimumFraming && clearance(wantedDirection) >= minimumFraming)
    direction = wantedDirection;
  m_BoomDirection = direction;
  const float allowed = clearance(direction);
  if (allowed < m_Distance) {
    // Collision safety may shorten the radius, never changes the orbit angles.
    if (m_Distance-allowed > .01f) m_RecoveryDelay = .12f;
    m_Distance = allowed;
  } else {
    m_RecoveryDelay = std::max(0.f,m_RecoveryDelay-dt);
    if (m_RecoveryDelay <= 0)
      m_Distance += (allowed-m_Distance)*(1-std::exp(-8*dt));
  }
  m_Eye = m_Target + direction*m_Distance;
  // Small movable crates occlude the character naturally instead of collapsing
  // the boom into its torso. Still prevent the camera endpoint entering a crate.
  float requiredLift = 0;
  if (world.CastSphereFraction(m_Eye,Vec3(0,.01f,0),.20f) < 1) {
    for (float lift : {.4f,.8f,1.2f,1.6f,2.0f}) {
      const Vec3 candidate = m_Eye + Vec3(0,lift,0);
      if (world.CastSphereFraction(candidate,Vec3(0,.01f,0),.20f) >= 1 &&
          world.CastSphereFraction(m_Target,candidate-m_Target,.20f,false) >= .99f) {
        requiredLift = lift;
        break;
      }
    }
  }
  m_Lift = requiredLift > m_Lift ? requiredLift :
      m_Lift + (requiredLift-m_Lift)*(1-std::exp(-8*dt));
  m_Eye.y += m_Lift;
}
}
