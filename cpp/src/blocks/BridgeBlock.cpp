// Bridge: joins the cells around it into one group whatever their color. It has no color and never needs painting.
#include "blocks/Blocks.h"
#include "ui/TilePaint.h"

namespace lc {

class BridgeBlock : public Block {
public:
    const char* id() const override { return "bridge"; }
    const char* gridChars() const override { return "="; }
    std::string rule() const override { return "A grey ring is a bridge: it joins the cells around it into one group whatever their color, and never needs painting."; }
    bool has(const Level& L) const override { return L.kind.find('=') != std::string::npos; }

    void parse(Level& L) const override {
        for (int i = 0; i < L.n; i++) if (L.kind[i] == '=') { L.cell &= ~(1u << i); L.pass |= 1u << i; }
    }
    void look(const Level& L, const Position&, int i, CellLook& look) const override { if (L.kind[i] == '=') look.bridge = true; }

    // A grey ring; the board view leaves out the tile itself for a bridge.
    void paintTile(const TilePaint& t) const override {
        if (t.level.kind[t.cell] != '=') return;
        t.canvas.beginShape();
        t.tileRing(50, 50, 17, 7);
        t.canvas.fillShape(t.dim);
    }
};

std::unique_ptr<Block> makeBridgeBlock() { return std::make_unique<BridgeBlock>(); }

}  // namespace lc
