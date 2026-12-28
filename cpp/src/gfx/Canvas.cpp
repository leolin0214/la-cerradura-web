#include "gfx/Canvas.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace lc {

namespace {

inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// Distance from point p to the line piece a-b.
inline float distanceToSegment(float px, float py, Point a, Point b) {
    float vx = b.x - a.x, vy = b.y - a.y, wx = px - a.x, wy = py - a.y;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 0 ? clamp01((wx * vx + wy * vy) / len2) : 0;
    float dx = wx - t * vx, dy = wy - t * vy;
    return std::sqrt(dx * dx + dy * dy);
}

inline uint32_t blendPixel(uint32_t dst, const Color& c, float alpha) {
    float dr = float((dst >> 16) & 255), dg = float((dst >> 8) & 255), db = float(dst & 255);
    int r = int(dr + (c.r - dr) * alpha + 0.5f), g = int(dg + (c.g - dg) * alpha + 0.5f), b = int(db + (c.b - db) * alpha + 0.5f);
    return 0xff000000u | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
}

}  // namespace

void Canvas::resize(int pixelWidth, int pixelHeight, float scale) {
    if (pixelWidth == w_ && pixelHeight == h_ && scale == scale_) return;
    w_ = std::max(1, pixelWidth); h_ = std::max(1, pixelHeight); scale_ = scale;
    pixels_.assign(size_t(w_) * h_, 0xffffffffu);
    mask_.assign(size_t(w_) * h_, 0);
    background_.clear();
    dirty_ = { w_, h_, 0, 0 };
}

void Canvas::paintBackground(Color center, Color edge) {
    if (background_.empty()) {
        // CSS: radial-gradient(ellipse at center, center 45%, edge 100%). The ellipse passes through the
        // corners, so its radii are half the width and height times the square root of 2.
        background_.resize(pixels_.size());
        const float rx = w_ * 0.5f * 1.41421356f, ry = h_ * 0.5f * 1.41421356f;
        for (int y = 0; y < h_; y++) for (int x = 0; x < w_; x++) {
            float dx = (x + 0.5f - w_ * 0.5f) / rx, dy = (y + 0.5f - h_ * 0.5f) / ry;
            float t = clamp01((std::sqrt(dx * dx + dy * dy) - 0.45f) / 0.55f);
            background_[size_t(y) * w_ + x] = blendPixel(0, center.mix(edge, t), 1);
        }
    }
    std::memcpy(pixels_.data(), background_.data(), pixels_.size() * sizeof(uint32_t));
}

void Canvas::beginShape() {
    // Wipe whatever an unfinished shape left behind.
    for (int y = dirty_.y0; y < dirty_.y1; y++) std::memset(&mask_[size_t(y) * w_ + dirty_.x0], 0, size_t(std::max(0, dirty_.x1 - dirty_.x0)));
    dirty_ = { w_, h_, 0, 0 };
}

Canvas::Box Canvas::claim(float minX, float minY, float maxX, float maxY) {
    Box b{ std::max(0, int(std::floor(minX)) - 1), std::max(0, int(std::floor(minY)) - 1),
           std::min(w_, int(std::ceil(maxX)) + 1), std::min(h_, int(std::ceil(maxY)) + 1) };
    if (b.x0 < b.x1 && b.y0 < b.y1) {
        dirty_.x0 = std::min(dirty_.x0, b.x0); dirty_.y0 = std::min(dirty_.y0, b.y0);
        dirty_.x1 = std::max(dirty_.x1, b.x1); dirty_.y1 = std::max(dirty_.y1, b.y1);
    }
    return b;
}

inline void Canvas::cover(int x, int y, float amount) {
    if (amount <= 0) return;
    uint8_t v = uint8_t(clamp01(amount) * 255 + 0.5f);
    uint8_t& m = mask_[size_t(y) * w_ + x];
    if (v > m) m = v;
}

// Each part below works the same way: for every pixel it might touch, measure how far the pixel's center is
// from the edge of the part (negative inside), and cover the pixel fully, partly or not at all accordingly.
// The partly covered pixels along the edge are what makes the edge look smooth.

