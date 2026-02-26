cmake_minimum_required(VERSION 3.16)

# ── Zoldrix Animation ──
file(GLOB_RECURSE ANIM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT ANIM_SOURCES)
    add_library(zoldrix-animation INTERFACE)
    target_include_directories(zoldrix-animation INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-animation INTERFACE zoldrix-math)
else()
    add_library(zoldrix-animation STATIC ${ANIM_SOURCES})
    target_include_directories(zoldrix-animation PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-animation PUBLIC zoldrix-math)
    target_compile_features(zoldrix-animation PUBLIC cxx_std_17)
endif()
