// Files: turns the game's file names into something the system can open.
// Inside the game every file name is UTF-8 text (that is what SDL hands out). On Windows, opening a file by a
// plain text name would misread letters outside the system's own code page (for example a user folder with
// Chinese characters), so every file is opened through filePath().
#pragma once
#include <filesystem>
#include <string>

namespace lc {

inline std::filesystem::path filePath(const std::string& utf8Name) { return std::filesystem::u8path(utf8Name); }

}  // namespace lc
