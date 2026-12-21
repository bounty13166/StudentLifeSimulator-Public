# Set the project version and minimum CMake version.
cmake_minimum_required(VERSION 3.24)
project("StudentLifeSimulator" VERSION 0.2 LANGUAGES CXX)
# Place executables in the desktop folder unless the caller chose a location.
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/desktop")
endif()
# Require standard C++17 across the project.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(STUDENT_LIFE_BUILD_GUI "Build the desktop application" ON)
# Build the simulation rules as a library shared by the applications and tests.
add_library(student_life_engine
    src/engine/World.cpp
)
target_include_directories(student_life_engine PUBLIC src/engine)
# Link the command-line simulator directly to the engine.
add_executable(student_life_console src/console/main.cpp)
target_link_libraries(student_life_console PRIVATE student_life_engine)
# Include the Qt interface and embedded platform game in desktop builds.
if(STUDENT_LIFE_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)
    add_subdirectory(games/pistachio)
    add_library(student_life_ui STATIC
        src/gui/WorldController.hpp
        src/gui/screens/Coursework.cpp
        src/gui/play/RoomAudio.cpp
        resources/student_audio.qrc
        src/gui/screens/Apartment.cpp
        src/gui/screens/MainWindow.cpp
        src/gui/play/ApartmentCanvas.cpp
        src/gui/play/Avatar.cpp
        src/gui/play/Navigation.cpp
        src/gui/rooms/RoomScene.cpp
    )
    # Generate Qt meta-object and resource code for the interface library.
    set_target_properties(student_life_ui PROPERTIES AUTOMOC ON AUTORCC ON)
    target_include_directories(student_life_ui PUBLIC src/gui)
    target_link_libraries(student_life_ui PUBLIC Qt6::Widgets student_life_engine PRIVATE Pistachio::Game Qt6::Multimedia)
    # Build the desktop executable with its bundled theme.
    qt_add_executable(student_life_simulator WIN32 src/gui/main.cpp resources/theme.qrc)
    set_target_properties(student_life_simulator PROPERTIES AUTORCC ON OUTPUT_NAME "${PROJECT_NAME}")
    target_link_libraries(student_life_simulator PRIVATE student_life_ui)
    # Embed the Windows icon and version information.
    if(WIN32)
        target_sources(student_life_simulator PRIVATE "resources/StudentLifeSimulator.rc")
        set_source_files_properties("resources/StudentLifeSimulator.rc" PROPERTIES
            OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/StudentLifeSimulator.ico")
        # Deploy Qt runtime dependencies beside the Windows executable.
        if(TARGET Qt6::windeployqt AND NOT CMAKE_CROSSCOMPILING)
            add_custom_command(TARGET student_life_simulator POST_BUILD
                COMMAND Qt6::windeployqt --no-translations "$<TARGET_FILE:student_life_simulator>"
                VERBATIM)
        endif()
    endif()

    # Both executables use the same runtime directory and the same five levels and artwork.
    add_custom_target(console_assets
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/games/pistachio/assets/levels" "$<TARGET_FILE_DIR:student_life_simulator>/pistachio/levels"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/games/pistachio/assets/processed" "$<TARGET_FILE_DIR:student_life_simulator>/pistachio/processed"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/games/pistachio/assets/panoramas" "$<TARGET_FILE_DIR:student_life_simulator>/pistachio/panoramas"
        VERBATIM)
    add_dependencies(student_life_simulator console_assets)
endif()

# List headers on their owning targets for the IDE project tree.
target_sources(student_life_engine PRIVATE
    src/engine/World.hpp
)
if(STUDENT_LIFE_BUILD_GUI)
    target_sources(student_life_ui PRIVATE
        src/gui/play/ApartmentCanvas.hpp
        src/gui/play/Avatar.hpp
        src/gui/play/Navigation.hpp
        src/gui/play/RoomAudio.hpp
        src/gui/rooms/RoomScene.hpp
        src/gui/screens/Apartment.hpp
        src/gui/screens/Coursework.hpp
        src/gui/screens/MainWindow.hpp
    )
endif()
