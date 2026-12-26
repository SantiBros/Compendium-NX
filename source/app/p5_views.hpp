#pragma once
// The views that make the app's look (see p5.hpp): the city behind every page, the header
// with the page's name and the date, the button bar, the phone that carries installs and
// questions, its chat bubbles and answers, and the messages that slide in.

#include <borealis.hpp>

#include <functional>
#include <string>
#include <vector>

#include "p5.hpp"

namespace app::p5 {

// The whole screen: the city at night behind everything.
class Root : public brls::Box {
public:
    Root();
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;
    // Red-stage designs: where the red half ends and the black one starts (it slides there), and the shapes that
    // sweep across the screen when the page changes.
    void setSplit(float x);
    void wipe();

private:
    void drawStage(NVGcontext* vg, float x, float y, float width, float height);
    void drawWipe(NVGcontext* vg, float x, float y, float width, float height);
    float splitFrom_ = 1500, splitTo_ = 800, splitAt_ = -10, wipeAt_ = -10;
};

// The top of the screen: the page's name in big slanted letters (sliding in when it changes),
// today's date like a calendar page, and the pages as tabs (L and R move between them).
class Header : public brls::Box {
public:
    Header();
    void setPage(const std::string& title, const std::string& subtitle);
    void setSubtitle(const std::string& subtitle) { subtitle_ = subtitle; }
    // `badges`: a number on a tab (mods installed, files waiting in the inbox); 0 shows none.
    void setTabs(std::vector<std::string> names, int active, std::vector<int> badges = {});
    void setGameTag(const std::string& game, const std::string& version) {
        gameTag_ = game;
        gameVersion_ = version;
    }
    std::function<void(int)> onTab;  // a tab was tapped
    std::function<void()> onMenu;    // the page's name was tapped, in designs with a main menu

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    // One for each mm::HeaderStyle.
    void drawCutouts(NVGcontext* vg, float x, float y, float width);
    void drawClassic(NVGcontext* vg, float x, float y, float width);
    void drawClassicTabs(NVGcontext* vg, float x, float y, float width);

