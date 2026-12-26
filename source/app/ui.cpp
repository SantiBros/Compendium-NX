#include "ui.hpp"

#include "app_state.hpp"
#include "p5_stage.hpp"
#include "p5_views.hpp"

#include <algorithm>

namespace app::ui {

FocusSink::FocusSink() {
    setFocusable(true);
    setHideHighlight(true);
    setHideClickAnimation(true);
    setDimensions(0, 0);
}

void FocusSink::onFocusLost() {
    brls::Box::onFocusLost();
    parked_ = false;
}

void FocusSink::park() {
    parked_ = true;
    brls::Application::giveFocus(this);
}

bool focusInside(brls::View* container) {
    for (auto* v = brls::Application::getCurrentFocus(); v; v = v->getParent())
        if (v == container) return true;
    return false;
}

bool focusParked() { return dynamic_cast<FocusSink*>(brls::Application::getCurrentFocus()) != nullptr; }

void parkFocusIfInside(brls::View* container, FocusSink* sink) {
    if (sink && focusInside(container)) sink->park();
}

bool tryFocus(brls::View* target) {
    if (!target || !target->getDefaultFocus()) return false;
    brls::Application::giveFocus(target);
    return true;
}

ProgressBar::ProgressBar(float width) : brls::Box(brls::Axis::ROW), width_(width) {
    setWidth(width);
    setMaxWidthPercentage(100);
    setHeight(10);
    setBackgroundColor(nvgRGBA(0xF5, 0xF5, 0xF2, 0x40));
    fill_ = new brls::Box();
    fill_->setBackgroundColor(p5::red());
    fill_->setWidth(0);
    fill_->setShrink(1);
    addView(fill_);
}

void ProgressBar::setProgress(float fraction) {
    // Pixel widths, not percentages: the fill must never be wider than the track.
    if (!(fraction >= 0.0f)) fraction = 0.0f;  // also catches NaN
    float track = getWidth() > 0 ? std::min(getWidth(), width_) : width_;
    fill_->setWidth(std::clamp(fraction, 0.0f, 1.0f) * track);
}

brls::Label* label(const std::string& text, float size, NVGcolor color, bool singleLine) {
    auto* l = new brls::Label();
    l->setFontSize(size);
    l->setTextColor(color);
    l->setSingleLine(singleLine);
    if (!singleLine) l->setIsWrapping(true);
    l->setText(text);
    return l;
}

brls::Label* title(const std::string& text) {
    auto* l = new p5::Text(p5::fontLabel(), 28, ui::text());
    l->setText(text);
    return l;
}

brls::Label* paneTitle(const std::string& text) {
    auto* l = new p5::Text(p5::fontTitle(), 34, ui::text());
    l->setText(text);
    return l;
}

brls::Label* caption(const std::string& text, NVGcolor color) {
    auto* l = new p5::Text(p5::fontLabel(), 18, color);
    l->setText(text);
    return l;
}

brls::Label* rowTitle(const std::string& text) {
    auto* l = new p5::Text(p5::fontUi(), 21, ui::text());
    if (AppState::get().look().cutLongNames) l->setAutoAnimate(false);  // cut with "…": scrolling while selected hid the start of the name
    l->setText(text);
    return l;
}

brls::Box* pane() {
    auto* p = new p5::Panel();
    p->setGrow(1);
    p->setPadding(24, 30, 20, 36);
    return p;
}

brls::Box* hbox() {
    auto* b = new brls::Box(brls::Axis::ROW);
    b->setAlignItems(brls::AlignItems::CENTER);
    return b;
}

brls::Box* vbox() {
    auto* b = new brls::Box(brls::Axis::COLUMN);
    return b;
}

namespace {
constexpr float kLeanRoom = 32;
}

brls::Box* rows() {
    if (!AppState::get().look().listOnRight) return vbox();
    auto* b = new p5::LeanBox();
    b->setPaddingLeft(kLeanRoom);  // the lowest rows move left by up to this much
    return b;
}

void addHalves(brls::Box* page, brls::Box* list, brls::View* details) {
    if (!AppState::get().look().listOnRight) {
        page->addView(list);
        page->addView(details);
        return;
    }
    list->setWidth(536);
    // The list keeps its own room for leaning; what's above it (its title, the source tabs) starts where its rows do.
    list->setPaddingLeft(0);
    for (auto* v : list->getChildren())
        if (!dynamic_cast<brls::ScrollingFrame*>(v)) v->setMarginLeft(kLeanRoom + 32);
    list->setPaddingRight(list->getPaddingRight() + 10);
    if (auto* sheet = dynamic_cast<brls::Box*>(details)) sheet->setPadding(40, 92, 24, 44);  // clear of its leaning side
    page->setPaddingLeft(22);
    page->addView(details);
    page->addView(list);
}

std::string readMoreHint() {
    return std::string("Press ") + (AppState::get().look().listOnRight ? "←" : "→") + " to read the full description";
}

brls::View* grow() {
    auto* v = new brls::Box();
    v->setGrow(1.0f);
    return v;
}

void tappable(brls::View* view, Tap mode) {
    auto wasFocused = std::make_shared<bool>(false);
    auto tracking = std::make_shared<bool>(false);
    view->addGestureRecognizer(new brls::TapGestureRecognizer([view, mode, wasFocused, tracking](brls::TapGestureStatus status, brls::Sound* sound) {
        if (AppState::get().installBusy()) {
            *tracking = false;
            return;
        }
        switch (status.state) {
            case brls::GestureState::UNSURE:
            case brls::GestureState::START:  // touch down (START while the list is still scrolling)
                if (!*tracking) {
                    *tracking = true;
                    *wasFocused = brls::Application::getCurrentFocus() == view;
                }
                break;
            case brls::GestureState::END: {
                *tracking = false;
                bool act = mode == Tap::Act || *wasFocused;
                brls::Application::giveFocus(view);
                if (!act) {
                    *sound = brls::SOUND_FOCUS_CHANGE;
                    break;
                }
                // Like pressing A: the nearest view up the chain that handles A (some pages
                // register it on the list rather than on each row).
                for (auto* v = view; v; v = v->getParent()) {
                    for (auto& action : v->getActions()) {
                        if (action->getType() != brls::ACTION_GAMEPAD || action->getButton() != brls::BUTTON_A || !action->isAvailable()) continue;
                        view->playClickAnimation();
                        if (action->getActionListener()(v)) *sound = action->getSound();
                        return;
                    }
                }
                break;
            }
            default:
                *tracking = false;
                break;
        }
    }));
}

void BusyBox::update(size_t done, size_t total) {
    if (!total) return;
    bar->setVisibility(brls::Visibility::VISIBLE);
    bar->setProgress(static_cast<float>(done) / total);
    count->setText(std::to_string(done) + " / " + std::to_string(total) + " files");
}

BusyBox busyBox(const std::string& statusText, const std::string& hintText, const std::string& pleaseWait) {
    BusyBox b{};
    // The phone, centered, with the app telling what it's doing.
    b.box = vbox();
    b.box->setGrow(1);
    b.box->setJustifyContent(brls::JustifyContent::CENTER);
    b.box->setAlignItems(brls::AlignItems::CENTER);
    auto* phone = new p5::Phone("WORKING");
    phone->setWidth(620);
    auto* bubble = new p5::Bubble(p5::Speaker::App, "Compendium", statusText);
    phone->addView(bubble);
    b.status = bubble->textLabel();
    b.bar = new ProgressBar(420);
    b.bar->setMargins(4, 0, 0, 74);
    b.bar->setVisibility(brls::Visibility::INVISIBLE);
    phone->addView(b.bar);
    b.count = new p5::Text(p5::fontLabel(), 18, p5::white());
    b.count->setMargins(8, 0, 0, 74);
    phone->addView(b.count);
    auto* hint = new p5::Bubble(p5::Speaker::App, "", hintText);
    hint->setMarginTop(14);
    phone->addView(hint);
    b.box->addView(phone);
    b.box->setFocusable(true);
    b.box->setHideHighlight(true);
    for (auto button : {brls::BUTTON_NAV_LEFT, brls::BUTTON_NAV_RIGHT, brls::BUTTON_NAV_UP, brls::BUTTON_NAV_DOWN, brls::BUTTON_A,
                        brls::BUTTON_X, brls::BUTTON_Y, brls::BUTTON_LT, brls::BUTTON_RT})
        b.box->registerAction("", button, [](brls::View*) { return true; }, true);
    for (auto button : {brls::BUTTON_B, brls::BUTTON_START})
        b.box->registerAction("", button, [pleaseWait](brls::View*) {
            p5::notify(pleaseWait);
            return true;
        }, true);
    return b;
}

brls::Box* focusRow() {
    auto* b = new p5::Card();
    b->setPadding(8, 18, 8, 22);
    b->setMarginBottom(8);
    b->setMarginLeft(12);
    return b;
}

}  // namespace app::ui
