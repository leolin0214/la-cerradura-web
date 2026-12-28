// SvgPath: reads the "d" text of an SVG <path> and turns it into straight line pieces.
// The web game draws its icons and marks as SVG paths; keeping the same path text here means the C++ game
// draws exactly the same shapes.
#pragma once
#include <string>
#include <vector>

namespace lc {

struct Point { float x = 0, y = 0; };

class SvgPath {
public:
    // One continuous stroke of the pen: a list of points, and whether it returns to its start.
    struct Subpath {
        std::vector<Point> points;
        bool closed = false;
    };

    SvgPath() = default;
    // Supports the commands the game uses: M L H V C A Z in upper (absolute) and lower (relative) case.
    explicit SvgPath(const std::string& d);

    const std::vector<Subpath>& subpaths() const { return subpaths_; }

private:
    void arcTo(Point from, float rx, float ry, float rotationDeg, bool largeArc, bool sweep, Point to);
    void cubicTo(Point p0, Point p1, Point p2, Point p3);

    std::vector<Subpath> subpaths_;
};

}  // namespace lc
