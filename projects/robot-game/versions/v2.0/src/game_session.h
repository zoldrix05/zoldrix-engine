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
  void Update(float dt, Math::Vec3 direction, bool sprint, bool jump, bool interact, bool grab = false);
  Physics::PhysicsWorld &World() { return m_World; }
  Math::Vec3 Player() const { return m_World.GetCharacterPosition(); }
  Math::Vec3 RenderPlayer() const { return m_World.GetRenderCharacterPosition(); }
  const std::vector<Block> &Blocks() const { return m_Blocks; }
  const std::vector<Block> &Crates() const { return m_Crates; }
  BatteryState Battery() const { return m_Battery; }
  Math::Vec3 BatteryPosition() const;
  Math::Vec3 SocketPosition() const { return {2.4f, 0.8f, -10.2f}; }
  float DoorProgress() const { return m_DoorProgress; }
  float Facing() const { return m_Facing; }
  float WalkCycle() const { return m_WalkCycle; }
  float WalkBlend() const { return m_WalkBlend; }
  bool HoldingCrate() const { return m_HeldCrate != Physics::INVALID_BODY; }
  Physics::BodyID HeldCrate() const { return m_HeldCrate; }
  Math::Vec3 PlatePosition() const { return {-3.f,.07f,4.5f}; }
  Math::Vec3 HazardPosition() const { return {4.f,.025f,-5.f}; }
  bool PlateOccupied() const { return m_PlateOccupied; }
  bool RelayPowered() const { return m_RelayPowered; }
  float WarehouseDoorProgress() const { return m_WarehouseDoorProgress; }
  bool CheckpointActive() const { return m_Checkpoint; }
  int Respawns() const { return m_Respawns; }
  bool Completed() const { return m_Completed; }
  std::string Prompt() const;
  std::string Objective() const;
private:
  void AddBlock(Math::Vec3 center, Math::Vec3 size, Math::Vec3 color,
                 Math::Quat rotation = Math::Quat(1, 0, 0, 0));
  Physics::BodyID FindReachableCrate() const;
  void DropCrate();
  void UpdateCarry();
  void UpdatePlate(float dt);
  Physics::BodyID m_HeldCrate = Physics::INVALID_BODY, m_WarehouseDoor = Physics::INVALID_BODY;
  float m_PlateTimer = 0, m_WarehouseDoorProgress = 0;
  bool m_PlateOccupied = false, m_RelayPowered = false, m_Checkpoint = false;
  int m_Respawns = 0;
  Physics::PhysicsWorld m_World;
  std::vector<Block> m_Blocks, m_Crates;
  Physics::BodyID m_Door = Physics::INVALID_BODY;
  BatteryState m_Battery = BatteryState::OnPlatform;
  float m_DoorProgress = 0, m_Facing = 0, m_WalkCycle = 0, m_WalkBlend = 0;
  bool m_Completed = false;
};
}
