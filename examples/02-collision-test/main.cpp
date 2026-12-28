/**
 * Example 02 — Window Test
 *
 * Abre una ventana compatible con Vulkan; no dibuja frames.
 */

#include <iomanip>
#include <iostream>
#include <zoldrix/core/core.h>
#include <GLFW/glfw3.h>

int main() {
  using namespace Zoldrix::Core;

  // ── Crear ventana ──
  Window window;
  WindowConfig config;
  config.title = "Zoldrix Engine — Window Test";
  config.width = 1280;
  config.height = 720;

  if (!window.Init(config)) {
    std::cerr << "Error al crear la ventana\n";
    return 1;
  }

  window.SetResizeCallback(
      [](int w, int h) { std::cout << "[Resize] " << w << "x" << h << "\n"; });

  // ── Game loop simple ──
  TimeStep time;
  float fpsTimer = 0.0f;
  int frameCount = 0;

  std::cout
      << "Ventana abierta. Presiona ESC o cierra la ventana para salir.\n";

  while (!window.ShouldClose()) {
    // No renderer runs here: wait for events instead of spinning the CPU.
    window.WaitEventsTimeout(1.0 / 60.0);
    if (glfwGetKey(window.GetHandle(), GLFW_KEY_ESCAPE) == GLFW_PRESS)
      glfwSetWindowShouldClose(window.GetHandle(), GLFW_TRUE);
    time.Update();

    frameCount++;
    fpsTimer += time.DeltaTime();

    // Count event-loop iterations, not rendered frames.
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  Iteraciones/s: " << frameCount << "  |  DeltaTime: " << std::fixed
                << std::setprecision(4) << time.DeltaTime() << "s"
                << std::flush;
      frameCount = 0;
      fpsTimer = 0.0f;
    }
  }

  std::cout << "\n[Window] Cerrada.\n";
  return 0;
}
