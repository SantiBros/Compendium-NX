#pragma once
// What Persona 5's New Design draws its own way: the red and black stage and the shapes that sweep across it, the
// white sheet, the torn slip of the selected row, lists that lean, and the main menu. Designs turn each on in mm::Look.

#include <borealis.hpp>

#include <functional>
#include <string>
#include <vector>

#include "p5.hpp"

namespace app::p5 {

extern const char* kWeekdays[];
const char* partOfDay(int hour);

inline float easeOut(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

// How much the stage leans: x moved left for each unit down.
constexpr float kLean = 0.12f;

// Whether what's being drawn now sits on something white (the sheet, a selected row): views with see-through
// backgrounds made for a dark panel turn solid there. Set while a Backdrop lives.
bool onLight();
class Backdrop {
public:
    explicit Backdrop(bool light);
    ~Backdrop();
    Backdrop(const Backdrop&) = delete;
    Backdrop& operator=(const Backdrop&) = delete;

private:
    bool before_;
};

// The color that reads on white in place of one chosen for a dark background.
NVGcolor inkFor(NVGcolor c);

// Draws a box's children with their labels in inkFor()'s colors. The labels keep their own, so whatever changes them
// meanwhile (ON / OFF, a status) still works.
void drawInked(brls::Box* box, const std::function<void()>& draw);

// A list whose rows follow the stage's lean: each is moved sideways by how high it is on the screen.
class LeanBox : public brls::Box {
public:
    LeanBox();
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) override;
};

// The page on the stage: it slides in when it's shown.
class PageHolder : public brls::Box {
public:
    PageHolder();
    void enter();
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) override;

private:
    float enteredAt_ = -10;
};

// Letters cut out of paper that drop in one after another; `t` is the time since they started.
float cutouts(NVGcontext* vg, float x, float y, float size, const std::string& word, unsigned seed, float t);

// Settings' sections, in a column: A goes to one, and the one the selected row is in is marked.
class IndexItem : public brls::Box {
public:
    IndexItem(const std::string& text, std::function<bool()> here);
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) override;
    bool here() const { return here_ && here_(); }

private:
    std::string text_;
    std::function<bool()> here_;
};

// The column itself: coming in from the rows lands on the section they're in.
class IndexColumn : public brls::Box {
public:
    IndexColumn();
    brls::View* getDefaultFocus() override;
};

}  // namespace app::p5
