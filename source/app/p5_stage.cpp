#include "p5_stage.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>

#include "app_state.hpp"
#include "p5_views.hpp"
#include "platform.hpp"
#include "ui.hpp"

namespace app::p5 {

namespace {

bool g_onLight = false;

void quad(NVGcontext* vg, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, NVGcolor c) {
    nvgBeginPath(vg);
    nvgMoveTo(vg, x0, y0);
    nvgLineTo(vg, x1, y1);
    nvgLineTo(vg, x2, y2);
    nvgLineTo(vg, x3, y3);
    nvgClosePath(vg);
    nvgFillColor(vg, c);
    nvgFill(vg);
}

// A seed that changes a few times a second, so torn edges look drawn by hand.
unsigned boil(unsigned seed) { return seed + unsigned(now() * 5) % 3 * 101u; }

// Views that bring their own background: what's inside them keeps its colors.
bool ownBackground(brls::View* v) {
    return dynamic_cast<Card*>(v) || dynamic_cast<Tag*>(v) || dynamic_cast<Chip*>(v) || dynamic_cast<Note*>(v) ||
           dynamic_cast<Phone*>(v) || dynamic_cast<Bubble*>(v) || dynamic_cast<Reply*>(v);
}

void labelsOf(brls::Box* box, std::vector<std::pair<brls::Label*, NVGcolor>>& out) {
    for (auto* c : box->getChildren()) {
        if (auto* l = dynamic_cast<brls::Label*>(c)) out.push_back({l, l->getTextColor()});
        else if (auto* b = dynamic_cast<brls::Box*>(c); b && !ownBackground(b)) labelsOf(b, out);
    }
}

// Where the stage's edge is at height `y`, for a split given at mid-height.
float edgeAt(float split, float y) { return split - (y - 360) * kLean; }

}  // namespace

bool onLight() { return g_onLight; }
Backdrop::Backdrop(bool light) : before_(g_onLight) { g_onLight = light; }
Backdrop::~Backdrop() { g_onLight = before_; }

NVGcolor inkFor(NVGcolor c) {
    const float a = c.a, light = 0.3f * c.r + 0.59f * c.g + 0.11f * c.b;
    NVGcolor out = c;
    if (c.r > 0.7f && c.g < 0.45f && c.b < 0.5f) out = nvgRGB(0xC8, 0x0C, 0x1B);       // red
    else if (c.r > 0.9f && c.g > 0.7f && c.b < 0.5f) out = nvgRGB(0x8A, 0x50, 0x00);   // a warning's yellow
    else if (c.g > c.r + 0.15f) out = nvgRGB(0x0B, 0x6B, 0x35);                         // green
    else if (light > 0.8f) out = black();
    else if (light > 0.4f) out = nvgRGB(0x4E, 0x4A, 0x52);  // grey
    out.a = a;
    return out;
}

void drawInked(brls::Box* box, const std::function<void()>& draw) {
    std::vector<std::pair<brls::Label*, NVGcolor>> labels;
    labelsOf(box, labels);
    for (auto& [l, c] : labels) l->setTextColor(inkFor(c));
    {
        Backdrop light(true);
        draw();
    }
    for (auto& [l, c] : labels) l->setTextColor(c);
}

// ================================================================== the stage

void Root::setSplit(float x) {
    if (x == splitTo_) return;
    splitFrom_ = splitFrom_ + (splitTo_ - splitFrom_) * easeOut((now() - splitAt_) / 0.45f);
    splitTo_ = x;
    splitAt_ = now();
}

void Root::wipe() { wipeAt_ = now(); }

void Root::drawStage(NVGcontext* vg, float x, float y, float width, float height) {
    const float t = now();
    // the red half: a big star turning slowly in a darker red, and the city faint behind it
    nvgBeginPath(vg);
    nvgRect(vg, x, y, width, height);
    nvgFillPaint(vg, nvgLinearGradient(vg, x, y, x + 500, y + height, nvgRGB(0xEA, 0x14, 0x24), nvgRGB(0xC4, 0x0A, 0x18)));
    nvgFill(vg);
    if (int city = image(vg, "city.jpg"); city > 0) {
        const float drift = std::sin(t * 0.05f) * 8;
        nvgBeginPath(vg);
        nvgRect(vg, x, y, width, height);
        nvgFillPaint(vg, nvgImagePattern(vg, x - 12 + drift, y, width + 24, height, 0, city, 0.20f));
        nvgFill(vg);
    }
    burst(vg, x + 250, y + 420, 520, 215, 9, t * 0.05f, withAlpha(redDeep(), 0.55f));
    burst(vg, x + 250, y + 420, 330, 140, 9, t * 0.05f, withAlpha(red(), 0.75f));
    halftone(vg, x, y + height - 190, 330, 190, 17, withAlpha(black(), 0.35f));

    // the black half, its edge leaning, with a white line and a thin red one along it
    const float split = splitFrom_ + (splitTo_ - splitFrom_) * easeOut((t - splitAt_) / 0.45f);
    const float top = x + edgeAt(split, 0), bottom = x + edgeAt(split, height);
    quad(vg, top - 22, y, x + width, y, x + width, y + height, bottom - 40, y + height, withAlpha(black(), 0.55f));
    quad(vg, top - 6, y, x + width, y, x + width, y + height, bottom - 6, y + height, white());
    quad(vg, top, y, x + width, y, x + width, y + height, bottom, y + height, black());
    quad(vg, top + 9, y, top + 12, y, bottom + 12, y + height, bottom + 9, y + height, red());
    // dots at the top right corner
    nvgSave(vg);
    nvgIntersectScissor(vg, x + std::max(0.0f, split - 40), y, width, height);
    halftone(vg, x + width - 300, y, 300, 150, 17, withAlpha(red(), 0.5f), false);
    nvgRestore(vg);
}

void Root::drawWipe(NVGcontext* vg, float x, float y, float width, float height) {
    // Covers the screen at once and uncovers it from left to right: black, then a white and a red edge.
    const float t = (now() - wipeAt_) / 0.42f;
    if (t < 0 || t >= 1) return;
    const float at = x - 260 + (width + 560) * easeOut(t * 0.9f) / easeOut(0.9f);
    const float lean = height * 0.32f, far = x + width + 400;
    quad(vg, at + lean, y, far, y, far, y + height, at, y + height, red());
    quad(vg, at + lean + 70, y, far, y, far, y + height, at + 120, y + height, white());
    quad(vg, at + lean + 110, y, far, y, far, y + height, at + 138, y + height, black());
}

// ================================================================== letters

float cutouts(NVGcontext* vg, float x, float y, float size, const std::string& word, unsigned seed, float t) {
    unsigned s = seed * 7919u + 13;
    auto next = [&s] {
        s = s * 1664525u + 1013904223u;
        return float((s >> 8) & 0xFFFF) / 65535.0f;
    };
    float at = x;
    int i = 0;
    for (char c : word) {
        if (c == ' ') {
            at += size * 0.3f;
            continue;
        }
        const std::string ch(1, c);
        const int kind = i % 3;  // white on black, black on white, white on black with a white edge
        const float big = size * (0.9f + 0.24f * next());
        const float w = textWidth(vg, fontTitle(), big, ch) + big * 0.24f, h = big * 0.98f;
        const float in = easeOut((t - i * 0.028f) / 0.24f);
        const float angle = (next() - 0.5f) * 0.26f + (1 - in) * 0.9f;
        const float rise = (next() - 0.5f) * size * 0.14f;
        nvgSave(vg);
        nvgGlobalAlpha(vg, in);
        nvgTranslate(vg, at + w / 2, y - h * 0.36f + rise - (1 - in) * 60);
        nvgRotate(vg, angle);
        const float cut = (next() - 0.5f) * size * 0.12f;  // no two edges the same
        quad(vg, -w / 2 + 4, -h / 2 + 5, w / 2 + 4, -h / 2 + 5 + cut, w / 2 + 4, h / 2 + 5, -w / 2 + 4, h / 2 + 5 - cut, shade(0.45f));
        if (kind == 2) quad(vg, -w / 2 - 3, -h / 2 - 3, w / 2 + 3, -h / 2 - 3 + cut, w / 2 + 3, h / 2 + 3, -w / 2 - 3, h / 2 + 3 - cut, white());
        quad(vg, -w / 2, -h / 2, w / 2, -h / 2 + cut, w / 2, h / 2, -w / 2, h / 2 - cut, kind == 1 ? white() : black());
        nvgFontFaceId(vg, fontTitle());
        nvgFontSize(vg, big);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        nvgFillColor(vg, kind == 1 ? black() : white());
        nvgText(vg, 0, big * 0.04f, ch.c_str(), nullptr);
        nvgRestore(vg);
        at += w - size * 0.03f;
        ++i;
    }
    return at - x;
}

// ================================================================== the header

void Header::drawCutouts(NVGcontext* vg, float x, float y, float width) {
    const float t = now() - changedAt_;
    const float tw = cutouts(vg, x + 34, y + 72, 62, title_, unsigned(title_.size()) * 31u + 7, t);
    if (!subtitle_.empty()) {
        const float in = easeOut((t - 0.18f) / 0.25f);
        const float sw = textWidth(vg, fontLabel(), 19, subtitle_), sx = x + 34 + tw + 18 + (1 - in) * 60;
        nvgSave(vg);
        nvgGlobalAlpha(vg, in);
        slant(vg, sx + 3, y + 55, sw + 28, 26, 8, black());
        slant(vg, sx, y + 51, sw + 28, 26, 8, white());
        text(vg, fontLabel(), 19, sx + 14, y + 71, subtitle_, black(), Left, -0.18f);
        nvgRestore(vg);
    }

    // the pages, as tiles; the one shown is larger, white and named
    static const char* const icons[] = {ui::icon::browse, ui::icon::search, ui::icon::add, ui::icon::myMods, ui::icon::settings};
    const float grown = easeOut((now() - tabChangedAt_) / 0.25f);
    const float small = 46, gap = 8;
    float total = 0;
    std::vector<float> widths;
    for (size_t i = 0; i < tabs_.size(); ++i) {
        const float named = textWidth(vg, fontLabel(), 21, tabs_[i]) + 66;
        widths.push_back(int(i) == active_ ? small + (named - small) * grown : small);
        total += widths.back() + gap;
    }
    float tx = x + width - 60 - total;
    text(vg, fontBody(), 22, tx - 24, y + 49, buttonGlyph(brls::BUTTON_LT), withAlpha(white(), 0.75f), Center);
    tabSpans_.clear();
    for (size_t i = 0; i < tabs_.size(); ++i) {
        const bool on = int(i) == active_;
        const float w = widths[i];
        if (on) {
            slant(vg, tx + 4, y + 22, w, 46, 9, red());
            jagged(vg, tx + 2, y + 17, w - 4, 46, 3, boil(97u + unsigned(i)), white());
        } else {
            slant(vg, tx, y + 20, w, 42, 9, nvgRGB(0x26, 0x24, 0x2A));
        }
        text(vg, fontBody(), 24, tx + small / 2, y + 50, icons[i % 5], on ? red() : withAlpha(white(), 0.85f), Center);
        if (on && grown > 0.6f) text(vg, fontLabel(), 21, tx + 46, y + 48, tabs_[i], black(), Left, -0.18f);
        if (const int n = i < badges_.size() ? badges_[i] : 0; n > 0) {
            const std::string count = n > 99 ? "99+" : std::to_string(n);
            const float bw = textWidth(vg, fontLabel(), 15, count) + 13;
            slant(vg, tx + w - bw + 5, y + 10, bw, 18, 4, on ? black() : red());
            text(vg, fontLabel(), 15, tx + w - bw / 2 + 5, y + 24, count, white(), Center, -0.15f);
        }
        tabSpans_.push_back({tx - 3 - x, tx + w + 5 - x});
        tx += w + gap;
    }
    text(vg, fontBody(), 22, tx + 18, y + 49, buttonGlyph(brls::BUTTON_RT), withAlpha(white(), 0.75f), Center);

    auto tm = platform::localTime(int64_t(std::time(nullptr)));
    const std::string line = gameTag_ + "  ·  " + gameVersion_ + "  ·  " + kWeekdays[std::clamp(tm.tm_wday, 0, 6)] + " " +
                             std::to_string(tm.tm_mon + 1) + "/" + std::to_string(tm.tm_mday);
    text(vg, fontLabel(), 17, x + width - 30, y + 88, line, withAlpha(white(), 0.7f), Right, -0.18f);
}

// ================================================================== rows

float Card::pop() {
    if (!AppState::get().look().strikeRows || !isFocused()) return 0;
    return -16 * easeOut((now() - focusedAt_) / 0.14f);
}

void Card::drawStrike(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    if (!isFocused()) {
        slant(vg, x, y, width, height, skew, nvgRGB(0x1D, 0x1B, 0x20));
        slant(vg, x, y + height - 2, width - skew, 2, 0, nvgRGB(0x38, 0x34, 0x3C));
        brls::Box::draw(vg, x, y, width, height, style, ctx);
        return;
    }
    const float t = now() - focusedAt_;
    nvgSave(vg);
    nvgTranslate(vg, pop(), 0);
    // a red slash behind, a black shadow, the torn white slip, and a star at its corner
    const float grow = easeOut(t / 0.18f);
    slant(vg, x - 24, y + height - 12, (width + 44) * grow, 20, 10, red());
    jagged(vg, x + 5, y + 6, width, height, 4, boil(31), black());
    jagged(vg, x, y, width, height, 4, boil(7), white());
    burst(vg, x + 1, y + 3, 17, 7, 5, now() * 1.2f, black());
    burst(vg, x + 1, y + 3, 12, 5, 5, now() * 1.2f, red());
    drawInked(this, [&] { brls::Box::draw(vg, x, y, width, height, style, ctx); });
    nvgRestore(vg);
}

LeanBox::LeanBox() : brls::Box(brls::Axis::COLUMN) {}

void LeanBox::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    for (auto* child : getChildren()) {
        const float top = child->getY(), bottom = top + child->getHeight();
        if (bottom < 60 || top > brls::Application::ORIGINAL_WINDOW_HEIGHT) continue;
        nvgSave(vg);
        nvgTranslate(vg, -((top + bottom) / 2 - 380) * kLean, 0);
        child->frame(ctx);
        nvgRestore(vg);
    }
}

