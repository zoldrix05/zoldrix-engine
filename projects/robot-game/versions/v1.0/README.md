# Robot — versión 1.0

Primera versión jugable para PC del proyecto del robot, desarrollada sobre Zoldrix Engine en C++ con Vulkan y Jolt. El nombre es provisional. Esta entrega comprende un patio pequeño y una misión completa: recuperar una batería, alimentar un terminal y atravesar una puerta.

## Jugar en CLion

Seleccionar **Robot v1.0 (Juego)** en el selector de ejecución y pulsar Run. Si todavía no aparece, recargar el proyecto CMake. La configuración está en `.run/Robot_v1_0.run.xml` y utiliza el perfil Debug y el directorio `cmake-build-debug/projects/robot-game/versions/v1.0`.

Pulsar **Enter** en la pantalla inicial. La cámara captura el ratón durante el juego; Tab lo libera, Escape abre la pausa y cerrar la ventana termina la aplicación.

| Control | Acción |
|---|---|
| WASD | Moverse con respecto a la cámara |
| Ratón | Girar y elevar la cámara |
| Espacio | Saltar cuando el robot está apoyado |
| Shift izquierdo | Correr |
| E | Recoger la batería o instalarla cerca del terminal |
| Escape / Enter | Pausar / continuar |
| Tab | Liberar o capturar el ratón |
| R | Reiniciar el recorrido |

## Recorrido

1. Ir a la rampa de la izquierda y subir a la plataforma.
2. Acercarse a la batería naranja y pulsar E cuando aparezca el aviso.
3. Llevarla al terminal junto a la puerta y pulsar E.
4. Esperar a que la puerta se eleve y cruzar hacia la zona verde.
5. Aparece la confirmación de recorrido completado. R permite repetirlo.

El patio incluye paredes, una rampa, un obstáculo bajo para saltar y tres cajas dinámicas que se pueden empujar. El robot es un modelo geométrico propio, con cabeza, visor, antena, mochila y extremidades articuladas de forma procedural. No requiere modelos, texturas o tipografías externos.

## Compilar desde la raíz del repositorio

```bash
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug --target robot-game --parallel 2
cd cmake-build-debug/projects/robot-game/versions/v1.0
./robot-game
```

Se necesita `glslc` o `glslangValidator`. Los shaders de esta versión se compilan automáticamente al modificarse. El juego busca `shaders/` junto a su ejecutable; puede iniciarse desde otra carpeta usando su ruta.

## Organización

- `src/game_session.*`: escenario, misión, batería, puerta y estado del recorrido; se prueba sin abrir ventanas.
- `src/game_renderer.*`: robot geométrico, escenario, iluminación, cámara enviada a Vulkan y HUD.
- `src/hud_font.h`: fuente de píxeles propia para las instrucciones.
- `src/main.cpp`: entrada de escritorio, pausa, cámara de seguimiento y ciclo de aplicación.
- `shaders/`: shaders del mundo y de la interfaz.

El controlador de cápsula y las consultas físicas reutilizables viven en `engine/zoldrix-physics`. El adaptador de teclado y ratón vive en `engine/zoldrix-input`. La simulación del personaje comparte el paso fijo de 60 Hz con los cuerpos rígidos.

## Verificación

Desde la raíz, compilar `robot-gameplay-regression` y ejecutar `ctest --test-dir cmake-build-debug -R robot-mission --output-on-failure`. La prueba recorre la misión con movimiento real del controlador: suelo, salto, puerta cerrada, rampa, recogida, entrega, apertura, final y reinicio.

Con `ZOLDRIX_DESKTOP_TESTS=ON`, CTest añade `robot-render`: 150 frames con empuje de una caja, salto, giro de cámara y dos cambios de tamaño. También puede ejecutarse `./robot-game --smoke-test` desde el directorio del ejecutable. Si las capas de Khronos están disponibles, se activa la validación de API; `VK_LAYER_VALIDATE_SYNC=1` habilita además la de sincronización.

