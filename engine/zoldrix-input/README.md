# Zoldrix Input

Adaptador de entrada de escritorio utilizado por Robot v1.0. `DesktopInput` lee teclado y ratón mediante GLFW y produce un `FrameInput` independiente de GLFW para la lógica del juego.

Incluye movimiento WASD, pulsaciones únicas de salto/interacción/reinicio/pausa, tecla de correr, desplazamiento del ratón y captura o liberación del cursor. Activa movimiento de ratón sin aceleración del sistema cuando está disponible. Reinicia la referencia del ratón al recuperar foco o cambiar la captura para evitar saltos de cámara.

El soporte de controles táctiles y gamepad sigue pendiente. El módulo depende de GLFW y no depende de `zoldrix-core`.

```cpp
#include <zoldrix/input/input.h>
```
