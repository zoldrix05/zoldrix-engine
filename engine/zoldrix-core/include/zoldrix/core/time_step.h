#pragma once

/**
 * Zoldrix Core — TimeStep
 *
 * Utilidad para medir delta time y tiempo transcurrido.
 * Cada proyecto implementa su propio game loop, pero usa TimeStep para medir.
 */

namespace Zoldrix::Core {
class TimeStep {
public:
  void Update();
  void Reset() { m_FirstFrame = true; m_DeltaTime = 0.0f; }

  float DeltaTime() const { return m_DeltaTime; }
  float ElapsedTime() const { return m_ElapsedTime; }
  float FPS() const { return m_DeltaTime > 0.0f ? 1.0f / m_DeltaTime : 0.0f; }

private:
  float m_DeltaTime = 0.0f;
  float m_ElapsedTime = 0.0f;
  double m_LastTime = 0.0;
  bool m_FirstFrame = true;
};

} // namespace Zoldrix::Core
