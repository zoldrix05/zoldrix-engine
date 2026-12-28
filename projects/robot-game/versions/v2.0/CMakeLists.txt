add_library(robot-gameplay-v2 STATIC src/game_session.cpp src/orbit_camera.cpp)
target_include_directories(robot-gameplay-v2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(robot-gameplay-v2 PUBLIC zoldrix-physics zoldrix-math)

add_executable(robot-game-v2 src/main.cpp src/game_renderer.cpp)
target_link_libraries(robot-game-v2 PRIVATE robot-gameplay-v2 zoldrix-renderer zoldrix-core zoldrix-input)
target_compile_definitions(robot-game-v2 PRIVATE ROBOT_GAME_VERSION="2.0")

find_program(ROBOT_GLSLC NAMES glslc)
find_program(ROBOT_GLSLANG NAMES glslangValidator)
if(NOT ROBOT_GLSLC AND NOT ROBOT_GLSLANG)
    message(FATAL_ERROR "Robot v2.0 necesita glslc o glslangValidator para compilar sus shaders.")
endif()
set(ROBOT_SHADER_OUTPUTS)
foreach(shader world.vert world.frag hud.vert hud.frag)
    set(source ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${shader})
    set(output ${CMAKE_CURRENT_BINARY_DIR}/shaders/${shader}.spv)
    if(ROBOT_GLSLC)
        set(compiler_command ${ROBOT_GLSLC} ${source} -o ${output})
    else()
        set(compiler_command ${ROBOT_GLSLANG} -V ${source} -o ${output})
    endif()
    add_custom_command(OUTPUT ${output}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shaders
        COMMAND ${compiler_command}
        DEPENDS ${source} VERBATIM)
    list(APPEND ROBOT_SHADER_OUTPUTS ${output})
endforeach()
# Keep the resource directory beside the executable in every configuration.
set_target_properties(robot-game-v2 PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/$<0:>")
add_custom_target(robot-game-v2-resources DEPENDS ${ROBOT_SHADER_OUTPUTS})
add_dependencies(robot-game-v2 robot-game-v2-resources)
