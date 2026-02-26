cmake_minimum_required(VERSION 3.16)

# ── GLFW ──
set(GLFW_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/glfw)

if(EXISTS ${GLFW_DIR}/CMakeLists.txt)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    add_subdirectory(${GLFW_DIR} ${CMAKE_CURRENT_BINARY_DIR}/glfw-build)
endif()

# ── Zoldrix Core ──
file(GLOB_RECURSE CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT CORE_SOURCES)
    add_library(zoldrix-core INTERFACE)
    target_include_directories(zoldrix-core INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-core INTERFACE zoldrix-math zoldrix-input)
    if(TARGET glfw)
        target_link_libraries(zoldrix-core INTERFACE glfw)
    endif()
else()
    add_library(zoldrix-core STATIC ${CORE_SOURCES})
    target_include_directories(zoldrix-core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-core PUBLIC zoldrix-math zoldrix-input)
    if(TARGET glfw)
        target_link_libraries(zoldrix-core PUBLIC glfw)
    endif()
    target_compile_features(zoldrix-core PUBLIC cxx_std_17)
endif()
