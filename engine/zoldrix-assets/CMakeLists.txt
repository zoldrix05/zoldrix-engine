cmake_minimum_required(VERSION 3.16)

# ── Assimp ──
set(ASSIMP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/assimp)

if(EXISTS ${ASSIMP_DIR}/CMakeLists.txt)
    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
    add_subdirectory(${ASSIMP_DIR} ${CMAKE_CURRENT_BINARY_DIR}/assimp-build)
endif()

# ── stb (header-only) ──
set(STB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/stb)

if(EXISTS ${STB_DIR}/stb_image.h)
    add_library(stb INTERFACE)
    target_include_directories(stb INTERFACE ${STB_DIR})
endif()

# ── Zoldrix Assets ──
file(GLOB_RECURSE ASSETS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT ASSETS_SOURCES)
    add_library(zoldrix-assets INTERFACE)
    target_include_directories(zoldrix-assets INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-assets INTERFACE zoldrix-renderer zoldrix-animation)
    if(TARGET assimp)
        target_link_libraries(zoldrix-assets INTERFACE assimp)
    endif()
    if(TARGET stb)
        target_link_libraries(zoldrix-assets INTERFACE stb)
    endif()
else()
    add_library(zoldrix-assets STATIC ${ASSETS_SOURCES})
    target_include_directories(zoldrix-assets PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-assets PUBLIC zoldrix-renderer zoldrix-animation)
    if(TARGET assimp)
        target_link_libraries(zoldrix-assets PUBLIC assimp)
    endif()
    if(TARGET stb)
        target_link_libraries(zoldrix-assets PUBLIC stb)
    endif()
    target_compile_features(zoldrix-assets PUBLIC cxx_std_17)
endif()
