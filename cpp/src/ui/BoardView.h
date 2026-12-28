// BoardView: draws a level and plays it. (The web game's js/view.js.)
//
//   BoardView board(fonts, listener);
//   board.load(level, cellSize, now);     // show a level
//   board.tap(cell, now);                 // the player tapped a cell
//   board.undo(now);  board.reset(now);
//   board.draw(canvas, x, y, now);        // paint it with its top-left corner at (x, y)
//
// It keeps the level, the position being played and the positions before it (for undo), and for every cell
// the small animations that make changes ripple outward from the tapped cell.
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "core/Level.h"
#include "gfx/Canvas.h"
#include "gfx/Font.h"
#include "gfx/Tween.h"

namespace lc {

// The fonts the game uses: the same font in three weights.
struct Fonts {
    Font light, regular, medium;
    Fonts(const std::string& folder)
        : light(folder + "/LexendDeca-Light.ttf"), regular(folder + "/LexendDeca-Regular.ttf"), medium(folder + "/LexendDeca-Medium.ttf") {}
};

class BoardView {
public:
    // Who wants to hear about the game being played.
    class Listener {
    public:
        virtual ~Listener() = default;
        // A sentence for the player, such as why a cell cannot be flipped.
        virtual void boardSays(const std::string& text) = 0;
        // The position changed (a move, an undo, a reset or a new level).
        virtual void boardChanged(BoardView& board) = 0;
    };

    // A move: flipping a cell by hand, or opening a lock.
    struct Move { enum Kind { Flip, Open } kind; int index; };

    BoardView(const Fonts& fonts, Listener& listener) : fonts_(fonts), listener_(listener) {}

    // Shows a level from its start. cellSize is the width of one cell in CSS pixels. With enter = true the
    // tiles arrive one diagonal after another.
    void load(const Level& level, float cellSize, double now, bool enter);
    // Takes the level off the board (nothing is drawn or playable until the next load).
    void clear() { levels_.clear(); cells_.clear(); history_.clear(); hover_ = -1; }
    bool loaded() const { return !levels_.empty(); }
    const Level& level() const { return levels_.back(); }
    int moves() const { return int(history_.size()); }
    bool won() const { return loaded() && level().won(position_); }

    // The player tapped cell i: flips it, or (on the second tap within half a second) opens its lock.
    void tap(int i, double now);
    // Makes a move; false when the rules do not allow it.
    bool move(Move m, double now);
    void undo(double now);
    void reset(double now);

    // Changes the width of one cell (the window was resized).
    void setCellSize(float cellSize) { cellSize_ = cellSize; }
    // Size of the whole board in CSS pixels.
    float width() const { return loaded() ? level().cols * cellSize_ : 0; }
    float height() const { return loaded() ? level().rows * cellSize_ : 0; }
    // The cell under the point (px, py), given the board's top-left corner, or -1.
    int cellAt(float px, float py, float boardX, float boardY) const;
    // The cell the mouse is over (drawn slightly brighter), or -1.
    void setHover(int cell) { hover_ = cell; }

    // Paints the board. opacity and zoom apply to the board as a whole (used when one level makes way for the next).
    void draw(Canvas& canvas, float boardX, float boardY, double now, float opacity = 1, float zoom = 1) const;
    // True while something on the board is still moving.
    bool animating(double now) const;

private:
    // The animations of one cell.
    struct CellAnim {
        CellLook look;            // what the cell looked like at the last change
        Tween white;              // 0 black .. 1 white
        Tween bar;                // the diagonal bar of a held cell
        Tween pin, crack;         // stripes, dashed square
        Tween padGone;            // 0 padlock shown .. 1 padlock flown off (its lock was opened)
        Pulse pop, shake, enter;  // shrinks for a moment when it flips; shakes when refused; arrives at load
        std::string label;        // text under the padlock
        bool padOff = false;      // the lock cannot open right now: its padlock is drawn fainter
    };

    // Brings every cell's look up to date with the position. from: the cell the change starts at,
    // NO_RIPPLE for no ripple, SWEEP for a sweep from the top-left corner (reset).
    static constexpr int NO_RIPPLE = -1, SWEEP = -2;
    void refresh(int from, double now, bool snap = false);
    // Grid distance of every cell from the tapped cell, so changes ripple outward from it.
    std::vector<float> distances(int from) const;
    void say(const std::string& text);
    void shake(int i, double now);
    void drawCell(Canvas& canvas, int i, float x, float y, float size, double now, float opacity) const;
    void drawPadlock(Canvas& canvas, const struct TilePaint& paint, int lock, const CellAnim& a, double now, float opacity) const;

    const Fonts& fonts_;
    Listener& listener_;
    std::vector<Level> levels_;                       // holds the one level being played (empty before load)
    Position position_;
    std::vector<std::pair<Position, int>> history_;   // earlier positions, each with the cell that was tapped
    std::vector<CellAnim> cells_;
    float cellSize_ = 96;
    int lastTapCell_ = -1;                            // for double taps on a lock
    double lastTapTime_ = 0;
    int hover_ = -1;
};

}  // namespace lc
