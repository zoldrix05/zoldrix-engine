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
  m_Battery = BatteryState::OnPlatform; m_DoorProgress = 0;
  m_Facing = 0; m_WalkCycle = 0; m_WalkBlend = 0; m_Completed = false;
  const Vec3 wall(0.17f, 0.25f, 0.28f), floor(0.27f, 0.34f, 0.35f);
  AddBlock({0, -0.3f, -1}, {22, .6f, 28}, floor);
  AddBlock({-10.6f, 1, -1}, {.6f, 2, 28}, wall);
  AddBlock({10.6f, 1, -1}, {.6f, 2, 28}, wall);
  AddBlock({0, 1, 12.6f}, {22, 2, .6f}, wall);
  AddBlock({0, 1, -14.6f}, {22, 2, .6f}, wall);
  AddBlock({-6, 1.7f, -8}, {9, 3.4f, .6f}, wall);
  AddBlock({6, 1.7f, -8}, {9, 3.4f, .6f}, wall);
  AddBlock({0, 3.3f, -8}, {3, .5f, .8f}, wall);
  m_Door = m_World.AddStaticBox({0, 1.5f, -8}, {1.5f, 1.5f, .25f});
  if (m_Door == Physics::INVALID_BODY) throw std::runtime_error("No se pudo crear la puerta");
  // The inclined thin box meets the top of the platform at z=-3.1.
  AddBlock({-5.0f, .77f, .0f}, {3.2f, .25f, 6.4f}, {.50f, .40f, .26f},
           glm::angleAxis(Radians(15), Vec3(1, 0, 0)));
  AddBlock({-5, .8f, -4.8f}, {4, 1.6f, 3.4f}, {.38f, .44f, .43f});
  AddBlock({2.4f, .5f, -6.2f}, {.85f, 1.0f, .7f}, {.17f, .24f, .27f});
  // Short jump obstacle, kept away from the ramp and the objective route.
  AddBlock({4, .25f, 3}, {3, .5f, .65f}, {.7f, .44f, .20f});
  for (const Vec3 position : {Vec3(3, .55f, -.5f), Vec3(4.6f, .55f, -1.2f), Vec3(5.5f, .55f, .8f)}) {
    const auto id = m_World.AddBox(position, Vec3(.5f), 12, 0.0f, .85f, .7f, .8f);
    m_Crates.push_back({position, Vec3(1), {.61f, .43f, .25f}, Quat(1,0,0,0), id});
  }
  Physics::CharacterSettings movement;
  movement.minecraftMovement = true;
  movement.sprintMultiplier = SprintMultiplier;
  movement.groundBraking = 55.f;
  if (!m_World.CreateCharacter({0, .05f, 7}, movement)) throw std::runtime_error("No se pudo crear el robot");
}
Vec3 GameSession::BatteryPosition() const {
  if (m_Battery == BatteryState::Installed) return SocketPosition() + Vec3(0, .7f, 0);
  if (m_Battery == BatteryState::Carried) {
    return RenderPlayer() + Vec3(-std::sin(m_Facing) * .50f, 1.05f, -std::cos(m_Facing) * .50f);
  }
  return {-5, 2.0f, -5};
}
void GameSession::Update(float dt, Vec3 direction, bool sprint, bool jump, bool interact) {
  if (!std::isfinite(dt) || dt <= 0) return;
  dt = std::min(dt, .1f);
  if (m_Completed) direction = Vec3(0);
  direction.y = 0;
  if (glm::length(direction) > 1) direction = glm::normalize(direction);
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
    const float target = std::atan2(-travel.x, -travel.z);
    m_Facing += std::remainder(target - m_Facing, TWO_PI) * (1.f - std::exp(-24.f * dt));
    m_WalkCycle = std::fmod(m_WalkCycle + distance * TWO_PI / .96f, TWO_PI);
  }
  if (Player().y < -4) m_World.TeleportCharacter({0, .1f, 7});
  if (interact && !m_Completed) {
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
  if (m_DoorProgress > .9f && Player().z < -10.2f) m_Completed = true;
}
std::string GameSession::Prompt() const {
  if (m_Completed) return "R - VOLVER A JUGAR";
  if (m_Battery == BatteryState::OnPlatform && Player().y > 1.1f && glm::distance(Player() + Vec3(0,.8f,0), BatteryPosition()) < 1.8f)
    return "E - RECOGER BATERIA";
  if (m_Battery == BatteryState::Carried && glm::distance(Player() + Vec3(0,.8f,0), SocketPosition()) < 1.8f)
    return "E - INSTALAR BATERIA";
  return "";
}
std::string GameSession::Objective() const {
  if (m_Completed) return "RECORRIDO COMPLETADO";
  if (m_Battery == BatteryState::OnPlatform) return "01 / SUBE LA RAMPA Y RECUPERA LA BATERIA";
  if (m_Battery == BatteryState::Carried) return "02 / LLEVA LA BATERIA AL TERMINAL";
  return "03 / ATRAVIESA LA PUERTA";
}
}
