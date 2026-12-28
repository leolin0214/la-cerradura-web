#include "gfx/SvgPath.h"

#include <cctype>
#include <cmath>
#include <cstdlib>

namespace lc {

namespace {

const float PI = 3.14159265358979f;

// Reads numbers and command letters out of path text such as "M9 14 4 9l5-5".
class Reader {
public:
    explicit Reader(const std::string& text) : s_(text) {}

    void skipSeparators() {
        while (i_ < s_.size() && (std::isspace((unsigned char)s_[i_]) || s_[i_] == ',')) i_++;
    }
    bool done() { skipSeparators(); return i_ >= s_.size(); }
    bool atCommand() { skipSeparators(); return i_ < s_.size() && std::isalpha((unsigned char)s_[i_]); }
    char command() { return s_[i_++]; }
    float number() {
        skipSeparators();
        const char* begin = s_.c_str() + i_;
        char* end = nullptr;
        float v = std::strtof(begin, &end);
        i_ += size_t(end - begin);
        if (end == begin) i_ = s_.size();   // not a number: stop reading instead of looping forever
        return v;
    }
    // Arc flags are single digits and may be written with no space after them ("a3 3 0 013 3").
    bool flag() {
        skipSeparators();
        return i_ < s_.size() && s_[i_++] == '1';
    }

private:
    const std::string& s_;
    size_t i_ = 0;
};

}  // namespace

SvgPath::SvgPath(const std::string& d) {
    Reader in(d);
    Point pen, start;
    char cmd = 0;
    while (!in.done()) {
        if (in.atCommand()) cmd = in.command();
        const bool rel = std::islower((unsigned char)cmd) != 0;
        const Point base = rel ? pen : Point{};
        switch (std::toupper((unsigned char)cmd)) {
        case 'M': {
            pen = { base.x + in.number(), base.y + in.number() };
            start = pen;
            subpaths_.push_back({ { pen }, false });
            cmd = rel ? 'l' : 'L';   // further coordinate pairs after a move are lines
            break;
        }
        case 'L': pen = { base.x + in.number(), base.y + in.number() }; subpaths_.back().points.push_back(pen); break;
        case 'H': pen.x = base.x + in.number(); subpaths_.back().points.push_back(pen); break;
        case 'V': pen.y = base.y + in.number(); subpaths_.back().points.push_back(pen); break;
        case 'C': {
            Point p1{ base.x + in.number(), base.y + in.number() };
            Point p2{ base.x + in.number(), base.y + in.number() };
            Point p3{ base.x + in.number(), base.y + in.number() };
            cubicTo(pen, p1, p2, p3);
            pen = p3;
            break;
        }
        case 'A': {
            float rx = in.number(), ry = in.number(), rot = in.number();
            bool large = in.flag(), sweep = in.flag();
            Point to{ base.x + in.number(), base.y + in.number() };
            arcTo(pen, rx, ry, rot, large, sweep, to);
            pen = to;
            break;
        }
        case 'Z':
            if (!subpaths_.empty()) subpaths_.back().closed = true;
            pen = start;
            subpaths_.push_back({ { pen }, false });   // anything drawn next starts a new stroke from here
            break;
        default: return;   // a command this reader does not know
        }
    }
    // Drop strokes that never drew anything (left behind by Z or a trailing M).
    std::vector<Subpath> kept;
    for (auto& sp : subpaths_) if (sp.points.size() > 1 || !sp.closed) if (sp.points.size() > 1) kept.push_back(std::move(sp));
    subpaths_ = std::move(kept);
}

void SvgPath::cubicTo(Point p0, Point p1, Point p2, Point p3) {
    const int steps = 16;
    for (int i = 1; i <= steps; i++) {
        float t = float(i) / steps, v = 1 - t;
        float a = v * v * v, b = 3 * v * v * t, c = 3 * v * t * t, e = t * t * t;
        subpaths_.back().points.push_back({ a * p0.x + b * p1.x + c * p2.x + e * p3.x, a * p0.y + b * p1.y + c * p2.y + e * p3.y });
    }
}

// The SVG way of writing an arc gives its two ends; drawing it needs its center and angles. This is the
// conversion from the SVG specification (appendix "Elliptical arc implementation notes").
void SvgPath::arcTo(Point from, float rx, float ry, float rotationDeg, bool largeArc, bool sweep, Point to) {
    auto& pts = subpaths_.back().points;
    rx = std::fabs(rx); ry = std::fabs(ry);
    if (rx == 0 || ry == 0 || (from.x == to.x && from.y == to.y)) { pts.push_back(to); return; }
    const float phi = rotationDeg * PI / 180, cosPhi = std::cos(phi), sinPhi = std::sin(phi);
    const float dx = (from.x - to.x) / 2, dy = (from.y - to.y) / 2;
    const float x1 = cosPhi * dx + sinPhi * dy, y1 = -sinPhi * dx + cosPhi * dy;
    // Radii too small to reach both ends are scaled up.
    const float lambda = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry);
    if (lambda > 1) { rx *= std::sqrt(lambda); ry *= std::sqrt(lambda); }
    float num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1;
    float den = rx * rx * y1 * y1 + ry * ry * x1 * x1;
    float k = std::sqrt(std::max(0.f, num / den)) * (largeArc == sweep ? -1.f : 1.f);
    const float cx1 = k * rx * y1 / ry, cy1 = -k * ry * x1 / rx;
    const float cx = cosPhi * cx1 - sinPhi * cy1 + (from.x + to.x) / 2;
    const float cy = sinPhi * cx1 + cosPhi * cy1 + (from.y + to.y) / 2;
    const float a0 = std::atan2((y1 - cy1) / ry, (x1 - cx1) / rx);
    float sweepAngle = std::atan2((-y1 - cy1) / ry, (-x1 - cx1) / rx) - a0;
    if (sweep && sweepAngle < 0) sweepAngle += 2 * PI;
    if (!sweep && sweepAngle > 0) sweepAngle -= 2 * PI;
    const int steps = std::max(4, int(std::ceil(std::fabs(sweepAngle) / (PI / 24))));
    for (int i = 1; i <= steps; i++) {
        float a = a0 + sweepAngle * i / steps;
        float ex = rx * std::cos(a), ey = ry * std::sin(a);
        pts.push_back({ cosPhi * ex - sinPhi * ey + cx, sinPhi * ex + cosPhi * ey + cy });
    }
    pts.back() = to;
}

}  // namespace lc
