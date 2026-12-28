// Blast lock: opening it flips its group and also every cell that touches the group.
// In "extra" it is an X on the lock's cell.
#include "blocks/Blocks.h"
#include "ui/TilePaint.h"

namespace lc {

class BlastBlock : public Block {
public:
    const char* id() const override { return "blast"; }
    const char* extraChars() const override { return "X"; }
    std::string rule() const override { return "A lock with a spark in its body is a blast lock: opening it flips its group and also every cell that touches the group."; }
    bool has(const Level& L) const override { for (char t : L.type) if (t == 'X') return true; return false; }
    bool owns(const Level& L, int i) const override { return L.lockOf[i] >= 0 && L.extras[i] == 'X'; }

    uint32_t spread(const Level& L, uint32_t, int k, uint32_t mask) const override {
        if (L.type[k] != 'X') return mask;
        uint32_t out = mask;
        for (int i = 0; i < L.n; i++) if ((mask >> i) & 1) for (int j : L.nb[i]) out |= 1u << j;
        return out & L.cell;
    }
    // Its own padlock: a burst cut out of the body.
    bool paintPadlock(const TilePaint& t, int k, float x, float y, float size, Color color) const override {
        if (t.level.type[k] != 'X') return false;
        static const SvgPath shackle("M7.5 11V7.5a4.5 4.5 0 0 1 9 0V11");
        static const SvgPath body("M6.7 9.7h10.6a3 3 0 0 1 3 3v6.6a3 3 0 0 1-3 3H6.7a3 3 0 0 1-3-3v-6.6a3 3 0 0 1 3-3zM12 11.6l1.2 3.2 3.2 1.2-3.2 1.2-1.2 3.2-1.2-3.2-3.2-1.2 3.2-1.2z");
        const float unit = size / 24;   // the padlock is drawn in a box 24 units wide
        t.canvas.beginShape();
        t.canvas.addStroke(shackle, { x, y }, unit, 2.6f);
        t.canvas.addFill(body, { x, y }, unit);
        t.canvas.fillShape(color);
        return true;
    }
};

std::unique_ptr<Block> makeBlastBlock() { return std::make_unique<BlastBlock>(); }

}  // namespace lc
