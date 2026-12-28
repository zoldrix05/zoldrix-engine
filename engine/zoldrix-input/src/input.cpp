#include <zoldrix/input/input.h>
#include <GLFW/glfw3.h>
namespace Zoldrix::Input {
FrameInput DesktopInput::Poll(GLFWwindow *window) {
  FrameInput result;
  bool focused = glfwGetWindowAttrib(window, GLFW_FOCUSED);
  const int codes[] = {GLFW_KEY_SPACE, GLFW_KEY_E, GLFW_KEY_R, GLFW_KEY_ESCAPE,
                       GLFW_KEY_ENTER, GLFW_KEY_TAB, GLFW_KEY_LEFT_SHIFT, GLFW_KEY_F};
  bool pressed[8]{};
  for (int i = 0; i < 8; ++i) {
    const bool held = focused && glfwGetKey(window, codes[i]) == GLFW_PRESS;
    pressed[i] = held && !m_Keys[i]; m_Keys[i] = held;
  }
  result.jumpHeld = m_Keys[0];
  result.jump = pressed[0]; result.interact = pressed[1]; result.restart = pressed[2];
  result.pause = pressed[3]; result.accept = pressed[4]; result.toggleCursor = pressed[5];
  result.sprint = m_Keys[6];
  result.grab = pressed[7];
  auto down = [&](int key) { return focused && glfwGetKey(window, key) == GLFW_PRESS; };
  result.right = float(down(GLFW_KEY_D)) - float(down(GLFW_KEY_A));
  result.forward = float(down(GLFW_KEY_W)) - float(down(GLFW_KEY_S));
  double x, y; glfwGetCursorPos(window, &x, &y);
  if (!m_FirstMouse && focused && m_Captured) {
    result.lookX = static_cast<float>(x - m_X);
    result.lookY = static_cast<float>(y - m_Y);
  }
  m_X = x; m_Y = y; m_FirstMouse = !focused;
  return result;
}
void DesktopInput::SetCaptured(GLFWwindow *window, bool captured) {
  m_Captured = captured; m_FirstMouse = true;
  glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
  if (glfwRawMouseMotionSupported())
    glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
}
}
