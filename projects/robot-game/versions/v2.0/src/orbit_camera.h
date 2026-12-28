#pragma once
#include <zoldrix/physics/physics_world.h>
namespace RobotGame {
class OrbitCamera {
public:
  void Reset(Zoldrix::Math::Vec3 feet);
  void Rotate(float mouseX, float mouseY);
  void Update(const Zoldrix::Physics::PhysicsWorld &world, Zoldrix::Math::Vec3 renderedFeet, float dt);
  Zoldrix::Math::Vec3 Eye() const { return m_Eye; }
  Zoldrix::Math::Vec3 Target() const { return m_Target; }
  Zoldrix::Math::Vec3 Forward() const;
  Zoldrix::Math::Vec3 Right() const;
  float Distance() const { return m_Distance; }
private:
  Zoldrix::Math::Vec3 m_Eye{0}, m_Target{0}, m_BoomDirection{0,0,1};
  float m_Yaw = 0, m_Pitch = .38f, m_DesiredYaw = 0, m_DesiredPitch = .38f;
  float m_Distance = 6, m_RecoveryDelay = 0, m_Lift = 0;
};
}
