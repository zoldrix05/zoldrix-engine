# Pruebas de regresión

Compilar normalmente y ejecutar `ctest --test-dir build --output-on-failure` desde la raíz.

- `physics-fixed-step`: compara la caída de un cuerpo a 30, 60, 120 y 144 FPS; comprueba acumulación fraccionaria, reinicio tras pausa, tiempos inválidos y recuperación limitada tras un bloqueo.
- `model-hierarchy`: importa un glTF con dos instancias de una malla y transformaciones anidadas de traslación, rotación y escala. Comprueba las matrices acumuladas y un archivo inexistente.
- `vulkan-resources`: carga una textura real en Vulkan y comprueba el contrato de propiedad. En Linux, inyecta fallos en creación, asignación, enlace, mapeo, grabación, envío y espera; cuenta los recursos para detectar fugas. También simula ausencia de memoria compatible, anisotropía no disponible y un límite de anisotropía inferior a 16. Necesita un dispositivo Vulkan; devuelve el código de omisión 77 si no puede crear la instancia o no hay dispositivos.
- `render-frames-and-resize`: opcional, requiere una sesión gráfica. Renderiza 120 frames con recursos de depuración independientes por frame y recrea el swapchain dos veces. Se habilita con `cmake -S . -B build -DZOLDRIX_DESKTOP_TESTS=ON`, seguido de recompilación. Si las capas de Khronos están disponibles, usa `VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build --output-on-failure` para comprobar sincronización. La prueba falla si aparecen mensajes `VUID-`, `SYNC-HAZARD` o `Validation Error`.

`robot-mission` comprueba el recorrido completo de Robot v1.0 sin abrir una ventana. `robot-render`, disponible con las pruebas de escritorio, renderiza 150 frames del juego y cambia el tamaño de su ventana dos veces.

La textura TGA y el glTF de `fixtures/` son recursos mínimos creados para estas pruebas. Los fallos se inyectan únicamente en el ejecutable de pruebas Linux mediante las opciones `--wrap` del enlazador; no alteran el motor ni las demos.

La prueba de presentación comprueba ejecución y validación de API, no la apariencia visual. No sustituye pruebas en Android ni en otras GPU. Las capas de validación son opcionales y se informa en la salida si no están disponibles.

`robot-motion` comprueba el movimiento visual entre pasos físicos, el reinicio de la interpolación al teletransportar, la distancia de frenado de una caja, el seguimiento de cámara amortiguado, la sensibilidad de ratón independiente de los FPS y la colisión de cámara con obstáculos. `robot-render` incluye empuje, salto y giro de cámara en su recorrido gráfico automático.

La prueba del salto exige una altura próxima a 1,25 m y una trayectoria equivalente a la referencia de 20 Hz. `robot-motion` también reproduce una caja entre la cámara y el robot para comprobar que no se colapse la distancia, y una caja alta en la posición de la cámara para comprobar que esta se eleva fuera de la geometría.

## Versiones del robot

Las pruebas de la 1.0 están en `projects/robot-game/versions/v1.0/tests/` y mantienen sus nombres `robot-mission` y `robot-motion`. La nueva `robot-v2-mission`, en `projects/robot-game/versions/v2.0/tests/`, comprueba el controlador de cajas a 30/144 FPS, colisiones con paredes, agarre, suelta, activación exclusiva de la placa con una caja apoyada, relé persistente, puerta, punto de control, peligro eléctrico, batería, salida y reinicio. `robot-v2-render` añade el recorrido gráfico de la 2.0 cuando se habilitan las pruebas de escritorio.

Ambas versiones compilan recursos y ejecutables en carpetas diferentes. Los tests de una versión solo enlazan su biblioteca de juego.
