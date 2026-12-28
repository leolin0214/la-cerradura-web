// Pinned cell: never flips by hand; only an opening lock can change it.
#include "blocks/Blocks.h"
#include "ui/TilePaint.h"

namespace lc {

class PinBlock : public Block {
public:
    const char* id() const override { return "pin"; }
    const char* gridChars() const override { return "BW"; }
    const char* colorPair() const override { return "BW"; }
    std::string rule() const override { return "A striped cell is pinned: you can never flip it by hand. Only an opening lock can change it."; }
    bool has(const Level& L) const override { return L.kind.find_first_of("BW") != std::string::npos; }

    void parse(Level& L) const override {
        for (int i = 0; i < L.n; i++) if (isPin(L.kind[i])) L.fixed |= 1u << i;
    }
    void look(const Level& L, const Position&, int i, CellLook& look) const override { if (isPin(L.kind[i])) look.pin = true; }

    // Three diagonal stripes. (A used-up cracked cell shows them too, which is why this does not ask what
    // kind of cell it is, only how strongly the stripes show.)
    void paintTile(const TilePaint& t) const override {
        if (t.pinAmount <= 0) return;
        static const SvgPath stripes("m20 80 60-60M15 50l35-35M85 50 50 85");
        t.canvas.beginShape();
        t.tileStroke(stripes, 10);
        t.canvas.fillShape(t.border.faded(t.pinAmount));
    }

private:
    static bool isPin(char k) { return k == 'B' || k == 'W'; }
};

std::unique_ptr<Block> makePinBlock() { return std::make_unique<PinBlock>(); }

}  // namespace lc
