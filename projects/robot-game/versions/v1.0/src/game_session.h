#pragma once
#include <zoldrix/physics/physics_world.h>
#include <vector>
#include <string>
namespace RobotGame {
using namespace Zoldrix;
struct Block {
  Math::Vec3 center, size, color;
  Math::Quat rotation{1, 0, 0, 0};
  Physics::BodyID body = Physics::INVALID_BODY;
};
enum class BatteryState { OnPlatform, Carried, Installed };
class GameSession {
public:
  static constexpr float WalkSpeed = 4.317181f;
  static constexpr float SprintMultiplier = 1.6f;
  static constexpr float SprintSpeed = WalkSpeed * SprintMultiplier;
  void Reset();
  void Update(float dt, Math::Vec3 direction, bool sprint, bool jump, bool interact);
  Physics::PhysicsWorld &World() { return m_World; }
  Math::Vec3 Player() const { return m_World.GetCharacterPosition(); }
  Math::Vec3 RenderPlayer() const { return m_World.GetRenderCharacterPosition(); }
  const std::vector<Block> &Blocks() const { return m_Blocks; }
  const std::vector<Block> &Crates() const { return m_Crates; }
  BatteryState Battery() const { return m_Battery; }
  Math::Vec3 BatteryPosition() const;
  Math::Vec3 SocketPosition() const { return {2.4f, 0.8f, -6.2f}; }
  float DoorProgress() const { return m_DoorProgress; }
  float Facing() const { return m_Facing; }
  float WalkCycle() const { return m_WalkCycle; }
  float WalkBlend() const { return m_WalkBlend; }
  bool Completed() const { return m_Completed; }
  std::string Prompt() const;
  std::string Objective() const;
private:
  void AddBlock(Math::Vec3 center, Math::Vec3 size, Math::Vec3 color,
                 Math::Quat rotation = Math::Quat(1, 0, 0, 0));
  Physics::PhysicsWorld m_World;
  std::vector<Block> m_Blocks, m_Crates;
  Physics::BodyID m_Door = Physics::INVALID_BODY;
  BatteryState m_Battery = BatteryState::OnPlatform;
  float m_DoorProgress = 0, m_Facing = 0, m_WalkCycle = 0, m_WalkBlend = 0;
  bool m_Completed = false;
};
}
