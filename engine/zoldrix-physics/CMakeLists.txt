cmake_minimum_required(VERSION 3.16)

# ── Jolt Physics (submodule) ──
set(JOLT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/JoltPhysics)

if(EXISTS ${JOLT_DIR}/Build/CMakeLists.txt)
    option(TARGET_HELLO_WORLD "Build HelloWorld" OFF)
    option(TARGET_PERFORMANCE_TEST "Build PerformanceTest" OFF)
    option(TARGET_SAMPLES "Build Samples" OFF)
    option(TARGET_UNIT_TESTS "Build UnitTests" OFF)
    option(TARGET_VIEWER "Build JoltViewer" OFF)

    # Desactivar features GPU para evitar dependencia de glslc/dxc
    set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
    set(JPH_USE_DX12 OFF CACHE BOOL "" FORCE)
    set(JPH_USE_MTL OFF CACHE BOOL "" FORCE)
    set(JPH_USE_CPU_COMPUTE OFF CACHE BOOL "" FORCE)
    set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
    set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)

    add_subdirectory(${JOLT_DIR}/Build ${CMAKE_CURRENT_BINARY_DIR}/jolt-build)
else()
    message(WARNING
        "Jolt Physics no encontrado en thirdparty/JoltPhysics.\n"
        "Ejecuta: git submodule update --init --recursive"
    )
endif()

# ── Zoldrix Physics Library ──
file(GLOB_RECURSE ZOLDRIX_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT ZOLDRIX_SOURCES)
    add_library(zoldrix-physics INTERFACE)
    target_include_directories(zoldrix-physics INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-physics INTERFACE zoldrix-math)
    if(TARGET Jolt)
        target_link_libraries(zoldrix-physics INTERFACE Jolt)
    endif()
else()
    add_library(zoldrix-physics STATIC ${ZOLDRIX_SOURCES})
    target_include_directories(zoldrix-physics PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-physics PUBLIC zoldrix-math Jolt)
    target_compile_features(zoldrix-physics PUBLIC cxx_std_17)
endif()