PageHolder::PageHolder() : brls::Box(brls::Axis::ROW) {}

void PageHolder::enter() { enteredAt_ = now(); }

void PageHolder::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    const float left = 1 - easeOut((now() - enteredAt_ - 0.05f) / 0.4f);
    if (!AppState::get().look().redStage || left <= 0) {
        brls::Box::draw(vg, x, y, width, height, style, ctx);
        return;
    }
    nvgSave(vg);
    nvgTranslate(vg, left * 110, 0);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
    nvgRestore(vg);
}

// ================================================================== the white sheet

void Panel::drawPaper(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    // Its right side follows the stage's edge.
    const float right = x + width - 6, slope = height * kLean;
    quad(vg, x + 28, y + 14, right + 4, y + 10, right - slope + 6, y + height + 6, x + 10, y + height + 2, black());
    quad(vg, x + 18, y + 6, right - 8, y, right - slope - 8, y + height - 4, x, y + height - 10, white());
    nvgSave(vg);
    nvgIntersectScissor(vg, x, y, width - slope - 20, height - 10);
    halftone(vg, x + width - slope - 220, y + height - 130, 200, 120, 13, withAlpha(black(), 0.10f), false);
    nvgRestore(vg);
    // red tape at the top left corner
    quad(vg, x + 6, y + 30, x + 104, y - 6, x + 112, y + 8, x + 12, y + 46, red());
    drawInked(this, [&] { brls::Box::draw(vg, x, y, width, height, style, ctx); });
}

