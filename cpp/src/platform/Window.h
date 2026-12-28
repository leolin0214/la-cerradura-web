// Window: the game's window on the screen, made with SDL.
// The game paints each frame into the window's Canvas; present() hands that picture to SDL, which shows it.
#pragma once
#include <string>

#include <SDL.h>

#include "gfx/Canvas.h"

namespace lc {

class Window {
public:
    // Opens a window width x height (in screen points, the same as CSS pixels). Throws std::runtime_error
    // if SDL cannot open one.
    Window(const std::string& title, int width, int height);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // The picture to paint the next frame into. Call again after the window was resized: this fits the
    // canvas to the window (on a dense screen such as Retina it has more pixels than the window has points).
    Canvas& canvas();
    // Shows the canvas on the screen.
    void present();
    // Shows a hand cursor (over something clickable) or the normal arrow.
    void setHandCursor(bool hand);

private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;   // the canvas's pixels, uploaded for SDL to draw
    int textureW_ = 0, textureH_ = 0;
    SDL_Cursor* arrow_ = nullptr;
    SDL_Cursor* hand_ = nullptr;
    bool handShown_ = false;
    Canvas canvas_;
};

}  // namespace lc
