cmake_minimum_required(VERSION 3.14)
project(SideScrollerGame VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch dependencies
include(FetchContent)

# GLFW - Window and Input
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM - Math library
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)
FetchContent_MakeAvailable(glm)

# GLAD - OpenGL loader (we'll generate and include it)
add_library(glad STATIC
    ${CMAKE_SOURCE_DIR}/external/glad/src/glad.c
)
target_include_directories(glad PUBLIC ${CMAKE_SOURCE_DIR}/external/glad/include)

# Source files (domain folders)
set(SOURCES
    src/game/main.cpp
    src/game/Game.cpp
    src/character/Player.cpp
    src/character/Inventory.cpp
    src/rendering/Camera.cpp
    src/rendering/Renderer.cpp
    src/rendering/Texture.cpp
    src/world/ObjectSpawner.cpp
    src/world/Collision.cpp
    src/minigame/Minigame.cpp
)

set(HEADERS
    src/game/Game.h
    src/character/Player.h
    src/character/Inventory.h
    src/rendering/Camera.h
    src/rendering/Renderer.h
    src/rendering/Texture.h
    src/world/ObjectSpawner.h
    src/world/Collision.h
    src/minigame/Minigame.h
    src/audio/AudioManager.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glad
    glm::glm
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/external/stb
)

# Copy shaders and assets to build directory
file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})

# Windows-specific settings
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
endif()
