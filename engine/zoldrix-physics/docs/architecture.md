# Arquitectura — Zoldrix Physics

> **Alcance:** propuesta de arquitectura de combate del plan inicial. Los módulos de combate, hitboxes y respuesta descritos aquí no están implementados. La API actual es `PhysicsWorld`; consulta el [estado de la integración](../README.md).

## Filosofía

Zoldrix Physics no reemplaza Jolt, lo **extiende**. Jolt maneja la simulación de bajo nivel (rigid bodies, colisiones, constraints). Zoldrix añade una capa de alto nivel enfocada en mecánicas de combate.

## Capas

```
┌──────────────────────────────┐
│   Tu Juego / Demo            │  ← projects/
├──────────────────────────────┤
│   Zoldrix Physics API        │  ← include/zoldrix/
│   ├── Combat System          │
│   ├── Hitbox/Hurtbox System  │
│   └── Response System        │
├──────────────────────────────┤
│   Jolt Physics               │  ← thirdparty/JoltPhysics/
│   ├── Rigid Bodies           │
│   ├── Collision Detection    │
│   ├── Constraints            │
│   └── Character Controller   │
└──────────────────────────────┘
```

## Módulos

### `collision/`
Extensiones de colisión: hitboxes orientadas al combate, layers personalizados, queries de combate.

### `dynamics/`
Wrappers sobre rigid bodies de Jolt con utilidades para fuerzas de impacto, knockback, stagger.

### `combat/`
El módulo central y diferenciador:
- **Parry System**: Ventanas de parry, deflect, timing
- **Hit Response**: Reacciones al daño, stagger, knockback
- **Hitbox Manager**: Registro y gestión de hitboxes/hurtboxes por frame

## Decisiones de Diseño

_Se irán documentando aquí conforme avance el desarrollo._
