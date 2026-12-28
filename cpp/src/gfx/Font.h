// Font: loads a TrueType font file and draws text with it onto a Canvas.
// The web game uses the font "Lexend Deca"; the same font files ship in cpp/assets/fonts.
// (Reading the font file is done by the small library stb_truetype, in third_party/.)
#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include "gfx/Canvas.h"

namespace lc {

class Font {
public:
    // Throws std::runtime_error if the file cannot be read.
    explicit Font(const std::string& path);
    ~Font();
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

    // Width of the text at the given size (CSS pixels). letterSpacing is extra space after each letter.
    float measure(const std::string& text, float size, float letterSpacing = 0) const;
    // Height of one line of text, as the browser lays it out with "line-height: normal".
    float lineHeight(float size) const;
    // Distance from the top of a line to the line the letters stand on.
    float ascent(float size) const;

    // Draws text with its left end at x, standing on the line y = baseline.
    void draw(Canvas& canvas, const std::string& text, float x, float baseline, float size, Color color, float letterSpacing = 0) const;
    // Draws one line of text centered on the point (cx, cy).
    void drawCentered(Canvas& canvas, const std::string& text, float cx, float cy, float size, Color color) const;
    // Draws text starting at x, vertically centered on cy.
    void drawLeft(Canvas& canvas, const std::string& text, float x, float cy, float size, Color color, float letterSpacing = 0) const;

    // Splits text into lines no wider than maxWidth, breaking at spaces.
    std::vector<std::string> wrap(const std::string& text, float size, float maxWidth) const;

private:
    struct Glyph { int w = 0, h = 0, left = 0, top = 0; std::vector<uint8_t> coverage; };
    const Glyph& glyph(int index, float pixelSize, int subpixel) const;

    struct Impl;
    std::unique_ptr<Impl> impl_;
    // Letters already turned into pixels, by (glyph, size in quarter pixels, sideways shift in quarter pixels).
    mutable std::map<std::tuple<int, int, int>, Glyph> cache_;
};

}  // namespace lc
