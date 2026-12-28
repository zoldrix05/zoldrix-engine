cmake_minimum_required(VERSION 3.16)
project(Portafolio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ══════════════════════════════════════════
#  Engine Libraries (orden por dependencias)
# ══════════════════════════════════════════

# Nivel 0 — Sin dependencias internas
add_subdirectory(engine/zoldrix-math)
add_subdirectory(engine/zoldrix-input)

# Nivel 1 — Dependen de math/input
add_subdirectory(engine/zoldrix-animation)
add_subdirectory(engine/zoldrix-core)

# Nivel 2 — Dependen de core
add_subdirectory(engine/zoldrix-renderer)
add_subdirectory(engine/zoldrix-physics)

# Nivel 3 — Dependen de renderer/animation
add_subdirectory(engine/zoldrix-assets)

# ══════════════════════════════════════════
#  Ejemplos
# ══════════════════════════════════════════
add_subdirectory(examples)

# ══════════════════════════════════════════
#  Proyectos
# ══════════════════════════════════════════
add_subdirectory(projects/robot-game)
# add_subdirectory(projects/parry-system)
# add_subdirectory(projects/ragdoll-combat)

# Regression tests for simulation, model transforms and Vulkan resource loading.
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
