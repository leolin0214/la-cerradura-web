// Double lock: must be opened twice. The first time its group flips and the lock stays in place.
// In "extra" it is a D on the lock's cell. Each double lock keeps one bit of the position: set until its first opening.
#include "blocks/Blocks.h"

namespace lc {

class DoubleBlock : public Block {
public:
    const char* id() const override { return "double"; }
    const char* extraChars() const override { return "D"; }
    std::string rule() const override { return "A lock marked \xC3\x97" "2 has to be opened twice. The first time its group flips and the lock stays, holding whatever group it now belongs to."; }
    bool has(const Level& L) const override { for (char t : L.type) if (t == 'D') return true; return false; }
    bool owns(const Level& L, int i) const override { return L.lockOf[i] >= 0 && L.extras[i] == 'D'; }

    void parse(Level& L) const override {
        for (char t : L.type) L.twice.push_back(t == 'D' ? 1u << L.reserve(1) : 0);   // the lock's bit in meta, or 0
        for (uint32_t b : L.twice) L.meta0 |= b;
    }
    // First opening: the lock stays closed and only its "twice" bit is used up.
    uint32_t after(const Level& L, uint32_t meta, int k, uint32_t next) const override {
        return meta & L.twice[k] ? (next | (1u << k)) & ~L.twice[k] : next;
    }
    std::string label(const Level& L, const Position& p, int k, const Group&) const override {
        return p.meta & L.twice[k] ? "\xC3\x97" "2" : "";   // "×2"
    }
};

std::unique_ptr<Block> makeDoubleBlock() { return std::make_unique<DoubleBlock>(); }

}  // namespace lc
