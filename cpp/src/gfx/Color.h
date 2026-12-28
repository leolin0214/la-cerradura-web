// Color: an RGB color with opacity, plus the helpers the drawing code needs (mixing, fading).
#pragma once
#include <cstdint>

namespace lc {

struct Color {
    float r = 0, g = 0, b = 0;   // 0..255
    float a = 1;                 // opacity, 0..1

    // A color written the way CSS writes it: Color::hex(0x4a4a4a).
    static Color hex(uint32_t rgb, float alpha = 1) {
        return { float((rgb >> 16) & 255), float((rgb >> 8) & 255), float(rgb & 255), alpha };
    }
    // The same color with its opacity multiplied by k.
    Color faded(float k) const { return { r, g, b, a * k }; }
    // The color a share t of the way from this one to the other (t = 0: this, t = 1: other).
    Color mix(const Color& o, float t) const {
        return { r + (o.r - r) * t, g + (o.g - g) * t, b + (o.b - b) * t, a + (o.a - a) * t };
    }
    // Brighter or darker, like the CSS filter brightness(k).
    Color brightened(float k) const {
        auto cap = [](float v) { return v > 255 ? 255.f : v; };
        return { cap(r * k), cap(g * k), cap(b * k), a };
    }
};

}  // namespace lc
