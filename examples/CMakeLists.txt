cmake_minimum_required(VERSION 3.16)

# ── Ejemplo 01: Hello World (Math test) ──
add_executable(01-hello-world 01-hello-world/main.cpp)
target_link_libraries(01-hello-world PRIVATE zoldrix-math)

# ── Descomentar conforme se creen ──
# ── Ejemplo 02: Window Test ──
add_executable(02-window-test 02-collision-test/main.cpp)
target_link_libraries(02-window-test PRIVATE zoldrix-core)

# ── Ejemplo 03: Vulkan Init Test ──
add_executable(03-vulkan-init 03-constraints/main.cpp)
target_link_libraries(03-vulkan-init PRIVATE zoldrix-renderer zoldrix-core zoldrix-math)

# ── Ejemplo 04: Vulkan Triangle ──
add_executable(04-vulkan-triangle 04-character-controller/main.cpp)
target_link_libraries(04-vulkan-triangle PRIVATE zoldrix-renderer zoldrix-core zoldrix-math)

# Copiar shaders compilados al directorio del ejecutable
add_custom_command(TARGET 04-vulkan-triangle POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:04-vulkan-triangle>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/shaders/triangle.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/triangle.frag.spv
        $<TARGET_FILE_DIR:04-vulkan-triangle>/shaders/
)

# ── Ejemplo 05: 3D Cube ──
add_executable(05-cube 05-cube/main.cpp)
target_link_libraries(05-cube PRIVATE zoldrix-renderer zoldrix-core zoldrix-math)

add_custom_command(TARGET 05-cube POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:05-cube>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.frag.spv
        $<TARGET_FILE_DIR:05-cube>/shaders/
)

# ── Ejemplo 06: Debug Renderer ──
add_executable(06-debug-renderer 06-debug-renderer/main.cpp)
target_link_libraries(06-debug-renderer PRIVATE zoldrix-renderer zoldrix-core zoldrix-math)

add_custom_command(TARGET 06-debug-renderer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:06-debug-renderer>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.frag.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.frag.spv
        $<TARGET_FILE_DIR:06-debug-renderer>/shaders/
)

# ── Ejemplo 07: Stress Test ──
add_executable(07-stress-test 07-stress-test/main.cpp)
target_link_libraries(07-stress-test PRIVATE zoldrix-renderer zoldrix-core zoldrix-math)

add_custom_command(TARGET 07-stress-test POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:07-stress-test>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.frag.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.frag.spv
        $<TARGET_FILE_DIR:07-stress-test>/shaders/
)

# ── Ejemplo 08: Model Loader ──
add_executable(08-model-loader 08-model-loader/main.cpp)
target_link_libraries(08-model-loader PRIVATE zoldrix-assets zoldrix-renderer zoldrix-core zoldrix-math)

add_custom_command(TARGET 08-model-loader POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:08-model-loader>/shaders
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:08-model-loader>/models
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.frag.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.frag.spv
        $<TARGET_FILE_DIR:08-model-loader>/shaders/
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/models/diamond.obj
        ${CMAKE_SOURCE_DIR}/shared/models/torus.obj
        $<TARGET_FILE_DIR:08-model-loader>/models/
)

# ── Ejemplo 09: Falling Cubes (Physics) ──
add_executable(09-falling-cubes 09-falling-cubes/main.cpp)
target_link_libraries(09-falling-cubes PRIVATE zoldrix-physics zoldrix-renderer zoldrix-core zoldrix-math)

add_custom_command(TARGET 09-falling-cubes POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:09-falling-cubes>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/mesh.frag.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.vert.spv
        ${CMAKE_SOURCE_DIR}/shared/shaders/debug.frag.spv
        $<TARGET_FILE_DIR:09-falling-cubes>/shaders/
)
