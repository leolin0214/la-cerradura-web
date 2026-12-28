// Cracked cell: can be flipped by hand once, then it is pinned. Each cracked cell keeps one bit of the position:
// set once its flip has been used.
#include "blocks/Blocks.h"
#include "ui/TilePaint.h"

namespace lc {

class CrackBlock : public Block {
public:
    const char* id() const override { return "crack"; }
    const char* gridChars() const override { return "xy"; }
    const char* colorPair() const override { return "xy"; }
    std::string rule() const override { return "A cell with a dashed square is cracked: you can flip it by hand once, then it is pinned."; }
    bool has(const Level& L) const override { return L.kind.find_first_of("xy") != std::string::npos; }

    void parse(Level& L) const override {
        L.crack.assign(size_t(L.n), 0);   // the cell's bit in meta, or 0
        for (int i = 0; i < L.n; i++) if (isCrack(L.kind[i])) { L.crack[i] = 1u << L.reserve(1); L.flipMeta[i] |= L.crack[i]; }
    }
    std::string veto(const Level& L, const Position& p, int i, uint32_t) const override {
        return p.meta & L.crack[i] ? "This cell is pinned." : "";
    }
    // Once used it looks like a pinned cell.
    void look(const Level& L, const Position& p, int i, CellLook& look) const override {
        if (!L.crack[i]) return;
        if (p.meta & L.crack[i]) look.pin = true; else look.crack = true;
    }
    // A dashed square just inside the tile's face.
    void paintTile(const TilePaint& t) const override {
        if (t.crackAmount <= 0) return;
        // The SVG rect x=23 y=23 width=54 height=54 rx=3, written as a path.
        static const SvgPath square("M26 23H74A3 3 0 0 1 77 26V74A3 3 0 0 1 74 77H26A3 3 0 0 1 23 74V26A3 3 0 0 1 26 23Z");
        t.canvas.beginShape();
        t.canvas.addDashedStroke(square, t.tileOrigin, t.tileUnit, 3, 5, 7);
        t.canvas.fillShape(t.crackInk.faded(t.crackAmount));
    }

private:
    static bool isCrack(char k) {
        return k == 'x' || k == 'y';
    }
};

std::unique_ptr<Block> makeCrackBlock() { return std::make_unique<CrackBlock>(); }

}  // namespace lc
