#pragma once

/**
 * Zoldrix Core — Window
 *
 * Crea y maneja una ventana compatible con Vulkan usando GLFW.
 * No crea contexto OpenGL (GLFW_NO_API).
 */

#include <functional>
#include <string>

struct GLFWwindow;

namespace Zoldrix::Core {
struct WindowConfig {
  std::string title = "Zoldrix Engine";
  int width = 1280;
  int height = 720;
  bool resizable = true;
};

class Window {
public:
  Window() = default;
  ~Window();

  bool Init(const WindowConfig &config = {});
  void Shutdown();

  bool ShouldClose() const;
  void PollEvents();
  void WaitEvents();
  void WaitEventsTimeout(double timeout);

  // ── Getters ──
  GLFWwindow *GetHandle() const { return m_Window; }
  int GetWidth() const { return m_Width; }
  int GetHeight() const { return m_Height; }
  bool WasResized() const { return m_Resized; }
  void ResetResizedFlag() { m_Resized = false; }

  // ── Callbacks ──
  using ResizeCallback = std::function<void(int, int)>;
  void SetResizeCallback(ResizeCallback cb) { m_ResizeCallback = cb; }

private:
  GLFWwindow *m_Window = nullptr;
  int m_Width = 0;
  int m_Height = 0;
  bool m_Resized = false;
  ResizeCallback m_ResizeCallback;

  static void FramebufferResizeCallback(GLFWwindow *window, int width,
                                        int height);
};

} // namespace Zoldrix::Core
