#include "core/Progress.h"

#include <fstream>

#include "core/Files.h"
#include "core/Json.h"

namespace lc {

Progress::Progress(const std::string& path) : path_(path) {
    if (path_.empty()) return;
    try {
        const Json file = Json::parseFile(path_);
        for (const auto& [id, moves] : file["solved"].members()) solved_[id] = int(moves.number());
        for (const auto& [id, flag] : file["perfect"].members()) { (void)flag; perfect_.insert(id); }
    } catch (const std::exception&) {
        // No file yet (first run) or an unreadable one: start with nothing solved.
    }
}

void Progress::record(const std::string& id, int moves, int best) {
    bool changed = false;
    auto it = solved_.find(id);
    if (it == solved_.end() || it->second > moves) { solved_[id] = moves; changed = true; }
    if (moves <= best && !perfect_.count(id)) { perfect_.insert(id); changed = true; }
    if (changed) save();
}

void Progress::save() const {
    if (path_.empty()) return;
    // Write a new file beside the old one and swap it in only once it is complete, so a failed write (a full
    // disk, say) never destroys the progress already saved.
    const std::string fresh = path_ + ".new";
    {
    std::ofstream out(filePath(fresh), std::ios::binary | std::ios::trunc);
    if (!out) return;
    out << "{\n  \"solved\": {";
    const char* sep = "";
    for (const auto& [id, moves] : solved_) { out << sep << "\n    " << Json::quote(id) << ": " << moves; sep = ","; }
    out << "\n  },\n  \"perfect\": {";
    sep = "";
    for (const auto& id : perfect_) { out << sep << "\n    " << Json::quote(id) << ": 1"; sep = ","; }
    out << "\n  }\n}\n";
    out.flush();
    if (!out) return;
    }
    std::error_code failed;
    std::filesystem::rename(filePath(fresh), filePath(path_), failed);
}

}  // namespace lc
