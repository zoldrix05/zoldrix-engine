# Robot 2.0 — desarrollo

Primer incremento de la segunda versión: restaurar la energía de una instalación y salir. Conserva el salto, movimiento, cámara y frenado aprobados en la 1.0, y añade manipulación de cajas y una placa de presión. La versión 1.0 sigue disponible por separado.

## Ejecutar

En CLion, recargar CMake y elegir **Robot v2.0 (Desarrollo)**. Pulsar Enter para comenzar.

Desde la raíz del repositorio:

```bash
cmake -S . -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-debug --target robot-game-v2 --parallel 2
./cmake-build-debug/projects/robot-game/versions/v2.0/robot-game-v2
```

El ejecutable encuentra sus shaders junto a él, sin depender de la carpeta de trabajo.

## Controles

| Control | Acción |
|---|---|
| WASD / ratón | Movimiento / cámara |
| Espacio / Shift | Saltar / correr |
| F | Agarrar una caja cercana de frente / soltarla |
| E | Recoger la batería / instalarla |
| Esc / Enter | Pausa / continuar |
| Tab | Liberar o capturar el ratón |
| R | Reiniciar todo el nivel, incluido el relé y el punto de control |

Solo se puede llevar una caja, y no se puede agarrar otra mientras se lleva la batería. Mientras se sujeta una caja se excluye la colisión con el propio robot para evitar que lo empuje durante los giros. Las cajas siguen siendo cuerpos físicos: no se teletransportan a las manos. Se usa un controlador de velocidad limitado, evaluado a 60 Hz. Se sueltan si una pared impide mantenerlas delante o quedan demasiado lejos. F las suelta, sin lanzarlas.

## Recorrido

1. **Almacén:** agarrar con F una caja cercana, llevarla al centro de la placa naranja y soltarla. Debe reposar sobre la placa durante 0,4 segundos. Estar de pie sobre ella o sostener una caja en el aire no activa el relé.
2. La señal verde confirma la activación. El relé conserva la energía hasta reiniciar y abre la primera puerta, incluso si luego se retira la caja.
3. **Patio de energía:** cruzar para activar el punto de control. La zona naranja de la derecha es eléctrica: tocarla por el suelo devuelve al punto de control. Saltarla es posible. El punto de control solo dura durante la partida; no guarda una partida en disco.
4. Subir por la rampa izquierda, recoger la batería con E, llevarla al terminal y volver a pulsar E.
5. **Salida:** cruzar la segunda puerta y llegar a la zona verde.

## Organización y verificación

- `src/`: código propio de esta versión; `game_session` se prueba sin ventana.
- `shaders/`: recursos Vulkan propios.
- `tests/`: recorrido, manipulación, placa, peligros y reinicio.
- `media/`: capturas de esta versión.
- `../../CHANGELOG.md`: alcance completado y tareas pendientes para cerrar la 2.0.

```bash
cmake --build cmake-build-debug --target robot-v2-regression --parallel 2
ctest --test-dir cmake-build-debug -R robot-v2 --output-on-failure
```

Con `ZOLDRIX_DESKTOP_TESTS=ON` también se ejecuta `robot-v2-render`: arranque, agarre, traslado y suelta de caja, salto, giro de cámara y cambios de tamaño. Las pruebas de la 1.0 se mantienen para comprobar compatibilidad con el motor compartido.

Esta entrega inicia la 2.0. Aún faltan audio, una ambientación más elaborada y ampliar los acertijos hasta la duración propuesta de 10–15 minutos.

## Vista del primer incremento

![Almacén y placa de presión](media/gameplay-v2.0.png)
