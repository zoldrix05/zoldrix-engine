# Zoldrix Core

Servicios básicos de escritorio para el motor.

## Implementado

- Creación, cierre y consulta del estado de una ventana GLFW.
- Procesamiento de eventos y notificación de cambios de tamaño.
- Medición de tiempo entre frames, tiempo transcurrido y FPS mediante `TimeStep`.

Cada ejemplo implementa su propio bucle de aplicación. `TimeStep::Reset` permite descartar el tiempo transcurrido durante una pausa. La simulación fija con acumulador se implementa en `PhysicsWorld`. Un bucle compartido, el ECS, la gestión de escenas y la capa de plataforma Android están pendientes.

## Dependencias

- `zoldrix-math`, `zoldrix-input` y GLFW, según la configuración CMake.

## Uso

```cpp
#include <zoldrix/core/core.h>
```
