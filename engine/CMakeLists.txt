set(ENGINE_NAME FikaEngine)

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    src/*.cpp
    src/*.h
)

add_library(${ENGINE_NAME} ${ENGINE_SOURCES})

target_link_libraries(${ENGINE_NAME}
    PUBLIC
    glfw
    glm::glm
    glad
    imgui
    miniaudio
)

target_precompile_headers(${ENGINE_NAME} PRIVATE
    <vector>
    <string>
    <memory>
    <map>
    <memory>
    <glm/glm.hpp>
    <glad/glad.h>
    <GLFW/glfw3.h>
    <miniaudio.h>
    <imgui.h>
)

if(WIN32)
    target_link_libraries(${ENGINE_NAME} PUBLIC opengl32)
else()
    target_link_libraries(${ENGINE_NAME} PUBLIC OpenGL::GL)
endif()

target_include_directories(${ENGINE_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Filters (optional)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src PREFIX "Source" FILES ${ENGINE_SOURCES})