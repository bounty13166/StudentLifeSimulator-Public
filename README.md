# StudentLifeSimulator

A Qt desktop simulation of a Cairo student's day. Start a new game, customize the student, and use the apartment desk to prepare for the university exam. Click furniture or use WASD and E. Play, Pause and Next Tick control the clock. Each tick advances 15 simulated minutes.

The activity tab shows what your student is doing. At a desk, use Previous page and Next page to read the five lessons in the OOP handbook. Take a seat at the university before 18:00. The paper opens at 09:45 and shows one question at a time. Choose an answer to each of the five questions and hand it in. Three correct answers pass. The clock waits while you read, and handing in costs one simulated hour.

The phone calls Hla, the kitchen serves koshary, and the courtyard has its own sounds. Use **View > Mute student-life sounds** to silence the simulation. The console uses the skin tone and shirt color you chose at the start.

A Team Radiant project built with C++ and Qt 6.

Use **Full screen** or **F11** to switch display modes at any time. The room and console scale proportionally; mouse input follows the same scene coordinates.

## Play Escape from Pistachio

Click the apartment’s game console, or stand in its highlighted floor area and press E. The console opens Escape from Pistachio in the same window. Choose **Start escape** to play. Use **Back to apartment** at any time, or **Quit** on Pistachio’s title screen, to return. The Cairo clock pauses while the console is open and resumes at the same position and time. The student stays seated until you move, so the regular Gaming activity resumes. Press E at the seat to start another visit at Pistachio’s title screen.

The ConsoleScreen class in [MainWindow.cpp](src/gui/screens/MainWindow.cpp) hosts the loading screen and game widget. The [Pistachio game](games/pistachio) includes five levels. The separate command-line simulation in `src/console` is also available.

## Read the project

Click the apartment desk and follow the student through four files.

1. [RoomScene.cpp](src/gui/rooms/RoomScene.cpp) defines the desk as a Study station. Show its clickable area and the point where the student stands.
2. [Navigation.cpp](src/gui/play/Navigation.cpp) handles the click, routes the student around furniture, and calls `useStation` on arrival. Pressing E at the desk reaches the same function.
3. [WorldController.hpp](src/gui/WorldController.hpp) passes the activity to the simulation. Its timer advances the world and emits a snapshot for the screen.
4. [World.cpp](src/engine/World.cpp) checks whether studying is allowed. Each tick adds 15 minutes of study and calls `Character::tick`. The character loops over its needs and calls each one's virtual `tick`. Energy falls by 0.75 per study tick.

To show the OOP design, open [World.hpp](src/engine/World.hpp) beside World.cpp. Find the abstract `Need` class, its private value, the four subclasses and their overrides. Then find the character's collection of `unique_ptr<Need>`.

| Another feature to demonstrate | Where to open the code |
| --- | --- |
| New game, appearance selection, and opening the apartment console | [MainWindow.cpp](src/gui/screens/MainWindow.cpp) |
| Clock, needs bars, and activity panel | [Apartment.cpp](src/gui/screens/Apartment.cpp) |
| Handbook pages and exam answers | [Coursework.cpp](src/gui/screens/Coursework.cpp) |
| Room painting and drawing the student | [ApartmentCanvas.cpp](src/gui/play/ApartmentCanvas.cpp) and [Avatar.cpp](src/gui/play/Avatar.cpp) |
| Phone, kitchen, and courtyard sounds | [RoomAudio.cpp](src/gui/play/RoomAudio.cpp) |
| Embedded Pistachio game loop | [Game.cpp](games/pistachio/game/window/Game.cpp) |

## Build and run on Windows

Install CMake 3.24 or newer, Ninja, Qt 6.2 or newer with Widgets and Multimedia, and the matching MinGW C++17 compiler. Use a shell with the Qt and compiler bin directories and Ninja on PATH. Set CMAKE_PREFIX_PATH to your Qt installation. The example uses the local Qt installation.

```powershell
$env:Path = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:Path
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64
cmake --build build
& ".\build\desktop\StudentLifeSimulator.exe"
```

The console executable is in the same directory. For a console-only build, configure a separate directory with `-DSTUDENT_LIFE_BUILD_GUI=OFF`.
