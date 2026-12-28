#include "platform/Window.h"

#include <stdexcept>

namespace lc {

Window::Window(const std::string& title, int width, int height) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(std::string("SDL could not start: ") + SDL_GetError());
    window_ = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height,
                               SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window_) throw std::runtime_error(std::string("SDL could not open a window: ") + SDL_GetError());
    SDL_SetWindowMinimumSize(window_, 360, 420);
    // Prefer the graphics card and wait for the screen's refresh; fall back to plain software drawing.
    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer_) throw std::runtime_error(std::string("SDL could not create a renderer: ") + SDL_GetError());
    arrow_ = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
    hand_ = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND);
}

Window::~Window() {
    if (texture_) SDL_DestroyTexture(texture_);
    if (arrow_) SDL_FreeCursor(arrow_);
    if (hand_) SDL_FreeCursor(hand_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

Canvas& Window::canvas() {
    int points = 0, pointsH = 0, pixels = 0, pixelsH = 0;
    SDL_GetWindowSize(window_, &points, &pointsH);
    SDL_GetRendererOutputSize(renderer_, &pixels, &pixelsH);
    canvas_.resize(pixels, pixelsH, points > 0 ? float(pixels) / float(points) : 1.f);
    return canvas_;
}

void Window::present() {
    const int w = canvas_.pixelWidth(), h = canvas_.pixelHeight();
    if (!texture_ || w != textureW_ || h != textureH_) {
        if (texture_) SDL_DestroyTexture(texture_);
        texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        textureW_ = w; textureH_ = h;
    }
    if (!texture_) return;
    SDL_UpdateTexture(texture_, nullptr, canvas_.pixels(), w * int(sizeof(uint32_t)));
    SDL_RenderClear(renderer_);
    SDL_RenderCopy(renderer_, texture_, nullptr, nullptr);
    SDL_RenderPresent(renderer_);
}

void Window::setHandCursor(bool hand) {
    if (hand == handShown_) return;
    handShown_ = hand;
    SDL_SetCursor(hand ? hand_ : arrow_);
}

}  // namespace lc
