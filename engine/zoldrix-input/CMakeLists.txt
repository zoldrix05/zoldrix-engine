cmake_minimum_required(VERSION 3.16)

# ── Zoldrix Input ──
file(GLOB_RECURSE INPUT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT INPUT_SOURCES)
    add_library(zoldrix-input INTERFACE)
    target_include_directories(zoldrix-input INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
else()
    add_library(zoldrix-input STATIC ${INPUT_SOURCES})
    target_include_directories(zoldrix-input PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_compile_features(zoldrix-input PUBLIC cxx_std_17)
    target_link_libraries(zoldrix-input PUBLIC glfw)
endif()
