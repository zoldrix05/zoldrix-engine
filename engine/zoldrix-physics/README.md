# Zoldrix Physics

Capa de integración en C++ sobre [Jolt Physics](https://github.com/jrouwe/JoltPhysics). Jolt realiza la simulación física; `PhysicsWorld` ofrece una API simplificada para utilizarla desde los ejemplos y futuros juegos.

## Implementado

- Inicialización y cierre de un mundo físico con gravedad configurable.
- Creación de suelo estático, cajas y esferas dinámicas.
- Configuración de masa, fricción y restitución en los cuerpos dinámicos.
- Consulta de transformaciones, posiciones, velocidades y actividad.
- Aplicación de fuerzas e impulsos, cambio de velocidad y eliminación de cuerpos.
- Simulación fija a 60 Hz con acumulador y hasta cuatro pasos por actualización; el exceso de tiempo tras una pausa larga se descarta.
- `ResetSimulationClock` descarta el tiempo acumulado al reanudar una pausa explícita.
- Controlador `CharacterVirtual` de Jolt con cápsula, movimiento, salto, rampas y escalones pequeños; actualizado en el mismo paso fijo.
- Cajas estáticas rotadas con fricción configurable, amortiguación configurable de cajas dinámicas, rayos y barridos de esfera para la cámara.
- Posiciones de presentación interpoladas para el personaje y los cuerpos; salto configurable por altura y aceleración/frenado del controlador.
- Pruebas de regresión para diferentes FPS, pausas, tiempos inválidos y el recorrido del robot.
- Demo `09-falling-cubes`: 20 cubos con gravedad y colisiones.

## Estructura actual

```text
zoldrix-physics/
├── include/zoldrix/physics/
│   ├── physics.h
│   └── physics_world.h
├── src/physics_world.cpp
├── thirdparty/JoltPhysics/
└── docs/
```

La API utilizada por la demo se incluye mediante:

```cpp
#include <zoldrix/physics/physics.h>
```

El archivo `include/zoldrix/physics.h` pertenece al esqueleto inicial y todavía no exporta `PhysicsWorld`.

## Pendiente

- Validación de entradas y manejo de fallos al crear cuerpos.
- Ampliar las consultas físicas y el soporte de varios personajes.
- Ampliar las pruebas a fuerzas, contactos y creación de cuerpos.

Parry, hitboxes de combate y ragdolls son propuestas documentadas; todavía no están implementados en esta capa. La documentación de arquitectura inicial describe esas propuestas.

## Compilar

Desde la raíz del portafolio, tras inicializar los submódulos:

```bash
cmake -S . -B build
cmake --build build --target zoldrix-physics --parallel 2
```

### Control de posición de un cuerpo dinámico

`SetBodyPositionTarget(id, target, ignoreCharacter)` mantiene un cuerpo dinámico cerca de un objetivo mediante velocidad limitada (8 m/s) y compensación de gravedad, aplicada en cada paso fijo de 60 Hz. Conserva colisiones con el escenario; no teletransporta el cuerpo. `ignoreCharacter=true` evita que una caja sujetada empuje a su portador durante los giros. `ClearBodyPositionTarget()` devuelve el cuerpo a su dinámica normal; eliminar el cuerpo también cancela el controlador. Solo puede existir un cuerpo controlado por mundo. Robot 2.0 utiliza esta capacidad; la 1.0 no la activa.
