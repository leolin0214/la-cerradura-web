// LevelStore: reads the levels from the levels/ folder, the same files the web game uses.
//   levels/index.json   "chapters" (letter -> name) and "levels" (place -> id, e.g. "A01": "5ijv97")
//   levels/<id>.json    one level: "grid", "mark", "extra" (only if needed) and "best"
#pragma once
#include <map>
#include <string>
#include <vector>

#include "core/Level.h"

namespace lc {

class LevelStore {
public:
    // root is the folder that holds levels/. Throws std::runtime_error if the index cannot be read.
    explicit LevelStore(const std::string& root);

    // The places in play order: "A01", "A02", ...
    const std::vector<std::string>& places() const { return places_; }
    int count() const { return int(places_.size()); }
    // The position of a place in play order, or -1.
    int indexOf(const std::string& place) const;
    // The id of the level at position k.
    const std::string& idOf(int k) const { return ids_[size_t(k)]; }
    // What the game calls level k: its chapter letter and its number, such as "A1".
    std::string title(int k) const;
    char chapterOf(int k) const { return places_[size_t(k)][0]; }
    // The name of a chapter, or "".
    std::string chapterName(char letter) const;

    // The level with this id, read from its file the first time it is asked for.
    // Throws std::runtime_error if the file is missing or broken.
    const LevelData& level(const std::string& id);

private:
    std::string root_;
    std::vector<std::string> places_, ids_;
    std::map<char, std::string> chapters_;
    std::map<std::string, LevelData> cache_;
};

}  // namespace lc
