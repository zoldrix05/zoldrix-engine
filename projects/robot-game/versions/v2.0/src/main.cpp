  #include "game_renderer.h"
#include "orbit_camera.h"
#include <zoldrix/input/input.h>
#include <zoldrix/math/math.h>
#include <GLFW/glfw3.h>
#include <chrono>
#include <iostream>
#include <filesystem>
#include <string>
#include <stdexcept>
using namespace Zoldrix;
using namespace Zoldrix::Math;
int main(int argc,char **argv) {
  bool smoke=false;
  for(int i=1;i<argc;++i) {
    if(std::string(argv[i])=="--smoke-test") smoke=true;
    else if(std::string(argv[i])=="--help") {
      std::cout << "Robot v2.0 - WASD mover, raton camara, espacio saltar, F caja, E bateria, SHIFT correr, ESC pausa, R reiniciar, TAB cursor.\n";
      return 0;
    } else { std::cerr << "Argumento desconocido\n"; return 1; }
  }
  try {
    Core::Window window;
    Core::WindowConfig config; config.title="Robot - version 2.0 (Desarrollo) | Zoldrix";
    if(smoke) { if(!glfwInit()) return 1; glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE); }
    if(!window.Init(config)) return 1;
    RobotGame::GameSession game; game.Reset();
    RobotGame::GameRenderer renderer;
    renderer.Init(window, std::filesystem::absolute(argv[0]).parent_path().string());
    Input::DesktopInput input;
    bool started=smoke,paused=false;
    if(!smoke) input.SetCaptured(window.GetHandle(),false);
    float time=0,titleTimer=0;
    RobotGame::OrbitCamera camera;
    if (smoke) game.World().TeleportCharacter({-2,.05f,9.4f});
    camera.Reset(game.RenderPlayer());
    int frames=0,smokeFrames=0;
    Core::TimeStep clock;
    auto reset=[&]() {
      game.Reset(); camera.Reset(game.RenderPlayer()); time=0; started=true; paused=false;
      input.SetCaptured(window.GetHandle(),!smoke); clock.Reset();
    };
    std::cout << "\nROBOT - VERSION 2.0\nWASD: mover | Raton: camara | ESPACIO: saltar\n"
                 "F: agarrar/soltar caja | E: bateria | SHIFT: correr | ESC: pausa | R: reiniciar | TAB: cursor\n";
    while(!window.ShouldClose()) {
      window.PollEvents();
      if(window.ShouldClose()) break;
      auto controls=input.Poll(window.GetHandle());
      if (smoke) {
        controls.forward = smokeFrames > 15 && smokeFrames < 45 ? 1.0f : 0.0f;
        controls.grab = smokeFrames == 5 || smokeFrames == 48;
        controls.jump = smokeFrames == 55;
        controls.lookX = smokeFrames > 80 ? 2.0f : 0.0f;
      }
      if(!smoke && !glfwGetWindowAttrib(window.GetHandle(),GLFW_FOCUSED) && started && !paused) {
        paused=true; input.SetCaptured(window.GetHandle(),false); game.World().ResetSimulationClock();
      }
      if(window.GetWidth()==0 || window.GetHeight()==0) {
        window.WaitEvents(); clock.Reset(); game.World().ResetSimulationClock(); continue;
      }
      clock.Update(); const float dt=smoke ? 1.f/60 : std::min(clock.DeltaTime(),.1f);
      if(controls.restart) reset();
      if(!started && controls.accept) {
        started=true; input.SetCaptured(window.GetHandle(),true); clock.Reset();
      } else if(started && (controls.pause || (paused && controls.accept))) {
        paused=!paused; input.SetCaptured(window.GetHandle(),!paused);
        game.World().ResetSimulationClock(); clock.Reset();
      }
      if(controls.toggleCursor && started && !paused)
        input.SetCaptured(window.GetHandle(),!input.IsCaptured());
      if(started && !paused && !game.Completed()) {
        camera.Rotate(controls.lookX,controls.lookY);
        game.Update(dt,camera.Forward()*controls.forward+camera.Right()*controls.right,
                    controls.sprint,controls.jump || controls.jumpHeld,controls.interact,controls.grab);
        if (smoke && smokeFrames == 14 && !game.HoldingCrate())
          throw std::runtime_error("La prueba grafica no pudo agarrar la caja");
        if (smoke && smokeFrames == 49 && game.HoldingCrate())
          throw std::runtime_error("La prueba grafica no pudo soltar la caja");
        time+=dt;
        if(game.Completed()) input.SetCaptured(window.GetHandle(),false);
      }
      camera.Update(game.World(),game.RenderPlayer(),dt);
      renderer.Render(game,camera.Eye(),camera.Target(),time,paused,started,input.IsCaptured());
      titleTimer+=dt; ++frames;
      if(titleTimer>=1) {
        const std::string title="Robot v2.0 (Desarrollo) | "+game.Objective()+" | "+std::to_string(frames)+" FPS";
        glfwSetWindowTitle(window.GetHandle(),title.c_str()); titleTimer=0; frames=0;
      }
      if(smoke && ++smokeFrames==45) glfwSetWindowSize(window.GetHandle(),1024,768);
      if(smoke && smokeFrames==90) glfwSetWindowSize(window.GetHandle(),1280,720);
      if(smoke && smokeFrames>=150) break;
    }
    input.SetCaptured(window.GetHandle(),false);
    renderer.Shutdown();
    std::cout << "Robot v2.0: cierre correcto" << (smoke ? " - 150 frames de prueba" : "") << "\n";
  } catch(const std::exception &error) { std::cerr<<"[Robot] "<<error.what()<<'\n'; return 1; }
}
