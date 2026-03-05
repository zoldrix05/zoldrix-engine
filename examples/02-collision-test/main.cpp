/**
 * Example 02 — Window Test
 *
 * Abre una ventana Vulkan-compatible y muestra FPS.
 */

#include <iomanip>
#include <iostream>
#include <zoldrix/core/core.h>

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
    window.PollEvents();
    time.Update();

    frameCount++;
    fpsTimer += time.DeltaTime();

    // Imprimir FPS cada segundo
    if (fpsTimer >= 1.0f) {
      std::cout << "\r  FPS: " << frameCount << "  |  DeltaTime: " << std::fixed
                << std::setprecision(4) << time.DeltaTime() << "s"
                << std::flush;
      frameCount = 0;
      fpsTimer = 0.0f;
    }
  }

  std::cout << "\n[Window] Cerrada.\n";
  return 0;
}
