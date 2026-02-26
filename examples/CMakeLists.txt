cmake_minimum_required(VERSION 3.16)

# ── Ejemplo 01: Hello World ──
add_executable(01-hello-world 01-hello-world/main.cpp)
target_link_libraries(01-hello-world PRIVATE zoldrix-physics)

# ── Descomentar conforme se creen ──
# add_executable(02-collision-test 02-collision-test/main.cpp)
# target_link_libraries(02-collision-test PRIVATE zoldrix-physics)

# add_executable(03-constraints 03-constraints/main.cpp)
# target_link_libraries(03-constraints PRIVATE zoldrix-physics)

# add_executable(04-character-controller 04-character-controller/main.cpp)
# target_link_libraries(04-character-controller PRIVATE zoldrix-physics)
