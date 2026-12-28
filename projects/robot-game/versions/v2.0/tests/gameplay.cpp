#include "game_session.h"
#include <zoldrix/math/math.h>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace RobotGame;
using namespace Zoldrix;
using namespace Zoldrix::Math;
static void Require(bool ok,const char *message) { if(!ok) throw std::runtime_error(message); }
static void Idle(GameSession &game,int ticks=60) {
  for(int i=0;i<ticks;++i) game.Update(1.f/60,Vec3(0),false,false,false);
}
static void Walk(GameSession &game,Vec3 target) {
  for(int i=0;i<900;++i) {
    Vec3 delta=target-game.Player(); delta.y=0;
    if(glm::length(delta)<.10f) { Idle(game,15); return; }
    game.Update(1.f/60,glm::normalize(delta),false,false,false);
  }
  std::cerr<<"Blocked at "<<game.Player().x<<","<<game.Player().y<<","<<game.Player().z<<" target "<<target.x<<","<<target.z<<'\n';
  throw std::runtime_error("cannot navigate version 2 mission");
}
static void Grab(GameSession &game) { game.Update(1.f/60,Vec3(0),false,false,false,true); }
static void CheckCarryPhysics() {
  // The fixed-step controller must lift sleeping bodies and respect walls.
  auto lift=[](int fps) {
    Physics::PhysicsWorld world; world.Init({0,-16,0}); world.AddFloor();
    const auto crate=world.AddBox({0,.5f,0},Vec3(.5f),12,0,.85f,.7f,.8f);
    for(int i=0;i<120;++i) world.Update(1.f/60);
    world.SetBodyPositionTarget(crate,{0,1.05f,0});
    for(int i=0;i<fps;++i) world.Update(1.f/fps);
    const auto held=world.GetPosition(crate);
    Require(std::abs(held.y-1.05f)<.04f,"hold controller cannot lift a sleeping crate");
    world.ClearBodyPositionTarget();
    for(int i=0;i<120;++i) world.Update(1.f/60);
    Require(world.GetPosition(crate).y<.56f,"released crate does not obey gravity");
    return held;
  };
  Require(glm::distance(lift(30),lift(144))<.003f,"carry physics depends on render FPS");
  Physics::PhysicsWorld wall; wall.Init({0,-16,0}); wall.AddFloor();
  wall.AddStaticBox({0,1,0},{.15f,1,3});
  const auto crate=wall.AddBox({-2,.55f,0},Vec3(.5f),12,0,.85f);
  wall.SetBodyPositionTarget(crate,{2,1.05f,0});
  for(int i=0;i<180;++i) wall.Update(1.f/60);
  Require(wall.GetPosition(crate).x<-.6f,"held crate passes through a solid wall");
  wall.RemoveBody(crate); wall.Update(1.f/60); // Removing a held body clears the controller.
}
int main() {
  try {
    CheckCarryPhysics();
    GameSession game; game.Reset(); Idle(game);
    Grab(game); Require(!game.HoldingCrate(),"can grab a crate from too far away");
    // A player's weight is deliberately insufficient for this relay puzzle.
    game.World().TeleportCharacter({-3,.2f,4.5f}); Idle(game);
    Require(!game.PlateOccupied() && !game.RelayPowered(),"player activates the crate-only plate");
    // A nearby crate behind a wall must not be grabbed.
    game.Reset(); game.World().TeleportCharacter({-2,.05f,9.4f}); Idle(game);
    game.World().AddStaticBox({-2,1,8.7f},{1,1,.1f});
    Grab(game); Require(!game.HoldingCrate(),"can grab a crate through a wall");
    game.Reset(); Idle(game);
    Walk(game,{-2,0,10}); Walk(game,{-2,0,9.4f});
    Require(game.Prompt()=="F - AGARRAR CAJA","missing crate interaction prompt");
    Grab(game); Require(game.HoldingCrate(),"cannot grab a reachable crate");
    const auto held=game.HeldCrate(); Idle(game);
    Require(game.World().GetPosition(held).y>.95f,"grabbed box remains on the ground");
    Walk(game,{-3,0,9.4f}); Walk(game,{-3,0,5.9f}); Idle(game);
    Require(game.HoldingCrate(),"crate is lost during transport");
    Require(!game.PlateOccupied() && !game.RelayPowered(),"held box activates plate in mid-air");
    Grab(game); Require(!game.HoldingCrate(),"F does not release the crate");
    Idle(game,150);
    std::cout<<"Placed crate: "<<game.World().GetPosition(held).x<<","<<game.World().GetPosition(held).y<<","<<game.World().GetPosition(held).z<<'\n';
    Require(game.PlateOccupied() && game.RelayPowered(),"grounded crate does not activate relay");
    Require(game.WarehouseDoorProgress()==1,"warehouse gate does not open");
    // The latched relay remains powered when the crate is removed.
    Grab(game); Require(game.HoldingCrate(),"cannot retrieve the crate after relay activation");
    Walk(game,{-5,0,5.9f}); Grab(game); Idle(game);
    Require(!game.PlateOccupied() && game.RelayPowered(),"relay loses its latched power");
    Walk(game,{0,0,5.9f}); Walk(game,{0,0,0});
    Require(game.CheckpointActive(),"crossing the warehouse does not set checkpoint");
    Walk(game,{7,0,0}); Walk(game,{7,0,-4});
    for(int i=0;i<180 && game.Respawns()==0;++i)
      game.Update(1.f/60,{-1,0,0},false,false,false);
    Require(game.Respawns()==1,"electrical zone does not recover player");
    Require(glm::distance(game.Player(),Vec3(0,.05f,0))<.1f,"player does not return to checkpoint");
    Require(game.RelayPowered(),"checkpoint recovery resets the solved puzzle");
    Walk(game,{-5,0,.5f}); Walk(game,{-5,0,-8.8f});
    Require(game.Player().y>1.4f,"cannot climb the courtyard ramp");
    game.Update(1.f/60,Vec3(0),false,false,true);
    Require(game.Battery()==BatteryState::Carried,"cannot collect battery in version 2");
    Grab(game); Require(!game.HoldingCrate(),"battery carrier can also hold a crate");
    Walk(game,{1.1f,0,-10.2f});
    game.Update(1.f/60,Vec3(0),false,false,true); Idle(game,120);
    Require(game.Battery()==BatteryState::Installed && game.DoorProgress()==1,"final gate is not powered");
    Walk(game,{0,0,-13.5f});
    for(int i=0;i<60 && !game.Completed();++i) game.Update(1.f/60,{0,0,-1},false,false,false);
    Require(game.Completed(),"version 2 exit never completes");
    game.Reset(); Idle(game);
    Require(!game.Completed() && !game.HoldingCrate() && !game.RelayPowered() &&
            !game.CheckpointActive() && game.Respawns()==0 && game.WarehouseDoorProgress()==0 &&
            game.Battery()==BatteryState::OnPlatform,"restart leaves version 2 state behind");
    std::cout<<"Version 2: carry, collision, release, plate, relay, checkpoint, hazard, battery, exit and restart passed\n";
  } catch(const std::exception &e) { std::cerr<<e.what()<<'\n'; return 1; }
}
