cmake_minimum_required(VERSION 3.28)

project(2BodySim VERSION 0.12 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM
)

FetchContent_Declare(
    ImGui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.9b
    GIT_SHALLOW ON
)

FetchContent_MakeAvailable(SFML)
FetchContent_MakeAvailable(ImGui)

set(IMGUI_DIR ${imgui_SOURCE_DIR})
set(IMGUI_SFML_FIND_SFML OFF)

FetchContent_Declare(
    ImGui-SFML
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG master
    GIT_SHALLOW ON
)

FetchContent_MakeAvailable(ImGui-SFML)

add_executable(2BodySim
    src/main.cpp

    src/core/corpo.cpp
    src/core/terra.cpp
    src/core/espaconave.cpp
    src/core/integradores.cpp
    src/core/simulacao.cpp

    src/fisica/energia.cpp
    src/fisica/newtonianGravity.cpp

    src/orbital/orbita.cpp

    src/visualization/textureManager.cpp
    src/visualization/simulationRenderer.cpp
)

add_custom_command(
    TARGET 2BodySim
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets
    $<TARGET_FILE_DIR:2BodySim>/assets
)

target_include_directories(2BodySim
    PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(2BodySim PRIVATE /W4)
else()
    target_compile_options(2BodySim PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(2BodySim
    PRIVATE
    SFML::Graphics
    ImGui-SFML::ImGui-SFML
)
