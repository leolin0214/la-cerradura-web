// TilePaint: everything a block needs to draw its part of one cell.
//
// The web game draws a tile as a small SVG picture 100 units wide. The helpers here take coordinates in those
// same units, so the numbers in the blocks' drawing code are the numbers of the web game's SVG.
#pragma once
#include "core/Level.h"
#include "gfx/Canvas.h"
#include "gfx/Color.h"
#include "gfx/SvgPath.h"

namespace lc {

struct TilePaint {
    Canvas& canvas;
    const Level& level;
    const Position& position;
    int cell;                 // which cell is being drawn

    // Where the tile picture is on the canvas: its top-left corner, and the size of one of its 100 units.
    // (The tile shrinks for a moment when it flips, so this can differ from the cell's own box below.)
    Point tileOrigin;
    float tileUnit;
    // The cell's own box: marks drawn over the tile, and the padlock, do not shrink with it.
    Point cellOrigin;
    float cellSize;

    // Colors of this tile right now. They glide between the black set and the white set while a cell flips.
    Color border;             // the tile's margin; also the color of stripes and of the "held" bar
    Color face;               // the tile's face
    Color ink;                // marks and text on the tile
    Color crackInk;           // the dashed square of a cracked cell
    Color dim;                // the grey of a bridge ring

    // How white the tile is right now: 0 black, 1 white, in between while it flips.
    float whiteAmount;
    // How strongly each mark shows, 0 (hidden) to 1; these glide too.
    float pinAmount;          // stripes of a pinned cell
    float crackAmount;        // dashed square of a cracked cell

    // --- drawing in tile units (0..100), added to the canvas's current shape -----------------------------
    void tileStroke(const SvgPath& path, float lineWidth) const { canvas.addStroke(path, tileOrigin, tileUnit, lineWidth); }
    void tileRing(float cx, float cy, float r, float lineWidth) const {
        canvas.addRing(tileOrigin.x + cx * tileUnit, tileOrigin.y + cy * tileUnit, r * tileUnit, lineWidth * tileUnit);
    }
    // --- drawing in cell units (0..100): marks over the tile ----------------------------------------------
    float cellUnit() const { return cellSize / 100; }
    void decoStroke(const SvgPath& path, float lineWidth) const { canvas.addStroke(path, cellOrigin, cellUnit(), lineWidth); }
    void decoFill(const SvgPath& path) const { canvas.addFill(path, cellOrigin, cellUnit()); }
    void decoCircle(float cx, float cy, float r) const {
        canvas.addCircle(cellOrigin.x + cx * cellUnit(), cellOrigin.y + cy * cellUnit(), r * cellUnit());
    }
};

}  // namespace lc
