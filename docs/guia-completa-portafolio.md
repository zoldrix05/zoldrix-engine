# Guía Completa — Todo lo que Hicimos en el Portafolio

> **Alcance:** guía de planificación inicial y aprendizaje. Algunas funciones descritas son propuestas, no implementaciones. El renderizador actual usa Vulkan; consulta el [README principal](../README.md) y el [resumen actualizado](portfolio-overview.md) para conocer el estado real.

> Este documento explica paso a paso, como si no supieras nada de programación ni de motores de juegos, todo lo que se creó en tu portafolio y por qué.

---

## Tabla de Contenidos

1. [¿Qué es un portafolio?](#1-qué-es-un-portafolio)
2. [¿Qué es un motor de juegos?](#2-qué-es-un-motor-de-juegos)
3. [¿Qué es Jolt Physics?](#3-qué-es-jolt-physics)
4. [La estructura que creamos](#4-la-estructura-que-creamos)
5. [Las 7 librerías del motor](#5-las-7-librerías-del-motor)
6. [El sistema de build (CMake)](#6-el-sistema-de-build-cmake)
7. [Control de versiones (Git)](#7-control-de-versiones-git)
8. [Los examples y projects](#8-los-examples-y-projects)
9. [Cómo se conecta todo](#9-cómo-se-conecta-todo)
10. [Archivos que creamos](#10-archivos-que-creamos)
11. [Próximos pasos](#11-próximos-pasos)

---

## 1. ¿Qué es un portafolio?

Un **portafolio** es una colección organizada de tus proyectos que demuestra tus habilidades. Es lo que muestras cuando aplicas a un trabajo, subes contenido a YouTube, o publicas en tu página web.

Nuestro portafolio no es un solo proyecto — es un **ecosistema** que contiene:
- Un motor de físicas propio (tu producto central)
- Demos que demuestran lo que el motor puede hacer
- Documentación que explica cómo funciona todo
- Material multimedia (screenshots, videos) para publicar

La carpeta raíz es:
```
/home/zoldrix/Documentos/Portafolio/
```

---

## 2. ¿Qué es un motor de juegos?

Un motor de juegos es el **software base** sobre el que se construyen videojuegos. Piensa en Unity o Unreal Engine — son motores completos. Un motor tiene muchas partes:

| Parte | ¿Qué hace? | Ejemplo real |
|---|---|---|
| **Física** | Simula gravedad, colisiones, fuerzas | Una espada golpea un escudo |
| **Renderizado** | Dibuja todo en pantalla | Los gráficos 3D que ves |
| **Assets** | Carga modelos, texturas, sonidos | Un modelo FBX de un personaje |
| **Animación** | Mueve los huesos del personaje | La animación de caminar |
| **Input** | Lee el teclado, mouse, gamepad | Presionar L1 para hacer parry |
| **Matemáticas** | Vectores, matrices, ángulos | Calcular la dirección de un golpe |
| **Core** | Ventana, bucle de juego | El programa que se ejecuta |

Nosotros no estamos creando un motor desde cero absoluto — estamos **usando Jolt Physics como base** y construyendo encima. Eso es lo inteligente: aprovechar el trabajo de profesionales de la industria (Jolt se usó en Horizon Forbidden West) y enfocarnos en lo que nos importa: **las mecánicas de combate**.

---

## 3. ¿Qué es Jolt Physics?

Jolt Physics es una **librería de simulación física** escrita en C++ por Jorrit Rouwe. Es la misma que se usó en:
- **Horizon Forbidden West** (PlayStation)
- **Death Stranding 2** (PlayStation)
- **Godot Engine** (motor de juegos open source)

Jolt maneja todo lo de bajo nivel:
- Colisiones entre objetos
- Gravedad y fuerzas
- Cuerpos rígidos (un escudo, una espada, un muro)
- Ragdolls (cuando un personaje muere y su cuerpo cae como muñeco)
- Vehículos
- Personajes (character controllers)

Nosotros incorporamos Jolt como **git submodule** dentro de nuestro proyecto. Eso significa que el código fuente de Jolt vive dentro de nuestra carpeta, pero sigue siendo un proyecto separado que podemos actualizar cuando quieran.

**Lo que hace Jolt por nosotros**: la simulación física pesada.
**Lo que hacemos nosotros encima**: sistemas de combate, parry, hitboxes, etc.

---

## 4. La estructura que creamos

Aquí está todo lo que creamos, con explicación de cada carpeta:

```
Portafolio/
│
├── engine/                     👈 TODAS las librerías del motor
│   ├── zoldrix-math/           Matemáticas (vectores, matrices)
│   ├── zoldrix-input/          Control (teclado, mouse, gamepad)
│   ├── zoldrix-animation/      Animación de personajes
│   ├── zoldrix-core/           Ventana y bucle del juego
│   ├── zoldrix-renderer/       Dibujar cosas en pantalla
│   ├── zoldrix-physics/        FÍSICA — aquí vive Jolt
│   └── zoldrix-assets/         Cargar modelos FBX, texturas
│
├── examples/                   👈 Programas SIMPLES que prueban una cosa
│   └── 01-hello-world/         "Hola mundo" con el motor
│
├── projects/                   👈 Demos COMPLEJAS que usan todo el motor
│   ├── parry-system/           Demo del sistema de parry (Sekiro)
│   └── ragdoll-combat/         Demo de combate con ragdolls
│
├── docs/                       👈 Documentación del portafolio
├── website/                    👈 Tu futura página web
├── shared/                     👈 Recursos compartidos (shaders, tools)
│
├── CMakeLists.txt              👈 Instrucciones para compilar TODO
├── README.md                   👈 Presentación del portafolio
└── .gitignore                  👈 Archivos que Git debe ignorar
```

### ¿Por qué está separado así?

**`engine/`** contiene las **librerías** — código que NO se ejecuta solo, sino que otros programas usan.

**`examples/`** son programas **ejecutables simples** que prueban UNA cosa de la librería. Por ejemplo:
- `01-hello-world` → Crear un mundo físico
- `02-collision-test` → Probar que dos objetos colisionan
- `03-constraints` → Probar que dos objetos están conectados (como una bisagra)

**`projects/`** son programas **ejecutables complejos** que usan la librería madura para crear algo impresionante.

La idea es: **primero construyes la librería, luego la pruebas con examples, y finalmente la usas en projects.**

---

## 5. Las 7 librerías del motor

Cada librería es un **módulo independiente** que hace UNA cosa bien. Así es más fácil de mantener, debuggear y entender.

### Diagrama de dependencias

```
                    zoldrix-math          zoldrix-input
                   (GLM wrapper)          (keyboard/mouse)
                   /     |     \              |
                  /      |      \             |
    zoldrix-animation  zoldrix-core    zoldrix-physics
    (skeletal anim)   (ventana/ECS)    (Jolt wrapper)
                         |
                  zoldrix-renderer
                  (OpenGL/GLAD)
                         |
                  zoldrix-assets
                  (FBX/Assimp)
```

Las flechas van de abajo hacia arriba: `zoldrix-assets` depende de `zoldrix-renderer`, que depende de `zoldrix-core`, que depende de `zoldrix-math` y `zoldrix-input`.

### Detalle de cada librería

#### 1. `zoldrix-math` — Matemáticas
- **¿Qué hace?**: Operaciones con vectores (posición, dirección), matrices (transformaciones), quaternions (rotaciones)
- **¿Por qué la necesitamos?**: TODO en un motor de juegos son matemáticas. Mover un personaje = sumar vectores. Rotar una cámara = multiplicar matrices.
- **Third-party**: [GLM](https://github.com/g-truc/glm) — librería estándar para matemáticas en OpenGL, header-only (solo archivos .h, no necesita compilarse)
- **Archivo clave**: `include/zoldrix/math/math.h`

#### 2. `zoldrix-input` — Input
- **¿Qué hace?**: Lee el teclado, mouse y gamepad
- **¿Por qué la necesitamos?**: Para que el jugador pueda controlar el personaje. Presionar L1 = parry. Mover el stick = caminar.
- **Especial para combate**: Input buffering (guardar inputs por unos frames) y combo detection (detectar secuencias de botones)
- **Archivo clave**: `include/zoldrix/input/input.h`

#### 3. `zoldrix-animation` — Animación
- **¿Qué hace?**: Mueve los huesos de un esqueleto 3D para animar personajes
- **¿Por qué la necesitamos?**: El parry requiere sincronización precisa con la animación. Frame 5 = vulnerable, frame 8-12 = ventana de parry, frame 13+ = recuperación.
- **Incluye**: Skeletal animation, blending (mezclar dos animaciones), state machines (idle → attack → parry → stagger)
- **Archivo clave**: `include/zoldrix/animation/animation.h`

#### 4. `zoldrix-core` — Núcleo
- **¿Qué hace?**: Crea la ventana del juego, ejecuta el game loop (el ciclo infinito que actualiza y dibuja el juego), maneja entidades
- **¿Por qué la necesitamos?**: Sin ventana no puedes ver nada. Sin game loop no pasa nada.
- **Third-party**: [GLFW](https://github.com/glfw/glfw) — crea ventanas y maneja input de bajo nivel
- **El game loop**: Cada frame hace: `leer input → actualizar física → actualizar lógica → dibujar`
- **Archivo clave**: `include/zoldrix/core/core.h`

#### 5. `zoldrix-renderer` — Renderizado
- **¿Qué hace?**: Dibuja gráficos 3D usando OpenGL
- **¿Por qué la necesitamos?**: Para VER lo que la física está haciendo. También para el debug renderer que dibuja hitboxes, rayos, etc.
- **Third-party**: [GLAD](https://glad.dav1d.de/) — carga las funciones de OpenGL en tu programa
- **Crítico para el portafolio**: El debug renderer te permite VISUALIZAR las hitboxes del parry, las fuerzas de impacto, etc. Eso es lo que se ve bien en YouTube.
- **Archivo clave**: `include/zoldrix/renderer/renderer.h`

#### 6. `zoldrix-physics` — Física (EL PRINCIPAL)
- **¿Qué hace?**: Wrappea Jolt Physics y añade sistemas de combate encima
- **¿Por qué es la más importante?**: Es tu diferenciador. Cualquiera puede usar Jolt directamente, pero TÚ estás creando un sistema de parry, hitboxes de combate, respuestas de impacto, etc.
- **Third-party**: [Jolt Physics](https://github.com/jrouwe/JoltPhysics) — motor de físicas AAA
- **Lo que añadimos sobre Jolt**:
  - Sistema de parry con ventanas de timing
  - Hitboxes y hurtboxes para combate
  - Hit response (knockback, stagger)
  - Integración con animaciones
- **Archivo clave**: `include/zoldrix/physics.h`

#### 7. `zoldrix-assets` — Carga de Assets
- **¿Qué hace?**: Carga archivos 3D (FBX, OBJ, GLTF), texturas (PNG, JPG) y sonidos
- **¿Por qué la necesitamos?**: Los modelos 3D se crean en Blender/Maya y se exportan como FBX. Esta librería los lee y los convierte en datos que el renderer puede dibujar.
- **Third-party**: 
  - [Assimp](https://github.com/assimp/assimp) — carga 40+ formatos de modelos 3D, incluyendo FBX
  - [stb_image](https://github.com/nothings/stb) — carga texturas PNG/JPG en un solo archivo .h
- **Archivo clave**: `include/zoldrix/assets/assets.h`

---

## 6. El sistema de build (CMake)

### ¿Qué es compilar?

Compilar es transformar tu código C++ (que los humanos leen) en un ejecutable (.exe) que la computadora entiende. No puedes simplemente "correr" un archivo .cpp.

### ¿Qué es CMake?

**CMake** es una herramienta que genera las instrucciones de compilación. Es como un "receta" que dice:
- Qué archivos compilar
- En qué orden
- Qué librerías conectar
- Qué opciones usar

Cada carpeta con código tiene su propio `CMakeLists.txt`.

### ¿Cómo funciona nuestro CMake?

```
CMakeLists.txt (RAÍZ)
├── "Compila todas las librerías del engine"
│   ├── engine/zoldrix-math/CMakeLists.txt      → Crea librería "zoldrix-math"
│   ├── engine/zoldrix-input/CMakeLists.txt      → Crea librería "zoldrix-input"
│   ├── engine/zoldrix-animation/CMakeLists.txt  → Crea librería "zoldrix-animation"
│   ├── engine/zoldrix-core/CMakeLists.txt       → Crea librería "zoldrix-core"
│   ├── engine/zoldrix-renderer/CMakeLists.txt   → Crea librería "zoldrix-renderer"
│   ├── engine/zoldrix-physics/CMakeLists.txt    → Crea librería "zoldrix-physics"
│   └── engine/zoldrix-assets/CMakeLists.txt     → Crea librería "zoldrix-assets"
│
└── "Compila los examples que usan esas librerías"
    └── examples/CMakeLists.txt
        └── "01-hello-world usa zoldrix-physics"
```

El CMake raíz las compila **en orden de dependencias**:
1. Primero `zoldrix-math` y `zoldrix-input` (no dependen de nada)
2. Luego `zoldrix-animation` y `zoldrix-core` (dependen de math/input)
3. Luego `zoldrix-renderer` y `zoldrix-physics` (dependen de core)
4. Finalmente `zoldrix-assets` (depende de renderer y animation)

### ¿Cómo se compila?

```bash
cd /home/zoldrix/Documentos/Portafolio
mkdir build          # Crear carpeta para archivos de compilación
cd build
cmake ..             # Generar instrucciones de compilación
cmake --build .      # Compilar todo
```

### ¿Qué es una librería estática vs interface?

- **Librería estática (.a)**: Tiene código compilado. Se crea cuando hay archivos `.cpp` en `src/`.
- **Librería interface**: Solo tiene headers. No se compila, solo le dice a otros programas "aquí están mis archivos .h".

Actualmente todas nuestras librerías son **interface** porque aún no tienen código `.cpp`. Conforme añadamos implementación, CMake las convertirá automáticamente en librerías estáticas.

---

## 7. Control de versiones (Git)

### ¿Qué es Git?

**Git** es un sistema que guarda el historial de cambios de tu código. Cada vez que haces un "commit", Git toma una foto de TODOS tus archivos en ese momento. Si algo se rompe, puedes volver atrás.

### ¿Qué hicimos con Git?

Inicializamos un repositorio Git en el portafolio e hicimos 3 commits:

| # | Commit | Qué se hizo |
|---|---|---|
| 1 | `Initial commit` | Estructura base del portafolio con `zoldrix-physics` |
| 2 | `Add Jolt Physics as submodule` | Clonamos todo el código de Jolt dentro del proyecto |
| 3 | `Add engine libraries` | Creamos las 6 librerías nuevas y movimos physics a `engine/` |

### ¿Qué es un git submodule?

Un **submodule** es un repositorio Git dentro de otro repositorio Git. Jolt Physics tiene su propio repositorio en GitHub. En vez de copiar su código, le decimos a Git: "incluye este otro repositorio aquí". 

Ventajas:
- Puedes actualizar Jolt a la última versión con `git submodule update`
- No se mezcla tu código con el de Jolt
- Git sabe que es un proyecto separado

Jolt vive en: `engine/zoldrix-physics/thirdparty/JoltPhysics/`

### ¿Qué es .gitignore?

Un archivo que le dice a Git qué archivos NO rastrear. Por ejemplo:
- `build/` — archivos de compilación (son enormes y se regeneran)
- `*.o` — archivos objeto (intermedios de compilación)
- `.vscode/` — configuración de tu editor

---

## 8. Los examples y projects

### Examples (pruebas unitarias)

Son programas **simples** que prueban UNA sola cosa de tu librería:

| Example | ¿Qué prueba? |
|---|---|
| `01-hello-world` | Crear un mundo físico y un cuerpo |
| `02-collision-test` | Dos objetos colisionan |
| `03-constraints` | Dos objetos conectados (bisagra, resorte) |
| `04-character-controller` | Un personaje que camina |

Cada example tiene su propio `main.cpp` y se compila como un ejecutable independiente que linkea contra `zoldrix-physics`.

### Projects (demos complejas)

Son programas **complejos** que demuestran mecánicas completas:

| Project | ¿Qué demuestra? |
|---|---|
| `parry-system` | El sistema de parry completo tipo Sekiro |
| `ragdoll-combat` | Combate con transiciones a ragdoll |

Estos se empiezan DESPUÉS de que la librería esté madura.

---

## 9. ¿Cómo se conecta todo?

```
                    ┌───────────────────┐
                    │    Tu Juego/Demo   │  projects/parry-system
                    └────────┬──────────┘
                             │ usa
                    ┌────────┴──────────┐
                    │  Zoldrix Physics   │  engine/zoldrix-physics
                    │  (tu API propia)   │
                    └────────┬──────────┘
                             │ wrappea
                    ┌────────┴──────────┐
                    │   Jolt Physics     │  thirdparty/JoltPhysics
                    │  (motor base AAA)  │
                    └───────────────────┘
```

**Jolt** hace la simulación pesada (colisiones, gravedad, fuerzas).
**Zoldrix** añade la capa de combate (parry, hitboxes, stagger).
**Tu juego** usa Zoldrix para crear la experiencia completa.

---

## 10. Archivos que creamos

### Documentación

| Archivo | Contenido |
|---|---|
| `README.md` | Presentación del portafolio, arquitectura, cómo compilar |
| `docs/portfolio-overview.md` | Bio, tech stack, tabla de proyectos |
| `docs/project-template.md` | Checklist para crear nuevos proyectos |
| `engine/zoldrix-physics/docs/architecture.md` | Diagrama de capas del motor |
| `engine/zoldrix-physics/docs/jolt-notes.md` | Todos los URLs de Jolt |
| `engine/zoldrix-physics/docs/combat-mechanics.md` | Análisis de parry en Sekiro/DS/ER |
| `engine/zoldrix-physics/docs/devlog/001-setup.md` | Primera entrada del diario de desarrollo |

### Código

| Archivo | Propósito |
|---|---|
| `CMakeLists.txt` (raíz) | Compila todo en orden |
| `engine/*/CMakeLists.txt` (×7) | Compila cada librería |
| `examples/CMakeLists.txt` | Compila los examples |
| `engine/*/include/zoldrix/*/*.h` (×7) | Header público de cada librería |
| `examples/01-hello-world/main.cpp` | Primer programa ejecutable |

### Configuración

| Archivo | Propósito |
|---|---|
| `.gitignore` | Archivos que Git ignora |
| `.gitmodules` | Configuración del submodule de Jolt |

### Total: 35 archivos propios + Jolt Physics completo (24,871 archivos)

---

## 11. Próximos pasos

El orden recomendado para empezar a desarrollar:

1. **Agregar GLM como submodule** → Para tener matemáticas
2. **Agregar GLFW como submodule** → Para tener una ventana
3. **Compilar Jolt** → Verificar que todo funciona
4. **HelloWorld con Jolt** → Tu primer mundo físico funcional
5. **Empezar `zoldrix-math`** → Wrappers de GLM con utilidades
6. **Empezar `zoldrix-core`** → Crear ventana + game loop
7. **Empezar `zoldrix-renderer`** → Dibujar algo en pantalla
8. **Empezar `zoldrix-physics`** → Tu primera hitbox de combate
9. **Primer example funcional** → Dos objetos colisionando visualmente
10. **Iterar** → Cada feature nueva = nuevo example + devlog + video
