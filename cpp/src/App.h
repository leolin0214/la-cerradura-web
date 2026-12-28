// App: the game as a whole. It opens the window, loads the fonts, the levels and the saved progress, shows the
// menu or a level, and runs the loop that passes the player's input to the screen and paints it.
// (The web game's js/app.js.)
#pragma once
#include <memory>
#include <string>

#include "core/LevelStore.h"
#include "core/Progress.h"
#include "gfx/Tween.h"
#include "platform/Window.h"
#include "ui/BoardView.h"
#include "ui/GameScreen.h"
#include "ui/MenuScreen.h"
#include "ui/Screen.h"

namespace lc {

class App : private Navigator {
public:
    struct Options {
        std::string dataFolder;      // the folder holding levels/ and the fonts; "" to look for it
        std::string startPlace;      // a level to open at once, such as "A01"; "" for the menu
        std::string progressFile;    // where to keep progress; "" for the usual place
        int width = 1280, height = 800;
    };

    explicit App(const Options& options);
    // Runs until the window is closed.
    void run();

private:
    // Navigator
    void showMenu() override;
    void openLevel(int k) override;

    void show(Screen* screen);
    void handle(const SDL_Event& event, bool& quit);
    void paint();
    double now() const { return SDL_GetTicks() / 1000.0; }

    Window window_;
    std::unique_ptr<Fonts> fonts_;
    std::unique_ptr<LevelStore> store_;      // null when the levels could not be loaded
    std::unique_ptr<Progress> progress_;
    std::unique_ptr<MenuScreen> menu_;
    std::unique_ptr<GameScreen> game_;       // null when there are no levels
    Screen* current_ = nullptr;
    Tween screenFade_{ 1 };                  // a screen fades in when it is shown
    bool dirty_ = true;                      // the window needs painting again
};

// Finds the folder that holds levels/index.json: next to the program, in the folders above it, or the folder
// the program was built from. Returns "" if it is nowhere.
std::string findDataFolder(const std::string& preferred);
// Finds the folder holding the font files, given the data folder. Returns "" if it is nowhere.
std::string findFontFolder(const std::string& dataFolder);

}  // namespace lc
