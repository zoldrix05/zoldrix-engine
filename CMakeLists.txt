cmake_minimum_required(VERSION 3.16)
project(Portafolio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── Librería de Físicas ──
add_subdirectory(zoldrix-physics)

# ── Ejemplos ──
add_subdirectory(examples)

# ── Proyectos (descomentar cuando estén listos) ──
# add_subdirectory(projects/parry-system)
# add_subdirectory(projects/ragdoll-combat)
