#pragma once
struct GLFWwindow;
namespace Zoldrix::Input {
struct FrameInput {
  float right = 0, forward = 0;
  float lookX = 0, lookY = 0;
  bool grab = false, jumpHeld = false, jump = false, interact = false, restart = false;
  bool pause = false, accept = false, toggleCursor = false, sprint = false;
};
// Desktop adapter. Game logic consumes FrameInput, independently of GLFW.
class DesktopInput {
public:
  FrameInput Poll(GLFWwindow *window);
  void SetCaptured(GLFWwindow *window, bool captured);
  bool IsCaptured() const { return m_Captured; }
private:
  bool m_Keys[8]{};
  bool m_Captured = false, m_FirstMouse = true;
  double m_X = 0, m_Y = 0;
};
}