## Alcance de la versión 1.0

Versión inicial jugable para PC, con gráficos geométricos, iluminación direccional, niebla y una misión. La historia completa, audio, guardado, animación esquelética, controles táctiles y distribución Android quedan para versiones posteriores. Los perfiles de calidad móvil aún no están implementados.

## Vista del juego

![Robot v1.0 en el patio](media/gameplay-v1.0.png)

## Ajustes de movimiento y cámara

- El robot toma como referencia el movimiento normal sobre suelo seco de **Minecraft Java**, con un bloque equivalente a un metro: caminar **4,317 m/s**, correr **6,908 m/s** (ajuste propio: 60 % más rápido que caminar) y salto de **1,252 m** aproximadamente. Llevar la batería conserva estas velocidades. Se mantiene **Shift** para correr y **Espacio** para saltar; mantener Espacio repite el salto al aterrizar.
- El controlador parte de las reglas de Minecraft y aplica reglas a **20 Hz** con tres subpasos de colisión de Jolt a **60 Hz**: impulso vertical **0,42 bloques/tick**, gravedad **0,08 bloques/tick²** y retención vertical **0,98** después del movimiento. No utiliza un multiplicador artificial para bajar. Retiene **0,546** del impulso horizontal por tick en suelo y **0,91** en aire; el control aéreo es menor y saltar corriendo añade **0,2 bloques/tick** hacia el movimiento. Referencia técnica consultada: [implementación abierta prismarine-physics](https://github.com/PrismarineJS/prismarine-physics/blob/master/index.js), una recreación comunitaria, no código oficial de Mojang. Es una adaptación para nuestro robot y colisiones de Jolt; no incluye hielo, agua, hambre, pociones ni todas las particularidades de Minecraft.
- Las cajas mantienen gravedad de **16 m/s²**, masa **12 kg**, restitución cero, fricción **0,85** y amortiguación lineal/angular **0,7/0,8**. El suelo usa fricción **0,9** y la fuerza máxima de empuje es **220 N**.
- El robot añade un frenado de suelo de **55 m/s²** al soltar las teclas para reducir el deslizamiento, conservando el impulso en el aire. Las piernas se animan a partir de la distancia realmente recorrida, con una fase de apoyo del pie y otra de elevación; se detienen al quedar bloqueado y durante el salto. La velocidad y el frenado del juego son ajustes propios sobre la referencia.
- El robot y las cajas se dibujan con posiciones interpoladas entre pasos físicos. La interacción sigue utilizando las posiciones reales de Jolt.
- La cámara sigue ese movimiento interpolado, suaviza el anclaje y los ángulos con una respuesta independiente de los FPS, y comprueba obstáculos mediante una esfera de 20 cm. El radio se acorta frente a paredes y geometría estática; las cajas móviles no empujan la cámara hacia el torso del robot. Si una caja oculta al personaje, lo tapa de forma natural, sin rayos X ni siluetas. Cuando una pared deja demasiado poco espacio, la cámara busca un encuadre por arriba o por un lado antes de acercarse al torso. Se comprueba además que la cámara no termine dentro de una caja alta y se recupera la altura suavemente al despejarse.
- La captura del ratón utiliza movimiento sin aceleración del sistema cuando GLFW y la plataforma lo permiten. La sensibilidad se aplica al desplazamiento del ratón y no se multiplica por el tiempo de frame.

La prueba `robot-motion` comprueba interpolación a 144 FPS, frenado de cajas, respuesta de cámara a correcciones de posición, giro equivalente a 60/144 FPS y colisiones de cámara. La prueba `robot-mission` también compara la trayectoria del salto con la referencia de 20 Hz, mide ambas velocidades, frenado, impulso al saltar corriendo, repetición al mantener Espacio y equivalencia a 30/144 FPS.



## Estado

Versión 1.0 cerrada. Su código y recursos propios se conservan aquí; las funciones nuevas se desarrollan en `../v2.0/`. Ambas versiones utilizan las bibliotecas compartidas de `engine/`.
