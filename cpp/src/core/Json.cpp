#include "core/Json.h"

#include "core/Files.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace lc {

// Walks through the text one value at a time.
class JsonReader {
public:
    explicit JsonReader(const std::string& text) : s_(text) {}

    Json document() {
        Json v = value();
        space();
        if (i_ != s_.size()) fail("unexpected text after the end");
        return v;
    }

private:
    [[noreturn]] void fail(const std::string& why) { throw std::runtime_error("JSON: " + why + " at character " + std::to_string(i_)); }
    void space() { while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\n' || s_[i_] == '\r' || s_[i_] == '\t')) i_++; }
    bool take(char c) { space(); if (i_ < s_.size() && s_[i_] == c) { i_++; return true; } return false; }
    void expect(char c) { if (!take(c)) fail(std::string("expected '") + c + "'"); }
    bool word(const char* w) { size_t n = std::char_traits<char>::length(w); if (s_.compare(i_, n, w) == 0) { i_ += n; return true; } return false; }

    Json value() {
        space();
        if (i_ >= s_.size()) fail("unexpected end");
        Json v;
        char c = s_[i_];
        if (c == '{') {
            i_++; v.type_ = Json::Type::Object;
            if (take('}')) return v;
            do { space(); std::string name = text(); expect(':'); v.members_[name] = value(); } while (take(','));
            expect('}');
        } else if (c == '[') {
            i_++; v.type_ = Json::Type::Array;
            if (take(']')) return v;
            do v.items_.push_back(value()); while (take(','));
            expect(']');
        } else if (c == '"') {
            v.type_ = Json::Type::String; v.string_ = text();
        } else if (word("true")) { v.type_ = Json::Type::Bool; v.number_ = 1; }
        else if (word("false")) { v.type_ = Json::Type::Bool; }
        else if (word("null")) { }
        else {
            const char* begin = s_.c_str() + i_; char* end = nullptr;
            v.number_ = std::strtod(begin, &end);
            if (end == begin) fail("unexpected character");
            i_ += size_t(end - begin); v.type_ = Json::Type::Number;
        }
        return v;
    }

    std::string text() {
        if (i_ >= s_.size() || s_[i_] != '"') fail("expected a string");
        i_++;
        std::string out;
        while (i_ < s_.size() && s_[i_] != '"') {
            char c = s_[i_++];
            if (c != '\\') { out += c; continue; }
            if (i_ >= s_.size()) break;
            char e = s_[i_++];
            switch (e) {
            case 'n': out += '\n'; break; case 't': out += '\t'; break; case 'r': out += '\r'; break;
            case 'b': out += '\b'; break; case 'f': out += '\f'; break;
            case 'u': {   // \uXXXX, written back out as UTF-8
                unsigned cp = unsigned(std::strtoul(s_.substr(i_, 4).c_str(), nullptr, 16)); i_ += 4;
                if (cp < 0x80) out += char(cp);
                else if (cp < 0x800) { out += char(0xC0 | (cp >> 6)); out += char(0x80 | (cp & 0x3F)); }
                else { out += char(0xE0 | (cp >> 12)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F)); }
                break;
            }
            default: out += e;
            }
        }
        if (i_ >= s_.size()) fail("a string is not closed");
        i_++;
        return out;
    }

    const std::string& s_;
    size_t i_ = 0;
};

Json Json::parse(const std::string& text) { return JsonReader(text).document(); }

Json Json::parseFile(const std::string& path) {
    std::ifstream in(filePath(path), std::ios::binary);
    if (!in) throw std::runtime_error(path + " is missing");
    std::stringstream buf; buf << in.rdbuf();
    try { return parse(buf.str()); } catch (const std::exception& e) { throw std::runtime_error(path + ": " + e.what()); }
}

const Json& Json::operator[](const std::string& name) const {
    static const Json none;
    auto it = members_.find(name);
    return it == members_.end() ? none : it->second;
}

std::string Json::quote(const std::string& text) {
    std::string out = "\"";
    for (char c : text) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out + "\"";
}

}  // namespace lc
