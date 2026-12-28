// Wall: a gap in the board. Nothing is drawn there and groups do not cross it.
#include "blocks/Blocks.h"

#include <algorithm>

namespace lc {

using std::find;
using std::make_unique;
using std::string;
using std::unique_ptr;

class WallBlock : public Block {
public:
    const char* id() const override { return "wall"; }
    const char* gridChars() const override { return "#"; }
    bool has(const Level& L) const override { return L.kind.find('#') != string::npos; }

    void parse(Level& L) const override {
        int n = L.n;

        for (int i=0; i<n; i++) {
            if (L.kind[i] != '#') continue;
            L.cell &= ~(1u << i);    // Walls don't have color
            for (int j : L.nb[i]) {  // Erase neighbors
                auto& list = L.nb[j];
                auto it = find(list.begin(), list.end(), i);
                if (it != list.end()) list.erase(it);
            }
            L.nb[i].clear();
        }
    }
    void look(const Level& L, const Position&, int i, CellLook& look) const override {
        if (L.kind[i] == '#') look.wall = true;
    }
};

unique_ptr<Block> makeWallBlock() { return make_unique<WallBlock>(); }

}  // namespace lc
