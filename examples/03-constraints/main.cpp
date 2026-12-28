/**
 * Example 03 — Vulkan Init Test
 *
 * Inicializa Vulkan completo: Instance → Surface → Device → Swapchain.
 * Comprueba la inicialización; todavía no dibuja ni presenta frames.
 */

#include <zoldrix/core/core.h>
#include <zoldrix/renderer/renderer.h>

#include <iostream>

int main() {
  using namespace Zoldrix::Core;
  using namespace Zoldrix::Renderer;

  // ── Ventana ──
  Window window;
  WindowConfig winConfig;
  winConfig.title = "Zoldrix — Vulkan Init Test";
  winConfig.width = 1280;
  winConfig.height = 720;

  if (!window.Init(winConfig)) {
    std::cerr << "Error al crear la ventana\n";
    return 1;
  }

  // ── Vulkan Context ──
  VulkanContext ctx;
  VkContextConfig vkConfig;
  vkConfig.appName = "Vulkan Init Test";
  vkConfig.enableValidation = true;

  if (!ctx.Init(window.GetHandle(), vkConfig)) {
    std::cerr << "Error al inicializar Vulkan\n";
    return 1;
  }

  // Resize callback
  window.SetResizeCallback([&ctx](int w, int h) {
    if (w > 0 && h > 0)
      ctx.OnResize(static_cast<uint32_t>(w), static_cast<uint32_t>(h));
  });

  // ── Loop ──
  TimeStep time;
  float fpsTimer = 0.0f;
  int frameCount = 0;

  std::cout
      << "\nVulkan inicializado correctamente (sin renderizado). Cierra la ventana para salir.\n";

  while (!window.ShouldClose()) {
    // Initialization test only: avoid a busy loop with no submitted frames.
    window.WaitEventsTimeout(1.0 / 60.0);
    time.Update();

    frameCount++;
    fpsTimer += time.DeltaTime();

    if (fpsTimer >= 1.0f) {
      std::cout << "\r  Iteraciones/s: " << frameCount << std::flush;
      frameCount = 0;
      fpsTimer = 0.0f;
    }
  }

  // ── Cleanup ──
  ctx.Shutdown();
  window.Shutdown();

  std::cout << "\nLimpieza completa.\n";
  return 0;
}