// ================================================================== the card for installs and questions

void Phone::drawSlab(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    if (shownAt_ < 0) shownAt_ = now();
    const float t = now() - shownAt_, in = easeOut(t / 0.22f);
    nvgSave(vg);
    nvgTranslate(vg, (1 - in) * 60, 0);
    const float x1 = x + width, y1 = y + height;
    quad(vg, x + 20, y + 20, x1 + 6, y + 6, x1 - 2, y1 + 2, x + 4, y1 + 4, red());
    quad(vg, x + 8, y + 8, x1 - 4, y, x1 - 12, y1 - 8, x, y1 - 2, white());
    quad(vg, x + 15, y + 15, x1 - 11, y + 7, x1 - 18, y1 - 15, x + 7, y1 - 9, black());
    nvgSave(vg);
    nvgIntersectScissor(vg, x + 14, y + 14, width - 32, height - 30);
    // its title on a red wedge, dots behind the messages
    quad(vg, x, y, x1, y, x1, y + 34, x, y + 78, red());
    halftone(vg, x + width - 270, y + height - 170, 250, 150, 13, withAlpha(red(), 0.55f), false);
    nvgRestore(vg);
    cutouts(vg, x + 38, y + 60, 40, title_, unsigned(title_.size()) * 17u, t);
    nvgSave(vg);
    nvgIntersectScissor(vg, x + 12, y + 84, width - 26, height - 102);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
    nvgRestore(vg);
    nvgRestore(vg);
}

