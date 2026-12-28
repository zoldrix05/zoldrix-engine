add_executable(physics-regression physics_regression.cpp)
target_link_libraries(physics-regression PRIVATE zoldrix-physics)
add_test(NAME physics-fixed-step COMMAND physics-regression)

add_executable(model-regression model_regression.cpp)
target_link_libraries(model-regression PRIVATE zoldrix-assets)
add_test(NAME model-hierarchy COMMAND model-regression ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/hierarchy.gltf)

add_executable(vulkan-regression vulkan_regression.cpp)
target_link_libraries(vulkan-regression PRIVATE zoldrix-assets zoldrix-renderer)
add_test(NAME vulkan-resources COMMAND vulkan-regression ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pixel.tga)
set_tests_properties(vulkan-resources PROPERTIES SKIP_RETURN_CODE 77)

# Exercise resource rollback against real Vulkan, injecting individual API failures.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(vulkan-regression PRIVATE vulkan_faults.cpp)
    target_compile_definitions(vulkan-regression PRIVATE ZOLDRIX_FAULT_TESTS)
    foreach(function vkCreateBuffer vkAllocateMemory vkBindBufferMemory vkMapMemory
            vkCreateImage vkBindImageMemory vkAllocateCommandBuffers vkBeginCommandBuffer
            vkEndCommandBuffer vkCreateFence vkQueueSubmit vkWaitForFences
            vkCreateImageView vkCreateSampler vkGetPhysicalDeviceMemoryProperties
            vkDestroyBuffer vkFreeMemory vkDestroyImage vkFreeCommandBuffers
            vkDestroyFence vkDestroyImageView vkDestroySampler
            vkGetPhysicalDeviceFeatures vkGetPhysicalDeviceProperties)
        target_link_options(vulkan-regression PRIVATE "-Wl,--wrap=${function}")
    endforeach()
endif()

option(ZOLDRIX_DESKTOP_TESTS "Run Vulkan presentation tests requiring a desktop session" OFF)
if(ZOLDRIX_DESKTOP_TESTS)
    add_executable(render-regression render_regression.cpp)
    target_link_libraries(render-regression PRIVATE zoldrix-renderer zoldrix-assets)
    add_test(NAME render-frames-and-resize COMMAND render-regression)
    set_tests_properties(render-frames-and-resize PROPERTIES
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/examples"
        TIMEOUT 45
        FAIL_REGULAR_EXPRESSION "VUID-|SYNC-HAZARD|Validation Error")
endif()

add_executable(robot-gameplay-regression ${PROJECT_SOURCE_DIR}/projects/robot-game/versions/v1.0/tests/gameplay.cpp)
target_link_libraries(robot-gameplay-regression PRIVATE robot-gameplay)
add_test(NAME robot-mission COMMAND robot-gameplay-regression)
if(ZOLDRIX_DESKTOP_TESTS)
    add_test(NAME robot-render COMMAND robot-game --smoke-test)
    set_tests_properties(robot-render PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:robot-game>"
        TIMEOUT 45
        FAIL_REGULAR_EXPRESSION "VUID-|SYNC-HAZARD|Validation Error")
endif()

add_executable(robot-motion-regression ${PROJECT_SOURCE_DIR}/projects/robot-game/versions/v1.0/tests/motion.cpp)
target_link_libraries(robot-motion-regression PRIVATE robot-gameplay)
add_test(NAME robot-motion COMMAND robot-motion-regression)

# Version 2 tests only include version 2 game headers and state.
add_executable(robot-v2-regression ${PROJECT_SOURCE_DIR}/projects/robot-game/versions/v2.0/tests/gameplay.cpp)
target_link_libraries(robot-v2-regression PRIVATE robot-gameplay-v2)
add_test(NAME robot-v2-mission COMMAND robot-v2-regression)
if(ZOLDRIX_DESKTOP_TESTS)
    add_test(NAME robot-v2-render COMMAND robot-game-v2 --smoke-test)
    set_tests_properties(robot-v2-render PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:robot-game-v2>"
        TIMEOUT 45
        FAIL_REGULAR_EXPRESSION "VUID-|SYNC-HAZARD|Validation Error")
endif()