void Canvas::addRoundRect(float x, float y, float w, float h, float radius, float blur) {
    x *= scale_; y *= scale_; w *= scale_; h *= scale_; radius *= scale_; blur *= scale_;
    radius = std::min(radius, std::min(w, h) / 2);
    const float cx = x + w / 2, cy = y + h / 2, hx = w / 2 - radius, hy = h / 2 - radius;
    Box b = claim(x - blur, y - blur, x + w + blur, y + h + blur);
    for (int py = b.y0; py < b.y1; py++) for (int px = b.x0; px < b.x1; px++) {
        float qx = std::fabs(px + 0.5f - cx) - hx, qy = std::fabs(py + 0.5f - cy) - hy;
        float ox = std::max(qx, 0.f), oy = std::max(qy, 0.f);
        float d = std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.f) - radius;
        if (blur > 0) { float t = clamp01(0.5f - d / (2 * blur)); cover(px, py, t * t * (3 - 2 * t)); }
        else cover(px, py, 0.5f - d);
    }
}

void Canvas::addCircle(float cx, float cy, float radius) {
    cx *= scale_; cy *= scale_; radius *= scale_;
    Box b = claim(cx - radius, cy - radius, cx + radius, cy + radius);
    for (int py = b.y0; py < b.y1; py++) for (int px = b.x0; px < b.x1; px++) {
        float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
        cover(px, py, 0.5f - (std::sqrt(dx * dx + dy * dy) - radius));
    }
}

void Canvas::addRing(float cx, float cy, float radius, float lineWidth) {
    cx *= scale_; cy *= scale_; radius *= scale_; lineWidth *= scale_;
    const float outer = radius + lineWidth / 2;
    Box b = claim(cx - outer, cy - outer, cx + outer, cy + outer);
    for (int py = b.y0; py < b.y1; py++) for (int px = b.x0; px < b.x1; px++) {
        float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
        cover(px, py, 0.5f - (std::fabs(std::sqrt(dx * dx + dy * dy) - radius) - lineWidth / 2));
    }
}

void Canvas::capsule(Point a, Point b, float radius) {
    Box box = claim(std::min(a.x, b.x) - radius, std::min(a.y, b.y) - radius, std::max(a.x, b.x) + radius, std::max(a.y, b.y) + radius);
    for (int py = box.y0; py < box.y1; py++) for (int px = box.x0; px < box.x1; px++)
        cover(px, py, 0.5f - (distanceToSegment(px + 0.5f, py + 0.5f, a, b) - radius));
}

void Canvas::addLine(Point a, Point b, float lineWidth) {
    capsule({ a.x * scale_, a.y * scale_ }, { b.x * scale_, b.y * scale_ }, lineWidth * scale_ / 2);
}

void Canvas::addStroke(const SvgPath& path, Point origin, float unit, float lineWidth) {
    const float k = unit * scale_, ox = origin.x * scale_, oy = origin.y * scale_, r = lineWidth * k / 2;
    for (const auto& sp : path.subpaths()) {
        const auto& p = sp.points;
        const size_t count = p.size() - (sp.closed ? 0 : 1);
        for (size_t i = 0; i < count; i++) {
            const Point& a = p[i]; const Point& b = p[(i + 1) % p.size()];
            capsule({ a.x * k + ox, a.y * k + oy }, { b.x * k + ox, b.y * k + oy }, r);
        }
    }
}

void Canvas::addDashedStroke(const SvgPath& path, Point origin, float unit, float lineWidth, float dash, float gap) {
    const float k = unit * scale_, ox = origin.x * scale_, oy = origin.y * scale_, r = lineWidth * k / 2;
    for (const auto& sp : path.subpaths()) {
        const auto& p = sp.points;
        const size_t count = p.size() - (sp.closed ? 0 : 1);
        float phase = 0;       // how far into the current dash-or-gap the pen is
        bool drawing = true;
        for (size_t i = 0; i < count; i++) {
            Point a = p[i], b = p[(i + 1) % p.size()];
            float len = std::hypot(b.x - a.x, b.y - a.y), at = 0;
            while (at < len) {
                float room = (drawing ? dash : gap) - phase, step = std::min(room, len - at);
                if (drawing) {
                    Point s{ a.x + (b.x - a.x) * at / len, a.y + (b.y - a.y) * at / len };
                    Point e{ a.x + (b.x - a.x) * (at + step) / len, a.y + (b.y - a.y) * (at + step) / len };
                    capsule({ s.x * k + ox, s.y * k + oy }, { e.x * k + ox, e.y * k + oy }, r);
                }
                at += step; phase += step;
                if (phase >= (drawing ? dash : gap) - 1e-4f) { phase = 0; drawing = !drawing; }
            }
        }
    }
}

