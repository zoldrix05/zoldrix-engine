# 🎮 Portafolio — Game Development & Physics Engine

Portafolio de desarrollo de videojuegos centrado en un motor de físicas propio y mecánicas de combate AAA.

## Arquitectura

```
Portafolio/
├── engine/                  # Librerías del motor
│   ├── zoldrix-math/        # Vectores, matrices, quaternions (GLM)
│   ├── zoldrix-core/        # Ventana, game loop, ECS (GLFW)
│   ├── zoldrix-renderer/    # OpenGL, shaders, debug draw (GLAD)
│   ├── zoldrix-physics/     # Colisiones, combate (Jolt Physics)
│   ├── zoldrix-assets/      # FBX, OBJ, texturas (Assimp + stb)
│   ├── zoldrix-animation/   # Skeletal animation, blending
│   └── zoldrix-input/       # Keyboard, mouse, gamepad
├── examples/                # Tests de features individuales
├── projects/                # Demos complejas (parry, ragdoll...)
├── website/                 # Página web del portafolio
└── shared/                  # Recursos compartidos
```

## Tech Stack

- **Lenguaje**: C++17
- **Física**: [Jolt Physics](https://github.com/jrouwe/JoltPhysics)
- **Assets**: [Assimp](https://github.com/assimp/assimp) + [stb_image](https://github.com/nothings/stb)
- **Gráficos**: OpenGL (vía GLAD)
- **Ventana**: [GLFW](https://github.com/glfw/glfw)
- **Matemáticas**: [GLM](https://github.com/g-truc/glm)
- **Build System**: CMake 3.16+

## Compilar

```bash
git submodule update --init --recursive
mkdir build && cd build
cmake ..
cmake --build .
```

## Contacto

- **YouTube**: _Próximamente_
- **Web**: _Próximamente_
