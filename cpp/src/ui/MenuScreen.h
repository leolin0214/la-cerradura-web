// MenuScreen: the list of chapters and levels. Solved levels are dark; levels solved in the fewest moves
// possible get a muted gradient.
#pragma once
#include <string>
#include <vector>

#include "core/LevelStore.h"
#include "core/Progress.h"
#include "ui/BoardView.h"
#include "ui/Screen.h"

namespace lc {

class MenuScreen : public Screen {
public:
    // store may be null when the levels could not be loaded; the menu then shows `problem` instead.
    MenuScreen(const Fonts& fonts, LevelStore* store, const Progress& progress, Navigator& navigator, std::string problem);

    void draw(Canvas& canvas, double now) override;
    void mouseMoved(float x, float y) override { mouseX_ = x; mouseY_ = y; }
    void clicked(float x, float y, double now) override;
    void scrolled(float amount) override;
    bool clickableAt(float x, float y) const override { return levelAt(x, y) >= 0; }
    bool animating(double) const override { return false; }

private:
    // Where one level's button is.
    struct Button { int level; float x, y; };
    // Works out where everything goes for a window this wide.
    void layout(float width, float height);
    int levelAt(float x, float y) const;

    const Fonts& fonts_;
    LevelStore* store_;
    const Progress& progress_;
    Navigator& navigator_;
    std::string problem_;

    struct Row { char letter; float y; float nameX; float bottom; };   // y, bottom: where the chapter starts and ends
    bool narrow_ = false;   // the window is narrow: chapter names go above the buttons
    std::vector<Row> rows_;
    std::vector<Button> buttons_;
    float left_ = 0, contentHeight_ = 0, viewHeight_ = 0, scroll_ = 0;
    float mouseX_ = -1, mouseY_ = -1;
};

}  // namespace lc
