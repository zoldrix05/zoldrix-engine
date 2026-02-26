cmake_minimum_required(VERSION 3.16)

# ── GLM (header-only) ──
set(GLM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/glm)

if(EXISTS ${GLM_DIR}/CMakeLists.txt)
    add_subdirectory(${GLM_DIR} ${CMAKE_CURRENT_BINARY_DIR}/glm-build)
endif()

# ── Zoldrix Math ──
# Header-only library (wrapper sobre GLM + utilidades propias)
add_library(zoldrix-math INTERFACE)
target_include_directories(zoldrix-math INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(TARGET glm)
    target_link_libraries(zoldrix-math INTERFACE glm)
elseif(EXISTS ${GLM_DIR}/glm/glm.hpp)
    target_include_directories(zoldrix-math INTERFACE ${GLM_DIR})
endif()
