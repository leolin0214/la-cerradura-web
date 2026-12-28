// Wall: a gap in the board. Nothing is drawn there and groups do not cross it.
#include "blocks/Blocks.h"

namespace lc {

class WallBlock : public Block {
public:
    const char* id() const override { return "wall"; }
    const char* gridChars() const override { return "#"; }
    bool has(const Level& L) const override { return L.kind.find('#') != std::string::npos; }

    void parse(Level& L) const override {
        for (int i = 0; i < L.n; i++) {
            if (L.kind[i] != '#') continue;
            L.cell &= ~(1u << i);
            // A wall has no neighbours, and it is nobody's neighbour.
            for (int j : L.nb[i]) {
                auto& list = L.nb[j];
                for (size_t x = 0; x < list.size(); x++) if (list[x] == i) { list.erase(list.begin() + long(x)); break; }
            }
            L.nb[i].clear();
        }
    }
    void look(const Level& L, const Position&, int i, CellLook& look) const override { if (L.kind[i] == '#') look.wall = true; }
};

std::unique_ptr<Block> makeWallBlock() { return std::make_unique<WallBlock>(); }

}  // namespace lc
