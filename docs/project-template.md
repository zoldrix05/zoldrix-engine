# Template para Nuevos Proyectos

Usar esta estructura al crear un nuevo proyecto dentro de `projects/`:

```
projects/nombre-del-proyecto/
├── README.md              # Descripción, mecánicas, estado, dependencias
├── CMakeLists.txt         # Build config (linkear contra zoldrix-physics)
├── src/                   # Código fuente
├── assets/                # Modelos, texturas, audio
└── media/                 # Screenshots y videos para YouTube/web
    ├── screenshots/
    └── videos/
```

## Checklist para nuevo proyecto

- [ ] Crear carpeta en `projects/`
- [ ] Escribir `README.md` con descripción y estado
- [ ] Crear `CMakeLists.txt` que linkee `zoldrix-physics`
- [ ] Descomentar `add_subdirectory()` en el CMake raíz
- [ ] Actualizar tabla de proyectos en `docs/portfolio-overview.md`
