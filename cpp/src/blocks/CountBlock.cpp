// Counting locks encode sizes 1..35 as 1..9 and a..z. An ordinary L has target 0.
#include "blocks/Blocks.h"
#include "blocks/SymbolBlock.h"

namespace lc {
using namespace std;
class CountBlock : public SymbolBlock {
public:
    CountBlock() : SymbolBlock("123456789abcdefghijklmnopqrstuvwxyz") {}
    const char* id() const override { return "count"; }
    string rule() const override { return "A lock with a number opens only when its group has exactly that many cells. It shows \"now / needed\"."; }
    const char* markChars() const override { return symbols(); }
    bool has(const Level& L) const override { return occursIn(L.marks); }

    void parse(Level& L) const override {
        for (int i : L.lockAt) {
            // Keep need[k] aligned with lockAt[k], including ordinary locks between counters.
            L.need.push_back(code(L.marks[i]));
        }
    }

    void check(const Level& L, vector<string>& bad) const override {
        for (int n : L.need) {
            // This is a file-format bound. Reachability depends on the layout and legal moves.
            if (n>L.n) {
                bad.push_back("A counting lock asks for more cells than the board has.");
                return;
            }
        }
    }

    string blocker(const Level& L, const Position&, int k, int size) const override {
        const int target = L.need[k];  // Lock indices follow reading order.
        if (rejects(target,size))
            return "This lock needs a group of exactly " + to_string(target) + " cells.";
        return "";
    }

    string label(const Level& L, const Position&, int k, const Group& g) const override {
        const int target = L.need[k];
        if (!target) return "";
        // Display the same group size used by blocker(), excluding bridges.
        return to_string(g.size)+" / "+to_string(target);
    }
private:
    static bool rejects(int target, int size){
        if(target!=0&&target != size)
            return 1;
        return 0;    // Ordinary locks and exact matches pass this rule.
    }
};

unique_ptr<Block> makeCountBlock() { return make_unique<CountBlock>(); }

}  // namespace lc
