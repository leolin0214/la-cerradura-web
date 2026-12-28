// Progress: which levels the player has solved, kept in a small file between runs.
// (The web game keeps the same two lists in the browser's localStorage.) Progress is kept by level id, so it
// survives levels being reordered.
#pragma once
#include <map>
#include <set>
#include <string>

namespace lc {

class Progress {
public:
    // path: the file to keep the progress in; "" keeps it in memory only.
    explicit Progress(const std::string& path);

    bool solved(const std::string& id) const { return solved_.count(id) > 0; }
    // True once the level was solved in the fewest moves possible.
    bool perfect(const std::string& id) const { return perfect_.count(id) > 0; }

    // Records that a level was solved in `moves` moves; best is the fewest possible. Saves if anything changed.
    void record(const std::string& id, int moves, int best);

private:
    void save() const;

    std::string path_;
    std::map<std::string, int> solved_;   // level id -> fewest moves it was solved in
    std::set<std::string> perfect_;
};

}  // namespace lc
