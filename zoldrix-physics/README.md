# ⚡ Zoldrix Physics

Librería de físicas personalizada construida sobre [Jolt Physics](https://github.com/jrouwe/JoltPhysics), enfocada en mecánicas de combate de juegos AAA.

## Objetivo

Crear una capa de abstracción y extensión sobre Jolt que facilite implementar:

- **Sistemas de parry** (Sekiro, Dark Souls, Elden Ring)
- **Combate cuerpo a cuerpo** con respuestas físicas realistas
- **Ragdoll dinámico** para reacciones de daño
- **Hitboxes y hurtboxes** con detección precisa de colisiones

## Arquitectura

```
zoldrix-physics/
├── include/zoldrix/      # API pública
│   ├── physics.h          # Header principal
│   ├── collision/         # Detección de colisiones
│   ├── dynamics/          # Cuerpos rígidos, fuerzas
│   └── combat/            # Extensión de combate (parry, hitbox, etc.)
├── src/                   # Implementación
├── thirdparty/JoltPhysics # Jolt como submodule
└── tests/                 # Tests unitarios
```

## Dependencias

- **Jolt Physics** (incluido como git submodule)
- C++17 compiler (GCC 9+, Clang 10+, MSVC 2019+)
- CMake 3.16+

## Compilar

```bash
# Desde la raíz del portafolio
mkdir build && cd build
cmake ..
cmake --build . --target zoldrix-physics
```

## Estado

🔴 En desarrollo inicial
