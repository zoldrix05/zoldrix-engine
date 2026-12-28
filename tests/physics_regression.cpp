#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <zoldrix/physics/physics_world.h>
using namespace Zoldrix;
using namespace Zoldrix::Physics;

static void Require(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}
static Math::Vec3 Fall(int frames, float dt) {
  PhysicsWorld world;
  Require(world.Init(), "init");
  auto body = world.AddSphere({0, 100, 0}, 0.5f);
  for (int i = 0; i < frames; ++i) world.Update(dt);
  return world.GetPosition(body);
}
int main() {
  try {
    const auto reference = Fall(60, 1.0f / 60);
    Require(glm::distance(reference, Fall(30, 1.0f / 30)) < 1e-4f, "30 FPS changes simulation");
    Require(glm::distance(reference, Fall(120, 1.0f / 120)) < 1e-4f, "120 FPS changes simulation");
    Require(glm::distance(reference, Fall(144, 1.0f / 144)) < 1e-4f, "144 FPS changes simulation");
    Require(reference.y < 97 && reference.y > 93, "gravity did not advance");
    Require(glm::distance(Fall(1, 10), Fall(4, 1.0f / 60)) < 1e-4f, "stall exceeds four ticks");
    PhysicsWorld world;
    world.Init();
    auto body = world.AddBox({0, 100, 0}, {0.5f, 0.5f, 0.5f});
    for (float dt : {0.0f, -1.0f, std::numeric_limits<float>::quiet_NaN(),
                     std::numeric_limits<float>::infinity()}) world.Update(dt);
    Require(world.GetPosition(body).y == 100, "invalid delta advanced physics");
    world.Update(1.0f / 120);
    Require(world.GetPosition(body).y == 100, "fractional tick advanced physics");
    world.ResetSimulationClock();
    world.Update(1.0f / 120);
    Require(world.GetPosition(body).y == 100, "pause retained accumulated time");
    world.Update(1.0f / 120);
    Require(world.GetPosition(body).y < 100, "fractional ticks never accumulated");
    // Ensure long stalls do not leave a backlog for later frames.
    for (float stall : {0.1f, 0.2f, 0.25f, 10.0f}) {
    PhysicsWorld stalled, bounded;
    stalled.Init(); bounded.Init();
    auto a = stalled.AddSphere({0, 100, 0}, 0.5f);
    auto b = bounded.AddSphere({0, 100, 0}, 0.5f);
    stalled.Update(stall);
    for (int i = 0; i < 4; ++i) bounded.Update(1.0f / 60);
    stalled.Update(1.0f / 60); bounded.Update(1.0f / 60);
    Require(glm::distance(stalled.GetPosition(a), bounded.GetPosition(b)) < 1e-4f,
            "stall left overdue simulation ticks");
    }
    std::cout << "Physics regression passed\n";
  } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
