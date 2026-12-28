#include "ui/MenuScreen.h"

#include <algorithm>

#include "ui/Theme.h"

namespace lc {

namespace {
// Sizes from the web game's style.css.
const float TOP_BAR = 64, BUTTON = 44, BUTTON_GAP = 10, ROW_GAP = 14, LETTER_WIDTH = 26, COLUMN_GAP = 16;
}

MenuScreen::MenuScreen(const Fonts& fonts, LevelStore* store, const Progress& progress, Navigator& navigator, std::string problem)
    : fonts_(fonts), store_(store), progress_(progress), navigator_(navigator), problem_(std::move(problem)) {}

void MenuScreen::layout(float width, float height) {
    rows_.clear(); buttons_.clear();
    viewHeight_ = height;
    // The list is at most 880 wide, centered, with 22 of padding on each side.
    const float navWidth = std::min(880.f, width);
    left_ = (width - navWidth) / 2 + 22;
    // In a window 560 wide or less the web game drops the chapter letters and writes each chapter's name
    // above its buttons instead of beside them.
    narrow_ = width <= 560;
    const float nameHeight = narrow_ ? fonts_.light.lineHeight(13) + 6 : 0;
    const float first = narrow_ ? left_ : left_ + LETTER_WIDTH + COLUMN_GAP, right = left_ + navWidth - 44;
    float y = TOP_BAR + 10;
    if (store_) {
        for (int k = 0; k < store_->count(); k++) {
            const char letter = store_->chapterOf(k);
            float x = first;
            if (rows_.empty() || rows_.back().letter != letter) {
                if (!rows_.empty()) y += BUTTON + ROW_GAP;
                rows_.push_back({ letter, y, 0, y });
                y += nameHeight;
            } else {
                // Buttons go left to right; when the window is too narrow they wrap onto further lines.
                x = buttons_.back().x + BUTTON + BUTTON_GAP;
                if (x + BUTTON > right) { x = first; y += BUTTON + BUTTON_GAP; }
            }
            buttons_.push_back({ k, x, y });
            rows_.back().nameX = std::max(rows_.back().nameX, x + BUTTON + COLUMN_GAP);
            rows_.back().bottom = y + BUTTON;
        }
    }
    contentHeight_ = y + BUTTON + 40;
    scroll_ = std::max(0.f, std::min(scroll_, contentHeight_ - viewHeight_));
}

int MenuScreen::levelAt(float x, float y) const {
    for (const Button& b : buttons_) if (x >= b.x && x < b.x + BUTTON && y + scroll_ >= b.y && y + scroll_ < b.y + BUTTON) return b.level;
    return -1;
}

void MenuScreen::clicked(float x, float y, double) {
    const int k = levelAt(x, y);
    if (k >= 0) navigator_.openLevel(k);
}

void MenuScreen::scrolled(float amount) {
    scroll_ = std::max(0.f, std::min(scroll_ - amount * 40, contentHeight_ - viewHeight_));
}

void MenuScreen::draw(Canvas& canvas, double) {
    layout(canvas.width(), canvas.height());
    canvas.setOpacity(1);

    // The name of the game, top left.
    fonts_.regular.drawLeft(canvas, "La Cerradura", 24 , TOP_BAR / 2 - scroll_, 22, Theme::text, 22 * 0.04f);

    if (!store_) {
        float y = TOP_BAR + 20;
        for (const std::string& line : fonts_.light.wrap(problem_, 13, std::min(836.f, canvas.width() - 44))) {
            fonts_.light.drawLeft(canvas, line, left_, y, 13, Theme::dim);
            y += 18;
        }
        return;
    }

    // One row per chapter: its letter, its levels, its name.
    for (const Row& row : rows_) {
        const std::string name = store_->chapterName(row.letter);
        if (narrow_) {
            fonts_.light.drawLeft(canvas, name, left_, row.y + fonts_.light.lineHeight(13) / 2 - scroll_, 13, Theme::dim);
            continue;
        }
        const float cy = (row.y + row.bottom) / 2 - scroll_;   // centered on the chapter's lines of buttons
        fonts_.regular.drawCentered(canvas, std::string(1, row.letter), left_ + LETTER_WIDTH / 2, cy, 26, Theme::text);
        // The chapter's name goes to the right of the buttons, if the window leaves room for it.
        if (row.nameX + fonts_.light.measure(name, 13) <= canvas.width() - 8) fonts_.light.drawLeft(canvas, name, row.nameX, cy, 13, Theme::dim);
    }

    const int hover = levelAt(mouseX_, mouseY_);
    for (const Button& b : buttons_) {
        const std::string& id = store_->idOf(b.level);
        const float x = b.x, y = b.y - scroll_ - (b.level == hover ? 2 : 0);   // a button lifts a little under the mouse
        Color ink = Theme::whiteInk;
        canvas.dropShadow(x, y, BUTTON, BUTTON, 5, 2, 4, Color::hex(0x000000, 0.08f));
        if (progress_.perfect(id)) {
            // Solved in the fewest moves: a muted gradient, with a darker one of the same hues as the margin.
            canvas.beginShape(); canvas.addRoundRect(x, y, BUTTON, BUTTON, 5);
            canvas.fillShapeGradient(Color::hex(0x5a4a52), Color::hex(0x4b4d62), Color::hex(0x445a55), { x, y }, { x + BUTTON, y + BUTTON });
            canvas.beginShape(); canvas.addRoundRect(x + 3, y + 3, BUTTON - 6, BUTTON - 6, 2);
            canvas.fillShapeGradient(Color::hex(0x43343b), Color::hex(0x35374a), Color::hex(0x2e433f), { x + 3, y + 3 }, { x + BUTTON - 3, y + BUTTON - 3 });
            ink = Theme::blackInk;
        } else {
            const bool done = progress_.solved(id);
            canvas.fillRoundRect(x, y, BUTTON, BUTTON, 5, done ? Theme::blackBorder : Theme::whiteBorder);
            canvas.fillRoundRect(x + 3, y + 3, BUTTON - 6, BUTTON - 6, 2, done ? Theme::blackFace : Theme::whiteFace);
            if (done) ink = Theme::blackInk;
        }
        const std::string number = store_->title(b.level).substr(1);
        fonts_.light.drawCentered(canvas, number, x + BUTTON / 2, y + BUTTON / 2, 15, ink);
    }
}

}  // namespace lc