void Canvas::addFill(const SvgPath& path, Point origin, float unit) {
    const float k = unit * scale_, ox = origin.x * scale_, oy = origin.y * scale_;
    // All outline pieces, in real pixels.
    std::vector<std::pair<Point, Point>> edges;
    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    for (const auto& sp : path.subpaths()) {
        const auto& p = sp.points;
        for (size_t i = 0; i < p.size(); i++) {
            Point a{ p[i].x * k + ox, p[i].y * k + oy }, b{ p[(i + 1) % p.size()].x * k + ox, p[(i + 1) % p.size()].y * k + oy };
            edges.push_back({ a, b });
            minX = std::min(minX, a.x); maxX = std::max(maxX, a.x); minY = std::min(minY, a.y); maxY = std::max(maxY, a.y);
        }
    }
    if (edges.empty()) return;
    Box box = claim(minX, minY, maxX, maxY);
    for (int py = box.y0; py < box.y1; py++) for (int px = box.x0; px < box.x1; px++) {
        const float x = px + 0.5f, y = py + 0.5f;
        bool inside = false;
        float nearest = 1e9f;
        for (const auto& e : edges) {
            // Count the outline pieces a ray going right from the pixel crosses: odd means inside.
            if ((e.first.y > y) != (e.second.y > y) && x < e.first.x + (y - e.first.y) * (e.second.x - e.first.x) / (e.second.y - e.first.y)) inside = !inside;
            nearest = std::min(nearest, distanceToSegment(x, y, e.first, e.second));
        }
        cover(px, py, 0.5f + (inside ? nearest : -nearest));
    }
}

void Canvas::fillShape(Color color) {
    const float alpha = color.a * opacity_ * screenOpacity_ / 255.f;
    for (int y = dirty_.y0; y < dirty_.y1; y++) {
        uint8_t* m = &mask_[size_t(y) * w_];
        uint32_t* p = &pixels_[size_t(y) * w_];
        for (int x = dirty_.x0; x < dirty_.x1; x++) if (m[x]) { p[x] = blendPixel(p[x], color, m[x] * alpha); m[x] = 0; }
    }
    dirty_ = { w_, h_, 0, 0 };
}

void Canvas::fillShapeGradient(Color c0, Color c1, Color c2, Point a, Point b) {
    a = { a.x * scale_, a.y * scale_ }; b = { b.x * scale_, b.y * scale_ };
    const float vx = b.x - a.x, vy = b.y - a.y, len2 = vx * vx + vy * vy;
    for (int y = dirty_.y0; y < dirty_.y1; y++) {
        uint8_t* m = &mask_[size_t(y) * w_];
        uint32_t* p = &pixels_[size_t(y) * w_];
        for (int x = dirty_.x0; x < dirty_.x1; x++) if (m[x]) {
            float t = clamp01(((x + 0.5f - a.x) * vx + (y + 0.5f - a.y) * vy) / len2);
            Color c = t < 0.5f ? c0.mix(c1, t * 2) : c1.mix(c2, t * 2 - 1);
            p[x] = blendPixel(p[x], c, m[x] * c.a * opacity_ * screenOpacity_ / 255.f);
            m[x] = 0;
        }
    }
    dirty_ = { w_, h_, 0, 0 };
}

void Canvas::fillRoundRect(float x, float y, float w, float h, float radius, Color color) {
    beginShape(); addRoundRect(x, y, w, h, radius); fillShape(color);
}

void Canvas::fillCircle(float cx, float cy, float radius, Color color) {
    beginShape(); addCircle(cx, cy, radius); fillShape(color);
}

void Canvas::dropShadow(float x, float y, float w, float h, float radius, float dy, float blur, Color color) {
    beginShape(); addRoundRect(x, y + dy, w, h, radius, std::max(blur, 0.5f)); fillShape(color);
}

void Canvas::blendMask(const uint8_t* coverage, int maskW, int maskH, int x, int y, Color color) {
    const float alpha = color.a * opacity_ * screenOpacity_ / 255.f;
    for (int row = 0; row < maskH; row++) {
        int py = y + row;
        if (py < 0 || py >= h_) continue;
        for (int col = 0; col < maskW; col++) {
            int px = x + col;
            uint8_t m = coverage[row * maskW + col];
            if (!m || px < 0 || px >= w_) continue;
            uint32_t& p = pixels_[size_t(py) * w_ + px];
            p = blendPixel(p, color, m * alpha);
        }
    }
}

}  // namespace lc
