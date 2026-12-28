// La Cerradura, the desktop game: a C++ translation of the web game, drawn with SDL.
//
//   la-cerradura                 start at the menu
//   la-cerradura --level A01     open a level at once
//   la-cerradura --data <folder> the folder that holds levels/ (found by itself when run from the repository)
//   la-cerradura --size 1280x800 the size of the window
//   la-cerradura --progress <file>  keep the solved levels in this file
#define SDL_MAIN_HANDLED   // the program has an ordinary main(); SDL does not need to replace it
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

#include <SDL.h>

#include "App.h"

int main(int argc, char** argv) {
    SDL_SetMainReady();
    lc::App::Options options;
    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--level" && hasValue) options.startPlace = argv[++i];
        else if (arg == "--data" && hasValue) options.dataFolder = argv[++i];
        else if (arg == "--progress" && hasValue) options.progressFile = argv[++i];
        else if (arg == "--size" && hasValue) {
            if (std::sscanf(argv[++i], "%dx%d", &options.width, &options.height) != 2) { std::fprintf(stderr, "--size wants WIDTHxHEIGHT, for example 1280x800\n"); return 2; }
        } else {
            std::printf("Usage: la-cerradura [--level A01] [--data <folder>] [--size 1280x800] [--progress <file>]\n");
            return arg == "--help" || arg == "-h" ? 0 : 2;
        }
    }
    try {
        lc::App app(options);
        app.run();
    } catch (const std::exception& e) {
        // Something the game cannot run without is missing: say so in a box, and in the terminal.
        std::fprintf(stderr, "La Cerradura: %s\n", e.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "La Cerradura", e.what(), nullptr);
        return 1;
    }
    return 0;
}
