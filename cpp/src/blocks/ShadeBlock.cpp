// Shade lock: opens only while its own cell has the color of its dot.
// In "extra" it is an S (opens while the cell is black in the data, drawn white) or an M (the other color).
#include <algorithm>

#include "blocks/Blocks.h"
#include "ui/Theme.h"
#include "ui/TilePaint.h"

namespace lc {

using std::make_unique;
using std::min;
using std::string;
using std::unique_ptr;

class ShadeBlock : public Block {
public:
    const char* id() const override { return "shade"; }
    const char* extraChars() const override { return "SM"; }   // light for S, dark for M.
    string rule() const override { return "A lock with a dot is a shade lock: it opens only while its own cell has the color of the dot."; }
    bool has(const Level& L) const override { for (char t : L.type) if (t == 'S' || t == 'M') return true; return false; }
    bool owns(const Level& L, int i) const override { return L.lockOf[i] >= 0 && (L.extras[i] == 'S' || L.extras[i] == 'M'); }

    string blocker(const Level& L, const Position& p, int k, int) const override {
        const char t = L.type[k];
        const bool white = (p.col >> L.lockAt[k]) & 1;
        if (t == 'S' && white) return "This lock opens only while it is white.";
        if (t == 'M' && !white) return "This lock opens only while it is black.";
        return "";
    }
    
    float badgeHeight(const Level& L, int k, float cellSize) const override {
        if (L.type[k] == 'S' || L.type[k] == 'M') return dotSize(cellSize) + 2;
        return 0;
    }

    void paintBadge(const TilePaint& t, int k, float cx, float top) const override {
        const float d = dotSize(t.cellSize), cy = top + 2 + d / 2;
        t.canvas.fillCircle(cx, cy, d / 2, t.ink);
        t.canvas.fillCircle(cx, cy, d / 2 - 2, t.level.type[k] == 'S' ? Theme::whiteFace : Theme::blackFace);
    }

private:
    static float dotSize(float cellSize) { return min(cellSize * 0.22f, 13.f); }
};

unique_ptr<Block> makeShadeBlock() { return make_unique<ShadeBlock>(); }

}  // namespace lc
