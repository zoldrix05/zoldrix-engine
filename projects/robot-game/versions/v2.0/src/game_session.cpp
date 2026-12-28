#include "game_session.h"
#include <zoldrix/math/math.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace RobotGame {
using namespace Math;
void GameSession::AddBlock(Vec3 center, Vec3 size, Vec3 color, Quat rotation) {
  const auto body = m_World.AddStaticBox(center, size * 0.5f, rotation, 0.9f);
  if (body == Physics::INVALID_BODY) throw std::runtime_error("No se pudo crear el escenario");
  m_Blocks.push_back({center, size, color, rotation, body});
}
void GameSession::Reset() {
  m_World.Shutdown();
  if (!m_World.Init({0, -16.0f, 0})) throw std::runtime_error("No se pudo iniciar Jolt");
  m_Blocks.clear(); m_Crates.clear();
  m_HeldCrate = Physics::INVALID_BODY; m_WarehouseDoor = Physics::INVALID_BODY;
  m_PlateTimer = 0; m_WarehouseDoorProgress = 0; m_Respawns = 0;
  m_PlateOccupied = false; m_RelayPowered = false; m_Checkpoint = false;
  m_Battery = BatteryState::OnPlatform; m_DoorProgress = 0;
  m_Facing = 0; m_WalkCycle = 0; m_WalkBlend = 0; m_Completed = false;
  const Vec3 wall(0.17f, 0.25f, 0.28f), floor(0.27f, 0.34f, 0.35f);
  AddBlock({0, -0.3f, -3}, {22, .6f, 40}, floor);
  AddBlock({-10.6f, 1, -3}, {.6f, 2, 40}, wall);
  AddBlock({10.6f, 1, -3}, {.6f, 2, 40}, wall);
  AddBlock({0, 1, 16.6f}, {22, 2, .6f}, wall);
  AddBlock({0, 1, -22.6f}, {22, 2, .6f}, wall);
  AddBlock({-6, 1.7f, -12}, {9, 3.4f, .6f}, wall);
  AddBlock({6, 1.7f, -12}, {9, 3.4f, .6f}, wall);
  AddBlock({0, 3.3f, -12}, {3, .5f, .8f}, wall);
  m_Door = m_World.AddStaticBox({0, 1.5f, -12}, {1.5f, 1.5f, .25f});
  if (m_Door == Physics::INVALID_BODY) throw std::runtime_error("No se pudo crear la puerta");
  // Warehouse relay opens the first partition before the battery courtyard.
  AddBlock({-6,1.7f,2}, {9,3.4f,.6f}, {.25f,.30f,.36f});
  AddBlock({6,1.7f,2}, {9,3.4f,.6f}, {.25f,.30f,.36f});
  AddBlock({0,3.3f,2}, {3,.5f,.8f}, wall);
  m_WarehouseDoor = m_World.AddStaticBox({0,1.5f,2}, {1.5f,1.5f,.25f});
  if (m_WarehouseDoor == Physics::INVALID_BODY) throw std::runtime_error("No se pudo crear la puerta del almacen");
  AddBlock(PlatePosition() - Vec3(0,.025f,0), {2.4f,.09f,2.4f}, {.27f,.31f,.34f});
  // The inclined thin box meets the top of the platform at z=-7.1.
  AddBlock({-5.0f, .77f, -4.f}, {3.2f, .25f, 6.4f}, {.50f, .40f, .26f},
           glm::angleAxis(Radians(15), Vec3(1, 0, 0)));
  AddBlock({-5, .8f, -8.8f}, {4, 1.6f, 3.4f}, {.38f, .44f, .43f});
  AddBlock({2.4f, .5f, -10.2f}, {.85f, 1.0f, .7f}, {.17f, .24f, .27f});
  // Short jump obstacle, kept away from the ramp and the objective route.
  AddBlock({4, .25f, -1}, {3, .5f, .65f}, {.7f, .44f, .20f});
  for (const Vec3 position : {Vec3(-2, .55f, 8), Vec3(3.5f, .55f, 7), Vec3(5.5f, .55f, -2.5f)}) {
    const auto id = m_World.AddBox(position, Vec3(.5f), 12, 0.0f, .85f, .7f, .8f);
    m_Crates.push_back({position, Vec3(1), {.61f, .43f, .25f}, Quat(1,0,0,0), id});
  }
  Physics::CharacterSettings movement;
  movement.minecraftMovement = true;
  movement.sprintMultiplier = SprintMultiplier;
  movement.groundBraking = 55.f;
  if (!m_World.CreateCharacter({0, .05f, 10}, movement)) throw std::runtime_error("No se pudo crear el robot");
}
Vec3 GameSession::BatteryPosition() const {
  if (m_Battery == BatteryState::Installed) return SocketPosition() + Vec3(0, .7f, 0);
  if (m_Battery == BatteryState::Carried) {
    return RenderPlayer() + Vec3(-std::sin(m_Facing) * .50f, 1.05f, -std::cos(m_Facing) * .50f);
  }
  return {-5, 2.0f, -9};
}
void GameSession::Update(float dt, Vec3 direction, bool sprint, bool jump, bool interact, bool grab) {
  if (!std::isfinite(dt) || dt <= 0) return;
  dt = std::min(dt, .1f);
  if (m_Completed) direction = Vec3(0);
  direction.y = 0;
  if (glm::length(direction) > 1) direction = glm::normalize(direction);
  // Face the requested direction even when contact stops the robot. Collision
  // corrections must not turn it away from the crate the player is approaching.
  if (glm::length(direction) > .05f) {
    const float target = std::atan2(-direction.x,-direction.z);
    m_Facing += std::remainder(target-m_Facing,TWO_PI)*(1.f-std::exp(-24.f*dt));
  }
  if (grab && !m_Completed) {
    if (HoldingCrate()) DropCrate();
    else if (m_Battery != BatteryState::Carried) m_HeldCrate = FindReachableCrate();
  }
  UpdateCarry();
  const float speed = sprint ? SprintSpeed : WalkSpeed;
  const Vec3 previous = RenderPlayer();
  m_World.SetCharacterInput(direction * speed, jump && !m_Completed, sprint);
  m_World.Update(dt);
  Vec3 travel = RenderPlayer() - previous;
  travel.y = 0;
  const float distance = glm::length(travel);
  // Steps follow the drawn displacement: blocked and airborne robots do not walk.
  const bool walking = m_World.IsCharacterGrounded() && distance > .0001f;
  const float blend = walking ? std::clamp(distance / dt / WalkSpeed, 0.f, 1.f) : 0.f;
  m_WalkBlend = glm::mix(m_WalkBlend, blend, 1.f - std::exp(-24.f * dt));
  if (walking) {
    m_WalkCycle = std::fmod(m_WalkCycle + distance * TWO_PI / .96f, TWO_PI);
  }
  UpdatePlate(dt);
  if (m_RelayPowered && Player().z < .8f) m_Checkpoint = true;
  const Vec3 hazard = HazardPosition();
  const bool electrocuted = std::abs(Player().x-hazard.x) < 1.8f &&
      std::abs(Player().z-hazard.z) < 1.8f && Player().y < .18f;
  if (Player().y < -4 || electrocuted) {
    DropCrate(); ++m_Respawns;
    m_World.TeleportCharacter(m_Checkpoint ? Vec3(0,.05f,0) : Vec3(0,.05f,10));
  }
  if (interact && !m_Completed && !HoldingCrate()) {
    if (m_Battery == BatteryState::OnPlatform && Player().y > 1.1f && glm::distance(Player() + Vec3(0,.8f,0), BatteryPosition()) < 1.8f)
      m_Battery = BatteryState::Carried;
    else if (m_Battery == BatteryState::Carried && glm::distance(Player() + Vec3(0,.8f,0), SocketPosition()) < 1.8f)
      m_Battery = BatteryState::Installed;
  }
  if (m_Battery == BatteryState::Installed) {
    m_DoorProgress = std::min(1.0f, m_DoorProgress + dt * .7f);
    // Keep the doorway solid until its lower edge clears the entire capsule.
    if (m_DoorProgress > .6f && m_Door != Physics::INVALID_BODY) {
      m_World.RemoveBody(m_Door); m_Door = Physics::INVALID_BODY;
    }
  }
  if (m_DoorProgress > .9f && Player().z < -14.2f) m_Completed = true;
}
Physics::BodyID GameSession::FindReachableCrate() const {
  const Vec3 origin = Player() + Vec3(0,.9f,0);
  const Vec3 forward(-std::sin(m_Facing),0,-std::cos(m_Facing));
  auto best = Physics::INVALID_BODY;
  float bestDistance = 2.1f;
  for (const auto &crate : m_Crates) {
    const Vec3 delta = m_World.GetPosition(crate.body)-origin;
    const float distance = glm::length(delta);
    Vec3 planar(delta.x,0,delta.z);
    if (distance < bestDistance && glm::length(planar) > .01f &&
        glm::dot(glm::normalize(planar),forward) > .35f &&
        m_World.CastSphereFraction(origin,delta,.1f,false) > .99f) {
      best = crate.body; bestDistance = distance;
    }
  }
  return best;
}
void GameSession::DropCrate() {
  if (HoldingCrate()) m_World.SetVelocity(m_HeldCrate,Vec3(0));
  m_World.ClearBodyPositionTarget();
  m_HeldCrate = Physics::INVALID_BODY;
}
void GameSession::UpdateCarry() {
  if (!HoldingCrate()) return;
  const Vec3 origin = Player()+Vec3(0,1.05f,0);
  const Vec3 boom(-std::sin(m_Facing)*1.4f,0,-std::cos(m_Facing)*1.4f);
  const Vec3 crate = m_World.GetPosition(m_HeldCrate);
  // Release instead of dragging a box through a wall or pulling it from afar.
  if (glm::distance(crate,origin)>2.8f || m_World.CastSphereFraction(origin,boom,.60f,false)<.98f) {
    DropCrate(); return;
  }
  m_World.SetBodyPositionTarget(m_HeldCrate,origin+boom,true);
}
void GameSession::UpdatePlate(float dt) {
  m_PlateOccupied = false;
  for (const auto &crate : m_Crates) {
    const Vec3 p = m_World.GetPosition(crate.body);
    if (crate.body != m_HeldCrate && std::abs(p.x-PlatePosition().x)<.65f &&
        std::abs(p.z-PlatePosition().z)<.65f && p.y>.4f && p.y<.85f &&
        glm::length(m_World.GetVelocity(crate.body))<.35f) m_PlateOccupied = true;
  }
  m_PlateTimer = m_PlateOccupied ? m_PlateTimer + dt : 0.f;
  if (m_PlateTimer >= .4f) m_RelayPowered = true; // The relay latches until restart.
  if (m_RelayPowered) {
    m_WarehouseDoorProgress = std::min(1.f,m_WarehouseDoorProgress + dt*.7f);
    if (m_WarehouseDoorProgress > .6f && m_WarehouseDoor != Physics::INVALID_BODY) {
      m_World.RemoveBody(m_WarehouseDoor); m_WarehouseDoor = Physics::INVALID_BODY;
    }
  }
}
std::string GameSession::Prompt() const {
  if (m_Completed) return "R - VOLVER A JUGAR";
  if (HoldingCrate()) return "F - SOLTAR CAJA";
  if (m_Battery == BatteryState::OnPlatform && Player().y > 1.1f && glm::distance(Player() + Vec3(0,.8f,0), BatteryPosition()) < 1.8f)
    return "E - RECOGER BATERIA";
  if (m_Battery == BatteryState::Carried && glm::distance(Player() + Vec3(0,.8f,0), SocketPosition()) < 1.8f)
    return "E - INSTALAR BATERIA";
  if (m_Battery != BatteryState::Carried && FindReachableCrate() != Physics::INVALID_BODY)
    return "F - AGARRAR CAJA";
  return "";
}
std::string GameSession::Objective() const {
  if (m_Completed) return "INSTALACION RESTAURADA";
  if (!m_RelayPowered) return "01 / COLOCA UNA CAJA EN LA PLACA";
  if (m_Battery == BatteryState::OnPlatform) return "02 / SUBE LA RAMPA Y RECOGE LA BATERIA";
  if (m_Battery == BatteryState::Carried) return "03 / LLEVA LA BATERIA AL TERMINAL";
  return "04 / CRUZA LA PUERTA Y SAL DE LA INSTALACION";
}
}
