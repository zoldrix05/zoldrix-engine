#include <zoldrix/core/time_step.h>

#include <GLFW/glfw3.h>

namespace Zoldrix::Core {
void TimeStep::Update() {
  double currentTime = glfwGetTime();

  if (m_FirstFrame) {
    m_LastTime = currentTime;
    m_FirstFrame = false;
    m_DeltaTime = 1.0f / 60.0f; // Asumir 60fps en el primer frame
  } else {
    m_DeltaTime = static_cast<float>(currentTime - m_LastTime);
    m_LastTime = currentTime;
  }

  m_ElapsedTime = static_cast<float>(currentTime);
}

} // namespace Zoldrix::Core
