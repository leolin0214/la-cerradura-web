#include "gfx/Font.h"

#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "core/Files.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace lc {

namespace {

// Splits UTF-8 text into characters (the game shows "×" and "·", which take two bytes each).
std::vector<int> codepoints(const std::string& s) {
    std::vector<int> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        int cp = c, extra = 0;
        if (c >= 0xF0) { cp = c & 0x07; extra = 3; }
        else if (c >= 0xE0) { cp = c & 0x0F; extra = 2; }
        else if (c >= 0xC0) { cp = c & 0x1F; extra = 1; }
        i++;
        for (; extra > 0 && i < s.size(); extra--, i++) cp = (cp << 6) | ((unsigned char)s[i] & 0x3F);
        out.push_back(cp);
    }
    return out;
}

}  // namespace

struct Font::Impl {
    std::vector<unsigned char> file;
    stbtt_fontinfo info{};
    int ascent = 0, descent = 0, lineGap = 0;
};

Font::Font(const std::string& path) : impl_(new Impl) {
    std::ifstream in(filePath(path), std::ios::binary);
    if (!in) throw std::runtime_error("The font file " + path + " is missing.");
    impl_->file.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    if (impl_->file.empty() || !stbtt_InitFont(&impl_->info, impl_->file.data(), 0)) throw std::runtime_error("The font file " + path + " cannot be read.");
    stbtt_GetFontVMetrics(&impl_->info, &impl_->ascent, &impl_->descent, &impl_->lineGap);
}

Font::~Font() = default;

float Font::measure(const std::string& text, float size, float letterSpacing) const {
    const float k = stbtt_ScaleForMappingEmToPixels(&impl_->info, size);
    float x = 0;
    int prev = 0;
    for (int cp : codepoints(text)) {
        int g = stbtt_FindGlyphIndex(&impl_->info, cp), advance = 0, bearing = 0;
        if (prev) x += stbtt_GetGlyphKernAdvance(&impl_->info, prev, g) * k;
        stbtt_GetGlyphHMetrics(&impl_->info, g, &advance, &bearing);
        x += advance * k + letterSpacing;
        prev = g;
    }
    return x;
}

float Font::lineHeight(float size) const {
    return (impl_->ascent - impl_->descent + impl_->lineGap) * stbtt_ScaleForMappingEmToPixels(&impl_->info, size);
}

float Font::ascent(float size) const {
    return (impl_->ascent + impl_->lineGap / 2.f) * stbtt_ScaleForMappingEmToPixels(&impl_->info, size);
}

const Font::Glyph& Font::glyph(int index, float pixelSize, int subpixel) const {
    auto key = std::make_tuple(index, int(std::lround(pixelSize * 4)), subpixel);
    auto it = cache_.find(key);
    if (it != cache_.end()) return it->second;
    Glyph g;
    const float k = stbtt_ScaleForMappingEmToPixels(&impl_->info, pixelSize);
    unsigned char* bmp = stbtt_GetGlyphBitmapSubpixel(&impl_->info, k, k, subpixel / 4.f, 0, index, &g.w, &g.h, &g.left, &g.top);
    if (bmp) { g.coverage.assign(bmp, bmp + g.w * g.h); stbtt_FreeBitmap(bmp, nullptr); }
    return cache_.emplace(key, std::move(g)).first->second;
}

void Font::draw(Canvas& canvas, const std::string& text, float x, float baseline, float size, Color color, float letterSpacing) const {
    // Work in real pixels from here on, so letters stay sharp on dense screens.
    const float s = canvas.scale(), pixelSize = size * s;
    const float k = stbtt_ScaleForMappingEmToPixels(&impl_->info, pixelSize);
    float pen = x * s;
    const int base = int(std::lround(baseline * s));
    int prev = 0;
    for (int cp : codepoints(text)) {
        int gi = stbtt_FindGlyphIndex(&impl_->info, cp), advance = 0, bearing = 0;
        if (prev) pen += stbtt_GetGlyphKernAdvance(&impl_->info, prev, gi) * k;
        // Letters may start a quarter, half or three quarters of a pixel in, which keeps their spacing even.
        int whole = int(std::floor(pen)), sub = int((pen - whole) * 4);
        const Glyph& g = glyph(gi, pixelSize, sub);
        if (!g.coverage.empty()) canvas.blendMask(g.coverage.data(), g.w, g.h, whole + g.left, base + g.top, color);
        stbtt_GetGlyphHMetrics(&impl_->info, gi, &advance, &bearing);
        pen += advance * k + letterSpacing * s;
        prev = gi;
    }
}

void Font::drawLeft(Canvas& canvas, const std::string& text, float x, float cy, float size, Color color, float letterSpacing) const {
    draw(canvas, text, x, cy - lineHeight(size) / 2 + ascent(size), size, color, letterSpacing);
}

void Font::drawCentered(Canvas& canvas, const std::string& text, float cx, float cy, float size, Color color) const {
    drawLeft(canvas, text, cx - measure(text, size) / 2, cy, size, color);
}

std::vector<std::string> Font::wrap(const std::string& text, float size, float maxWidth) const {
    std::vector<std::string> lines;
    std::string line, word;
    auto flushWord = [&] {
        if (word.empty()) return;
        std::string tried = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(tried, size) > maxWidth) { lines.push_back(line); line = word; }
        else line = tried;
        word.clear();
    };
    for (char c : text) { if (c == ' ') flushWord(); else word += c; }
    flushWord();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

}  // namespace lc
