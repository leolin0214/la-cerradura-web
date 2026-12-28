# La Cerradura in C++ with SDL2. Build:
#   cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
#   cmake --build cpp/build --config Release
cmake_minimum_required(VERSION 3.16)
project(LaCerradura LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)   # the game paints every pixel itself, so an unoptimized build is slow
endif()

# --- SDL2: use the one installed on this machine; if there is none, download and build it. ---------------
option(LC_FETCH_SDL "Download and build SDL2 when it is not installed" ON)
find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
  find_package(SDL2 MODULE QUIET)
endif()
if(TARGET SDL2::SDL2)
  set(LC_SDL_TARGETS SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
  set(LC_SDL_TARGETS SDL2::SDL2-static)
elseif(SDL2_FOUND AND SDL2_LIBRARIES)
  # Older SDL2 packages only set variables.
  add_library(lc_sdl2 INTERFACE)
  target_include_directories(lc_sdl2 INTERFACE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(lc_sdl2 INTERFACE ${SDL2_LIBRARIES})
  set(LC_SDL_TARGETS lc_sdl2)
elseif(LC_FETCH_SDL)
  message(STATUS "SDL2 is not installed: downloading and building it (this takes a few minutes the first time)")
  include(FetchContent)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.tar.gz)
  FetchContent_MakeAvailable(SDL2)
  set(LC_SDL_TARGETS SDL2::SDL2-static)
else()
  message(FATAL_ERROR "SDL2 was not found. Install it (see cpp/README.md) or configure with -DLC_FETCH_SDL=ON.")
endif()

# --- The game without its window: rules, levels, drawing. Has no SDL in it, so the tests can use it. -------
add_library(lc_game STATIC
  src/core/Json.cpp
  src/core/Level.cpp
  src/core/LevelStore.cpp
  src/core/Progress.cpp
  src/blocks/Blocks.cpp
  src/blocks/WallBlock.cpp
  src/blocks/PinBlock.cpp
  src/blocks/CountBlock.cpp
  src/blocks/BridgeBlock.cpp
  src/blocks/CrackBlock.cpp
  src/blocks/TwinBlock.cpp
  src/blocks/DoubleBlock.cpp
  src/blocks/BlastBlock.cpp
  src/blocks/TunnelBlock.cpp
  src/blocks/ShadeBlock.cpp
  src/gfx/SvgPath.cpp
  src/gfx/Canvas.cpp
  src/gfx/Font.cpp
  src/ui/BoardView.cpp
  src/ui/MenuScreen.cpp
  src/ui/GameScreen.cpp)
target_include_directories(lc_game PUBLIC src)
target_include_directories(lc_game SYSTEM PRIVATE third_party)

# --- The game. -------------------------------------------------------------------------------------------
add_executable(la-cerradura src/main.cpp src/App.cpp src/platform/Window.cpp)
target_link_libraries(la-cerradura PRIVATE lc_game ${LC_SDL_TARGETS})
# So a freshly built game finds levels/ and the fonts wherever its build folder is.
get_filename_component(LC_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
target_compile_definitions(la-cerradura PRIVATE LC_SOURCE_ROOT="${LC_REPO_ROOT}")
if(WIN32)
  # No black console window behind the game; main() stays an ordinary main().
  set_target_properties(la-cerradura PROPERTIES WIN32_EXECUTABLE ON)
  if(MSVC)
    target_link_options(la-cerradura PRIVATE /ENTRY:mainCRTStartup)
  endif()
endif()

if(MSVC)
  target_compile_options(lc_game PRIVATE /W3)
else()
  target_compile_options(lc_game PRIVATE -Wall -Wextra)
  target_compile_options(la-cerradura PRIVATE -Wall -Wextra)
endif()

# --- "cmake --install" makes a folder that can be copied anywhere: the game, the levels, the fonts. ------
install(TARGETS la-cerradura RUNTIME DESTINATION .)
install(DIRECTORY ${LC_REPO_ROOT}/levels DESTINATION .)
install(DIRECTORY assets DESTINATION .)

# --- Tests: every level must be solvable in exactly the number of moves its file says. -------------------
enable_testing()
add_executable(lc_rules_test tests/rules_test.cpp)
target_link_libraries(lc_rules_test PRIVATE lc_game)
add_test(NAME rules COMMAND lc_rules_test ${LC_REPO_ROOT})

# Small in-memory boards isolate rule failures from changes to the campaign.
add_executable(lc_blocks_test tests/blocks_test.cpp)
target_link_libraries(lc_blocks_test PRIVATE lc_game)
add_test(NAME blocks COMMAND lc_blocks_test)
