cmake_minimum_required(VERSION 3.16)

# ── Vulkan ──
find_package(Vulkan REQUIRED)

# ── Zoldrix Renderer ──
file(GLOB_RECURSE RENDERER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(NOT RENDERER_SOURCES)
    add_library(zoldrix-renderer INTERFACE)
    target_include_directories(zoldrix-renderer INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-renderer INTERFACE
        zoldrix-math
        zoldrix-core
        Vulkan::Vulkan
    )
else()
    add_library(zoldrix-renderer STATIC ${RENDERER_SOURCES})
    target_include_directories(zoldrix-renderer PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(zoldrix-renderer PUBLIC
        zoldrix-math
        zoldrix-core
        Vulkan::Vulkan
    )
    target_compile_features(zoldrix-renderer PUBLIC cxx_std_17)
endif()

# ── Shader compilation helper ──
# Uso: compile_shader(shader.vert) → genera shader.vert.spv en el build dir
find_program(GLSLC glslc HINTS Vulkan::glslc)
if(NOT GLSLC)
    find_program(GLSLC glslangValidator)
endif()

function(compile_shader SHADER_SOURCE)
    get_filename_component(SHADER_NAME ${SHADER_SOURCE} NAME)
    set(SPIRV_OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/shaders/${SHADER_NAME}.spv)

    add_custom_command(
        OUTPUT ${SPIRV_OUTPUT}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shaders
        COMMAND ${GLSLC} ${SHADER_SOURCE} -o ${SPIRV_OUTPUT}
        DEPENDS ${SHADER_SOURCE}
        COMMENT "Compiling shader: ${SHADER_NAME}"
    )
endfunction()
