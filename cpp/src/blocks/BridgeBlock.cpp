// A bridge connects matching colors across a gap without adding a cell to the group.
#include "blocks/Blocks.h"
#include "blocks/SymbolBlock.h"
#include "ui/TilePaint.h"

namespace lc {

using namespace std;
class BridgeBlock : public SymbolBlock {
public:
    BridgeBlock() : SymbolBlock("=") {}
    const char* id() const override { return "bridge"; }
    string rule() const override { return "A grey ring is a bridge: it joins the cells around it into one group whatever their color, and never needs painting."; }
    const char* gridChars() const override { return symbols(); }
    bool has(const Level& L) const override { return occursIn(L.kind); }

    void parse(Level& L) const override {
        for (int i = 0; i < L.n; ++i) {
            if (!code(L.kind[i])) continue;
            const uint32_t bit = 1u << i;
            // Level::group follows pass even across consecutive bridges. Clearing cell also prevents manual flips.
            L.cell&=~bit;
            L.pass|=bit;
        }
    }

    void look(const Level& L, const Position&, int i, CellLook& out) const override {
        if (code(L.kind[i])) out.bridge = true;
    }

    // The board omits the tile face here and draws only the ring.
    void paintTile(const TilePaint& t) const override {
        if (t.level.kind[t.cell] != '=') return;
        t.canvas.beginShape();
        t.tileRing(50, 50, 17, 7);
        t.canvas.fillShape(t.dim);
    }
};

unique_ptr<Block> makeBridgeBlock() { return make_unique<BridgeBlock>(); }

}  // namespace lc
