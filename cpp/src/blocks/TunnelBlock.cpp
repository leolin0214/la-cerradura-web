// Tunnel: two cells with the same round hole count as neighbours, however far apart.
// In "extra" a tunnel is two cells with the same letter: P or Q.
#include <algorithm>
#include <map>

#include "blocks/Blocks.h"
#include "ui/TilePaint.h"

namespace lc {

class TunnelBlock : public Block {
public:
    const char* id() const override { return "tunnel"; }
    const char* extraChars() const override { return LETTERS; }
    std::string rule() const override { return "Two cells with the same round hole are joined by a tunnel: they count as neighbours, however far apart."; }
    bool has(const Level& L) const override { for (int t : L.tunnel) if (t >= 0) return true; return false; }
    bool owns(const Level& L, int i) const override { return is(L, i); }

    void parse(Level& L) const override {
        L.tunnel.assign(size_t(L.n), -1);   // the far end
        std::map<char, int> first;
        for (int i = 0; i < L.n; i++) {
            if (!is(L, i)) continue;
            char ch = L.extras[i];
            if (!first.count(ch)) { first[ch] = i; continue; }
            int j = first[ch];
            if (L.tunnel[j] >= 0) continue;
            L.tunnel[i] = j; L.tunnel[j] = i;
            if (std::find(L.nb[i].begin(), L.nb[i].end(), j) == L.nb[i].end()) { L.nb[i].push_back(j); L.nb[j].push_back(i); }
        }
    }
    void check(const Level& L, std::vector<std::string>& bad) const override {
        for (const char* ch = LETTERS; *ch; ch++) {
            int count = 0; bool offCell = false;
            for (int i = 0; i < L.n; i++) if (is(L, i) && L.extras[i] == *ch) { count++; if (!L.isCell(i)) offCell = true; }
            if (count && count != 2) bad.push_back(std::string("A tunnel has two ends: hole \"") + *ch + "\" is on " + std::to_string(count) + " cell" + (count > 1 ? "s" : "") + ".");
            if (offCell) bad.push_back("A tunnel must end on colored cells.");
        }
    }
    // A round hole: a disc in the ink color with a dot (tunnel P) or a bar (tunnel Q) in the tile's color.
    void paintDeco(const TilePaint& t) const override {
        if (!is(t.level, t.cell)) return;
        t.canvas.beginShape();
        // In the web game the disc has an outline 6 wide on a white tile and none on a black one, so it is
        // 3 larger there.
        t.decoCircle(50, 50, 15 + 3 * t.whiteAmount);
        t.canvas.fillShape(t.ink);
        t.canvas.beginShape();
        if (t.level.extras[t.cell] == 'P') {
            t.decoCircle(50, 50, 9);   // radius 6 plus half of its outline of 6
        } else {
            static const SvgPath bar("M41 50h18");
            t.decoStroke(bar, 6);
        }
        t.canvas.fillShape(t.face);
    }

private:
    static constexpr const char* LETTERS = "PQ";
    static bool is(const Level& L, int i) { return L.lockOf[i] < 0 && (L.extras[i] == 'P' || L.extras[i] == 'Q'); }
};

std::unique_ptr<Block> makeTunnelBlock() { return std::make_unique<TunnelBlock>(); }

}  // namespace lc
