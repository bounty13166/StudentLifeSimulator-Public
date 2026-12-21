# Configure the platform game and its optional Qt and standalone targets.
cmake_minimum_required(VERSION 3.24)
project(EscapeFromPistachio VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(PISTACHIO_BUILD_GAME "Build the Qt game widget" ON)
option(PISTACHIO_BUILD_STANDALONE "Build the standalone game executable" ${PROJECT_IS_TOP_LEVEL})
# Select warning flags for the active C++ compiler.
function(pistachio_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# Build gameplay, physics and drawing interfaces independently of Qt.
add_library(pistachio_core STATIC
    game/window/Screens.cpp
    game/actors/Character.cpp
    game/actors/Items.cpp
    game/actors/Enemies.cpp
    game/actors/Player.cpp
    game/actors/Weapons.cpp
    game/graphics/Animation.cpp
    game/graphics/Art.cpp
    game/graphics/SceneEffects.cpp
    game/graphics/HUD.cpp
    game/world/Combat.cpp
    game/world/Level.cpp
    game/world/Loot.cpp
    game/world/Physics.cpp)
target_include_directories(pistachio_core PUBLIC game)
target_compile_features(pistachio_core PUBLIC cxx_std_17)
set_target_properties(pistachio_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
pistachio_warnings(pistachio_core)

# Add Qt input, resources and rendering to the embeddable game widget.
if(PISTACHIO_BUILD_GAME)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Multimedia)
    add_library(pistachio_game STATIC
        game/window/Game.cpp
        game/window/Input.cpp
        game/graphics/Assets.cpp
        game/graphics/Resources.cpp)
    add_library(Pistachio::Game ALIAS pistachio_game)
    target_include_directories(pistachio_game PUBLIC game/window/include)
    target_compile_features(pistachio_game PUBLIC cxx_std_17)
    target_link_libraries(pistachio_game PUBLIC Qt6::Widgets PRIVATE pistachio_core Qt6::Multimedia)
    set_target_properties(pistachio_game PROPERTIES POSITION_INDEPENDENT_CODE ON)
    pistachio_warnings(pistachio_game)
endif()

# Link a standalone launcher when both the widget and executable are enabled.
if(PISTACHIO_BUILD_GAME AND PISTACHIO_BUILD_STANDALONE)
    add_executable(escape_from_pistachio game/window/main.cpp)
    target_link_libraries(escape_from_pistachio PRIVATE Pistachio::Game)
    pistachio_warnings(escape_from_pistachio)
    # Copy the Qt runtime for a native Windows build.
    if(WIN32 AND TARGET Qt6::windeployqt AND NOT CMAKE_CROSSCOMPILING)
        add_custom_command(TARGET escape_from_pistachio POST_BUILD
            COMMAND Qt6::windeployqt --no-translations "$<TARGET_FILE:escape_from_pistachio>"
            VERBATIM)
    endif()
    # Copy level files beside the standalone executable.
    add_custom_target(pistachio_data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels" "$<TARGET_FILE_DIR:escape_from_pistachio>/levels"
        VERBATIM)
    add_dependencies(escape_from_pistachio pistachio_data)
    # Copy each optional asset directory that exists.
    foreach(folder IN ITEMS processed panoramas sprites fonts audio)
        set(source "${CMAKE_CURRENT_SOURCE_DIR}/assets/${folder}")
        if(IS_DIRECTORY "${source}")
            add_custom_command(TARGET pistachio_data POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${source}" "$<TARGET_FILE_DIR:escape_from_pistachio>/assets/${folder}"
                VERBATIM)
        endif()
    endforeach()
endif()

# List headers on their owning targets for the IDE project tree.
target_sources(pistachio_core PRIVATE
    game/actors/Character.hpp
    game/actors/Enemies.hpp
    game/actors/Items.hpp
    game/actors/Player.hpp
    game/actors/Weapons.hpp
    game/graphics/Animation.hpp
    game/graphics/Art.hpp
    game/graphics/Canvas.hpp
    game/graphics/HUD.hpp
    game/graphics/SceneEffects.hpp
    game/window/Screens.hpp
    game/world/Combat.hpp
    game/world/Level.hpp
    game/world/Loot.hpp
    game/world/Physics.hpp
    game/world/Types.hpp
    game/world/UpdateContext.hpp
)
if(PISTACHIO_BUILD_GAME)
    target_sources(pistachio_game PRIVATE
        game/graphics/Assets.hpp
        game/graphics/Resources.hpp
        game/window/include/pistachio/Game.hpp
        game/window/Input.hpp
    )
endif()
