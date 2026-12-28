#include "core/LevelStore.h"

#include <stdexcept>

#include "core/Json.h"

namespace lc {

using std::exception;
using std::move;
using std::runtime_error;
using std::stoi;
using std::string;
using std::to_string;
using std::vector;

namespace {

vector<string> rowsOf(const Json& v) {
    vector<string> rows;
    for (const Json& r : v.items()) rows.push_back(r.string());
    return rows;
}

}

LevelStore::LevelStore(const string &root) : root_(root) {

    const Json index = Json::parseFile(root_ + "/levels/index.json");

    for (auto& [letter, name]: index["chapters"].members()) {
        if (!letter.empty()) chapters_[letter[0]] = name.string();
    }
    for (auto& [place, id]: index["levels"].members()) {
        places_.push_back(place);
        ids_.push_back(id.string());
    }

}

int LevelStore::indexOf(const string& place) const {
    for (int k=0; k<count(); k++) if (places_[k] == place) return k;
    return -1;
}

string LevelStore::title(int k) const {
    const string& place = places_[k];
    return place.substr(0, 1) + to_string(stoi(place.substr(1)));
}

string LevelStore::chapterName(char letter) const {
    auto it = chapters_.find(letter);
    return it == chapters_.end() ? "" : it->second;
}

const LevelData &LevelStore::level(const string& id) {
    
    auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    Json file;

    try {
        file = Json::parseFile(root_ + "/levels/" + id + ".json");
    }catch (const exception&) {
        throw runtime_error("levels/" + id + ".json is missing");
    }

    LevelData data;
    data.grid = rowsOf(file["grid"]);
    data.mark = rowsOf(file["mark"]);
    data.extra = rowsOf(file["extra"]);
    data.best = int(file["best"].number());
    return cache_.emplace(id, move(data)).first->second;
}

}  // namespace lc
