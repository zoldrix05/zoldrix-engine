#include "game_session.h"
#include <zoldrix/math/math.h>
#include <iostream>
#include <stdexcept>
using namespace RobotGame;
using namespace Zoldrix::Math;
static void Require(bool ok,const char *message) { if(!ok) throw std::runtime_error(message); }
static void Idle(GameSession &game,int ticks=60) { for(int i=0;i<ticks;++i) game.Update(1.f/60,Vec3(0),false,false,false); }
static bool WalkTo(GameSession &game,Vec3 target,int ticks=600) {
  for(int i=0;i<ticks;++i) {
    Vec3 delta=target-game.Player(); delta.y=0;
    if(glm::length(delta)<.15f) { Idle(game,10); return true; }
    game.Update(1.f/60,glm::normalize(delta),false,false,false);
  }
  std::cerr << "Walk blocked at " << game.Player().x << "," <<game.Player().y<<","<<game.Player().z<<'\n';
  return false;
}
// Compare physical travel against the dry-ground 20 Hz reference, independently
// of presentation interpolation. Collisions still run at 60 Hz.
static void CheckMinecraftMovement() {
  Physics::PhysicsWorld world; Require(world.Init(), "movement world init failed");
  world.AddFloor();
  Physics::CharacterSettings settings; settings.minecraftMovement = true;
  world.CreateCharacter({0,.05f,0}, settings);
  for (int i=0;i<60;++i) world.Update(1.f/60);
  const float base = world.GetCharacterPosition().y;
  world.SetCharacterInput(Vec3(0),true);
  double height=0, velocity=.42;
  for (int tick=0;tick<10;++tick) {
    height += velocity; velocity=(velocity-.08)*.98;
    for (int i=0;i<3;++i) world.Update(1.f/60);
    Require(std::abs(world.GetCharacterPosition().y-base-height)<.008,
            "jump trajectory differs from Minecraft reference");
  }
  for (int i=0;i<60;++i) world.Update(1.f/60);
  for (bool sprint : {false,true}) {
    const float speed = sprint ? 5.612335f : 4.317181f;
    world.SetCharacterInput({speed,0,0},false,sprint);
    for (int i=0;i<60;++i) world.Update(1.f/60);
    const float start=world.GetCharacterPosition().x;
    for (int i=0;i<60;++i) world.Update(1.f/60);
    const float measured=world.GetCharacterPosition().x-start;
    Require(std::abs(measured-speed)<.015f,"walking/sprint speed differs from reference");
    std::cout << (sprint ? "Sprint: " : "Walk: ") << measured << " m/s\n";
  }
  world.SetCharacterInput(Vec3(0),false);
  const float stopStart=world.GetCharacterPosition().x;
  for (int i=0;i<60;++i) world.Update(1.f/60);
  Require(world.GetCharacterPosition().x-stopStart<.4f,"ground braking feels like ice");
  // Held jump repeats after landing, and sprinting gives extra jump distance.
  auto jumpDistance=[&](bool sprint) {
    world.TeleportCharacter({0,.05f,0});
    for(int i=0;i<60;++i) world.Update(1.f/60);
    const float speed=sprint?5.612335f:4.317181f;
    world.SetCharacterInput({speed,0,0},false,sprint);
    for(int i=0;i<60;++i) world.Update(1.f/60);
    const float start=world.GetCharacterPosition().x;
    world.SetCharacterInput({speed,0,0},true,sprint);
    for(int i=0;i<30;++i) world.Update(1.f/60);
    return world.GetCharacterPosition().x-start;
  };
  Require(jumpDistance(true)>jumpDistance(false)+.8f,"sprint jump lacks horizontal boost");
  world.TeleportCharacter({0,.05f,0});
  for(int i=0;i<60;++i) world.Update(1.f/60);
  int launches=0; bool rising=false;
  float last=world.GetCharacterPosition().y;
  for(int i=0;i<150;++i) {
    world.SetCharacterInput(Vec3(0),true);
    world.Update(1.f/60);
    const float y=world.GetCharacterPosition().y;
    const bool nowRising=y>last+.01f;
    if(nowRising && !rising) ++launches;
    rising=nowRising; last=y;
  }
  Require(launches>=3,"holding Space does not repeat jumps");
  auto travel=[](int fps) {
    Physics::PhysicsWorld w; w.Init(); w.AddFloor();
    Physics::CharacterSettings c; c.minecraftMovement=true; w.CreateCharacter({0,.05f,0},c);
    w.SetCharacterInput({4.317181f,0,0},false);
    for(int i=0;i<fps;++i) w.Update(1.f/fps);
    return w.GetCharacterPosition();
  };
  Require(glm::distance(travel(30),travel(144))<.005f,"Minecraft movement depends on render FPS");
}
int main() {
  try {
    CheckMinecraftMovement();
    GameSession game; game.Reset(); Idle(game);
    Require(game.World().IsCharacterGrounded(),"robot is not grounded");
    Require(std::abs(game.Player().y)<.15f,"robot falls through floor");
    game.Update(1.f/60,Vec3(0),false,true,false);
    float highest=game.Player().y;
    int airborneTicks=0, peakTick=1, landingTick=0;
    for(int i=0;i<100;++i) {
      game.Update(1.f/60,Vec3(0),false,false,false);
      if (game.Player().y > highest) { highest=game.Player().y; peakTick=i+2; }
      if (game.Player().y > .08f) ++airborneTicks;
      if (!landingTick && i>3 && game.World().IsCharacterGrounded() && game.Player().y<.08f)
        landingTick=i+2;
    }
    Require(airborneTicks>=26 && airborneTicks<=44,"jump hangs in the air too long or lands too abruptly");
    Require(highest>1.23f && highest<1.28f,"jump height outside the tuned range");
    Require(landingTick>peakTick && landingTick-peakTick<=peakTick+3,
            "Minecraft jump timing outside expected range");
    std::cout << "Jump apex: " << highest << " m; ascent: " << peakTick/60.f
              << " s; descent: " << (landingTick-peakTick)/60.f << " s\n";
    Require(game.World().IsCharacterGrounded(),"jump never lands");
    for(int i=0;i<300;++i) game.Update(1.f/60,{0,0,-1},true,false,false);
    Require(game.Player().z>-7.6f,"closed door can be crossed");
    Require(!game.Completed(),"level completes without a battery");
    game.Reset(); Idle(game);
    Require(WalkTo(game,{1.5f,0,1}),"cannot reach crate area");
    Require(WalkTo(game,{3,0,1}),"cannot approach crate");
    const auto crate = game.Crates().front().body;
    const float before = game.World().GetPosition(crate).z;
    for(int i=0;i<120;++i) game.Update(1.f/60,{0,0,-1},false,false,false);
    Require(game.World().GetPosition(crate).z < before - .4f,"robot cannot push dynamic crates");
    game.Reset(); Idle(game);
    Require(WalkTo(game,{-5,0,4.5f}),"cannot reach ramp entrance");
    Require(WalkTo(game,{-5,0,-4.8f}),"cannot climb ramp onto platform");
    Require(game.Player().y>1.4f,"ramp did not raise the robot");
    game.Update(1.f/60,Vec3(0),false,false,true);
    Require(game.Battery()==BatteryState::Carried,"battery pickup failed");
    Require(WalkTo(game,{1.1f,0,-6.2f}),"cannot carry battery to terminal");
    game.Update(1.f/60,Vec3(0),false,false,true);
    Require(game.Battery()==BatteryState::Installed,"battery installation failed");
    Idle(game,120);
    Require(game.DoorProgress()==1,"gate never opens");
    Require(WalkTo(game,{0,0,-9.5f}),"cannot cross opened gate");
    for(int i=0;i<60 && !game.Completed();++i) game.Update(1.f/60,{0,0,-1},false,false,false);
    Require(game.Completed(),"exit does not complete the level");
    game.Reset(); Idle(game);
    Require(!game.Completed() && game.Battery()==BatteryState::OnPlatform && game.DoorProgress()==0,
             "restart did not restore mission");
    Require(game.World().CastRayFraction({0,1,0},{0,0,-10})<1,"camera ray misses closed gate");
    // The character shares the exact same 60 Hz simulation as the rigid bodies.
    auto move=[](int frames,float dt) {
      Physics::PhysicsWorld world; world.Init(); world.AddFloor(); world.CreateCharacter({0,.05f,0});
      world.SetCharacterInput({1,0,0},false);
      for(int i=0;i<frames;++i) world.Update(dt);
      return world.GetCharacterPosition();
    };
    Require(glm::distance(move(60,1.f/60),move(120,1.f/120))<.005f,"character speed depends on FPS");
    std::cout<<"Robot: floor, jump, closed door, ramp, pickup, delivery, open gate, completion and restart passed\n";
  } catch(const std::exception &e) { std::cerr<<e.what()<<'\n'; return 1; }
}
