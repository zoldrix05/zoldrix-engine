# Zoldrix Renderer

Capa de renderizado experimental sobre **Vulkan**, utilizada por los ejemplos de escritorio del portafolio.

## Implementado

- Instancia Vulkan, selección de GPU y dispositivo lógico.
- Superficie de escritorio mediante GLFW y gestión del swapchain.
- Render pass, framebuffers y buffer de profundidad.
- Buffers de vértices, índices y uniformes; descriptores y push constants.
- Carga de shaders SPIR-V y creación de pipelines.
- Renderizado de mallas y generación de primitivas.
- Dibujo de depuración: líneas, cajas, rayos, esferas, cápsulas, rejilla y ejes, con buffers y descriptores separados por frame simultáneo.
- Espera del frame antes de actualizar sus recursos y semáforos de presentación asociados a cada imagen del swapchain.
- Funciones opcionales de GPU habilitadas según soporte y comprobación de fallos en la ruta de comandos.

El shader de mallas actual aplica iluminación direccional sencilla y color por vértice. Los materiales texturizados, sombras y skybox están pendientes. La prueba gráfica opcional comprueba 120 frames y dos recreaciones del swapchain. La cobertura de fallos de otros componentes del renderizador todavía debe ampliarse.

## Dependencias

- `zoldrix-math` y `zoldrix-core`.
- Vulkan y GLFW para la integración de escritorio.

## Uso

```cpp
#include <zoldrix/renderer/renderer.h>
```

La instancia solicita actualmente Vulkan 1.3. Android todavía no tiene una capa de plataforma implementada. Los ejemplos copian shaders SPIR-V existentes; su recompilación automática desde GLSL está pendiente de integrar.