// ================================================================== Settings' index

IndexItem::IndexItem(const std::string& text, std::function<bool()> here)
    : brls::Box(brls::Axis::ROW), text_(text), here_(std::move(here)) {
    setHeight(46);
    setMarginBottom(6);
    setFocusable(true);
    setHideHighlight(true);
    setHideClickAnimation(true);
}

void IndexItem::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    const bool on = isFocused(), marked = !on && here();
    const float size = 23, w = std::min(width, textWidth(vg, fontLabel(), size, text_) + 40);
    if (on) {
        slant(vg, x + 5, y + 6, w + 8, height - 4, 9, black());
        jagged(vg, x, y + 1, w + 8, height - 6, 4, boil(19), white());
    } else if (marked) {
        slant(vg, x, y + 3, w, height - 8, 9, black());
    }
    text(vg, fontLabel(), size, x + 18, y + 31, text_, on ? black() : white(), Left, -0.18f);
}

IndexColumn::IndexColumn() : brls::Box(brls::Axis::COLUMN) {}

brls::View* IndexColumn::getDefaultFocus() {
    for (auto* c : getChildren())
        if (auto* item = dynamic_cast<IndexItem*>(c); item && item->here()) return item;
    return brls::Box::getDefaultFocus();
}

}  // namespace app::p5
