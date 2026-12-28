// GameScreen: one level being played: the board, the buttons along the top (menu, undo, reset, rules,
// previous, next), the line of text under the board and the rules box.
#pragma once
#include <stdexcept>
#include <string>
#include <vector>

#include "core/LevelStore.h"
#include "core/Progress.h"
#include "gfx/Tween.h"
#include "ui/BoardView.h"
#include "ui/Screen.h"

namespace lc {

class GameScreen : public Screen, private BoardView::Listener {
public:
    GameScreen(const Fonts& fonts, LevelStore& store, Progress& progress, Navigator& navigator);

    // Shows level k. arriving: the screen itself is just being shown (coming from the menu); otherwise the
    // level on screen first fades out.
    void open(int k, double now, bool arriving);
    int levelIndex() const { return index_; }

    void draw(Canvas& canvas, double now) override;
    void mouseMoved(float x, float y) override { mouseX_ = x; mouseY_ = y; }
    void clicked(float x, float y, double now) override;
    void keyPressed(Key key, double now) override;
    bool clickableAt(float x, float y) const override;
    bool animating(double now) const override;

private:
    // A round button with an icon, in the bar along the top.
    struct IconButton {
        enum Id { Back, Undo, Reset, Help, Previous, Next } id;
        SvgPath icon;
        bool filled = false;      // the icon is a solid shape, not just lines
        float x = 0, y = 0;       // top-left corner; buttons are 36 wide
        bool disabled = false;
        bool contains(float px, float py) const { return px >= x && px < x + 36 && py >= y && py < y + 36; }
    };
    struct Rect { float x = 0, y = 0, w = 0, h = 0; bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };

    // BoardView::Listener
    void boardSays(const std::string& text) override;
    void boardChanged(BoardView& board) override;

    void press(IconButton::Id id, double now);
    // Puts the level on the board (after the previous one has faded out).
    void loadNow(double now);
    // The cell size that fits the window, as the web game picks it.
    float fitCellSize(const Level& level) const;
    void layout(float width, float height);
    void drawTopBar(Canvas& canvas);
    void drawStatus(Canvas& canvas, double now);
    void drawRules(Canvas& canvas, double now);
    bool hasNext() const { return index_ + 1 < store_.count(); }

    const Fonts& fonts_;
    LevelStore& store_;
    Progress& progress_;
    Navigator& navigator_;
    BoardView board_;

    int index_ = -1;               // the level being shown, in play order
    bool pending_ = false;         // a level is waiting for the old one to fade out
    double pendingAt_ = 0;
    Tween boardFade_{ 1 };         // 0 hidden .. 1 shown; the board also shrinks a little while hidden

    std::string status_;           // the sentence under the board
    bool statusWon_ = false;       // it is the "Solved." line (with the Next level button)
    bool statusPerfect_ = false;
    Tween statusShown_{ 0 };
    std::string count_;            // "Moves 3 · best 5"

    std::vector<std::string> rules_;
    bool rulesOpen_ = false;
    Tween rulesShown_{ 0 };

    std::vector<IconButton> buttons_;
    float width_ = 1280, height_ = 800;     // the window, as of the last frame
    float boardX_ = 0, boardY_ = 0;
    Rect rulesBox_;                         // the rules box, when open
    Rect nextButton_;                       // the "Next level" button, when shown
    float titleX_ = 0;                      // center of the level's name in the top bar
    float mouseX_ = -1, mouseY_ = -1;
    double now_ = 0;                        // the time of the event or frame being handled
};

}  // namespace lc
