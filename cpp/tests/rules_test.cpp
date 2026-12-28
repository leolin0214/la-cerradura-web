// Checks the C++ rules against the level files: for every level of the game, search all positions for the
// shortest solution and compare its length with "best", the number the web game's solver wrote in the file.
// If the C++ rules differed from the JavaScript rules anywhere, some level would come out shorter, longer or
// unsolvable.
//
//   lc_rules_test <repository folder>
#include <cstdio>
#include <deque>
#include <string>
#include <unordered_map>

#include "core/Level.h"
#include "core/LevelStore.h"

using namespace lc;

// The fewest moves that solve the level, or -1 if it cannot be solved (-2 if the search grew too large).
static int shortestSolution(const Level& L) {
    auto key = [](const Position& p) { return (uint64_t(p.meta) << 32) | p.col; };
    std::unordered_map<uint64_t, int> moves;   // position -> fewest moves to reach it
    std::deque<Position> queue;
    const Position start = L.start();
    moves[key(start)] = 0;
    queue.push_back(start);
    while (!queue.empty()) {
        const Position p = queue.front(); queue.pop_front();
        const int m = moves[key(p)];
        if (L.won(p)) return m;
        if (moves.size() > 20000000) return -2;
        auto visit = [&](const Position& next) { if (moves.emplace(key(next), m + 1).second) queue.push_back(next); };
        const uint32_t held = L.held(p);
        for (int i = 0; i < L.n; i++) if (L.canFlip(p, i, held)) visit(L.flip(p, i));
        for (int k = 0; k < int(L.lockAt.size()); k++) if (auto next = L.open(p, k)) visit(*next);
    }
    return -1;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: lc_rules_test <repository folder>\n"); return 2; }
    int failures = 0;
    try {
        LevelStore store(argv[1]);
        for (int k = 0; k < store.count(); k++) {
            const std::string& place = store.places()[size_t(k)];
            const LevelData& data = store.level(store.idOf(k));
            const auto problems = Level::check(data);
            if (!problems.empty()) { std::printf("FAIL %s: %s\n", place.c_str(), problems.front().c_str()); failures++; continue; }
            const int found = shortestSolution(Level(data));
            if (found != data.best) { std::printf("FAIL %s: shortest solution %d, the file says %d\n", place.c_str(), found, data.best); failures++; }
        }
        std::printf("%d levels checked, %d failed\n", store.count(), failures);
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
    return failures ? 1 : 0;
}
