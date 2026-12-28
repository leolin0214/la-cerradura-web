# La Cerradura in C++ (SDL2)

The game from the top of this repository (menu, levels, rules, saved progress), translated to C++ and drawn
with SDL2. The level editor, the solver and the generator are not part of it. It reads the same `levels/`
folder as the web game, so a level changed there changes here too.

## Build and run

You need a C++17 compiler and CMake 3.16 or newer. SDL2 is used if it is installed; if it is not, CMake
downloads and builds it (needs internet the first time, and takes a few minutes).

```
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
cmake --build cpp/build --config Release
```

Then run the program from anywhere inside the repository:

| System | Getting SDL2 first (optional) | Run |
|---|---|---|
| Linux | `sudo apt install libsdl2-dev` (or your distribution's package) | `cpp/build/la-cerradura` |
| macOS | `brew install sdl2` | `cpp/build/la-cerradura` |
| Windows (Visual Studio) | nothing: let CMake download it | `cpp\build\Release\la-cerradura.exe` |
| Windows (MSYS2 MinGW) | `pacman -S mingw-w64-x86_64-SDL2` | `cpp/build/la-cerradura.exe` |

Options: `--level A01` opens a level at once, `--size 1280x800` sets the window size, `--data <folder>` names
the folder that holds `levels/` (only needed when the program is moved out of the repository) and
`--progress <file>` says where solved levels are kept.

`cmake --install cpp/build --prefix <folder>` makes a folder with the program, the levels and the fonts that
can be copied anywhere (if the game was built against an installed SDL2 instead of the downloaded one, the
other machine needs SDL2 too).

Run both rule checks from the repository root after building.

```
ctest --test-dir cpp/build -C Release --output-on-failure
```

- `rules` compares each level's shortest solution with the `best` value saved by the web solver.
- `blocks` checks symbol lookup and copying, pinned cells, bridges and counting locks on in-memory boards.
  Run just this suite with `ctest --test-dir cpp/build -C Release -R blocks --output-on-failure`.

Keep `src/blocks/SymbolBlock.h` with `PinBlock.cpp`, `BridgeBlock.cpp` and `CountBlock.cpp` when merging.
The factories and `allBlocks()` registration stay unchanged. Symbol order determines the count values
and the black/white order of the pin pair.

## Playing

The same as the web game. Click a cell to flip it; double-click a lock to open it. Keys: `Z` or `U` undo, `R`
reset, `Esc` or `Q` menu, left and right arrows for the previous and next level. Solved levels are remembered
in a file in your user folder.

## How the code is laid out

Everything is in `src/`, one class per file, each with a comment at the top saying what it is for.

| Folder | What is in it | Web game counterpart |
|---|---|---|
| `core/` | `Level` (the rules: cells, locks, groups), `Block` (the interface special blocks implement), `LevelStore` (reads `levels/`), `Progress` (solved levels), `Json` | `js/lock.js`, parts of `js/app.js` |
| `blocks/` | one class per special block: wall, pin, count, bridge, crack, twin, double, blast, tunnel, shade. Each holds the block's rule, checks, sentence in the rules box and drawing. `Blocks.cpp` lists them. | `js/blocks/*.js`, `js/load.js` |
| `gfx/` | `Canvas` (smooth-edged drawing into a picture in memory), `SvgPath` (reads SVG path text, so icons use the web game's own paths), `Font` (text), `Tween` (animation), `Color` | what the browser does for the web game |
| `ui/` | `BoardView` (draws and plays a level), `MenuScreen`, `GameScreen`, `Theme` (colors and timings from `style.css`) | `js/view.js`, `js/app.js`, `style.css`, `index.html` |
| `platform/` | `Window`: the SDL window; shows the Canvas on screen | – |
| `App`, `main.cpp` | starts everything and runs the input and paint loop | `js/app.js` |

How a frame reaches the screen: the game paints into a `Canvas` (plain memory), `Window::present` copies it into
an SDL texture, and SDL draws that texture in the window. SDL also supplies the window, the mouse and the
keyboard. The game paints its own pixels because SDL's built-in drawing has no rounded shapes or smooth edges.

To add a block: write `src/blocks/<Name>Block.cpp`, add it to `Blocks.h`, `Blocks.cpp` and `CMakeLists.txt`.

## Other people's work in this folder

- `assets/fonts/` – the font Lexend Deca (the one the web game uses), under the SIL Open Font License; see
  `assets/fonts/OFL.txt`.
- `third_party/stb_truetype.h` – reads font files; public domain / MIT, by Sean Barrett.
