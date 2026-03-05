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

# add_executable(04-character-controller 04-character-controller/main.cpp)
# target_link_libraries(04-character-controller PRIVATE zoldrix-physics)
