cmake_minimum_required(VERSION 3.22.1)
project(extremefps CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(extremefps SHARED
    core/Engine.cpp
    input/InputSystem.cpp
    player/PlayerController.cpp
    scene/Scene.cpp
    animation/Skeleton.cpp
    animation/HandPose.cpp
    animation/ArmAnimator.cpp
    renderer/Shader.cpp
    renderer/Renderer.cpp
    renderer/ArmAsset.cpp
    renderer/ArmRenderer.cpp
    platform/JniBridge.cpp)

target_include_directories(extremefps PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(extremefps PRIVATE -Wall -Wextra -fno-exceptions -fno-rtti)

find_library(log-lib log)
find_library(gles3-lib GLESv3)
target_link_libraries(extremefps ${log-lib} ${gles3-lib})
