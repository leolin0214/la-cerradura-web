// Regression checks for symbol ownership, the three symbol-based rules and their interaction.
#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
#include "blocks/Blocks.h"
#include "blocks/SymbolBlock.h"
#include "core/Level.h"

using namespace lc;
namespace {
int checks = 0, failures = 0;
void expect(bool ok, const std::string& detail) {
    ++checks;
    if (!ok) ++failures;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << detail << '\n';
}
LevelData row(std::string grid, std::string mark) { return {{grid}, {mark}, {}, 0}; }

void symbolsTest() {
    const SymbolTable pair("BW"), digits("123456789abcdefghijklmnopqrstuvwxyz");
    expect(pair('B') == 1 && pair('W') == 2, "BW -> 1, 2 (start at one)");
    expect(pair('w') == 0 && pair('\0') == 0 && SymbolTable("")('B') == 0, "no match -> 0");
    expect(digits('1') == 1 && digits('9') == 9 && digits('a') == 10 &&
           digits('z') == 35 && digits('L') == 0, "decode 1, 9, a, z and L");
    const Level hit(row("b=W", "..2")), miss(row("bww", "..L"));
    expect(makePinBlock()->has(hit) && !makePinBlock()->has(miss), "find W at the end of grid");
    expect(makeBridgeBlock()->has(hit) && !makeBridgeBlock()->has(miss), "find = in grid");
    expect(makeCountBlock()->has(hit) && !makeCountBlock()->has(miss), "check mark separately");
}

void pinTest() {
    const Level L(row("bBWw", "...."));
    const auto p = L.start();
    expect(L.fixed == 6u && L.cell == 15u, "bBWw: fixed=0110, cell=1111");
    expect(L.canFlip(p, 0, 0) && !L.canFlip(p, 1, 0) && !L.canFlip(p, 2, 0) &&
           L.canFlip(p, 3, 0), "only the free cells can flip by hand");
    expect(L.look(p, 1, 0).pin && L.look(p, 2, 0).pin && !L.look(p, 0, 0).pin,
           "pinned appearance agrees with the rule");
    CellLook prior; prior.pin = true;
    makePinBlock()->look(L, p, 0, prior);
    expect(prior.pin, "leave another rule's flag intact");
    const Level M(row("wW", "L."));
    const auto next = M.open(M.start(), 0);
    expect(next && next->col == 0 && M.won(*next), "an opening lock can still flip W");
    const Level wide(row(std::string(29,'b') + "B", std::string(30,'.')));
    expect(wide.fixed == (1u << 29), "last legal cell (index 29)");
}

void bridgeTest() {
    const Level L(row("w=w", "L.."));
    const auto p = L.start();
    const auto g = L.group(p.col, 0);
    expect(L.cell == 5 && L.pass == 2 && !L.isCell(1), "w=w: cell=101, pass=010");
    expect(g.mask == 5 && g.size == 2, "cross the bridge without counting it");
    const auto v = L.look(p, 1, L.held(p));
    expect(v.bridge && !v.colored && !L.look(p, 0, L.held(p)).bridge, "only the bridge is marked");
    const Level split(row("w=b", "L.."));
    expect(split.group(split.start().col, 0).size == 1, "far cell still needs the lock color");
    const Level pair(row("w==w", "L..."));
    expect(pair.pass == 6 && pair.cell == 9 && pair.group(pair.start().col, 0).mask == 9,
           "keep both bridges");
    expect(!Level::check(row("w=w", ".L.")).empty(), "a lock cannot sit on a bridge");
}

void countTest() {
    const Level L(row("wwbbbbbbbb", ".L......a2"));
    expect(L.need == std::vector<int>{0,10,2}, "separate lock index k from cell index i");
    expect(Level::check(row("ww","2.")).empty(), "size equal to board is valid");
    expect(!Level::check(row("ww","3.")).empty(), "reject demand above board size");
    const Level ordinary(row("ww","L."));
    const auto p = ordinary.start();
    expect(ordinary.open(p,0).has_value() && ordinary.label(p,0,ordinary.group(p.col,0)).empty(),
           "L has no threshold or counter");
    for (const std::string grid : {"wbb","wwb","www"}) {
        const Level level(row(grid,"2.."));
        const auto start = level.start();
        const auto g = level.group(start.col,0);
        const bool exact = (g.size == 2);
        const auto result = level.open(start,0);
        expect(result.has_value() == exact, grid + " size=" + std::to_string(g.size)
                + " target=2 -> " + (exact ? "open" : "blocked"));
        expect(level.label(start,0,g) == std::to_string(g.size)+" / 2", "label for " + grid);
        if (exact) expect(result && result->col == 0 && !level.open(*result,0), "group flips only once");
    }
    // Keep this two-lock layout stable when the campaign is reordered.
    const Level real(LevelData{{"bBbW", "wbwb", "bwBW"}, {"....", "...L", "6..."}, {}, 8});
    const auto start = real.start();
    const Group g = real.group(start.col,1);
    expect(real.label(start,1,g) == "1 / 6" && !real.open(start,1), "second lock starts at 1 / 6");
    {
    const Level board(row("bww", "L.2"));
    const Position start = board.start();
    const int k = 1;
    const Group group = board.group(start.col, k);

    std::unique_ptr<Block> owned = makeCountBlock();
    const Block&rule  = *owned ;

    const auto text = rule.label(board, start, k, group);
    expect(text == "2 / 2" && board.open(start, k).has_value(),
           "my case: second lock after an ordinary lock");
}
}

// Expose the borrowed symbol buffer so copy tests can check storage identity.
struct Probe final : SymbolBlock {
    explicit Probe(const char* s) : SymbolBlock(s) {}
    const char* id() const override { return "test"; }
    using SymbolBlock::symbols;
    using SymbolBlock::code;
};
void copyTest() {
    static_assert(std::has_virtual_destructor<Block>::value, "base needs virtual destruction");
    const Probe source("BW");
    Probe copy(source);
    expect(copy.symbols() != source.symbols() && std::string(copy.symbols()) == "BW",
           "copy constructor: same text, different storage");
    Probe other("=");
    other = source;
    expect(other.symbols() != source.symbols() && std::string(other.symbols()) == "BW",
           "copy assignment replaces the old value");
    auto* old = other.symbols();
    other = other;
    expect(other.symbols() == old && std::string(other.symbols()) == "BW",
           "self-assignment guard keeps the buffer");
    {
        Probe temp("123");
        copy = temp;
    }
    expect(std::string(copy.symbols()) == "123" && std::string(source.symbols()) == "BW",
           "survives source destruction and leaves the first object alone");
    SymbolTable a("a"), b("b"), c("c");
    expect(&((a = b) = c) == &a && a('c') == 1 && b('b') == 1, "return the left object by reference");
}

void combinedTest() {
    const Level L(row("w=W","2.."));
    const auto p=L.start();
    const auto g=L.group(p.col,0);
    const auto next=L.open(p,0);
    expect(L.fixed==4 && L.pass==2 && g.mask==5 && g.size==2 &&
           L.label(p,0,g)=="2 / 2" && next && L.won(*next), "w=W 2.. -> open and win");
}
}  // namespace

int main() {
    symbolsTest();
    pinTest();
    bridgeTest();
    countTest();
    copyTest();
    combinedTest();
    std::cout << checks << " checks, " << failures << " failed\n";
    return failures ? 1 : 0;
}
