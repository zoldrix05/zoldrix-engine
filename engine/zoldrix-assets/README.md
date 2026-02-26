# ⚡ Zoldrix Assets

Carga de assets: modelos 3D (FBX, OBJ, GLTF), texturas, audio.

## Incluye

- Carga de modelos 3D vía [Assimp](https://github.com/assimp/assimp)
  - **FBX**, OBJ, GLTF, COLLADA, y 40+ formatos
- Carga de texturas vía [stb_image](https://github.com/nothings/stb)
  - PNG, JPG, HDR, BMP
- Cache de recursos (evitar recargar assets)
- Asset registry centralizado

## Dependencias

- `zoldrix-renderer` (para crear objetos GPU)
- `zoldrix-animation` (para datos de esqueleto)
- [Assimp](https://github.com/assimp/assimp)
- [stb_image](https://github.com/nothings/stb)

## Uso

```cpp
#include <zoldrix/assets/assets.h>
```

## Estado

🔴 En desarrollo inicial
