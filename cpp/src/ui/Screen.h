// Screen: one page of the game (the menu or a level). The App shows one screen at a time and passes it the
// player's clicks and keys. Navigator is how a screen asks to go somewhere else.
#pragma once
#include "gfx/Canvas.h"

namespace lc {

// The keys the game listens to, already translated from the keyboard.
enum class Key { Undo, Reset, Menu, Previous, Next };

class Navigator {
public:
    virtual ~Navigator() = default;
    virtual void showMenu() = 0;
    // Opens the level at position k in play order.
    virtual void openLevel(int k) = 0;
};

class Screen {
public:
    virtual ~Screen() = default;
    // Paints the screen. now is the time in seconds since the game started.
    virtual void draw(Canvas& canvas, double now) = 0;
    // The mouse moved to (x, y), in CSS pixels; (-1, -1) when it left the window.
    virtual void mouseMoved(float x, float y) = 0;
    virtual void clicked(float x, float y, double now) = 0;
    virtual void keyPressed(Key, double /*now*/) {}
    virtual void scrolled(float /*amount*/) {}
    // True when a click at (x, y) would do something (the App shows a hand cursor there).
    virtual bool clickableAt(float x, float y) const = 0;
    // True while something on the screen is moving and it must be painted again.
    virtual bool animating(double now) const = 0;
};

}  // namespace lc
