#include "core/Level.h"

#include <set>

#include "core/Block.h"

namespace lc {

std::string Level::gridChars() { std::string s = "bw"; for (const auto& b : allBlocks()) s += b->gridChars(); return s; }
std::string Level::markChars() { std::string s = ".L"; for (const auto& b : allBlocks()) s += b->markChars(); return s; }
std::string Level::extraChars() { std::string s = "."; for (const auto& b : allBlocks()) s += b->extraChars(); return s; }

bool Level::isWhite(char ch) {
    if (ch == 'w') return true;
    for (const auto& b : allBlocks()) if (b->colorPair() && b->colorPair()[1] == ch) return true;
    return false;
}

Level::Level(const LevelData& data) {
    rows = int(data.grid.size()); cols = int(data.grid[0].size()); n = rows * cols;
    best = data.best;
    for (const auto& row : data.grid) kind += row;
    for (const auto& row : data.mark) marks += row;
    if (data.extra.empty()) extras.assign(size_t(n), '.');
    else for (const auto& row : data.extra) extras += row;

    // Number the locks in reading order.
    lockOf.assign(size_t(n), -1);
    for (int i = 0; i < n; i++) if (marks[i] != '.') {
        lockOf[i] = int(lockAt.size());
        lockAt.push_back(i);
        type.push_back(extras[i] == '.' ? 0 : extras[i]);
    }
    // Each cell touches the cells above, below, left and right of it.
    nb.resize(size_t(n));
    for (int i = 0; i < n; i++) {
        int r = i / cols, c = i % cols;
        if (r > 0) nb[i].push_back(i - cols);
        if (r < rows - 1) nb[i].push_back(i + cols);
        if (c > 0) nb[i].push_back(i - 1);
        if (c < cols - 1) nb[i].push_back(i + 1);
    }
    cell = n >= 32 ? 0xffffffffu : (1u << n) - 1;
    flipCol.resize(size_t(n));
    for (int i = 0; i < n; i++) flipCol[i] = 1u << i;
    flipMeta.assign(size_t(n), 0);

    for (const auto& b : allBlocks()) b->parse(*this);
}

std::vector<std::string> Level::check(const LevelData& lv) {
    std::vector<std::string> bad;
    const auto& rows = lv.grid;
    if (rows.empty() || rows[0].empty()) return { "The level has no cells." };
    struct Layer { const char* name; const std::vector<std::string>* text; std::string allowed; };
    const Layer layers[] = { { "grid", &lv.grid, gridChars() }, { "mark", &lv.mark, markChars() }, { "extra", &lv.extra, extraChars() } };
    for (const Layer& layer : layers) {
        const auto& a = *layer.text;
        if (layer.text == &lv.extra && a.empty()) continue;
        bool sameShape = a.size() == rows.size();
        for (const auto& r : a) if (r.size() != rows[0].size()) sameShape = false;
        if (!sameShape) return { std::string("\"") + layer.name + "\" does not have the same shape as the board." };
        std::set<char> odd;
        for (const auto& r : a) for (char ch : r) if (layer.allowed.find(ch) == std::string::npos) odd.insert(ch);
        if (!odd.empty()) {
            std::string list;
            for (char ch : odd) { if (!list.empty()) list += ' '; list += ch; }
            bad.push_back(std::string("Unknown character in \"") + layer.name + "\": " + list);
        }
    }
    if (!bad.empty()) return bad;
    if (int(rows.size() * rows[0].size()) > MAX_CELLS) return { "A board can have at most " + std::to_string(MAX_CELLS) + " cells." };

    Level L(lv);
    if (int(L.lockAt.size()) > MAX_LOCKS) bad.push_back("A level can have at most " + std::to_string(MAX_LOCKS) + " locks.");
    for (int i : L.lockAt) if (!L.isCell(i)) { bad.push_back("A lock must sit on a colored cell."); break; }
    if (L.bits > MAX_META) bad.push_back("Too many cracked cells and double locks together (at most " + std::to_string(MAX_META - MAX_LOCKS) + ").");
    for (int i = 0; i < L.n; i++) {
        if (L.extras[i] == '.') continue;
        bool owned = false;
        for (const auto& b : allBlocks()) if (b->owns(L, i)) owned = true;
        if (!owned) bad.push_back(std::string("The mark \"") + L.extras[i] + "\" in row " + std::to_string(i / L.cols + 1) + ", column " + std::to_string(i % L.cols + 1) + " does not belong on that cell.");
    }
    for (const auto& b : allBlocks()) b->check(L, bad);
    return bad;
}

Position Level::start() const {
    Position p;
    for (int i = 0; i < n; i++) if (isWhite(kind[i])) p.col |= 1u << i;
    p.meta = ((1u << lockAt.size()) - 1) | meta0;
    return p;
}

Group Level::group(uint32_t col, int k) const {
    // Spread out from the lock's cell over neighbours of the same color (and through bridges).
    const int s = lockAt[k];
    const uint32_t c = (col >> s) & 1;
    std::vector<int> queue{ s };
    uint32_t seen = 1u << s;
    Group g{ 1u << s, 1 };
    for (size_t h = 0; h < queue.size(); h++) for (int j : nb[queue[h]]) {
        if ((seen >> j) & 1) continue;
        if ((pass >> j) & 1) { seen |= 1u << j; queue.push_back(j); }
        else if (((col >> j) & 1) == c) { seen |= 1u << j; g.mask |= 1u << j; g.size++; queue.push_back(j); }
    }
    return g;
}

uint32_t Level::held(const Position& p) const {
    uint32_t m = 0;
    for (int k = 0; k < int(lockAt.size()); k++) if (closed(p, k)) m |= group(p.col, k).mask;
    return m;
}

std::string Level::whyNot(const Position& p, int i, uint32_t heldCells) const {
    if (!isCell(i)) return " ";
    if ((heldCells >> i) & 1) return "A lock is holding this cell.";
    for (const auto& b : allBlocks()) { std::string r = b->veto(*this, p, i, heldCells); if (!r.empty()) return r; }
    return (fixed >> i) & 1 ? "This cell is pinned." : "";
}

std::string Level::blocked(const Position& p, int k) const { return closed(p, k) ? blocked(p, k, group(p.col, k)) : "gone"; }

std::string Level::blocked(const Position& p, int k, const Group& g) const {
    if (!closed(p, k)) return "gone";
    for (const auto& b : allBlocks()) { std::string r = b->blocker(*this, p, k, g.size); if (!r.empty()) return r; }
    return "";
}

std::optional<Position> Level::open(const Position& p, int k) const {
    const Group g = group(p.col, k);
    if (!blocked(p, k, g).empty()) return std::nullopt;
    uint32_t mask = g.mask, meta = p.meta & ~(1u << k);
    for (const auto& b : allBlocks()) mask = b->spread(*this, p.col, k, mask);
    for (const auto& b : allBlocks()) meta = b->after(*this, p.meta, k, meta);
    return Position{ p.col ^ mask, meta };
}

CellLook Level::look(const Position& p, int i, uint32_t heldCells) const {
    CellLook look;
    for (const auto& b : allBlocks()) b->look(*this, p, i, look);
    if (isCell(i)) {
        look.colored = true;
        look.white = !((p.col >> i) & 1);   // shown inverted: the level data's "black" is drawn white, so the goal reads "all white"
        look.held = (heldCells >> i) & 1;
        const int k = lockOf[i];
        look.closedLock = k >= 0 && closed(p, k);
        look.openedLock = k >= 0 && !closed(p, k);
    }
    return look;
}

std::string Level::label(const Position& p, int k, const Group& g) const {
    std::string out;
    for (const auto& b : allBlocks()) {
        std::string t = b->label(*this, p, k, g);
        if (t.empty()) continue;
        if (!out.empty()) out += "  ";
        out += t;
    }
    return out;
}

std::vector<std::string> Level::rules() const {
    std::vector<std::string> out{
        "Make every cell white. Tap a cell to flip it between black and white.",
        "A lock holds its group: every cell of its own color that is joined to it. Held cells carry a diagonal bar and cannot be flipped.",
        "Double-tap a lock to open it: its whole group flips color and the lock is gone for good. A cell that joins a group is held too, so groups only grow.",
    };
    for (const auto& b : allBlocks()) if (!b->rule().empty() && b->has(*this)) out.push_back(b->rule());
    return out;
}

}  // namespace lc
