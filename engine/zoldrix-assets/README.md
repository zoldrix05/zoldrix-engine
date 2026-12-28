# Zoldrix Assets

Integración de modelos y texturas para el renderizador Vulkan.

## Implementado

- Importación de mallas mediante Assimp: posiciones, normales, coordenadas UV, colores e índices.
- Importadores OBJ, FBX y glTF habilitados en CMake.
- Transformaciones acumuladas de los nodos, conservadas por instancia de malla hasta el dibujo.
- Carga de mallas a buffers de la GPU.
- Decodificación de imágenes mediante stb_image y creación de imagen, vista y sampler Vulkan.

El ejemplo `08-model-loader` demuestra la carga de modelos OBJ. Los materiales y animaciones todavía no están integrados. La caché de recursos, el registro centralizado y la carga de audio están pendientes. El cargador de texturas comprueba los errores de Vulkan y libera recursos parciales al fallar. El parámetro opcional `anisotropyEnabled` solo debe activarse si esa función está habilitada en el dispositivo lógico; el nivel se limita a la capacidad de la GPU. La textura de salida debe estar vacía y solo se modifica al completar la carga.

## Dependencias

- `zoldrix-renderer` y `zoldrix-animation`, según la configuración CMake.
- Assimp y stb_image.

## Uso

```cpp
#include <zoldrix/assets/assets.h>
```
