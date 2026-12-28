# Zoldrix — Portafolio de desarrollo de videojuegos

Motor experimental en **C++17**, con renderizado **Vulkan** e integración de físicas **Jolt**. El repositorio reúne módulos del motor, ejemplos ejecutables y documentación de desarrollo.

La contribución propia incluye la organización del motor, la capa de renderizado Vulkan, la integración de recursos y la API `PhysicsWorld`. La simulación física la proporciona Jolt; las matemáticas, ventanas e importación de modelos se apoyan en GLM, GLFW y Assimp.

## Estado actual

| Componente | Implementado | Pendiente |
|---|---|---|
| Matemáticas | Tipos GLM, transformaciones e interpolación | Ampliar utilidades según las necesidades del juego |
| Core | Ventanas GLFW y medición del tiempo | Escenas y bucle de aplicación compartido |
| Renderizado | Inicialización Vulkan, swapchain, profundidad, buffers, descriptores, shaders, mallas y dibujo de depuración | Materiales, sombras y más cobertura de pruebas |
| Física | Capa sobre Jolt, paso fijo a 60 Hz, controlador de cápsula y consultas de rayos | Ampliar consultas e interacciones |
| Recursos | Importación de modelos con Assimp y carga de texturas con stb_image a Vulkan | Integración de materiales y caché |
| Entrada | Adaptador de teclado y ratón para PC, con pulsaciones y captura del cursor | Controles táctiles y gamepad |
| Animación | Estructura del módulo | Esqueletos, reproducción y mezclado |

La plataforma implementada es escritorio mediante GLFW. Android es un objetivo futuro: todavía faltan su capa de plataforma, controles táctiles y empaquetado. Los ejemplos son demostraciones manuales. CTest incluye pruebas de regresión de física, transformaciones de modelos y carga de recursos Vulkan, además de una prueba gráfica opcional con cambios de tamaño.

## Estructura

```text
Portafolio/
├── engine/                  # Módulos del motor y dependencias externas
│   ├── zoldrix-math/        # Tipos y utilidades sobre GLM
│   ├── zoldrix-core/        # Ventana GLFW y medición del tiempo
│   ├── zoldrix-renderer/    # Renderizado Vulkan y dibujo de depuración
│   ├── zoldrix-physics/     # Integración de Jolt mediante PhysicsWorld
│   ├── zoldrix-assets/      # Modelos y texturas
│   ├── zoldrix-animation/   # Estructura preparada; implementación pendiente
│   └── zoldrix-input/       # Entrada de escritorio para el juego
├── examples/                # Nueve demostraciones ejecutables
├── projects/                # Robot v1.0 y propuestas anteriores
├── website/                 # Reservado para una futura web; actualmente vacío
├── shared/                  # Modelos y shaders compartidos
└── docs/                    # Estado del portafolio y guías de aprendizaje
```

## Tecnologías

- **C++17** y **CMake**.
- **Vulkan** para gráficos; la instancia solicita actualmente Vulkan 1.3.
- [GLFW](https://github.com/glfw/glfw) para ventanas y superficies de escritorio.
- [GLM](https://github.com/g-truc/glm) para matemáticas.
- [Jolt Physics](https://github.com/jrouwe/JoltPhysics) para simulación física.
- [Assimp](https://github.com/assimp/assimp), configurado para importar OBJ, FBX y glTF.
- [stb_image](https://github.com/nothings/stb) para decodificar imágenes.

## Compilar y ejecutar

Se necesitan un compilador C++17, CMake compatible con las dependencias incluidas, herramientas de compilación y los archivos de desarrollo de Vulkan y del sistema de ventanas. En Linux, la configuración actual de GLFW habilita X11 y Wayland, por lo que requiere sus dependencias de desarrollo.

```bash
git submodule update --init --recursive
cmake -S . -B build
cmake --build build --parallel 2
```

Desde la raíz del repositorio, ejecutar un ejemplo con su directorio de recursos como directorio de trabajo:

```bash
cd build/examples
./09-falling-cubes
```

En entornos con varias configuraciones, la ubicación del ejecutable puede variar. Los ejemplos gráficos requieren una sesión gráfica y un dispositivo Vulkan compatible. Se distribuyen shaders SPIR-V ya compilados en `shared/shaders`; recompilar el proyecto no regenera automáticamente esos shaders al editar GLSL.

Consulta el [catálogo de ejemplos](examples/README.md) para conocer los nombres de los ejecutables y las carpetas que los contienen.

## Pruebas

```bash
ctest --test-dir build --output-on-failure
```

La prueba de recursos Vulkan necesita un dispositivo compatible y se omite si no puede inicializar Vulkan o no encuentra dispositivos. Para incluir la prueba de presentación, que requiere una sesión gráfica:

```bash
cmake -S . -B build -DZOLDRIX_DESKTOP_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Con las capas de validación de Khronos instaladas, `VK_LAYER_VALIDATE_SYNC=1` activa la validación de sincronización durante la prueba gráfica. Consulta [tests/README.md](tests/README.md) para conocer la cobertura y las limitaciones.

## Juego — Robot v1.0

[Robot v1.0](projects/robot-game/versions/v1.0/README.md) es la primera entrega jugable para PC: robot geométrico, movimiento y salto con Jolt, cámara en tercera persona, rampas, cajas dinámicas e interacción con una batería que alimenta una puerta. Incluye menú, pausa, reinicio, instrucciones en pantalla y final del recorrido.

En CLion se ejecuta seleccionando **Robot v1.0 (Juego)**. Su código cerrado está en `projects/robot-game/versions/v1.0/`. La dirección narrativa futura explora el deseo y el consumo mediante un mundo de robots tras la extinción humana; esta entrega establece la base jugable y no desarrolla todavía esa historia completa.

[Robot v2.0](projects/robot-game/versions/v2.0/README.md) está en desarrollo en `projects/robot-game/versions/v2.0/`, con ejecución independiente **Robot v2.0 (Desarrollo)**. Su primer incremento incorpora agarrar/soltar cajas con F, una placa de presión con relé, un almacén conectado al patio, un punto de control y una zona eléctrica. La [organización e historial](projects/robot-game/README.md) distingue la 1.0 cerrada de los avances y pendientes de la 2.0.


Las demos de parry y ragdoll son propuestas anteriores conservadas como referencia. Android y sus perfiles de calidad requieren trabajo y mediciones posteriores.

## Documentación

- [Resumen del portafolio](docs/portfolio-overview.md).
- [Ejemplos disponibles](examples/README.md).
- [Integración de físicas](engine/zoldrix-physics/README.md).
- [Guía inicial del proyecto](docs/guia-completa-portafolio.md), conservada como material de planificación y aprendizaje.