    std::string title_, subtitle_, gameTag_, gameVersion_;
    std::vector<std::string> tabs_;
    std::vector<int> badges_;
    int active_ = 0, previous_ = 0;
    float tabChangedAt_ = -10;
    float changedAt_ = -10;
    std::vector<std::pair<float, float>> tabSpans_;  // x from, x to (for taps)
};

// The bottom bar: what the buttons do here, and a line of status on the left.
class HintBar : public brls::Box {
public:
    HintBar();
    std::function<std::string()> status;  // left side ("31.5 GB free")
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    struct Spot {
        float x0, x1;
        std::shared_ptr<brls::Action> action;
        brls::View* owner;
    };
    std::vector<Spot> spots_;
};

// Messages that slide in at the top right, like a phone's notifications.
class Toasts : public brls::Box {
public:
    Toasts();
    ~Toasts() override;
    void push(const std::string& text);
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;
    static Toasts* current();

private:
    struct Toast {
        std::string text;
        float start;
    };
    std::vector<Toast> toasts_;
};

// Show a message the way the app does (falls back to Borealis' before the screen exists).
void notify(const std::string& text);

// The song that just started, on a slip that slides in at the bottom left, over the button bar,
// with a spinning record; it slides out again after a few seconds.
class NowPlaying : public brls::Box {
public:
    NowPlaying();
    struct Song {
        uint64_t serial = 0;  // changes when a new song starts
        std::string title, artist;
        bool playing = false;
    };
    std::function<Song()> song;
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    uint64_t shown_ = 0;
    float since_ = -100;
    std::string title_, artist_;
};

// A focusable row: a black slanted card, red when it's selected. Secondary text turns white
// on red so it stays readable.
class Card : public brls::Box {
public:
    Card();
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;
    void onFocusGained() override;
    void onFocusLost() override;
    float skew = 12;
    float pop();  // how far a selected row has jumped out, in designs where it does

private:
    void drawStrike(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx);
    float focusedAt_ = 0;
    void recolor(bool focused);
    std::vector<std::pair<brls::Label*, NVGcolor>> swapped_;
};

// A page's side panel: a dark slanted card with a white edge and a red corner.
class Panel : public brls::Box {
public:
    Panel();
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    void drawPaper(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx);
};

// A tab that's on (red) or off (dark), for small switches inside a page.
class Chip : public brls::Box {
public:
    explicit Chip(const std::string& text);
    void setOn(bool on);
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    brls::Label* label_;
    bool on_ = false;
};

// A small fact on a slanted slip ("♥ 33", "2 FILES", "ON"), in a row of them.
class Tag : public brls::Box {
public:
    Tag(const std::string& text, NVGcolor fill, NVGcolor ink, float size = 17);
    void setText(const std::string& text) { label_->setText(text); }
    void setColors(NVGcolor fill, NVGcolor ink) {
        fill_ = fill;
        label_->setTextColor(ink);
    }
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    brls::Label* label_;
    NVGcolor fill_;
};

// A note about a mod: a dark card with a mark in its color on the left, the icon in that color and the text
// light, so long notes read easily.
class Note : public brls::Box {
public:
    Note(const std::string& icon, const std::string& text, NVGcolor color);
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    NVGcolor color_;
};

// A picture in a tilted white frame with a shadow (wraps one view).
class Framed : public brls::Box {
public:
    explicit Framed(brls::View* content);
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;
};

// A heading inside a page: slanted white letters on a black slip, with a red mark.
class Heading : public brls::Box {
public:
    explicit Heading(const std::string& text);
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    std::string text_;
};

// A settings row: its name on the left, its value on the right (brls::DetailCell's use).
class DetailCell : public Card {
public:
    DetailCell();
    void setText(const std::string& text) { title_->setText(text); }
    void setTextColor(NVGcolor c) { title_->setTextColor(c); }
    void setDetailText(const std::string& text) { detail_->setText(text); }
    void setDetailTextColor(NVGcolor c) { detail_->setTextColor(c); }

protected:
    brls::Label* title_;
    brls::Label* detail_;
};

// An on/off settings row (brls::BooleanCell's use: init(), setOn()).
class BoolCell : public DetailCell {
public:
    BoolCell();
    void init(const std::string& title, bool on, std::function<void(bool)> changed);
    void setOn(bool on, bool animated = true);
    bool isOn() const { return on_; }

private:
    bool on_ = false;
    std::function<void(bool)> changed_;
};

// A red phone, its screen with a title and halftone, and the chat inside it.
class Phone : public brls::Box {
public:
    explicit Phone(const std::string& title = "CHAT");
    void setTitle(const std::string& title) { title_ = title; }
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    // On the red stage it's a torn black card instead of a phone.
    void drawSlab(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx);
    float shownAt_ = -1;
    std::string title_;
};

// Who a chat bubble comes from.
enum class Speaker { App, Mod, You };

// A chat message: an avatar (the mod's picture, or the app's) and a black bubble, or, for
// your side, a white bubble on the right.
class Bubble : public brls::Box {
public:
    Bubble(Speaker who, const std::string& name, const std::string& text);
    brls::Image* avatar() { return avatar_; }
    brls::Label* textLabel() { return text_; }
    void setText(const std::string& text) { text_->setText(text); }
    void setProgress(float fraction) { progress_ = fraction; }  // < 0: no bar
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

private:
    Speaker who_;
    brls::Image* avatar_ = nullptr;
    brls::Box* body_ = nullptr;
    brls::Label* text_ = nullptr;
    float progress_ = -1;
};

// An answer you can pick, on your side of the chat.
class Reply : public brls::Box {
public:
    explicit Reply(const std::string& text, const std::string& note = "");
    brls::Label* label() { return label_; }
    brls::Label* note() { return note_; }
    void setChecked(int state) { checked_ = state; }  // -1: no box, 0: empty, 1: ticked
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;
    void onFocusGained() override;
    void onFocusLost() override;

private:
    brls::Label* label_;
    brls::Label* note_ = nullptr;
    NVGcolor noteColor_{};
    int checked_ = -1;
};

// A question on the phone, over a dimmed screen. Same use as brls::Dialog: add the answers,
// then open(). B picks nothing (closes it) unless it isn't cancelable.
class Dialog {
public:
    explicit Dialog(const std::string& text, const std::string& title = "MESSAGE");
    void addButton(const std::string& label, std::function<void()> action);
    void setCancelable(bool cancelable) { cancelable_ = cancelable; }
    void open();

private:
    std::string text_, title_;
    std::vector<std::pair<std::string, std::function<void()>>> buttons_;
    bool cancelable_ = true;
};

}  // namespace app::p5
