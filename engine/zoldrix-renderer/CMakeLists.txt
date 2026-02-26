cmake_minimum_required(VERSION 3.16)

# ── GLAD ──
set(GLAD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/glad)

if(EXISTS ${GLAD_DIR}/src/glad.c)
    add_library(glad STATIC ${GLAD_DIR}/src/glad.c)
    target_include_directories(glad PUBLIC ${GLAD_DIR}/include)
endif()

# ── Zoldrix Renderer ──
file(GLOB_RECURSE RENDERER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT RENDERER_SOURCES)
    add_library(zoldrix-renderer INTERFACE)
    target_include_directories(zoldrix-renderer INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-renderer INTERFACE zoldrix-math zoldrix-core)
    if(TARGET glad)
        target_link_libraries(zoldrix-renderer INTERFACE glad)
    endif()
else()
    add_library(zoldrix-renderer STATIC ${RENDERER_SOURCES})
    target_include_directories(zoldrix-renderer PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-renderer PUBLIC zoldrix-math zoldrix-core)
    if(TARGET glad)
        target_link_libraries(zoldrix-renderer PUBLIC glad)
    endif()
    target_compile_features(zoldrix-renderer PUBLIC cxx_std_17)
endif()
