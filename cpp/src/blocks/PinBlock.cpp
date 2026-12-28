// Pinned cells keep their color and can still flip when a lock opens.
#include "blocks/Blocks.h"
#include "blocks/SymbolBlock.h"
#include "ui/TilePaint.h"

namespace lc {

class PinBlock : public SymbolBlock {
public:
    PinBlock() : SymbolBlock("BW") {}
    const char* id() const override { return "pin"; }
    std::string rule() const override { return "A striped cell is pinned: you can never flip it by hand. Only an opening lock can change it."; }
    const char* gridChars() const override { return symbols(); }
    const char* colorPair() const override { return symbols(); }
    bool has(const Level& L) const override { return occursIn(L.kind); }

    void parse(Level& L) const override {
        for (int i = 0; i < L.n; ++i) {
            // Level::whyNot checks fixed for manual moves. Level::open uses the group mask.
            if (code(L.kind[i])) {
                L.fixed |= 1u<<i;
            }
        }
    }

    void look(const Level& L, const Position&, int i, CellLook& out) const override {
        // CellLook is shared across rules. A spent cracked cell can also set pin.
        if (code(L.kind[i])) out.pin = true;
    }

    // Both kinds of pin use the same stripes during the transition.
    void paintTile(const TilePaint& t) const override {
        if (t.pinAmount <= 0) return;
        static const SvgPath stripes("m20 80 60-60M15 50l35-35M85 50 50 85");
        t.canvas.beginShape();
        t.tileStroke(stripes, 10);
        t.canvas.fillShape(t.border.faded(t.pinAmount));
    }
};

std::unique_ptr<Block> makePinBlock() { return std::make_unique<PinBlock>(); }

}  // namespace lc
