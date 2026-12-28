#include "ui/BoardView.h"

#include <algorithm>
#include <cmath>
#include <queue>

#include "core/Block.h"
#include "ui/Theme.h"
#include "ui/TilePaint.h"

namespace lc {

using std::max;
using std::queue;
using std::vector;

void BoardView::load(const Level& level, float cellSize, double now, bool enter) {
    levels_.clear();
    levels_.push_back(level);
    position_ = level.start();
    history_.clear();
    lastTapCell_ = -1;
    hover_ = -1;
    cellSize_ = cellSize;
    cells_.assign(size_t(level.n), CellAnim{});
    if (enter) for (int i = 0; i < level.n; i++) cells_[i].enter.play(now, (i / level.cols + i % level.cols) * 0.040, 0.38);
    refresh(NO_RIPPLE, now, true);
}

vector<float> BoardView::distances(int from) const {

    // 手搓 BFS

    const Level& L = level();
    int n = L.n, r = L.rows, c = L.cols;

    vector<float> dis(n, 0);

    if (from == NO_RIPPLE) return dis;
    if (from == SWEEP) {
        for (int i=0; i<n; i++) dis[i] = (i/c + i%c) * 0.6;
        return dis;
    }

    dis.assign(n, -1);
    dis[from] = 0;
    
    queue<int> q({from});
    while (q.size()) {
        int u = q.front(); q.pop();
        for (int j: L.nb[u]) {
            if (dis[j] < 0) {
                dis[j] = dis[u] + 1; q.push(j);
            }
        }
    }
    for (auto &v : dis) v = max(v, (float)0);
    return dis;
}

void BoardView::refresh(int from, double now, bool snap) {
    const Level& L = level();
    const uint32_t held = L.held(position_);
    const std::vector<float> d = distances(from);
    for (int i = 0; i < L.n; i++) {
        CellAnim& a = cells_[i];
        const CellLook look = L.look(position_, i, held);
        const bool flipped = look.white != a.look.white;
        // What each mark should show now. A closed lock's cell shows only its padlock.
        const float white = look.white ? 1.f : 0.f;
        const float bar = look.held && !look.closedLock ? 1.f : 0.f;
        const float pin = look.pin && !look.closedLock ? 1.f : 0.f;
        const float crack = look.crack && !look.closedLock ? 1.f : 0.f;
        const float gone = look.openedLock ? 1.f : 0.f;
        if (snap) {
            a.white.snap(white); a.bar.snap(bar); a.pin.snap(pin); a.crack.snap(crack); a.padGone.snap(gone);
        } else {
            const double delay = d[i] * Theme::rippleStep;
            a.white.go(white, now, delay, Theme::flipTime);
            a.bar.go(bar, now, delay, Theme::flipTime);
            a.pin.go(pin, now, delay, Theme::flipTime);
            a.crack.go(crack, now, delay, Theme::flipTime);
            a.padGone.go(gone, now, 0, 0.3);
            if (flipped && from != NO_RIPPLE) a.pop.play(now, delay, 0.42);
        }
        a.look = look;
        const int k = L.lockOf[i];
        if (look.closedLock) {
            const Group g = L.group(position_.col, k);
            a.padOff = !L.blocked(position_, k, g).empty();
            a.label = L.label(position_, k, g);
        }
    }
    listener_.boardChanged(*this);
}

void BoardView::say(const std::string& text) { if (!won()) listener_.boardSays(text); }

void BoardView::shake(int i, double now) { cells_[i].shake.play(now, 0, 0.3); }

bool BoardView::move(Move m, double now) {
    const Level& L = level();
    const int cell = m.kind == Move::Open ? L.lockAt[m.index] : m.index;
    std::optional<Position> next;
    if (m.kind == Move::Open) next = L.open(position_, m.index);
    else if (L.canFlip(position_, m.index, L.held(position_))) next = L.flip(position_, m.index);
    if (!next) return false;
    history_.push_back({ position_, cell });
    position_ = *next;
    refresh(cell, now);
    return true;
}

void BoardView::tap(int i, double now) {
    if (!loaded() || won()) return;
    const Level& L = level();
    const int k = L.lockOf[i];
    if (k >= 0 && L.closed(position_, k)) {
        // A lock opens on a double tap: the second tap on the same lock within half a second.
        if (lastTapCell_ != i || now - lastTapTime_ > 0.5) {
            lastTapCell_ = i; lastTapTime_ = now;
            say("Double-tap the lock to open it.");
            return;
        }
        lastTapCell_ = -1;
        if (!move({ Move::Open, k }, now)) { shake(i, now); say(L.blocked(position_, k)); }
        return;
    }
    lastTapCell_ = -1;
    const std::string why = L.whyNot(position_, i, L.held(position_));
    if (!why.empty()) {
        if (why != " ") { say(why); shake(i, now); }   // " ": a wall or a bridge, nothing to say
        return;
    }
    move({ Move::Flip, i }, now);
}

void BoardView::undo(double now) {
    if (history_.empty()) return;
    const auto last = history_.back();
    history_.pop_back();
    position_ = last.first;
    refresh(last.second, now);
}

void BoardView::reset(double now) {
    if (history_.empty()) return;
    position_ = level().start();
    history_.clear();
    refresh(SWEEP, now);
}

int BoardView::cellAt(float px, float py, float boardX, float boardY) const {
    if (!loaded()) return -1;
    const float cx = (px - boardX) / cellSize_, cy = (py - boardY) / cellSize_;
    if (cx < 0 || cy < 0 || cx >= level().cols || cy >= level().rows) return -1;
    return int(cy) * level().cols + int(cx);
}

bool BoardView::animating(double now) const {
    for (const CellAnim& a : cells_)
        if (a.white.running(now) || a.bar.running(now) || a.pin.running(now) || a.crack.running(now) || a.padGone.running(now) ||
            a.pop.running(now) || a.shake.running(now) || a.enter.running(now)) return true;
    return false;
}

void BoardView::draw(Canvas& canvas, float boardX, float boardY, double now, float opacity, float zoom) const {
    if (!loaded() || opacity <= 0) return;
    const Level& L = level();
    // Zoom the whole board about its center.
    const float size = cellSize_ * zoom;
    const float x0 = boardX + width() / 2 - L.cols * size / 2, y0 = boardY + height() / 2 - L.rows * size / 2;
    for (int i = 0; i < L.n; i++) drawCell(canvas, i, x0 + (i % L.cols) * size, y0 + (i / L.cols) * size, size, now, opacity);
    canvas.setOpacity(1);
}

void BoardView::drawCell(Canvas& canvas, int i, float x, float y, float size, double now, float opacity) const {
    const Level& L = level();
    const CellAnim& a = cells_[i];
    if (a.look.wall) return;

    // Arriving: the cell grows from 60% and fades in.
    const float entered = a.enter.progress(now);
    if (entered < 0) return;
    float cellZoom = 1;
    if (entered < 1) { float e = Easing::tileIn().at(entered); opacity *= e; cellZoom = 0.6f + 0.4f * e; }
    // Refused: the cell shakes left and right once.
    const float shaken = a.shake.progress(now);
    const float shift = shaken >= 0 && shaken < 1 ? -4 * std::sin(shaken * 6.2831853f) : 0;
    // Flipping: the tile shrinks to 84% and comes back.
    const float popped = a.pop.progress(now);
    float tileZoom = 1;
    if (popped > 0 && popped < 1) {
        tileZoom = popped < 0.4f ? 1 - 0.16f * Easing::ease().at(popped / 0.4f) : 0.84f + 0.16f * Easing::ease().at((popped - 0.4f) / 0.6f);
    }

    const float cx = x + size / 2 + shift, cy = y + size / 2;
    const float cellSize = size * cellZoom, tileSize = cellSize * tileZoom;
    const float white = a.white.value(now);

    Color face = Theme::blackFace.mix(Theme::whiteFace, white);
    if (i == hover_) face = face.brightened(1.06f);
    const TilePaint paint{
        canvas, L, position_, i,
        { cx - tileSize / 2, cy - tileSize / 2 }, tileSize / 100,
        { cx - cellSize / 2, cy - cellSize / 2 }, cellSize,
        Theme::blackBorder.mix(Theme::whiteBorder, white), face,
        Theme::blackInk.mix(Theme::whiteInk, white),
        Theme::blackCrack.mix(Theme::whiteCrack, white),
        Theme::dim,
        white,
        a.pin.value(now), a.crack.value(now),
    };
    const float u = paint.tileUnit, tx = paint.tileOrigin.x, ty = paint.tileOrigin.y;
    canvas.setOpacity(opacity);

    if (!a.look.bridge) {
        // The tile: a soft shadow, the margin, then the face.
        canvas.dropShadow(tx + 5 * u, ty + 5 * u, 90 * u, 90 * u, 5 * u, 2 * u, 2 * u, Color::hex(0x000000, 0.12f));
        canvas.fillRoundRect(tx + 5 * u, ty + 5 * u, 90 * u, 90 * u, 5 * u, paint.border);
        canvas.fillRoundRect(tx + 17 * u, ty + 17 * u, 66 * u, 66 * u, 4 * u, paint.face);
    }
    for (const auto& b : allBlocks()) b->paintTile(paint);
    // The bar across a held cell.
    const float bar = a.bar.value(now);
    if (bar > 0) {
        canvas.beginShape();
        canvas.addLine({ tx + 11 * u, ty + 11 * u }, { tx + 89 * u, ty + 89 * u }, 12 * u);
        canvas.fillShape(paint.border.faded(bar));
    }
    for (const auto& b : allBlocks()) b->paintDeco(paint);
    if (L.lockOf[i] >= 0 && a.look.colored) drawPadlock(canvas, paint, L.lockOf[i], a, now, opacity);
}

// The padlock of a lock: the icon, then the lock's text (such as "3 / 5"), then any badge, stacked and centered
// on the cell. When the lock opens the whole stack grows and fades away.
void BoardView::drawPadlock(Canvas& canvas, const TilePaint& paint, int lock, const CellAnim& a, double now, float opacity) const {
    const float gone = a.padGone.value(now);
    if (gone >= 1) return;
    const float zoom = 1 + 0.7f * gone, cell = paint.cellSize;
    const float alpha = opacity * (1 - gone);
    const float iconSize = cell * 0.34f * zoom, fontSize = cell * 0.14f * zoom, gap = 1 * zoom;
    const float textHeight = a.label.empty() ? 0 : fonts_.regular.lineHeight(fontSize);
    float badgeHeight = 0;
    for (const auto& b : allBlocks()) badgeHeight += b->badgeHeight(paint.level, lock, cell) * zoom;
    const float total = iconSize + gap + textHeight + (badgeHeight > 0 ? gap + badgeHeight : 0);
    const float cx = paint.cellOrigin.x + cell / 2;
    float top = paint.cellOrigin.y + cell / 2 - total / 2;

    // The icon: a block may bring its own; otherwise the standard padlock (a shackle over a rounded body).
    canvas.setOpacity(alpha * (a.padOff ? 0.45f : 1.f));
    const float ix = cx - iconSize / 2;
    bool drawn = false;
    for (const auto& b : allBlocks()) if (!drawn) drawn = b->paintPadlock(paint, lock, ix, top, iconSize, paint.ink);
    if (!drawn) {
        static const SvgPath shackle("M7.5 11V7.5a4.5 4.5 0 0 1 9 0V11");
        const float unit = iconSize / 24;
        canvas.beginShape();
        canvas.addStroke(shackle, { ix, top }, unit, 2.6f);
        // The body is the SVG rect x=5 y=11 width=14 height=10 rx=2 with an outline 2.6 wide around it.
        canvas.addRoundRect(ix + 3.7f * unit, top + 9.7f * unit, 16.6f * unit, 12.6f * unit, 3.3f * unit);
        canvas.fillShape(paint.ink);
    }
    canvas.setOpacity(alpha);
    top += iconSize + gap;
    if (!a.label.empty()) fonts_.regular.drawCentered(canvas, a.label, cx, top + textHeight / 2, fontSize, paint.ink);
    top += textHeight;
    if (badgeHeight > 0) {
        top += gap;
        for (const auto& b : allBlocks()) {
            const float h = b->badgeHeight(paint.level, lock, cell);
            if (h > 0) { b->paintBadge(paint, lock, cx, top); top += h * zoom; }
        }
    }
    canvas.setOpacity(opacity);
}

}  // namespace lc
