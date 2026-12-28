// The core rules of La Cerradura: cells, colors, locks and groups.
//
// A level is three text grids of the same shape, one character per cell (see the level files in levels/):
//   grid   b w free cells (black, white); blocks add more kinds of cell
//   mark   . nothing, L lock; blocks add more kinds of lock mark
//   extra  (optional) . nothing; blocks add marks that sit on top of a cell or a lock
// The game draws the two colors swapped (data "black" appears white), so the player's goal is "all white".
//
// Every special block (pinned cell, counting lock, bridge, ...) is its own class in src/blocks/ and plugs into
// these rules through the Block interface (core/Block.h).
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lc {

class Block;

// The three text grids of a level, exactly as written in its file, and the fewest moves it can be solved in.
struct LevelData {
    std::vector<std::string> grid, mark, extra;   // extra may be empty
    int best = 0;
};

// One position of a level while it is being played.
//   col   bit i is set when cell i is white (in the data's sense)
//   meta  the low 5 bits say which locks are still closed; blocks keep their own state in further bits
struct Position {
    uint32_t col = 0, meta = 0;
    bool operator==(const Position& o) const { return col == o.col && meta == o.meta; }
};

// The cells held by one lock: a bit per cell, and how many there are.
struct Group {
    uint32_t mask = 0;
    int size = 0;
};

// What one cell looks like in a position; the board view turns this into a picture.
struct CellLook {
    bool colored = false;      // a cell with a color (not a wall or a bridge)
    bool white = false;        // drawn white
    bool held = false;         // held by a lock: drawn with a diagonal bar
    bool closedLock = false;   // a closed lock sits here
    bool openedLock = false;   // a lock sat here and has been opened
    bool pin = false;          // drawn with the stripes of a pinned cell
    bool crack = false;        // drawn with the dashed square of a cracked cell
    bool bridge = false;
    bool wall = false;
};

class Level {
public:
    static constexpr int MAX_CELLS = 30, MAX_LOCKS = 5, MAX_META = 21;

    // Problems that make a level unusable, as sentences; an empty list means it can be parsed and played.
    static std::vector<std::string> check(const LevelData& data);

    // Works out everything about a level that never changes while it is played. Call check() first.
    explicit Level(const LevelData& data);

    // --- the board ---------------------------------------------------------------------------------------
    int rows = 0, cols = 0, n = 0;       // n = rows * cols
    int best = 0;                         // fewest moves found by the solver
    std::string kind, marks, extras;      // the three grids, row after row
    std::vector<int> lockAt;              // lock k sits on cell lockAt[k]
    std::vector<int> lockOf;              // the lock on cell i, or -1
    std::vector<char> type;               // the extra mark of lock k, or 0
    std::vector<std::vector<int>> nb;     // the neighbours of each cell

    // --- what blocks may change while the level is parsed -------------------------------------------------
    uint32_t cell = 0;                    // bit i: cell i has a color and must end white
    uint32_t pass = 0;                    // bit i: groups run through cell i whatever their color
    uint32_t fixed = 0;                   // bit i: cell i never flips by hand
    std::vector<uint32_t> flipCol;        // what a hand flip of cell i toggles in col
    std::vector<uint32_t> flipMeta;       // and what it sets in meta
    uint32_t meta0 = 0;                   // block bits that are set at the start
    int bits = MAX_LOCKS;                 // how many bits of meta are in use
    // Asks for `count` bits of meta for a block's own state; returns the first one.
    int reserve(int count) { int at = bits; bits += count; return at; }

    // --- what each block keeps about this level (filled in by that block) ---------------------------------
    std::vector<int> need;                // counting locks: the group size lock k asks for, or 0
    std::vector<uint32_t> crack;          // cracked cells: the cell's bit in meta, or 0
    std::vector<int> twin;                // twins: the cell that flips together with this one, or -1
    std::vector<uint32_t> twice;          // double locks: the lock's bit in meta, or 0
    std::vector<int> tunnel;              // tunnels: the far end, or -1

    // --- the rules -----------------------------------------------------------------------------------------
    Position start() const;
    bool isCell(int i) const { return (cell >> i) & 1; }
    bool closed(const Position& p, int k) const { return (p.meta >> k) & 1; }
    // Cells of the same color joined to lock k.
    Group group(uint32_t col, int k) const;
    // Every cell held by a closed lock, a bit per cell.
    uint32_t held(const Position& p) const;
    // "" when cell i can be flipped by hand, else the reason (a single space for something that is not a cell).
    std::string whyNot(const Position& p, int i, uint32_t held) const;
    bool canFlip(const Position& p, int i, uint32_t held) const { return whyNot(p, i, held).empty(); }
    Position flip(const Position& p, int i) const { return { p.col ^ flipCol[i], p.meta | flipMeta[i] }; }
    // "" when lock k can open now, else the reason ("gone" when it is already open).
    std::string blocked(const Position& p, int k) const;
    std::string blocked(const Position& p, int k, const Group& g) const;
    // The position after opening lock k, or nothing when it cannot open now.
    std::optional<Position> open(const Position& p, int k) const;
    bool won(const Position& p) const { return p.col == 0; }

    // --- for showing the level -----------------------------------------------------------------------------
    CellLook look(const Position& p, int i, uint32_t held) const;
    // What is written under the padlock of lock k (for example "3 / 5" or "×2"), or "".
    std::string label(const Position& p, int k, const Group& g) const;
    // The rules that apply to this level, as sentences.
    std::vector<std::string> rules() const;

    // The characters allowed in each of the three grids, with every block's own characters added.
    static std::string gridChars(), markChars(), extraChars();
    // True for the characters that mean a white cell in the data.
    static bool isWhite(char ch);
};

}  // namespace lc
