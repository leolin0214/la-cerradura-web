// Shade lock: opens only while its own cell has the color of its dot.
// In "extra" it is an S (opens while the cell is black in the data, drawn white) or an M (the other color).
#include <algorithm>

#include "blocks/Blocks.h"
#include "ui/Theme.h"
#include "ui/TilePaint.h"

namespace lc {

class ShadeBlock : public Block {
public:
    const char* id() const override { return "shade"; }
    const char* extraChars() const override { return "SM"; }
    std::string rule() const override { return "A lock with a dot is a shade lock: it opens only while its own cell has the color of the dot."; }
    bool has(const Level& L) const override { for (char t : L.type) if (t == 'S' || t == 'M') return true; return false; }
    bool owns(const Level& L, int i) const override { return L.lockOf[i] >= 0 && (L.extras[i] == 'S' || L.extras[i] == 'M'); }

    std::string blocker(const Level& L, const Position& p, int k, int) const override {
        const char t = L.type[k];
        const bool white = (p.col >> L.lockAt[k]) & 1;
        return t == 'S' && white ? "This lock opens only while it is white." : t == 'M' && !white ? "This lock opens only while it is black." : "";
    }
    // The dot under the padlock: light for S, dark for M, with a rim in the ink color.
    float badgeHeight(const Level& L, int k, float cellSize) const override {
        return L.type[k] == 'S' || L.type[k] == 'M' ? dotSize(cellSize) + 2 : 0;   // 2: the gap above the dot
    }
    void paintBadge(const TilePaint& t, int k, float cx, float top) const override {
        const float d = dotSize(t.cellSize), cy = top + 2 + d / 2;
        t.canvas.fillCircle(cx, cy, d / 2, t.ink);
        t.canvas.fillCircle(cx, cy, d / 2 - 2, t.level.type[k] == 'S' ? Theme::whiteFace : Theme::blackFace);
    }

private:
    // The dot is 22% of the cell wide, at most 13 pixels.
    static float dotSize(float cellSize) { return std::min(cellSize * 0.22f, 13.f); }
};

std::unique_ptr<Block> makeShadeBlock() { return std::make_unique<ShadeBlock>(); }

}  // namespace lc
