#include "core/LevelStore.h"

#include <stdexcept>

#include "core/Json.h"

namespace lc {

namespace {

std::vector<std::string> rowsOf(const Json& v) {
    std::vector<std::string> rows;
    for (const Json& r : v.items()) rows.push_back(r.string());
    return rows;
}

}  // namespace

LevelStore::LevelStore(const std::string& root) : root_(root) {
    const Json index = Json::parseFile(root_ + "/levels/index.json");
    for (const auto& [letter, name] : index["chapters"].members()) if (!letter.empty()) chapters_[letter[0]] = name.string();
    // The members of a JSON object come sorted by name, which is the play order: A01, A02, ... J07.
    for (const auto& [place, id] : index["levels"].members()) { places_.push_back(place); ids_.push_back(id.string()); }
}

int LevelStore::indexOf(const std::string& place) const {
    for (int k = 0; k < count(); k++) if (places_[size_t(k)] == place) return k;
    return -1;
}

std::string LevelStore::title(int k) const {
    const std::string& place = places_[size_t(k)];
    return place.substr(0, 1) + std::to_string(std::stoi(place.substr(1)));
}

std::string LevelStore::chapterName(char letter) const {
    auto it = chapters_.find(letter);
    return it == chapters_.end() ? "" : it->second;
}

const LevelData& LevelStore::level(const std::string& id) {
    auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    Json file;
    try { file = Json::parseFile(root_ + "/levels/" + id + ".json"); }
    catch (const std::exception&) { throw std::runtime_error("levels/" + id + ".json is missing"); }
    LevelData data;
    data.grid = rowsOf(file["grid"]);
    data.mark = rowsOf(file["mark"]);
    data.extra = rowsOf(file["extra"]);
    data.best = int(file["best"].number());
    return cache_.emplace(id, std::move(data)).first->second;
}

}  // namespace lc
