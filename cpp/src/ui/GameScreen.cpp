#include "ui/GameScreen.h"

#include <algorithm>
#include <cmath>

#include "ui/Theme.h"

namespace lc {

namespace {
const float TOP_BAR = 64, ICON_BUTTON = 36;
const char* const NEXT_LEVEL = "Next level";

// The icons of the top bar, as the SVG paths of the web game (drawn in a box 24 units wide).
const char* iconPath(int id) {
    switch (id) {
    case 0: return "M19 12H5M11 6l-6 6 6 6";                                                 // back: an arrow to the left
    case 1: return "M9 14 4 9l5-5M4 9h10a6 6 0 0 1 0 12h-3";                                 // undo: an arrow curling back
    case 2: return "M4 4v6h6M5.5 15a8 8 0 1 0 1-8.5L4 10";                                   // reset: an arrow going round
    case 3: return "M9.2 9a3 3 0 1 1 4.3 2.7c-.9.5-1.5 1.2-1.5 2.3M12 18h.01";               // help: a question mark
    case 4: return "m14 6-6 6 6 6z";                                                         // previous: a triangle to the left
    default: return "m10 6 6 6-6 6z";                                                        // next: a triangle to the right
    }
}
}  // namespace

GameScreen::GameScreen(const Fonts& fonts, LevelStore& store, Progress& progress, Navigator& navigator)
    : fonts_(fonts), store_(store), progress_(progress), navigator_(navigator), board_(fonts, *this) {
    for (int id = 0; id < 6; id++) {
        IconButton b;
        b.id = IconButton::Id(id);
        b.icon = SvgPath(iconPath(id));
        b.filled = id >= 4;
        buttons_.push_back(std::move(b));
    }
}

void GameScreen::open(int k, double now, bool arriving) {
    index_ = k;
    now_ = now;
    if (arriving || !board_.loaded()) {
        pending_ = false;
        loadNow(now);
    } else {
        // Let the level on screen fade out first, then bring in the new one.
        boardFade_.go(0, now, 0, 0.2);
        statusShown_.go(0, now, 0, 0.3);
        pending_ = true;
        pendingAt_ = now + 0.22;
    }
}

float GameScreen::fitCellSize(const Level& level) const {
    const float fit = std::floor(std::min({ (width_ - 24) / level.cols, (height_ - 190) / level.rows, 110.f }));
    return std::max(fit, 36.f);
}

void GameScreen::loadNow(double now) {
    pending_ = false;
    const std::string id = store_.idOf(index_);
    try {
        const LevelData& data = store_.level(id);
        const std::vector<std::string> problems = Level::check(data);
        if (!problems.empty()) throw std::runtime_error(problems.front());
        const Level level(data);
        rules_ = level.rules();
        // The rules box opens by itself on the first level of a chapter, until that level has been solved.
        const bool first = index_ == 0 || store_.chapterOf(index_ - 1) != store_.chapterOf(index_);
        rulesOpen_ = first && !progress_.solved(id);
        rulesShown_.snap(0);
        if (rulesOpen_) rulesShown_.go(1, now, 0, 0.25);
        statusShown_.snap(0);
        board_.load(level, fitCellSize(level), now, true);
        boardFade_.snap(0);
        boardFade_.go(1, now, 0, 0.2);
    } catch (const std::exception& e) {
        // Nothing to play: take the previous level off the board, so its moves cannot count for this one.
        board_.clear();
        rulesOpen_ = false;
        count_.clear();
        boardX_ = 0; boardY_ = (height_ - 104) / 2;
        status_ = e.what(); statusWon_ = false;
        statusShown_.go(1, now, 0, 0.3);
    }
}

void GameScreen::boardSays(const std::string& text) {
    status_ = text; statusWon_ = false;
    statusShown_.go(1, now_, 0, 0.3);
}

void GameScreen::boardChanged(BoardView& board) {
    const double now = now_;
    const Level& level = board.level();
    count_ = "Moves " + std::to_string(board.moves()) + " \xC2\xB7 best " + std::to_string(level.best);   // "·"
    if (board.won()) {
        progress_.record(store_.idOf(index_), board.moves(), level.best);
        statusWon_ = true;
        statusPerfect_ = board.moves() <= level.best;
        status_ = hasNext() ? "" : "That was the last level.";
        statusShown_.go(1, now, 0, 0.3);
    } else {
        statusShown_.go(0, now, 0, 0.3);
    }
}

void GameScreen::press(IconButton::Id id, double now) {
    const bool busy = pending_;   // while levels are changing, the board does not take moves
    switch (id) {
    case IconButton::Back: navigator_.showMenu(); break;
    case IconButton::Undo: if (!busy) board_.undo(now); break;
    case IconButton::Reset: if (!busy) board_.reset(now); break;
    case IconButton::Help:
        rulesOpen_ = !rulesOpen_;
        if (rulesOpen_) { rulesShown_.snap(0); rulesShown_.go(1, now, 0, 0.25); } else rulesShown_.snap(0);
        break;
    case IconButton::Previous: if (index_ > 0) navigator_.openLevel(index_ - 1); break;
    case IconButton::Next: if (hasNext()) navigator_.openLevel(index_ + 1); break;
    }
}

void GameScreen::keyPressed(Key key, double now) {
    now_ = now;
    switch (key) {
    case Key::Undo: press(IconButton::Undo, now); break;
    case Key::Reset: press(IconButton::Reset, now); break;
    case Key::Menu: navigator_.showMenu(); break;
    case Key::Previous: press(IconButton::Previous, now); break;
    case Key::Next: press(IconButton::Next, now); break;
    }
}

void GameScreen::clicked(float x, float y, double now) {
    now_ = now;
    for (const IconButton& b : buttons_) if (b.contains(x, y)) { if (!b.disabled) press(b.id, now); return; }
    if (rulesBox_.contains(x, y)) return;   // the rules box lies over the board; a click on it is not a move
    if (statusWon_ && hasNext() && board_.won() && nextButton_.contains(x, y)) { navigator_.openLevel(index_ + 1); return; }
    if (pending_) return;
    const int cell = board_.cellAt(x, y, boardX_, boardY_);
    if (cell >= 0) board_.tap(cell, now);
}

bool GameScreen::clickableAt(float x, float y) const {
    for (const IconButton& b : buttons_) if (b.contains(x, y)) return !b.disabled;
    if (rulesBox_.contains(x, y)) return false;
    if (statusWon_ && hasNext() && board_.won() && nextButton_.contains(x, y)) return true;
    const int cell = board_.cellAt(x, y, boardX_, boardY_);
    return cell >= 0 && board_.loaded() && (board_.level().isCell(cell));
}

bool GameScreen::animating(double now) const {
    return pending_ || board_.animating(now) || boardFade_.running(now) || statusShown_.running(now) || rulesShown_.running(now);
}

void GameScreen::layout(float width, float height) {
    width_ = width; height_ = height;
    // Top bar: three buttons on the left; rules, previous, the level's name and next on the right.
    const float y = 14, gap = 6;
    for (int i = 0; i < 3; i++) { buttons_[i].x = 18 + i * (ICON_BUTTON + gap); buttons_[i].y = y; }
    const std::string title = index_ >= 0 ? store_.title(index_) : "";
    const float titleWidth = std::max(44.f, fonts_.light.measure(title, 18));
    float right = width - 18;
    buttons_[IconButton::Next].x = right - ICON_BUTTON; right -= ICON_BUTTON + gap;
    titleX_ = right - titleWidth / 2; right -= titleWidth + gap;
    buttons_[IconButton::Previous].x = right - ICON_BUTTON; right -= ICON_BUTTON + gap;
    buttons_[IconButton::Help].x = right - ICON_BUTTON;
    for (int i = 3; i < 6; i++) buttons_[i].y = y;

    buttons_[IconButton::Undo].disabled = buttons_[IconButton::Reset].disabled = board_.moves() == 0;
    buttons_[IconButton::Previous].disabled = index_ <= 0;
    buttons_[IconButton::Next].disabled = !hasNext();

    // The board, the status line (44 high, 14 below the board) and the move count are stacked and centered
    // in the space under the top bar, which has 40 of padding at the bottom.
    if (board_.loaded()) {
        board_.setCellSize(fitCellSize(board_.level()));
        const float stack = board_.height() + 14 + 44 + fonts_.light.lineHeight(12);
        boardX_ = (width - board_.width()) / 2;
        boardY_ = TOP_BAR + std::max(0.f, (height - TOP_BAR - 40 - stack) / 2);
    }
}

void GameScreen::draw(Canvas& canvas, double now) {
    now_ = now;
    if (pending_ && now >= pendingAt_) loadNow(now);
    layout(canvas.width(), canvas.height());
    canvas.setOpacity(1);
    drawTopBar(canvas);

    const int hover = pending_ || rulesBox_.contains(mouseX_, mouseY_) ? -1 : board_.cellAt(mouseX_, mouseY_, boardX_, boardY_);
    board_.setHover(hover);
    const float shown = boardFade_.value(now);
    board_.draw(canvas, boardX_, boardY_, now, shown, 0.96f + 0.04f * shown);

    drawStatus(canvas, now);
    if (board_.loaded() && !count_.empty()) {
        const float y = boardY_ + board_.height() + 14 + 44 + fonts_.light.lineHeight(12) / 2;
        fonts_.light.drawCentered(canvas, count_, width_ / 2, y, 12, Theme::dim);
    }
    drawRules(canvas, now);
    canvas.setOpacity(1);
}

void GameScreen::drawTopBar(Canvas& canvas) {
    for (const IconButton& b : buttons_) {
        if (!b.disabled && b.contains(mouseX_, mouseY_)) canvas.fillCircle(b.x + 18, b.y + 18, 18, Color::hex(0x808080, 0.14f));
        // The icon is 20 wide inside the button; its lines are 2.4 units wide.
        const Point origin{ b.x + 8, b.y + 8 };
        const float unit = 20.f / 24;
        canvas.beginShape();
        canvas.addStroke(b.icon, origin, unit, 2.4f);
        if (b.filled) canvas.addFill(b.icon, origin, unit);
        canvas.fillShape(Theme::text.faded(b.disabled ? 0.3f : 1.f));
    }
    if (index_ >= 0) fonts_.light.drawCentered(canvas, store_.title(index_), titleX_, TOP_BAR / 2, 18, Theme::text);
}

void GameScreen::drawStatus(Canvas& canvas, double now) {
    const float shown = statusShown_.value(now);
    nextButton_ = {};
    if (shown <= 0) return;
    canvas.setOpacity(shown);
    const float size = 15, cy = boardY_ + board_.height() + 14 + 22;
    if (!statusWon_) {
        fonts_.light.drawCentered(canvas, status_, width_ / 2, cy, size, Theme::text);
    } else {
        // "Solved." or "Perfect." in a heavier weight, then the Next level button (or the last-level line).
        const std::string strong = statusPerfect_ ? "Perfect." : "Solved.";
        const float strongWidth = fonts_.medium.measure(strong, size), gap = 12;
        const float buttonWidth = fonts_.light.measure(NEXT_LEVEL, size) + 2 * 16 + 2 * 3;
        const float buttonHeight = fonts_.light.lineHeight(size) + 2 * 6 + 2 * 3;
        const float restWidth = hasNext() ? buttonWidth : fonts_.light.measure(status_, size);
        float x = (width_ - (strongWidth + gap + restWidth)) / 2;
        fonts_.medium.drawLeft(canvas, strong, x, cy, size, Theme::text);
        x += strongWidth + gap;
        if (hasNext()) {
            nextButton_ = { x, cy - buttonHeight / 2, buttonWidth, buttonHeight };
            canvas.fillRoundRect(x, nextButton_.y, buttonWidth, buttonHeight, 5, Theme::blackBorder);
            canvas.fillRoundRect(x + 3, nextButton_.y + 3, buttonWidth - 6, buttonHeight - 6, 2, Theme::blackFace);
            fonts_.light.drawCentered(canvas, NEXT_LEVEL, x + buttonWidth / 2, cy, size, Theme::blackInk);
        } else {
            fonts_.light.drawLeft(canvas, status_, x, cy, size, Theme::text);
        }
    }
    canvas.setOpacity(1);
}

// The rules box: a white card at the top right listing the rules that apply to this level.
void GameScreen::drawRules(Canvas& canvas, double now) {
    rulesBox_ = {};
    if (!rulesOpen_ || rules_.empty()) return;
    canvas.setOpacity(rulesShown_.value(now));
    const float size = 13.5f, lineHeight = size * 1.5f, border = 3, padX = 18, padY = 14, indent = 18, itemGap = 4;
    const float w = std::min(340.f, width_ - 36), x = width_ - 18 - w, y = 62;
    const float textWidth = w - 2 * border - 2 * padX - indent;
    std::vector<std::vector<std::string>> items;
    float h = 2 * border + 2 * padY + itemGap * (float(rules_.size()) + 1);
    for (const std::string& rule : rules_) { items.push_back(fonts_.light.wrap(rule, size, textWidth)); h += lineHeight * float(items.back().size()); }

    rulesBox_ = { x, y, w, h };
    canvas.dropShadow(x, y, w, h, 6, 6, 20, Color::hex(0x000000, 0.12f));
    canvas.fillRoundRect(x, y, w, h, 6, Theme::whiteBorder);
    canvas.fillRoundRect(x + border, y + border, w - 2 * border, h - 2 * border, 3, Theme::background);
    const float textX = x + border + padX + indent;
    float lineY = y + border + padY + itemGap;
    for (const auto& lines : items) {
        canvas.fillCircle(textX - 10.5f, lineY + lineHeight / 2 + 0.5f, 2.5f, Theme::text);   // the bullet
        for (const std::string& line : lines) {
            fonts_.light.drawLeft(canvas, line, textX, lineY + lineHeight / 2, size, Theme::text);
            lineY += lineHeight;
        }
        lineY += itemGap;
    }
    canvas.setOpacity(1);
}

}  // namespace lc
