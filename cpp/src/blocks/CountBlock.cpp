// Counting lock: opens only when its group has exactly the number of cells written on it.
// In "mark" the lock is written as its number in base 36: 1-9, then a = 10 ... z = 35.
#include "blocks/Blocks.h"

namespace lc {

class CountBlock : public Block {
public:
    const char* id() const override { return "count"; }
    const char* markChars() const override { return "123456789abcdefghijklmnopqrstuvwxyz"; }
    std::string rule() const override { return "A lock with a number opens only when its group has exactly that many cells. It shows \"now / needed\"."; }
    bool has(const Level& L) const override { for (int n : L.need) if (n) return true; return false; }

    void parse(Level& L) const override {
        for (int i : L.lockAt) {
            char ch = L.marks[i];
            L.need.push_back(ch == 'L' ? 0 : ch <= '9' ? ch - '0' : ch - 'a' + 10);
        }
    }
    void check(const Level& L, std::vector<std::string>& bad) const override {
        for (int n : L.need) if (n > L.n) { bad.push_back("A counting lock asks for more cells than the board has."); return; }
    }
    std::string blocker(const Level& L, const Position&, int k, int size) const override {
        return L.need[k] && size != L.need[k] ? "This lock needs a group of exactly " + std::to_string(L.need[k]) + " cells." : "";
    }
    std::string label(const Level& L, const Position&, int k, const Group& g) const override {
        return L.need[k] ? std::to_string(g.size) + " / " + std::to_string(L.need[k]) : "";
    }
};

std::unique_ptr<Block> makeCountBlock() { return std::make_unique<CountBlock>(); }

}  // namespace lc
