#include "App.h"

#include <fstream>
#include <stdexcept>
#include <vector>

#include "core/Files.h"
#include "ui/Theme.h"

namespace lc {

namespace {

bool fileExists(const std::string& path) { return std::ifstream(filePath(path)).good(); }

// The folder the program file is in, with a trailing slash.
std::string programFolder() {
    char* base = SDL_GetBasePath();
    std::string folder = base ? base : "./";
    SDL_free(base);
    return folder;
}

}  // namespace

std::string findDataFolder(const std::string& preferred) {
    std::vector<std::string> tries;
    if (!preferred.empty()) tries.push_back(preferred);
    const std::string here = programFolder();
    // Next to the program (an installed or copied game), then up to four folders above it (a build folder
    // inside the repository), then the current folder, then the folder the program was built from.
    std::string up = here;
    for (int i = 0; i < 5; i++) { tries.push_back(up); up += "../"; }
    tries.push_back(".");
#ifdef LC_SOURCE_ROOT
    tries.push_back(LC_SOURCE_ROOT);
#endif
    for (const std::string& t : tries) if (fileExists(t + "/levels/index.json")) return t;
    return "";
}

std::string findFontFolder(const std::string& dataFolder) {
    std::vector<std::string> tries{ dataFolder + "/cpp/assets/fonts", dataFolder + "/assets/fonts", programFolder() + "assets/fonts" };
#ifdef LC_SOURCE_ROOT
    tries.push_back(std::string(LC_SOURCE_ROOT) + "/cpp/assets/fonts");
#endif
    for (const std::string& t : tries) if (fileExists(t + "/LexendDeca-Light.ttf")) return t;
    return "";
}

App::App(const Options& options) : window_("La Cerradura", options.width, options.height) {
    const std::string data = findDataFolder(options.dataFolder);
    const std::string fontFolder = findFontFolder(data);
    if (fontFolder.empty()) throw std::runtime_error("The font files (cpp/assets/fonts/LexendDeca-*.ttf) could not be found. Run the game from the repository, or pass --data <folder>.");
    fonts_ = std::make_unique<Fonts>(fontFolder);

    std::string problem;
    try {
        if (data.empty()) throw std::runtime_error("levels/index.json was not found");
        store_ = std::make_unique<LevelStore>(data);
    } catch (const std::exception& e) {
        problem = std::string("The levels could not be loaded (") + e.what() + "). Start the game from the repository folder, or pass --data <folder> with the folder that holds levels/.";
    }

    // Progress is kept in the per-user folder the system gives to this program.
    std::string progressFile = options.progressFile;
    if (progressFile.empty()) {
        char* pref = SDL_GetPrefPath("la-cerradura", "La Cerradura");
        if (pref) { progressFile = std::string(pref) + "progress.json"; SDL_free(pref); }
    }
    progress_ = std::make_unique<Progress>(progressFile);

    Navigator& navigator = *this;   // the screens ask the App to change screen through this
    menu_ = std::make_unique<MenuScreen>(*fonts_, store_.get(), *progress_, navigator, problem);
    if (store_ && store_->count() > 0) game_ = std::make_unique<GameScreen>(*fonts_, *store_, *progress_, navigator);
    current_ = menu_.get();

    // Like opening the web game at .../#A01.
    const int start = store_ ? store_->indexOf(options.startPlace) : -1;
    if (start >= 0) openLevel(start);
}

void App::show(Screen* screen) {
    if (current_ == screen) return;
    current_ = screen;
    screenFade_.snap(0);
    screenFade_.go(1, now(), 0, 0.35);
    dirty_ = true;
}

void App::showMenu() { show(menu_.get()); }

void App::openLevel(int k) {
    if (!game_) return;
    const bool arriving = current_ != game_.get();
    // Show the screen first so that its size is known when the level picks its cell size.
    show(game_.get());
    game_->open(k, now(), arriving);
    dirty_ = true;
}

void App::handle(const SDL_Event& e, bool& quit) {
    const double t = now();
    switch (e.type) {
    case SDL_QUIT: quit = true; break;
    case SDL_WINDOWEVENT:
        if (e.window.event == SDL_WINDOWEVENT_LEAVE) current_->mouseMoved(-1, -1);
        break;
    case SDL_MOUSEMOTION:
        current_->mouseMoved(float(e.motion.x), float(e.motion.y));
        break;
    case SDL_MOUSEBUTTONDOWN:
        if (e.button.button == SDL_BUTTON_LEFT) {
            current_->mouseMoved(float(e.button.x), float(e.button.y));
            current_->clicked(float(e.button.x), float(e.button.y), t);
        }
        break;
    case SDL_MOUSEWHEEL:
        current_->scrolled(float(e.wheel.y));
        break;
    case SDL_KEYDOWN:
        if (e.key.repeat) break;
        switch (e.key.keysym.sym) {
        case SDLK_z: case SDLK_u: current_->keyPressed(Key::Undo, t); break;
        case SDLK_r: current_->keyPressed(Key::Reset, t); break;
        case SDLK_ESCAPE: case SDLK_q: current_->keyPressed(Key::Menu, t); break;
        case SDLK_LEFT: current_->keyPressed(Key::Previous, t); break;
        case SDLK_RIGHT: current_->keyPressed(Key::Next, t); break;
        default: break;
        }
        break;
    default: break;
    }
    dirty_ = true;
}

void App::paint() {
    const double t = now();
    Canvas& canvas = window_.canvas();
    canvas.setScreenOpacity(1);
    canvas.setOpacity(1);
    canvas.paintBackground(Theme::background, Theme::backgroundEdge);
    canvas.setScreenOpacity(screenFade_.value(t));
    current_->draw(canvas, t);
    canvas.setScreenOpacity(1);
    window_.present();
}

void App::run() {
    bool quit = false;
    while (!quit) {
        SDL_Event event;
        const bool moving = current_->animating(now()) || screenFade_.running(now());
        // While nothing moves, sleep until the player does something; otherwise keep painting frames.
        if (!moving && !dirty_) { if (SDL_WaitEvent(&event)) handle(event, quit); }
        while (SDL_PollEvent(&event)) handle(event, quit);

        int mx = 0, my = 0;
        const bool inside = SDL_GetMouseFocus() != nullptr;
        SDL_GetMouseState(&mx, &my);
        window_.setHandCursor(inside && current_->clickableAt(float(mx), float(my)));

        dirty_ = false;
        paint();
    }
}

}  // namespace lc
