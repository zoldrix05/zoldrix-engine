# Resumen del portafolio

Portafolio técnico de desarrollo de videojuegos en C++, centrado actualmente en un motor experimental con Vulkan y una capa de integración de Jolt Physics.

## Trabajo propio y dependencias

El trabajo propio comprende la arquitectura modular, la capa de renderizado Vulkan, la integración de modelos y texturas, la API `PhysicsWorld` y los ejemplos. GLM aporta las operaciones matemáticas; GLFW, las ventanas; Assimp y stb_image, la importación de recursos; Jolt, la simulación física.

## Estado verificable

| Área | Estado |
|---|---|
| Renderizado Vulkan | Implementado y utilizado en ejemplos de escritorio |
| Integración Jolt | Implementada; paso fijo a 60 Hz y demo de 20 cubos con gravedad |
| Modelos | Cargador Assimp y ejemplo con modelos OBJ |
| Texturas | Cargador implementado; materiales texturizados pendientes de integrar en las demos |
| Entrada | Teclado y ratón de escritorio, pulsaciones y captura del cursor |
| Animación | Robot articulado procedural en el juego; animación esquelética pendiente |
| Parry y ragdoll | Propuestas documentadas, sin código de juego |
| Robot v1.0 | Patio jugable, controlador, batería, puerta, pausa, reinicio y final de misión |
| Android | Pendiente |
| Web del portafolio | Pendiente; carpeta vacía |
| Pruebas automáticas | Regresiones de física, modelos y recursos Vulkan; presentación gráfica opcional |

Los ejemplos muestran avances técnicos. Robot v1.0 reúne esos sistemas en una misión jugable pequeña; la campaña narrativa completa sigue pendiente. Las cifras de FPS del historial corresponden a observaciones previas y no permiten comparar rendimiento sin documentar hardware, configuración y condiciones de prueba.

## Dirección creativa

La idea actual explora una Tierra posterior a la extinción humana, habitada por robots. El conflicto del deseo y el consumo se comunicaría mediante escenarios, mejoras del protagonista y consecuencias visibles de sus acciones. Se busca narrativa ambiental, con una identidad propia.

La versión 1.0 implementa el primer patio con movimiento, cámara, batería y puerta. El siguiente desarrollo narrativo puede incorporar una mejora del robot con un coste observable. La historia completa y su desenlace siguen abiertos.

## Presentación pública

La [entrada principal del repositorio](../README.md) y el [catálogo de ejemplos](../examples/README.md) describen las funciones disponibles. Aún faltan capturas, un vídeo de demostración y una versión distribuible para acompañar una presentación pública del proyecto.
