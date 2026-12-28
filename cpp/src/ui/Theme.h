// Theme: the colors and timings of the game, the same values as the web game's style.css.
#pragma once
#include "gfx/Color.h"

namespace lc {

struct Theme {
    // The page.
    static inline const Color background = Color::hex(0xffffff);       // --bg
    static inline const Color backgroundEdge = Color::hex(0xf1f1f1);   // --bg2
    static inline const Color text = Color::hex(0x666666);             // --ink
    static inline const Color dim = Color::hex(0xb0b0b0);              // --dim

    // A white tile: margin, face, cracked-cell dashes, ink.
    static inline const Color whiteBorder = Color::hex(0xdedede);      // --wb
    static inline const Color whiteFace = Color::hex(0xf2f2f2);        // --wf
    static inline const Color whiteCrack = Color::hex(0xc2c2c2);       // --wx
    static inline const Color whiteInk = Color::hex(0x4a4a4a);         // --wi
    // A black tile.
    static inline const Color blackBorder = Color::hex(0x4a4a4a);      // --bb
    static inline const Color blackFace = Color::hex(0x333333);        // --bf
    static inline const Color blackCrack = Color::hex(0x747474);       // --bx
    static inline const Color blackInk = Color::hex(0xf2f2f2);         // --bi

    // Seconds.
    static constexpr double flipTime = 0.32;    // --t: how long a tile takes to change color
    static constexpr double rippleStep = 0.07;  // --step: delay per cell of distance from the tapped cell
};

}  // namespace lc
