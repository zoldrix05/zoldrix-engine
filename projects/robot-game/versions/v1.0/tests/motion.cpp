#include "game_session.h"
#include "orbit_camera.h"
#include <zoldrix/math/math.h>
#include <iostream>
#include <stdexcept>
using namespace Zoldrix;
using namespace Zoldrix::Math;
using namespace RobotGame;
static void Require(bool ok,const char *message) { if(!ok) throw std::runtime_error(message); }
int main() {
  try {
    // The game uses stronger stopping than the reference profile and a faster sprint.
    GameSession game; game.Reset();
    for(int i=0;i<60;++i) game.Update(1.f/60,Vec3(0),false,false,false);
    for(int i=0;i<30;++i) game.Update(1.f/60,{1,0,0},true,false,false);
    const Vec3 runStart=game.Player();
    for(int i=0;i<30;++i) game.Update(1.f/60,{1,0,0},true,false,false);
    const float runSpeed=(game.Player().x-runStart.x)*2.f;
    Require(std::abs(runSpeed-GameSession::SprintSpeed)<.02f,"Shift does not reach the faster sprint speed");
    const Vec3 release=game.Player();
    for(int i=0;i<30;++i) game.Update(1.f/60,Vec3(0),false,false,false);
    const float stopping=glm::distance(release,game.Player());
    Require(stopping<.16f,"robot slides after releasing movement");
    Require(game.WalkBlend()<.01f,"walking animation continues after stopping");
    const float idleCycle=game.WalkCycle();
    for(int i=0;i<30;++i) game.Update(1.f/60,Vec3(0),false,false,false);
    Require(std::abs(game.WalkCycle()-idleCycle)<.001f,"steps advance without displacement");
    game.World().AddStaticBox(game.Player()+Vec3(.7f,.75f,0),{.25f,.75f,2});
    for(int i=0;i<90;++i) game.Update(1.f/60,{1,0,0},false,false,false);
    const float blockedCycle=game.WalkCycle();
    for(int i=0;i<30;++i) game.Update(1.f/60,{1,0,0},false,false,false);
    Require(std::abs(std::remainder(game.WalkCycle()-blockedCycle,TWO_PI))<.05f,
            "blocked robot keeps stepping in place");
    Require(game.WalkBlend()<.05f,"blocked robot still has full walking animation");
    std::cout<<"Sprint speed: "<<runSpeed<<" m/s; stopping distance: "<<stopping<<" m\n";

    // At 144 Hz, drawing poses must continue moving on frames without a 60 Hz tick.
    Physics::PhysicsWorld moving;
    moving.Init({0,0,0}); moving.CreateCharacter({0,0,0}); moving.SetCharacterInput({1,0,0},false);
    for(int i=0;i<60;++i) moving.Update(1.f/60);
    float previous=moving.GetRenderCharacterPosition().x;
    for(int i=0;i<144;++i) {
      moving.Update(1.f/144);
      const float x=moving.GetRenderCharacterPosition().x;
      Require(x>previous,"render character froze between simulation ticks");
      Require(std::abs((x-previous)-1.f/144)<.0002f,"render position jumps at a fixed tick");
      previous=x;
    }
    moving.TeleportCharacter({5,2,0});
    Require(glm::distance(moving.GetRenderCharacterPosition(),Vec3(5,2,0))<.001f,"teleport interpolates across the level");

    // A crate given 3 m/s must stop promptly on the tuned floor, using Jolt contact friction.
    Physics::PhysicsWorld crates; crates.Init({0,-16,0});
    crates.AddStaticBox({0,-.3f,0},{10,.3f,10},Quat(1,0,0,0),.9f);
    auto box=crates.AddBox({0,.51f,0},Vec3(.5f),12,0,.85f,.7f,.8f);
    for(int i=0;i<60;++i) crates.Update(1.f/60);
    crates.SetVelocity(box,{3,0,0});
    const auto start=crates.GetPosition(box);
    for(int i=0;i<90;++i) crates.Update(1.f/60);
    const float travel=glm::distance(start,crates.GetPosition(box));
    Require(travel<.6f,"crate slides too far after a push");
    Require(glm::length(crates.GetVelocity(box))<.08f,"crate keeps sliding at rest");
    std::cout<<"Crate stopping distance from 3 m/s: "<<travel<<" m\n";

    Physics::PhysicsWorld empty; empty.Init({0,0,0});
    OrbitCamera camera; camera.Reset({0,0,0});
    Vec3 lastTarget=camera.Target();
    // A vertical contact correction must not become an abrupt camera jump or zoom.
    camera.Update(empty,{0,.15f,0},1.f/60);
    Require(glm::distance(camera.Target(),lastTarget)<.04f,"camera follows contact correction abruptly");
    Require(std::abs(camera.Distance()-6)<.001f,"jump changes the camera radius");
    auto orbit=[&](int fps) {
      OrbitCamera c;c.Reset({0,0,0});
      for(int i=0;i<fps;++i) { c.Rotate(120.f/fps,0);c.Update(empty,{0,0,0},1.f/fps); }
      for(int i=0;i<fps;++i) c.Update(empty,{0,0,0},1.f/fps);
      return c.Forward();
    };
    Require(glm::distance(orbit(60),orbit(144))<.001f,"mouse sensitivity depends on FPS");
    const Vec3 expected(std::sin(.3f),0,-std::cos(.3f));
    Require(glm::distance(orbit(60),expected)<.001f,"camera loses mouse movement");

    // A crate between the orbit and robot must not push the view into its body,
    // even when shoulder height is partially occluded and the anchor was moving.
    Physics::PhysicsWorld occlusion; occlusion.Init({0,0,0});
    occlusion.AddBox({0,.5f,.9f},Vec3(.5f),12,0,.85f);
    camera.Reset({0,0,0}); camera.Rotate(0,-120);
    for(int i=0;i<120;++i) camera.Update(occlusion,{0,0,0},1.f/60);
    Require(camera.Distance()>5.9f,"small crate collapses the camera into the robot");
    Require(glm::distance(camera.Eye(),camera.Target())>5.9f,"camera enters the robot behind a crate");
    Require(occlusion.CastSphereFraction(camera.Eye(),{0,.01f,0},.2f)>.99f,"camera endpoint enters a crate");
    // A dense/tall movable object at the camera endpoint must still be avoided.
    Physics::PhysicsWorld stacked; stacked.Init({0,0,0});
    stacked.AddBox({0,1,5.7f},{1,1,1},12,0,.85f);
    camera.Reset({0,0,0}); camera.Rotate(0,-120);
    for(int i=0;i<120;++i) camera.Update(stacked,{0,0,0},1.f/60);
    Require(stacked.CastSphereFraction(camera.Eye(),{0,.01f,0},.2f)>.99f,"lifted camera remains inside a tall crate");

    Physics::PhysicsWorld obstacles;obstacles.Init({0,0,0});
    auto wall=obstacles.AddStaticBox({0,1,4},{3,2,.25f});
    camera.Reset({0,0,0});
    for(int i=0;i<30;++i) camera.Update(obstacles,{0,0,0},1.f/60);
    Require(camera.Distance()<4,"camera sphere ignores the wall");
    Require(obstacles.CastSphereFraction(camera.Target(),camera.Eye()-camera.Target(),.2f)>.99f,
            "camera clips inside the wall");
    const float shortRadius=camera.Distance();
    obstacles.RemoveBody(wall);
    camera.Update(obstacles,{0,0,0},1.f/60);
    Require(camera.Distance()-shortRadius<.5f,"camera snaps outward when a wall clears");
    for(int i=0;i<120;++i) camera.Update(obstacles,{0,0,0},1.f/60);
    Require(camera.Distance()>5.99f,"camera never recovers its orbit distance");
    // Tight walls must cause a framing adjustment, not a close-up inside the robot.
    Physics::PhysicsWorld tight; tight.Init({0,0,0});
    tight.AddStaticBox({0,1.7f,.65f},{5,1.7f,.2f});
    camera.Reset({0,0,0});
    for (int i=0;i<120;++i) camera.Update(tight,{0,0,0},1.f/60);
    Require(glm::distance(camera.Eye(),camera.Target())>=1.8f,"wall forces a torso close-up");
    Require(tight.CastSphereFraction(camera.Target(),camera.Eye()-camera.Target(),.2f)>.99f,
            "framing adjustment crosses a wall");
    tight.AddStaticBox({.65f,1.7f,0},{.2f,1.7f,5});
    for (int i=0;i<120;++i) camera.Update(tight,{0,0,0},1.f/60);
    Require(glm::distance(camera.Eye(),camera.Target())>=1.8f,"corner forces a torso close-up");
    Require(tight.CastSphereFraction(camera.Target(),camera.Eye()-camera.Target(),.2f)>.99f,
            "corner framing crosses geometry");
    std::cout<<"Render interpolation, contact smoothing, mouse orbit and camera obstruction passed\n";
  } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
