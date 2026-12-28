// Twins: two free cells with the same shape. Flipping one by hand flips the other; while a lock holds either,
// neither can be flipped. In "extra" a pair is two cells with the same letter: a, b or c.
#include <map>

#include "blocks/Blocks.h"
#include "ui/TilePaint.h"

namespace lc {

class TwinBlock : public Block {
public:
    const char* id() const override { return "twin"; }
    const char* extraChars() const override { return LETTERS; }
    std::string rule() const override { return "Two cells with the same outlined shape are twins: flipping one by hand flips the other too. While a lock holds either of them, neither can be flipped."; }
    bool has(const Level& L) const override { for (int t : L.twin) if (t >= 0) return true; return false; }
    bool owns(const Level& L, int i) const override { return is(L, i); }

    void parse(Level& L) const override {
        L.twin.assign(size_t(L.n), -1);   // the cell that flips together with this one
        std::map<char, int> first;
        for (int i = 0; i < L.n; i++) {
            if (!is(L, i)) continue;
            char ch = L.extras[i];
            if (!first.count(ch)) { first[ch] = i; continue; }
            int j = first[ch];
            if (L.twin[j] >= 0) continue;
            L.twin[i] = j; L.twin[j] = i; L.flipCol[i] |= 1u << j; L.flipCol[j] |= 1u << i;
        }
    }
    void check(const Level& L, std::vector<std::string>& bad) const override {
        for (const char* ch = LETTERS; *ch; ch++) {
            int count = 0; bool notFree = false;
            for (int i = 0; i < L.n; i++) if (is(L, i) && L.extras[i] == *ch) { count++; if (L.kind[i] != 'b' && L.kind[i] != 'w') notFree = true; }
            if (count && count != 2) bad.push_back(std::string("Twins come in pairs: shape \"") + *ch + "\" is on " + std::to_string(count) + " cell" + (count > 1 ? "s" : "") + ".");
            if (notFree) bad.push_back("Twins must be free cells.");
        }
    }
    std::string veto(const Level& L, const Position&, int i, uint32_t held) const override {
        return L.twin[i] >= 0 && ((held >> L.twin[i]) & 1) ? "A lock is holding its twin." : "";
    }
    // The outline of a triangle, a square or a diamond in the middle of the tile.
    void paintDeco(const TilePaint& t) const override {
        if (!is(t.level, t.cell)) return;
        static const SvgPath shapes[] = { SvgPath("M50 34 66 62H34z"), SvgPath("M37 37H63V63H37z"), SvgPath("M50 32 68 50 50 68 32 50z") };
        t.canvas.beginShape();
        t.decoStroke(shapes[std::string(LETTERS).find(t.level.extras[t.cell])], 6);
        t.canvas.fillShape(t.ink);
    }

private:
    static constexpr const char* LETTERS = "abc";
    static bool is(const Level& L, int i) { return L.lockOf[i] < 0 && L.extras[i] != '.' && std::string(LETTERS).find(L.extras[i]) != std::string::npos; }
};

std::unique_ptr<Block> makeTwinBlock() { return std::make_unique<TwinBlock>(); }

}  // namespace lc
