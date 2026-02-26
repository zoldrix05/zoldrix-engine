# Guía Completa de Jolt Physics en Español

> Todo lo que necesitas saber sobre Jolt Physics, explicado desde cero. Basado en la documentación oficial y la charla GDC de Jorrit Rouwe.

---

## Tabla de Contenidos

1. [¿Qué es Jolt Physics?](#1-qué-es-jolt-physics)
2. [Historia y uso en la industria](#2-historia-y-uso-en-la-industria)
3. [Filosofía de diseño](#3-filosofía-de-diseño)
4. [Conceptos fundamentales de física en juegos](#4-conceptos-fundamentales-de-física-en-juegos)
5. [Cuerpos (Bodies)](#5-cuerpos-bodies)
6. [Formas (Shapes)](#6-formas-shapes)
7. [Constraints (Restricciones)](#7-constraints-restricciones)
8. [Detección de colisiones](#8-detección-de-colisiones)
9. [Character Controllers](#9-character-controllers)
10. [Soft Bodies y pelo](#10-soft-bodies-y-pelo)
11. [Ragdolls](#11-ragdolls)
12. [Vehículos](#12-vehículos)
13. [El paso de simulación](#13-el-paso-de-simulación)
14. [Convenciones y límites](#14-convenciones-y-límites)
15. [Mundos grandes y doble precisión](#15-mundos-grandes-y-doble-precisión)
16. [Simulación determinista](#16-simulación-determinista)
17. [Multithreading](#17-multithreading)
18. [Estructura del código fuente](#18-estructura-del-código-fuente)
19. [Cómo compilar Jolt](#19-cómo-compilar-jolt)
20. [Relevancia para nuestro proyecto](#20-relevancia-para-nuestro-proyecto)
21. [Recursos y enlaces](#21-recursos-y-enlaces)

---

## 1. ¿Qué es Jolt Physics?

**Jolt Physics** es una librería de **simulación física** y **detección de colisiones** escrita en C++17. Fue creada por **Jorrit Rouwe**, un ingeniero de Guerrilla Games (los creadores de Horizon).

Es una de las librerías de física más modernas y performantes que existen. Sus características principales:

- **Multi-core friendly**: Diseñada desde el principio para aprovechar múltiples CPUs
- **Determinista**: La misma entrada siempre produce la misma salida
- **Sin dependencias externas**: Solo usa la Standard Template Library (STL) de C++
- **Sin RTTI ni excepciones**: Más rápida y compatible con consolas de juegos
- **Licencia MIT**: Puedes usarla gratis, incluso en juegos comerciales

---

## 2. Historia y uso en la industria

### Origen

Jolt empezó como un **proyecto personal de aprendizaje** de Jorrit Rouwe. Con el tiempo, evolucionó hasta convertirse en el motor de físicas que se usó en producción en Guerrilla Games.

### Juegos y motores que usan Jolt

| Juego/Motor | Desarrollador | Notas |
|---|---|---|
| **Horizon Forbidden West** | Guerrilla Games | AAA PlayStation exclusive |
| **Death Stranding 2: On the Beach** | Kojima Productions | Reemplazó el motor de físicas anterior |
| **Godot Engine** | Comunidad open source | Motor de juegos completo, usa Jolt como backend de física |
| **Source Engine** (VPhysics-Jolt) | Comunidad | Reemplazo de VPhysics (Havok) |

### Charla GDC

En la **GDC 2022**, Jorrit dio la charla **"Architecting Jolt Physics for Horizon Forbidden West"** donde explica la arquitectura interna en detalle:
- [Slides con notas](https://jrouwe.nl/architectingjolt/ArchitectingJoltPhysics_Rouwe_Jorrit_Notes.pdf)
- [Video](https://gdcvault.com/play/1027891/Architecting-Jolt-Physics-for-Horizon)

---

## 3. Filosofía de diseño

Jorrit creó Jolt para resolver problemas que tenía con otros motores de física existentes:

### Acceso concurrente

> "Los juegos hacen más que simular física. Estas cosas pasan en múltiples hilos."

- **Cargar/descargar** secciones del mundo en segundo plano, sin bloquear la simulación
- **Queries de colisión** (como raycasting) pueden ejecutarse en paralelo con la simulación
- Los cambios a un cuerpo son **inmediatamente visibles** en el mismo hilo, y eventualmente consistentes en otros hilos

### No despertar cuerpos accidentalmente

En otros motores, cuando cargas una sección del mundo, los cuerpos cercanos se "despiertan" (empiezan a simularse) aunque no necesiten mostrarse. Esto consume rendimiento innecesariamente.

En Jolt:
- Los cuerpos **no se despiertan automáticamente** al crearlos
- Los cuerpos vecinos **no se despiertan** cuando se eliminan cuerpos cercanos
- Puedes activar el despertar manual si lo necesitas

### Simulación determinista

La simulación produce **exactamente el mismo resultado** si le das la misma entrada. Esto es fundamental para:
- **Netcode**: En juegos online, puedes enviar solo los inputs y la simulación se replica exactamente
- **Replays**: Puedes grabar solo los inputs y reproducir todo el juego
- **Debugging**: El mismo bug se puede reproducir exactamente

---

## 4. Conceptos fundamentales de física en juegos

Antes de entrar en Jolt, necesitas entender estos conceptos:

### Cuerpo rígido (Rigid Body)

Un objeto sólido que no se deforma. Una espada, un muro, una roca. Tiene:
- **Posición**: Dónde está
- **Rotación**: Cómo está orientado
- **Velocidad**: Qué tan rápido se mueve (lineal y angular)
- **Masa**: Qué tan pesado es
- **Forma**: Su geometría de colisión

### Colisión

Cuando dos cuerpos se superponen, el motor de físicas los detecta y los empuja fuera para que no se atraviesen. Este proceso tiene dos fases:

1. **Broad Phase**: Comprobación rápida y aproximada usando cajas delimitadoras (Bounding Boxes). Descarta rápidamente pares de objetos que claramente no están cerca.
2. **Narrow Phase**: Comprobación detallada y exacta entre las formas reales de los objetos para determinar si realmente colisionan.

### Constraint (Restricción)

Una regla que conecta dos cuerpos. Ejemplos:
- **Bisagra**: Las dos hojas de una puerta conectadas por una bisagra
- **Resorte**: Dos objetos conectados por un elástico
- **Fijo**: Dos objetos pegados (como un arma en la mano de un personaje)

### Raycast

Lanzar un "rayo" invisible desde un punto en una dirección y detectar con qué colisiona primero. Se usa para:
- Disparar armas
- Detectar si el jugador está mirando a un objeto
- Comprobar si hay suelo debajo del personaje

### Integración numérica

En cada frame, el motor calcula las nuevas posiciones de todos los objetos aplicando fuerzas, gravedad y colisiones. Este proceso se llama **integración** (porque está integrando las ecuaciones de movimiento en el tiempo).

---

## 5. Cuerpos (Bodies)

### Tipos de cuerpos

Jolt tiene 3 tipos de cuerpos:

| Tipo | ¿Se mueve? | ¿Responde a fuerzas? | Uso típico |
|---|---|---|---|
| **Static** | ❌ No | ❌ No | El suelo, muros, plataformas |
| **Dynamic** | ✅ Sí | ✅ Sí | Una caja que cae, una espada lanzada |
| **Kinematic** | ✅ Sí | ❌ No | Un ascensor, una plataforma móvil |

**Static**: No se mueve nunca. No tiene datos de movimiento (ahorra memoria). Si necesitas que se empiece a mover después, configura `mAllowDynamicOrKinematic = true` al crearlo.

**Dynamic**: Se mueve por fuerzas, gravedad, colisiones. Es el tipo más común para objetos que interactúan con el mundo.

**Kinematic**: Se mueve, pero TÚ controlas su velocidad directamente. No le afecta la gravedad ni las colisiones lo empujan. Es como un objeto "animado" que empuja a los demás pero no se deja empujar.

### Ciclo de vida de un Body

```
BodyInterface::CreateBody()    → Crear el cuerpo (NO lo añade al mundo)
BodyInterface::AddBody()       → Añadirlo al mundo (empieza a simularse)
    ... el juego corre ...
BodyInterface::RemoveBody()    → Quitarlo del mundo (deja de simularse)
BodyInterface::DestroyBody()   → Liberar la memoria
```

> **Importante**: NO puedes usar `new` ni `delete` con los Bodies. Siempre usa las funciones de `BodyInterface`.

### Carga masiva de objetos

Para cargar muchos objetos a la vez (como una sección entera del mundo):

```
BodyInterface::AddBodiesPrepare()   → Prepara los cuerpos (puede hacerse en segundo plano)
BodyInterface::AddBodiesFinalize()  → Los añade al mundo atómicamente
```

Esto es útil para **streaming** de niveles (cargar partes del mundo mientras el jugador camina).

### Sleeping (Dormir)

Los cuerpos que no se mueven entran en modo **sleep** para ahorrar CPU. Un cuerpo dormido:
- No se simula
- No consume CPU
- Se despierta cuando algo lo golpea o cuando lo fuerzas manualmente

---

## 6. Formas (Shapes)

Las formas definen la **geometría de colisión** de un cuerpo. Jolt soporta estas formas:

### Formas primitivas

| Forma | Descripción | Costo | Uso típico |
|---|---|---|---|
| **Sphere** | Esfera | ⭐ Muy barato | Pelotas, balas |
| **Box** | Caja | ⭐ Muy barato | Cajas, edificios simples |
| **Capsule** | Cilindro con semiesferas | ⭐ Barato | Personajes, extremidades |
| **Tapered Capsule** | Cápsula que se estrecha | ⭐ Barato | Dedos, objetos cónicos |
| **Cylinder** | Cilindro | ⭐ Barato | Pilares, ruedas |
| **Tapered Cylinder** | Cilindro que se estrecha | ⭐ Barato | Conos, embudos |

### Formas complejas

| Forma | Descripción | Costo | Uso típico |
|---|---|---|---|
| **Convex Hull** | Envolvente convexa de puntos | ⭐⭐ Moderado | Rocas, objetos irregulares |
| **Mesh** | Triángulos arbitrarios | ⭐⭐⭐ Caro | Terreno detallado, nivel completo |
| **Height Field** | Mapa de alturas | ⭐⭐ Moderado | Terreno abierto |
| **Plane** | Plano infinito | ⭐ Barato | Suelo simple |

### Formas compuestas

| Forma | Descripción | Uso típico |
|---|---|---|
| **Compound** | Varias formas juntas | Un personaje con hitbox para torso, cabeza, brazos |

### Convex Radius

Jolt añade un pequeño **radio convexo** a todas las formas. Esto suaviza las esquinas y hace que las colisiones sean más estables y eficientes. Por defecto es muy pequeño (no se nota visualmente).

### Centro de masa

El centro de masa se calcula automáticamente. Si necesitas un centro de masa diferente (por ejemplo, un martillo pesado en la cabeza), puedes ajustarlo.

### Escalar formas

Puedes escalar formas después de crearlas usando `ScaledShape`. Esto permite reutilizar la misma forma para objetos de diferentes tamaños sincambiar la geometría.

---

## 7. Constraints (Restricciones)

Los constraints conectan dos cuerpos con reglas específicas. Son fundamentales para tus mecánicas de combate.

### Lista completa de constraints

| Constraint | Descripción | Relevancia para combate |
|---|---|---|
| **Fixed** | Pega dos cuerpos sin movimiento | Arma en la mano |
| **Point** | Conecta en un punto (3 DOF menos) | Articulaciones simples |
| **Distance** | Conecta con una distancia fija (incluye resortes) | Cadenas, cuerdas |
| **Hinge** | Bisagra (gira en un eje) | Puertas, mandíbulas |
| **Slider** | Solo permite deslizamiento en un eje | Espadas envainadas |
| **Cone** | Limita rotación dentro de un cono | Articulaciones de ragdoll |
| **Swing-Twist** | Simula hombro humano | **Ragdolls de combate** |
| **6 DOF** | Control total de 6 ejes | Articulaciones complejas |
| **Path** | Sigue una curva spline | Rieles, caminos guiados |
| **Gear** | Conecta dos engranajes | Mecanismos |
| **Rack and Pinion** | Engranaje lineal | Trampas mecánicas |
| **Pulley** | Polea (dos puntos fijos) | Ascensores, puentes levadizos |
| **Vehicle** | Ruedas/orugas virtuales | Vehículos |

### Constraint Motors

Los motores permiten **mover** un constraint hacia una posición o velocidad objetivo. Esto es clave para:
- **Ragdolls animados**: El motor mueve las articulaciones del ragdoll hacia la pose de la animación
- **Parry**: Una fuerza que empuja la espada del enemigo al deflectarla

### Breakable Constraints

Puedes configurar constraints para que se **rompan** cuando la fuerza excede un límite. Ejemplo: un arma que sale volando de la mano del enemigo tras un parry perfecto.

---

## 8. Detección de colisiones

### Los dos niveles

```
┌─────────────────────┐
│     TU JUEGO         │  "¿Mi espada golpeó al enemigo?"
├─────────────────────┤
│   Narrow Phase       │  Comprobación precisa forma-a-forma
├─────────────────────┤
│   Broad Phase        │  Comprobación rápida por bounding boxes
└─────────────────────┘
```

### Broad Phase

Usa una estructura de datos tipo árbol (BVH — Bounding Volume Hierarchy) para descartar rápidamente pares de objetos que están lejos. Solo comprueba las **cajas delimitadoras** (bounding boxes), no las formas reales.

**Acceso**: `PhysicsSystem::GetBroadPhaseQuery()`

### Narrow Phase

Comprobación precisa entre las formas reales de dos objetos. Es mucho más costosa que la broad phase, por eso solo se ejecuta para pares que pasaron el filtro de la broad phase.

**Acceso**: `PhysicsSystem::GetNarrowPhaseQuery()`

### Tipos de queries de colisión

| Query | ¿Qué hace? | Uso en combate |
|---|---|---|
| **CastRay** | Lanza un rayo y detecta qué golpea | Apuntar armas, line of sight |
| **CollideShape** | Comprueba si una forma estática toca algo | Hitbox estática, sensor de parry |
| **CastShape** | Mueve una forma de A a B y detecta colisiones en el camino | Swing de espada, proyectiles |
| **CollidePoint** | Comprueba si un punto está dentro de una forma | Comprobar si un punto de impacto está en una hurtbox |

### Collision Layers y Filtrado

Puedes organizar los cuerpos en **layers** para controlar qué colisiona con qué. Ejemplo:

| Layer | Colisiona con |
|---|---|
| `PLAYER_HITBOX` | `ENEMY_HURTBOX` |
| `ENEMY_HITBOX` | `PLAYER_HURTBOX`, `PLAYER_PARRY` |
| `ENVIRONMENT` | Todo |
| `PROJECTILE` | `PLAYER_HURTBOX`, `ENEMY_HURTBOX`, `ENVIRONMENT` |

Esto evita colisiones innecesarias (tu hitbox no debería colisionar contigo mismo).

### Sensors (Volúmenes de trigger)

Los **sensors** son cuerpos que detectan colisiones pero **no generan respuesta física**. No empujan otros objetos, solo te avisan "algo entró aquí".

Uso en combate:
- Zona de detección del parry
- Trigger para iniciar el modo combate
- Área de efecto de un ataque especial

### Continuous Collision Detection (CCD)

Para objetos que se mueven **muy rápido** (como un proyectil), la detección normal puede fallar porque el objeto "pasa a través" de otro entre un frame y el siguiente. CCD resuelve esto detectando colisiones en el **camino** entre posiciones.

---

## 9. Character Controllers

Jolt ofrece dos tipos de controladores de personaje:

### Character (Rigid Body)

- Se basa en un **rigid body real** dentro de la simulación
- Es **barato** en rendimiento
- Reacciona naturalmente a colisiones con otros cuerpos dinámicos
- **Limitación**: Menos control porque está sujeto a la física real
- **Uso ideal**: NPCs simples, enemigos genéricos

### CharacterVirtual (Sin rigid body)

- **No tiene** un rigid body en la simulación
- Usa queries de colisión para simular uno
- Se actualiza **fuera** de la simulación de física, lo que te da más control
- **Funcionalidades extra**:
  - Deslizarse por paredes
  - Subir escaleras automáticamente
  - Pegarse al suelo en pendientes
  - Interacción con ascensores y plataformas móviles
  - Coordenada local personalizable (para caminar dentro de naves espaciales)
- **Uso ideal**: El jugador principal, personajes que necesitan comportamiento no-físico

### Para nuestro sistema de combate

Lo más probable es que uses **CharacterVirtual** para tu personaje jugable (más control sobre el movimiento en combate) y **Character** para enemigos simples. La combinación de ambos con tus constraints de combate dará un resultado profesional.

### Híbrido

Puedes crear un **híbrido** configurando `CharacterVirtualSettings::mInnerBodyShape`. Esto crea un rigid body interno que sigue al CharacterVirtual, permitiendo que:
- Los sensors lo detecten
- Los raycasts lo encuentren
- Otros cuerpos colisionen con él naturalmente

---

## 10. Soft Bodies y pelo

### Soft Bodies

A diferencia de los rigid bodies, los **soft bodies** se deforman. Jolt los simula usando vértices conectados por constraints:

- **Edge constraints**: Mantienen distancias entre vértices
- **Dihedral bend constraints**: Controlan la curvatura (para tela)
- **Volume constraints**: Mantienen el volumen (para bolas blandas)
- **Long range attachment**: Limitan cuánto se puede estirar
- **Internal pressure**: Simulan presión interna (un globo)

Uso en combate: ropa que reacciona a golpes, capas que se mueven con el movimiento.

### Simulación de pelo

Jolt tiene un sistema de pelo basado en **varillas de Cosserat** que corre en GPU:
- Pelos "guía" que se simulan + pelos "render" que los siguen
- Colisión pelo-a-pelo usando un grid de velocidades
- Se pueden anclar al mesh del cuero cabelludo

---

## 11. Ragdolls

Los ragdolls son esqueletos físicos donde cada hueso es un rigid body conectado por constraints. Jolt soporta tres modos:

### Hard Keying

Los huesos son **kinematic** — siguen la animación exactamente. No reaccionan a la física. Útil para:
- Personajes que no necesitan reaccionar a golpes
- Pose forzada durante una cinemática

### Soft Keying

Los huesos son **dynamic** pero les aplicas **velocidades** que los empujan hacia la pose de animación. Así reaccionan a la física pero tienden a volver a la pose. Útil para:
- Reacciones sutiles a golpes mientras el personaje sigue animando
- **El stagger** después de un parry exitoso

### Constraint Motors

Los constraints entre huesos tienen **motores** que los mueven hacia la pose de animación. Es como soft keying pero con más control sobre la fuerza y los límites.

### Mapeo de esqueletos

Jolt permite mapear un esqueleto de **alta resolución** (animación, muchos huesos) a uno de **baja resolución** (ragdoll, pocos huesos) y viceversa. Así la animación se ve detallada pero la física es barata.

**Esto es exactamente lo que necesitas para el sistema de parry**: transicionar suavemente entre animación → ragdoll → recuperación.

---

## 12. Vehículos

Jolt soporta tres tipos de vehículos:

- **Wheeled**: Coches con ruedas normales
- **Tracked**: Tanques y vehículos con orugas
- **Motorcycle**: Motocicletas (con inclinación)

No es el foco de tu proyecto, pero está disponible si algún día lo necesitas para un proyecto del portafolio.

---

## 13. El paso de simulación

### ¿Cómo funciona un frame de física?

Cada vez que llamas `PhysicsSystem::Update()`, Jolt ejecuta estos pasos:

```
1. Broad Phase Update        → Actualizar el árbol de bounding boxes
2. Step Listeners             → Notificar callbacks previos
3. Apply Gravity              → Aplicar gravedad a todos los dynamic bodies
4. Find Collisions            → Detectar todas las colisiones (broad + narrow)
5. Setup Velocity Constraints → Preparar los constraints para resolución
6. Build Islands              → Agrupar cuerpos conectados en "islas"
7. Solve Velocity Constraints → Resolver constraints (impulsos secuenciales)
8. Integrate Positions        → Mover los cuerpos según su velocidad
9. CCD                        → Detectar colisiones continuas
10. Solve Position Constraints → Corregir penetraciones
11. Soft Body Simulation      → Simular cuerpos blandos
12. Update Broad Phase        → Actualizar posiciones en el broad phase
```

### Islands (Islas)

Jolt agrupa los cuerpos que interactúan entre sí en **islas**. Cada isla se resuelve independientemente, lo que permite paralelizar el trabajo. Si dos grupos de objetos no interactúan, se procesan en hilos diferentes.

### Solver

Jolt usa un **Sequential Impulse Solver** con **warm starting** (método descrito por Erin Catto, creador de Box2D). Esto significa:
- Aplica impulsos iterativamente hasta que los constraints estén satisfechos
- Usa los impulsos del frame anterior como punto de partida ("warm start") para converger más rápido

### Timestep

La simulación es más estable a **60 Hz** (16.67ms por frame). Puedes subdividir cada paso en múltiples **collision steps** para mayor precisión:

```
60 Hz con 1 collision step → 1 simulación cada 16.67ms
60 Hz con 2 collision steps → 2 simulaciones de 8.33ms cada una
```

Más collision steps = más preciso pero más costoso en CPU.

---

## 14. Convenciones y límites

### Sistema de coordenadas

- **Mano derecha** (right-handed)
- **Y hacia arriba** (Y-up)
- **Columnas** para vectores y matrices (column-major)
- Transformar un punto: `Punto_transformado = Matriz * Punto`

### Unidades

Jolt funciona mejor con **unidades SI**:

| Magnitud | Unidad | Rango recomendado |
|---|---|---|
| Longitud | Metros | Objetos dinámicos: 0.1m — 10m |
| Velocidad | m/s | 0 — 500 m/s |
| Gravedad | m/s² | 0 — 10 m/s² |
| Masa | kg | — |
| Ángulos | Radianes | — |
| Tiempo | Segundos | — |
| Objetos estáticos | Metros | 0.1m — 2000m |

> **Si usas otras unidades** (centímetros, por ejemplo), escala los objetos antes de pasarlos a Jolt.

---

## 15. Mundos grandes y doble precisión

### Precisión flotante (float)

Por defecto, Jolt usa `float` (32 bits). Esto es preciso hasta ~5 km del origen. Más allá, empezarás a notar "jitter" (temblores en los objetos).

### Doble precisión (double)

Si tu mundo es más grande que 5 km, compila con `JPH_DOUBLE_PRECISION`. Esto:
- Almacena posiciones como `double` (64 bits)
- Es preciso a **miles de kilómetros** del origen
- Solo es **5-10% más lento** (Jolt baja a float donde puede)

### Implicaciones para tu proyecto

Para un sistema de combate donde todo pasa en un área pequeña (una arena, un corredor), `float` es más que suficiente. No necesitas doble precisión.

---

## 16. Simulación determinista

Jolt está diseñado para producir **exactamente el mismo resultado** dada la misma entrada. Requisitos:

- Misma plataforma
- Misma configuración de compilación
- Mismos inputs en el mismo orden
- Mismo timestep

### ¿Para qué sirve?

- **Netcode**: Solo envías inputs entre clientes, la simulación se replica
- **Replays**: Grabas inputs y reproduces exactamente lo que pasó
- **Tests**: Puedes reproducir bugs exactamente

### Limitaciones

- No es determinista **entre plataformas diferentes** (Windows vs Linux vs consola)
- Funciones como `sin()`, `cos()` pueden dar resultados ligeramente diferentes en bibliotecas de C diferentes

---

## 17. Multithreading

### ¿Por qué es importante?

Los procesadores modernos tienen 8-16+ núcleos. Un motor de físicas que solo usa 1 núcleo desperdicia el 87-94% del hardware.

### ¿Cómo lo hace Jolt?

Jolt usa un **JobSystem** que distribuye el trabajo en múltiples hilos:

1. Cada isla de cuerpos se resuelve en paralelo
2. Las queries de colisión pueden correr en paralelo con la simulación
3. La carga de objetos puede hacerse en segundo plano
4. Múltiples CharacterVirtual se actualizan concurrentemente

### Acceso seguro

- Si cambias un cuerpo **en el mismo hilo** que una query, el cambio es visible inmediatamente
- Si cambias un cuerpo **en otro hilo**, la query verá un estado consistente (antes o después del cambio, nunca un estado intermedio corrupto)

### Performance scaling

Jolt tiene un [documento de performance](https://jrouwe.nl/jolt/JoltPhysicsMulticoreScaling.pdf) que muestra cómo escala con más CPUs. Escala casi linealmente hasta 8 hilos, luego sigue mejorando pero con rendimientos decrecientes.

---

## 18. Estructura del código fuente

Cuando clones Jolt, encontrarás estas carpetas:

| Carpeta | Contenido |
|---|---|
| `Assets/` | Modelos y recursos para los samples |
| `Build/` | Scripts de compilación |
| `Docs/` | Documentación |
| `HelloWorld/` | Ejemplo mínimo — **empieza aquí** |
| `Jolt/` | **Todo el código fuente de la librería** |
| `JoltViewer/` | Visualizador de grabaciones de debug |
| `PerformanceTest/` | Benchmark de rendimiento |
| `Samples/` | Aplicación de samples (un sample por feature) |
| `TestFramework/` | Framework de renderizado para los samples |
| `UnitTests/` | Tests unitarios |

### Dentro de `Jolt/`

```
Jolt/
├── Core/           → Utilidades base (memoria, math, STL helpers)
├── Physics/        → El motor de física
│   ├── Body/       → Bodies y body interface
│   ├── Collision/  → Detección de colisiones
│   ├── Constraints/→ Todos los constraints
│   ├── Character/  → Character controllers
│   ├── Vehicle/    → Simulación de vehículos
│   ├── SoftBody/   → Cuerpos blandos
│   └── Ragdoll/    → Sistema de ragdoll
├── Geometry/       → Formas geométricas
├── Math/           → Vectores, matrices, SIMD
└── Renderer/       → Debug renderer
```

---

## 19. Cómo compilar Jolt

### Requisitos

- C++17 compatible: GCC 9+, Clang 10+, Visual Studio 2019+
- CMake 3.16+
- SSE2 mínimo en x86/x64

### Pasos (Linux)

```bash
# Clonar
git clone https://github.com/jrouwe/JoltPhysics.git

# Compilar
cd JoltPhysics/Build
mkdir build && cd build
cmake ..
cmake --build .
```

### Como submodule (nuestra forma)

```bash
# Ya lo hicimos:
# Jolt está en engine/zoldrix-physics/thirdparty/JoltPhysics/
# Nuestro CMake lo integra automáticamente
```

### Opciones de compilación relevantes

| Flag | Efecto |
|---|---|
| `JPH_DOUBLE_PRECISION` | Usar doubles para posiciones |
| `JPH_PROFILE_ENABLED` | Habilitar profiling |
| `JPH_DEBUG_RENDERER` | Habilitar debug renderer |
| `JPH_DISABLE_CUSTOM_ALLOCATOR` | Usar allocator estándar |

---

## 20. Relevancia para nuestro proyecto

### ¿Qué usaremos de Jolt?

| Feature de Jolt | Para qué lo usaremos |
|---|---|
| **Rigid Bodies** (dynamic/kinematic) | Espadas, escudos, personajes |
| **Shapes** (capsule, convex hull) | Hitboxes y hurtboxes |
| **Collision Queries** (CastShape) | Detectar golpes de espada |
| **Sensors** | Zona de detección del parry |
| **Constraints** (SwingTwist, 6DOF) | Articulaciones del ragdoll |
| **Constraint Motors** | Mover ragdoll hacia pose de animación |
| **Ragdolls** (soft keying) | Reacciones a golpes, stagger |
| **Character Controllers** | Movimiento del jugador y enemigos |
| **Collision Layers** | Separar hitboxes/hurtboxes/parry |
| **CCD** | Ataques rápidos que no atraviesen enemigos |

### ¿Qué construiremos nosotros ENCIMA?

| Feature nuestra | Lo que Jolt no hace |
|---|---|
| **Parry System** | Ventanas de timing, deflect perfecto, posture damage |
| **Hitbox Manager** | Activar/desactivar hitboxes por frame de animación |
| **Hit Response** | Decidir knockback, stagger, muerte según contexto |
| **Combat State Machine** | Transiciones entre estados de combate |
| **Animation Integration** | Sincronizar hitboxes con frames específicos |

---

## 21. Recursos y enlaces

### Oficiales

| Recurso | URL |
|---|---|
| Repositorio GitHub | https://github.com/jrouwe/JoltPhysics |
| API y Arquitectura (última) | https://jrouwe.github.io/JoltPhysics/ |
| Docs por release | https://jrouwe.github.io/JoltPhysicsDocs/ |
| HelloWorld | https://github.com/jrouwe/JoltPhysics/blob/master/HelloWorld/HelloWorld.cpp |
| Samples | https://github.com/jrouwe/JoltPhysics/tree/master/Samples/Tests |
| Build instructions | https://github.com/jrouwe/JoltPhysics/blob/master/Build/README.md |
| Release Notes | https://github.com/jrouwe/JoltPhysics/blob/master/Docs/ReleaseNotes.md |
| API Changes | https://github.com/jrouwe/JoltPhysics/blob/master/Docs/APIChanges.md |
| Performance Multicore | https://jrouwe.nl/jolt/JoltPhysicsMulticoreScaling.pdf |

### GDC Talk

| Recurso | URL |
|---|---|
| Slides | https://gdcvault.com/play/1027560/Architecting-Jolt-Physics-for-Horizon |
| Slides + notas | https://jrouwe.nl/architectingjolt/ArchitectingJoltPhysics_Rouwe_Jorrit_Notes.pdf |
| Video | https://gdcvault.com/play/1027891/Architecting-Jolt-Physics-for-Horizon |

### Bindings para otros lenguajes

| Lenguaje | URL |
|---|---|
| C# | https://github.com/amerkoleci/JoltPhysicsSharp |
| JavaScript / WebAssembly | https://github.com/jrouwe/JoltPhysics.js |
| Rust | https://github.com/SecondHalfGames/jolt-rust |
| Python | https://github.com/Evilpasture/Culverin |

### Integraciones en motores

| Motor | URL |
|---|---|
| Godot | https://github.com/godotengine/godot |
| Source Engine | https://github.com/Joshua-Ashton/VPhysics-Jolt |
| Unreal | https://github.com/Yadhu-S/UnrealJolt |

### Videos de aprendizaje recomendados

- Busca en YouTube: **"Jolt Physics tutorial"**, **"game physics engine"**
- Canal de Jorrit Rouwe con demos: [YouTube playlist](https://www.youtube.com/watch?v=pwyCW0yNKMA&list=PLYXVwtOr1CBxbA50jVg2dKUQvHW_5OOom)
