#include "home_page.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>

#include "p5_stage.hpp"
#include "platform.hpp"
#include "ui.hpp"

namespace app {

namespace {

constexpr float kWordHeight = 100;

// One page's name, across the red half. They step in and out, so no two start at the same place.
class MenuWord : public brls::Box {
public:
    MenuWord(const std::string& name, int index) : name_(name), index_(index), born_(p5::now()) {
        static const float steps[] = {0, 58, 16, 74, 34};
        setHeight(kWordHeight);
        setWidth(640);
        setMarginLeft(steps[index % 5]);
        setFocusable(true);
        setHideHighlight(true);
        setHideClickAnimation(true);
    }
    void onFocusGained() override {
        brls::Box::onFocusGained();
        focusedAt_ = p5::now();
        if (onFocus) onFocus();
    }
    std::function<void()> onFocus;

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style, brls::FrameContext*) override {
        using namespace p5;
        const bool on = isFocused();
        const float in = easeOut((now() - born_ - 0.12f - index_ * 0.045f) / 0.3f);
        const float grow = on ? easeOut((now() - focusedAt_) / 0.16f) : 0;
        const float size = 104 + 20 * grow;
        const float w = textWidth(vg, fontTitle(), size, name_);
        static const float turns[] = {-0.075f, -0.05f, -0.085f, -0.045f, -0.065f};
        nvgSave(vg);
        nvgGlobalAlpha(vg, in);
        nvgTranslate(vg, x - (1 - in) * 240, y + height / 2);
        nvgRotate(vg, turns[index_ % 5]);
        if (on) {
            const unsigned seed = 11u + unsigned(index_) * 17 + unsigned(now() * 5) % 3 * 101u;
            const float boxW = w + 74;
            slant(vg, -60, 34, (boxW + 130) * grow, 26, 14, black());
            jagged(vg, 8, -height / 2 + 10, boxW, height - 10, 7, seed + 5, black());
            jagged(vg, 0, -height / 2 + 2, boxW, height - 10, 7, seed, white());
            burst(vg, boxW + 16, -28, 44 * grow, 19 * grow, 5, now() * 0.9f, black());
            burst(vg, boxW + 16, -28, 33 * grow, 14 * grow, 5, now() * 0.9f, red());
            text(vg, fontTitle(), size, 34, size * 0.34f, name_, black(), Left, -0.12f);
        } else {
            text(vg, fontTitle(), size, 39, size * 0.34f + 6, name_, shade(0.5f), Left, -0.12f);
            text(vg, fontTitle(), size, 34, size * 0.34f, name_, white(), Left, -0.12f, black(), 5);
        }
        nvgRestore(vg);
    }

private:
    std::string name_;
    int index_;
    float born_, focusedAt_ = 0;
};

}  // namespace

HomePage::HomePage(std::vector<Entry> entries, int selected, std::function<void(int)> onPick)
    : brls::Box(brls::Axis::COLUMN), entries_(std::move(entries)), selected_(selected), selectedAt_(p5::now()) {
    setGrow(1);
    setPadding(106, 0, 0, 50);
    for (int i = 0; i < int(entries_.size()); ++i) {
        auto* word = new MenuWord(entries_[i].name, i);
        word->onFocus = [this, i] {
            if (selected_ != i) selectedAt_ = p5::now();
            selected_ = i;
        };
        word->registerClickAction([onPick, i](brls::View*) {
            brls::sync([onPick, i] { onPick(i); });  // next frame: it replaces this menu
            return true;
        });
        word->updateActionHint(brls::BUTTON_A, "Open");
        ui::tappable(word, ui::Tap::Act);
        addView(word);
        words_.push_back(word);
    }
}

brls::View* HomePage::getDefaultFocus() { return words_[size_t(selected_)]; }

void HomePage::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    using namespace p5;
    // ---- top left: whose menu this is
    float gw = textWidth(vg, fontLabel(), 26, game_);
    slant(vg, x - 10, y + 30, gw + 66, 38, 12, black());
    text(vg, fontLabel(), 26, x + 34, y + 58, game_, white(), Left, -0.18f);
    if (!version_.empty()) {
        float vw = textWidth(vg, fontLabel(), 20, version_);
        slant(vg, x + gw + 62, y + 40, vw + 30, 28, 9, white());
        text(vg, fontLabel(), 20, x + gw + 77, y + 61, version_, black(), Left, -0.18f);
    }

    // ---- top right: the date, large, like a calendar page
    auto tm = platform::localTime(int64_t(std::time(nullptr)));
    const std::string date = std::to_string(tm.tm_mon + 1) + "/" + std::to_string(tm.tm_mday);
    const std::string weekday = kWeekdays[std::clamp(tm.tm_wday, 0, 6)];
    const float right = x + width - 40;
    text(vg, fontTitle(), 116, right - 96, y + 118, date, white(), Right, -0.2f);
    slant(vg, right - 84, y + 36, 90, 44, 12, red());
    text(vg, fontLabel(), 34, right - 39, y + 70, weekday, white(), Center, -0.2f);
    const std::string part = partOfDay(tm.tm_hour);
    const float pw = textWidth(vg, fontLabel(), 20, part);
    slant(vg, right - pw - 26, y + 132, pw + 32, 26, 8, white());
    text(vg, fontLabel(), 20, right - 10, y + 152, part, black(), Right, -0.18f);

    // ---- what the selected page is for
    const auto& e = entries_[size_t(selected_)];
    const float t = now() - selectedAt_, in = easeOut((t - 0.03f) / 0.25f);
    const float left = x + 836;
    cutouts(vg, left, y + 268, 46, e.name, unsigned(e.name.size()) * 13u + unsigned(selected_), t);
    nvgSave(vg);
    nvgGlobalAlpha(vg, in);
    nvgTranslate(vg, (1 - in) * 40, 0);
    slant(vg, left - 8, y + 296, 390, 4, 2, red());
    nvgFontFaceId(vg, fontUi());
    nvgFontSize(vg, 27);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    nvgTextLineHeight(vg, 1.12f);
    nvgFillColor(vg, white());
    nvgTextBox(vg, left - 8, y + 316, 392, e.about.c_str(), nullptr);
    nvgRestore(vg);

    // ---- numbers
    struct Number {
        int n;
        const char* what;
        bool strong;
    } numbers[] = {{on_, "MODS ON", true}, {installed_, "INSTALLED", false}, {waiting_, "TO INSTALL", false}};
    float nx = left - 34;
    for (const auto& n : numbers) {
        slant(vg, nx, y + 470, 142, 112, 14, n.strong ? red() : nvgRGB(0x1D, 0x1B, 0x20));
        text(vg, fontTitle(), 70, nx + 73, y + 538, std::to_string(n.n), white(), Center, -0.15f);
        text(vg, fontLabel(), 19, nx + 66, y + 568, n.what, withAlpha(white(), n.strong ? 1.0f : 0.7f), Center, -0.18f);
        nx += 138;
    }
    // ---- the pages, the selected one over the others
    brls::View* top = nullptr;
    for (auto* w : words_) {
        if (w->isFocused()) top = w;
        else w->frame(ctx);
    }
    if (top) top->frame(ctx);
}

}  // namespace app
