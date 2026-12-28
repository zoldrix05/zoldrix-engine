# Robot — versiones del juego

El avance se organiza por versión. La **1.0 está cerrada** y la **2.0 está en desarrollo**. Las bibliotecas generales del motor siguen en `engine/` y se comparten entre ambas.

```text
projects/robot-game/
├── CMakeLists.txt
├── CHANGELOG.md
└── versions/
    ├── v1.0/         # Entrega cerrada: patio, batería y puerta
    │   ├── src/
    │   ├── shaders/
    │   ├── media/
    │   └── tests/
    └── v2.0/         # Desarrollo: cajas, placa y recorrido ampliado
        ├── src/
        ├── shaders/
        ├── media/
        └── tests/
```

| Versión | Estado | Opción de CLion | Target CMake |
|---|---|---|---|
| [1.0](versions/v1.0/README.md) | Cerrada | Robot v1.0 (Juego) | `robot-game` |
| [2.0](versions/v2.0/README.md) | En desarrollo | Robot v2.0 (Desarrollo) | `robot-game-v2` |

Recargar CMake en CLion después de cambiar esta organización. Cada ejecutable y sus shaders se generan en `cmake-build-debug/projects/robot-game/versions/vX.0/`. Las carpetas de compilación contienen archivos generados: se desarrolla dentro de `versions/`, nunca en `build/`.

Las mejoras específicas de la 2.0 se hacen en su carpeta. Los cambios generales del motor deben comprobarse con las pruebas de ambas versiones para conservar la 1.0 funcional. La separación conserva el código y los recursos del juego; no es una distribución autosuficiente del motor histórico.

[Historial y siguientes entregas](CHANGELOG.md).
