// Canvas: the picture of one frame, kept in memory as pixels, with smooth-edged (anti-aliased) drawing.
//
// SDL itself only draws jagged lines and rectangles, and the web game is made of rounded tiles, circles and
// thick round-ended strokes. So the game paints each frame into this Canvas and hands the finished picture to
// SDL, which puts it on the screen (see platform/Window).
//
// How to draw: build a shape out of parts, then fill it with a color.
//     canvas.beginShape();
//     canvas.addRoundRect(10, 10, 80, 80, 5);
//     canvas.addCircle(50, 50, 20);
//     canvas.fillShape(Color::hex(0x333333));
// The parts of one shape are merged first, so a half-transparent shape never shows its overlaps.
// All sizes are in the same units as CSS pixels; the canvas multiplies them by its scale (2 on a Retina
// screen), so the rest of the game never thinks about screen density.
#pragma once
#include <cstdint>
#include <vector>

#include "gfx/Color.h"
#include "gfx/SvgPath.h"

namespace lc {

class Canvas {
public:
    // Size in real screen pixels, and how many of those one CSS pixel covers.
    void resize(int pixelWidth, int pixelHeight, float scale);
    int pixelWidth() const { return w_; }
    int pixelHeight() const { return h_; }
    float scale() const { return scale_; }
    float width() const { return w_ / scale_; }     // in CSS pixels
    float height() const { return h_ / scale_; }
    const uint32_t* pixels() const { return pixels_.data(); }   // rows of 0xAARRGGBB

    // Everything drawn afterwards is this much see-through (multiplies each color's own opacity).
    void setOpacity(float opacity) { opacity_ = opacity; }
    float opacity() const { return opacity_; }
    // A second, outer opacity for a whole screen that is fading in; it multiplies the one above.
    void setScreenOpacity(float opacity) { screenOpacity_ = opacity; }

    // Paints the page background of the web game: white in the middle fading to light grey at the corners.
    void paintBackground(Color center, Color edge);

    // --- building a shape -------------------------------------------------------------------------------
    void beginShape();
    // A rectangle with rounded corners. blur > 0 gives it a soft edge that wide (used for shadows).
    void addRoundRect(float x, float y, float w, float h, float radius, float blur = 0);
    void addCircle(float cx, float cy, float radius);
    // A circle outline with the given line width.
    void addRing(float cx, float cy, float radius, float lineWidth);
    // A thick line with round ends.
    void addLine(Point a, Point b, float lineWidth);
    // The outline of a path, drawn with a round pen. Points are (x * unit + origin).
    void addStroke(const SvgPath& path, Point origin, float unit, float lineWidth);
    // The same, but as a dashed line: dash long pieces with gap long spaces (lengths in path units).
    void addDashedStroke(const SvgPath& path, Point origin, float unit, float lineWidth, float dash, float gap);
    // The inside of a path. Where its outlines overlap an even number of times there is a hole (SVG even-odd).
    void addFill(const SvgPath& path, Point origin, float unit);

    // --- painting the shape -----------------------------------------------------------------------------
    void fillShape(Color color);
    // Fills with a three-color gradient running from point a to point b (CSS linear-gradient with a middle stop).
    void fillShapeGradient(Color c0, Color c1, Color c2, Point a, Point b);

    // --- shortcuts for a shape made of one part ----------------------------------------------------------
    void fillRoundRect(float x, float y, float w, float h, float radius, Color color);
    void fillCircle(float cx, float cy, float radius, Color color);
    // A soft shadow under a rounded rectangle, like CSS box-shadow: 0 dy blur color.
    void dropShadow(float x, float y, float w, float h, float radius, float dy, float blur, Color color);

    // Paints a ready-made coverage picture (one byte per pixel, 255 = fully covered) in one color.
    // x and y are in real pixels. Text uses this for its letters.
    void blendMask(const uint8_t* coverage, int maskW, int maskH, int x, int y, Color color);

private:
    // Marks the pixel as covered at least this much (0..1).
    void cover(int x, int y, float amount);
    struct Box { int x0, y0, x1, y1; };
    // The pixels a part can touch, clipped to the canvas; also grows the shape's own box.
    Box claim(float minX, float minY, float maxX, float maxY);
    void capsule(Point a, Point b, float radius);   // in real pixels

    int w_ = 0, h_ = 0;
    float scale_ = 1, opacity_ = 1, screenOpacity_ = 1;
    std::vector<uint32_t> pixels_;
    std::vector<uint8_t> mask_;          // how much of each pixel the shape being built covers
    Box dirty_{ 0, 0, 0, 0 };            // the part of mask_ in use
    std::vector<uint32_t> background_;   // the page background, painted once per window size
    Color bgCenter_, bgEdge_;
};

}  // namespace lc
