cmake_minimum_required(VERSION 3.16)

# ── Jolt Physics (submodule) ──
set(JOLT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/JoltPhysics)

if(EXISTS ${JOLT_DIR}/CMakeLists.txt)
    # Deshabilitar los tests y samples de Jolt
    option(TARGET_HELLO_WORLD "Build HelloWorld" OFF)
    option(TARGET_PERFORMANCE_TEST "Build PerformanceTest" OFF)
    option(TARGET_SAMPLES "Build Samples" OFF)
    option(TARGET_UNIT_TESTS "Build UnitTests" OFF)
    option(TARGET_VIEWER "Build JoltViewer" OFF)

    add_subdirectory(${JOLT_DIR}/Build ${CMAKE_CURRENT_BINARY_DIR}/jolt-build)
else()
    message(WARNING
        "Jolt Physics no encontrado en thirdparty/JoltPhysics.\n"
        "Ejecuta: git submodule update --init --recursive"
    )
endif()

# ── Zoldrix Physics Library ──
file(GLOB_RECURSE ZOLDRIX_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

# Si aún no hay archivos fuente, crear un placeholder
if(NOT ZOLDRIX_SOURCES)
    message(STATUS "Zoldrix Physics: No source files yet, creating interface-only target")
    add_library(zoldrix-physics INTERFACE)
    target_include_directories(zoldrix-physics INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    if(TARGET Jolt)
        target_link_libraries(zoldrix-physics INTERFACE Jolt)
    endif()
else()
    add_library(zoldrix-physics STATIC ${ZOLDRIX_SOURCES})
    target_include_directories(zoldrix-physics PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    if(TARGET Jolt)
        target_link_libraries(zoldrix-physics PUBLIC Jolt)
    endif()
    target_compile_features(zoldrix-physics PUBLIC cxx_std_17)
endif()
