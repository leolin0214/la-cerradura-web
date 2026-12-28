#include "core/Level.h"

#include <set>
#include <queue>

#include "core/Block.h"

namespace lc {

using std::nullopt;
using std::optional;
using std::set;
using std::string;
using std::to_string;
using std::vector;

string Level::gridChars() {
    string s = "bw";
    for (auto &b: allBlocks()) s += b->gridChars();
    return s;
}
string Level::markChars() {
    string s = ".L";
    for (auto &b: allBlocks()) s += b->markChars();
    return s;
}
string Level::extraChars() {
    string s = ".";
    for (auto &b: allBlocks()) s += b->extraChars();
    return s;
}

bool Level::isWhite(char ch) {
    if (ch == 'w') return true;
    for (auto &b: allBlocks()) {
        if (b->colorPair() && b->colorPair()[1] == ch) return true;
    }
    return false;
}

// 手搓 Default constructor
Level::Level(const LevelData &data) {

    rows = data.grid.size();
    cols = data.grid[0].size();
    n = rows * cols;
    best = data.best;

    // Convert the level layout from string array to a 1D string
    for (auto &row: data.grid) kind += row;
    for (auto &row: data.mark) marks += row;
    if (data.extra.empty()) {
        extras = string(n, '.');
    }else{
        for (auto &row: data.extra) extras += row;
    }

    // Number the locks in reading order.
    lockOf = vector<int>(n, -1);
    for (int i=0, cnt=0; i<n; i++) {
        if (marks[i] == '.') continue;
        lockOf[i] = cnt++;
        lockAt.push_back(i);
        type.push_back(extras[i] == '.' ? 0 : extras[i]);
    }

    // Each cell touches the cells above, below, left and right of it.
    nb.resize(n);
    for (int i=0; i<n; i++) {
        int r = i / cols;
        int c = i % cols;
        if (r > 0) nb[i].push_back(i - cols);
        if (r < rows-1) nb[i].push_back(i + cols);
        if (c > 0) nb[i].push_back(i - 1);
        if (c < cols-1) nb[i].push_back(i + 1);
    }

    cell = (1u<<n) - 1;
    flipCol.resize(n);
    for (int i=0; i<n; i++) flipCol[i] = 1u<<i;
    flipMeta = vector<uint32_t>(n, 0);

    for (auto &b: allBlocks()) {
        b->parse(*this);
    }
}

// 手搓 check 函數  Report if the level is unusable
vector<string> Level::check(const LevelData &lv) {

    vector<string> bad;  // error messages

    auto &rows = lv.grid;
    if (rows.empty() || rows[0].empty()) {
        return {"The level has no cells."};
    }

    struct Layer {
        string name;
        const vector<string> *text;
        string allowed;
    };

    vector<Layer> layers = {
        {"grid", &lv.grid, gridChars()},
        {"mark", &lv.mark, markChars()},
        {"extra", &lv.extra, extraChars()}
    };

    for (auto &layer: layers) {
        auto &a = *layer.text;
        if (layer.text == &lv.extra && a.empty()) continue;

        bool same = a.size() == rows.size();
        for (auto &r: a) {
            if (r.size() != rows[0].size()) same = false;
        }
        if (!same) {
            return {"\"" + layer.name + "\" does not have the same shape as the board."};
        }

        set<char> odd;
        for (auto &r: a) {
            for (char ch: r) {
                if (layer.allowed.find(ch) == string::npos) odd.insert(ch);
            }
        }

        if (odd.size()) {
            string lst;
            for (char ch: odd) {
                if (lst.size()) lst += ' ';
                lst += ch;
            }
            bad.push_back("Unknown character in \"" + layer.name + "\": " + lst);
        }
    }

    if (bad.size()) return bad;
    if ((int) (rows.size() * rows[0].size()) > MAX_CELLS) {
        return {"A board can have at most " + to_string(MAX_CELLS) + " cells."};
    }

    Level L(lv);

    if ((int) L.lockAt.size() > MAX_LOCKS) {
        bad.push_back("A level can have at most " + to_string(MAX_LOCKS) + " locks.");
    }

    for (int i: L.lockAt) {
        if (!L.isCell(i)) {
            bad.push_back("A lock must sit on a colored cell.");
            break;
        }
    }

    if (L.bits > MAX_META) {
        bad.push_back("Too many cracked cells and double locks together (at most " + to_string(MAX_META - MAX_LOCKS) + ").");
    }

    for (int i=0; i<L.n; i++) {
        if (L.extras[i] == '.') continue;

        bool owned = false;
        for (auto &b: allBlocks()) {
            if (b->owns(L, i)) owned = true;
        }

        if (!owned) {
            int r = i / L.cols + 1;
            int c = i % L.cols + 1;
            bad.push_back(string("The mark \"") + L.extras[i] + "\" in row " + to_string(r) + ", column " + to_string(c) + " does not belong on that cell.");
        }
    }

    for (auto &b: allBlocks()) b->check(L, bad);

    return bad;
}

Position Level::start() const {
    Position p;
    for (int i=0; i<n; i++) {
        if (isWhite(kind[i])) p.col |= 1u << i;
    }
    p.meta = ((1u << lockAt.size()) - 1) | meta0;
    return p;
}

// Find group
Group Level::group(uint32_t color, int k) const {
    int s = lockAt[k];
    uint32_t c = (color >> s) & 1;

    vector<int> q({s});
    uint32_t vis = 1u << s;
    Group g = {1u << s, 1};

    for (int h=0; h<q.size(); h++) {
        int v = q[h];
        for (int u: nb[v]) {
            if ((vis >> u) & 1) continue;
            if ((pass >> u) & 1) {
                vis |= 1u << u;
                q.push_back(u);
            }else if (((color >> u) & 1) == c) {
                vis |= 1u << u;
                g.mask |= 1u << u, g.size++;
                q.push_back(u);
            }
        }
    }

    return g;
}

uint32_t Level::held(const Position &p) const {
    uint32_t res = 0;
    for (int k=0; k<(int) lockAt.size(); k++) {
        if (closed(p, k)) res |= group(p.col, k).mask;
    }
    return res;
}

string Level::whyNot(const Position &p, int i, uint32_t held) const {
    if (!isCell(i)) return " ";
    if ((held >> i) & 1) return "A lock is holding this cell.";

    for (auto &b: allBlocks()) {
        string res = b->veto(*this, p, i, held);
        if (res.size()) return res;
    }

    return ((fixed>>i) & 1) ? "This cell is pinned." : "";
}

string Level::blocked(const Position &p, int k) const {
    if (!closed(p, k)) return "gone";
    return blocked(p, k, group(p.col, k));
}

string Level::blocked(const Position &p, int k, const Group &g) const {
    if (!closed(p, k)) return "gone";
    for (auto &b: allBlocks()) {
        string res = b->blocker(*this, p, k, g.size);
        if (res.size()) return res;
    }
    return "";
}

// 手搓開鎖
optional<Position> Level::open(const Position &p, int k) const {

    Group g = group(p.col, k);
    if (blocked(p, k, g).size()) return nullopt;

    uint32_t mask = g.mask;
    uint32_t meta = p.meta & ~(1u<<k);
    for (auto &b: allBlocks()) mask = b->spread(*this, p.col, k, mask);
    for (auto &b: allBlocks()) meta = b->after(*this, p.meta, k, meta);

    return Position{p.col ^ mask, meta};
}

CellLook Level::look(const Position &p, int i, uint32_t held) const {

    CellLook res;
    for (auto &b: allBlocks()) b->look(*this, p, i, res);

    if (isCell(i)) {
        int k = lockOf[i];
        res.colored = true;
        res.white = !((p.col >> i) & 1);  // shown inverted: the level data's "black" is drawn white
        res.held = (held >> i) & 1;
        res.closedLock = k >= 0 && closed(p, k);
        res.openedLock = k >= 0 && !closed(p, k);
    }

    return res;
}

string Level::label(const Position &p, int k, const Group &g) const {
    string res;
    for (auto &b: allBlocks()) {
        string cur = b->label(*this, p, k, g);
        if (!cur.size()) continue;
        if (res.size()) res += "  ";
        res += cur;
    }
    return res;
}

// 手搓規則說明
vector<string> Level::rules() const {

    vector<string> res = {
        "Make every cell white. Tap a cell to flip it between black and white.",
        "A lock holds its connected group: The lock's cell and all same-colored cells connected to its sides can't be flipped by tapping.",
        "Double-tap a lock to open it: its whole connected group flips color and the lock is gone for good."
    };

    // Rules of other blocks
    for (auto &b: allBlocks()) {
        if (b->rule().size() && b->has(*this)) res.push_back(b->rule());
    }

    return res;
}

}  // namespace lc