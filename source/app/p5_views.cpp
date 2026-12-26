#include "p5_views.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <set>

#include "app_state.hpp"
#include "platform.hpp"

namespace app::p5 {

namespace {

float easeOut(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

const char* kWeekdays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

// The part of the day, as a calendar page would say it.
const char* partOfDay(int hour) {
    if (hour < 5) return "LATE NIGHT";
    if (hour < 11) return "MORNING";
    if (hour < 15) return "DAYTIME";
    if (hour < 18) return "AFTER SCHOOL";
    if (hour < 23) return "EVENING";
    return "LATE NIGHT";
}

// Left to right in the bar; A ends up last, at the right, as on the Switch.
int hintOrder(int button) {
    switch (button) {
        case brls::BUTTON_START: return 0;
        case brls::BUTTON_BACK: return 1;
        case brls::BUTTON_LB: return 2;
        case brls::BUTTON_RB: return 3;
        case brls::BUTTON_LT: return 4;
        case brls::BUTTON_RT: return 5;
        case brls::BUTTON_Y: return 6;
        case brls::BUTTON_X: return 7;
        case brls::BUTTON_B: return 8;
        case brls::BUTTON_A: return 9;
        case brls::BUTTON_NAV_LEFT: return -2;  // ◀ ▶ (a value to change) go first
        case brls::BUTTON_NAV_RIGHT: return -1;
        default: return 10;
    }
}

void collectLabels(brls::View* v, std::vector<brls::Label*>& out) {
    if (auto* l = dynamic_cast<brls::Label*>(v)) out.push_back(l);
    if (auto* b = dynamic_cast<brls::Box*>(v))
        for (auto* c : b->getChildren()) collectLabels(c, out);
}

bool sameColor(NVGcolor a, NVGcolor b) {
    return std::abs(a.r - b.r) < 0.01f && std::abs(a.g - b.g) < 0.01f && std::abs(a.b - b.b) < 0.01f;
}

}  // namespace

// ================================================================== Root

Root::Root() : brls::Box(brls::Axis::COLUMN) {}

void Root::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    nvgBeginPath(vg);
    nvgRect(vg, x, y, width, height);
    nvgFillColor(vg, black());
    nvgFill(vg);
    int city = image(vg, "city.jpg");
    if (city > 0) {
        // Cover the screen, and drift a little so the night isn't still.
        float drift = std::sin(now() * 0.05f) * 8;
        nvgBeginPath(vg);
        nvgRect(vg, x, y, width, height);
        nvgFillPaint(vg, nvgImagePattern(vg, x - 12 + drift, y, width + 24, height, 0, city, 1));
        nvgFill(vg);
    }
    // Pages read on top of it.
    nvgBeginPath(vg);
    nvgRect(vg, x, y, width, height);
    nvgFillColor(vg, shade(0.28f));
    nvgFill(vg);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

// ================================================================== Header

Header::Header() : brls::Box(brls::Axis::ROW) {
    setHeight(122);
    addGestureRecognizer(new brls::TapGestureRecognizer([this](brls::TapGestureStatus status, brls::Sound* sound) {
        if (status.state != brls::GestureState::END || !onTab) return;
        float px = status.position.x - getX(), py = status.position.y - getY();
        if (py < 84) return;
        for (size_t i = 0; i < tabSpans_.size(); ++i)
            if (px >= tabSpans_[i].first && px <= tabSpans_[i].second) {
                *sound = brls::SOUND_CLICK;
                onTab(int(i));
                return;
            }
    }));
}

void Header::setPage(const std::string& title, const std::string& subtitle) {
    if (title != title_) changedAt_ = now();
    title_ = title;
    subtitle_ = subtitle;
}

void Header::setTabs(std::vector<std::string> names, int active, std::vector<int> badges) {
    if (active != active_) {
        previous_ = active_;
        tabChangedAt_ = now();
    }
    tabs_ = std::move(names);
    active_ = active;
    badges_ = std::move(badges);
}

void Header::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    const float t = easeOut((now() - changedAt_) / 0.32f);

    // ---- the page's name: a red slash, a black jagged card, and the name sliding in
    float titleSize = 62;
    float tw = textWidth(vg, fontTitle(), titleSize, title_);
    float slide = (1 - t) * -70;
    nvgSave(vg);
    nvgGlobalAlpha(vg, std::max(0.0f, t));
    slant(vg, x - 20 + slide * 0.6f, y + 14, tw + 112, 62, 22, red());
    jagged(vg, x + 16 + slide, y + 8, tw + 54, 62, 5, unsigned(title_.size()) * 31u + 7, black());
    text(vg, fontTitle(), titleSize, x + 40 + slide, y + 64, title_, white(), Left, -0.2f);
    // the subtitle on a white slip after it
    if (!subtitle_.empty()) {
        float sw = textWidth(vg, fontLabel(), 20, subtitle_);
        float sx = x + 40 + tw + 46 + slide * 0.4f;
        slant(vg, sx, y + 44, sw + 30, 28, 9, white());
        text(vg, fontLabel(), 20, sx + 15, y + 65, subtitle_, black(), Left, -0.18f);
    }
    nvgRestore(vg);

    // ---- the date, like a calendar page: day/month big, the weekday on a black slip, the part of the day
    auto tm = platform::localTime(int64_t(std::time(nullptr)));
    std::string date = std::to_string(tm.tm_mon + 1) + "/" + std::to_string(tm.tm_mday);
    std::string weekday = kWeekdays[std::clamp(tm.tm_wday, 0, 6)];
    bool weekend = tm.tm_wday == 0 || tm.tm_wday == 6;
    float dateSize = 66;
    float dw = textWidth(vg, fontTitle(), dateSize, date);
    float right = x + width - 26;
    float wx = right - 82;
    float dx = wx - 10 - dw;
    text(vg, fontTitle(), dateSize, dx, y + 66, date, white(), Left, -0.2f, black(), 4);
    slant(vg, wx, y + 22, 82, 38, 10, black());
    text(vg, fontLabel(), 30, wx + 42, y + 52, weekday, weekend ? red() : white(), Center, -0.2f);
    std::string part = partOfDay(tm.tm_hour);
    float pw = textWidth(vg, fontLabel(), 18, part);
    slant(vg, right - pw - 28, y + 64, pw + 28, 22, 7, red());
    text(vg, fontLabel(), 18, right - 14, y + 81, part, white(), Right, -0.18f);

    switch (AppState::get().look().header) {
        case mm::HeaderStyle::Slips: drawSlipTabs(vg, x, y, width); break;
        case mm::HeaderStyle::Classic: drawClassicTabs(vg, x, y, width); break;
    }
}

void Header::drawSlipTabs(NVGcontext* vg, float x, float y, float width) {
    // ---- the pages, as slips on a black band: the one shown is a white card on a red burst
    float by = y + 86;
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, by + 8);
    nvgLineTo(vg, x + width, by);
    nvgLineTo(vg, x + width, by + 36);
    nvgLineTo(vg, x, by + 36);
    nvgClosePath(vg);
    nvgFillColor(vg, shade(0.88f));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, by + 8);
    nvgLineTo(vg, x + width, by);
    nvgStrokeColor(vg, red());
    nvgStrokeWidth(vg, 2);
    nvgStroke(vg);

    // the shoulder buttons that move between them, on little keys
    auto key = [&](float kx, brls::ControllerButton b) {
        slant(vg, kx, by + 9, 34, 22, 5, withAlpha(white(), 0.14f));
        text(vg, fontBody(), 20, kx + 17, by + 27, buttonGlyph(b), withAlpha(white(), 0.8f), Center);
    };
    float tx = x + 22;
    key(tx, brls::BUTTON_LT);
    tx += 50;
    const float tt = easeOut((now() - tabChangedAt_) / 0.22f);
    tabSpans_.clear();
    for (size_t i = 0; i < tabs_.size(); ++i) {
        const bool on = int(i) == active_;
        const float size = on ? 22 : 19;
        const float w = textWidth(vg, fontLabel(), size, tabs_[i]);
        const int badge = i < badges_.size() ? badges_[i] : 0;
        const std::string count = badge > 99 ? "99+" : std::to_string(badge);
        const float bw = badge > 0 ? textWidth(vg, fontLabel(), 15, count) + 14 : 0;
        const float slipW = w + 30 + (badge > 0 ? bw + 6 : 0);
        if (on) {
            // pops up a little as it's picked
            const float lift = (1 - tt) * 6;
            jagged(vg, tx - 8, by - 1 + lift, slipW + 16, 36, 3, 97u + unsigned(i), red());
            slant(vg, tx + 4, by + 8 + lift, slipW, 26, 9, black());
            slant(vg, tx, by + 4 + lift, slipW, 26, 9, white());
            text(vg, fontLabel(), size, tx + 15, by + 25 + lift, tabs_[i], black(), Left, -0.2f);
            if (badge > 0) {
                float cx = tx + 15 + w + 8;
                slant(vg, cx, by + 9 + lift, bw, 17, 4, red());
                text(vg, fontLabel(), 15, cx + bw / 2, by + 23 + lift, count, white(), Center, -0.15f);
            }
        } else {
            slant(vg, tx, by + 7, slipW, 24, 8, withAlpha(white(), 0.07f));
            text(vg, fontLabel(), size, tx + 15, by + 26, tabs_[i], withAlpha(white(), 0.78f), Left, -0.2f);
            if (badge > 0) {
                float cx = tx + 15 + w + 8;
                slant(vg, cx, by + 11, bw, 16, 4, withAlpha(red(), 0.85f));
                text(vg, fontLabel(), 14, cx + bw / 2, by + 24, count, white(), Center, -0.15f);
            }
        }
        tabSpans_.push_back({tx - 6 - x, tx + slipW + 6 - x});
        tx += slipW + 12;
    }
    key(tx + 2, brls::BUTTON_RT);

    // the game and its version, on a white slip at the right
    if (!gameTag_.empty()) {
        const float vw = gameVersion_.empty() ? 0 : textWidth(vg, fontLabel(), 17, gameVersion_) + 16;
        const float gw = textWidth(vg, fontLabel(), 19, gameTag_) + 24;
        float gx = x + width - 24 - vw - gw;
        slant(vg, gx, by + 8, gw, 24, 8, white());
        text(vg, fontLabel(), 19, gx + gw / 2, by + 26, gameTag_, black(), Center, -0.2f);
        if (vw > 0) text(vg, fontLabel(), 17, gx + gw + 10, by + 26, gameVersion_, withAlpha(white(), 0.72f), Left, -0.18f);
    }
}

void Header::drawClassicTabs(NVGcontext* vg, float x, float y, float width) {
    // ---- the tabs, on a black band
    float by = y + 88;
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, by + 6);
    nvgLineTo(vg, x + width, by);
    nvgLineTo(vg, x + width, by + 34);
    nvgLineTo(vg, x, by + 34);
    nvgClosePath(vg);
    nvgFillColor(vg, shade(0.86f));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, by + 6);
    nvgLineTo(vg, x + width, by);
    nvgStrokeColor(vg, red());
    nvgStrokeWidth(vg, 2);
    nvgStroke(vg);

    float tx = x + 26;
    text(vg, fontBody(), 22, tx, by + 26, buttonGlyph(brls::BUTTON_LT), grey());
    tx += 40;
    tabSpans_.clear();
    for (size_t i = 0; i < tabs_.size(); ++i) {
        bool on = int(i) == active_;
        float size = on ? 23 : 20;
        float w = textWidth(vg, fontLabel(), size, tabs_[i]);
        if (on) {
            jagged(vg, tx - 10, by + 4, w + 20, 26, 3, 97u + unsigned(i), red());
            text(vg, fontLabel(), size, tx, by + 26, tabs_[i], white(), Left, -0.2f);
        } else {
            text(vg, fontLabel(), size, tx, by + 26, tabs_[i], withAlpha(white(), 0.72f), Left, -0.2f);
        }
        tabSpans_.push_back({tx - 12 - x, tx + w + 12 - x});
        tx += w + 34;
    }
    text(vg, fontBody(), 22, tx - 8, by + 26, buttonGlyph(brls::BUTTON_RT), grey());
    if (!gameTag_.empty())
        text(vg, fontLabel(), 18, x + width - 26, by + 25, gameTag_ + "  ·  " + gameVersion_, withAlpha(white(), 0.8f), Right, -0.18f);
}

// ================================================================== HintBar

HintBar::HintBar() : brls::Box(brls::Axis::ROW) {
    setHeight(50);
    addGestureRecognizer(new brls::TapGestureRecognizer([this](brls::TapGestureStatus status, brls::Sound* sound) {
        if (status.state != brls::GestureState::END) return;
        float px = status.position.x - getX();
        for (const auto& s : spots_)
            if (px >= s.x0 && px <= s.x1 && s.action->isAvailable()) {
                *sound = s.action->getSound();
                s.action->getActionListener()(s.owner);
                return;
            }
    }));
}

void HintBar::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, y + 10);
    nvgLineTo(vg, x + width, y);
    nvgLineTo(vg, x + width, y + height);
    nvgLineTo(vg, x, y + height);
    nvgClosePath(vg);
    nvgFillColor(vg, shade(0.9f));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgMoveTo(vg, x, y + 10);
    nvgLineTo(vg, x + width, y);
    nvgStrokeColor(vg, red());
    nvgStrokeWidth(vg, 2);
    nvgStroke(vg);

    if (status) text(vg, fontLabel(), 18, x + 26, y + 36, status(), grey(), Left, -0.18f);

    // What the selected view and the views around it answer to.
    struct Hint {
        std::shared_ptr<brls::Action> action;
        brls::View* owner;
    };
    std::vector<Hint> hints;
    std::set<int> seen;
    for (auto* v = brls::Application::getCurrentFocus(); v; v = v->getParent())
        for (const auto& a : v->getActions()) {
            if (a->getType() != brls::ACTION_GAMEPAD || a->isHidden() || a->getHintText().empty()) continue;
            if (!seen.insert(a->getButton()).second) continue;
            hints.push_back({a, v});
        }
    std::stable_sort(hints.begin(), hints.end(),
                     [](const Hint& a, const Hint& b) { return hintOrder(a.action->getButton()) < hintOrder(b.action->getButton()); });

    spots_.clear();
    float at = x + width - 28;
    for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
        const auto& h = *it;
        auto label = h.action->getHintText();
        auto glyph = buttonGlyph(static_cast<brls::ControllerButton>(h.action->getButton()));
        bool on = h.action->isAvailable();
        float lw = textWidth(vg, fontLabel(), 21, label);
        float gw = textWidth(vg, fontBody(), 24, glyph);
        float x1 = at, x0 = at - lw - gw - 8;
        NVGcolor c = on ? white() : withAlpha(white(), 0.35f);
        text(vg, fontLabel(), 21, x1, y + 37, label, c, Right, -0.18f);
        text(vg, fontBody(), 24, x0, y + 38, glyph, on ? (h.action->getButton() == brls::BUTTON_A ? red() : white()) : c);
        spots_.push_back({x0 - x - 6, x1 - x + 6, h.action, h.owner});
        at = x0 - 26;
    }
}

// ================================================================== Toasts

namespace {
Toasts* g_toasts = nullptr;
constexpr float kToastLife = 4.4f;
constexpr float kToastWidth = 440;
}  // namespace

Toasts::Toasts() : brls::Box(brls::Axis::COLUMN) {
    g_toasts = this;
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionTop(0);
    setPositionRight(0);
    setWidth(kToastWidth + 40);
    setHeight(1);
}

Toasts::~Toasts() {
    if (g_toasts == this) g_toasts = nullptr;
}

Toasts* Toasts::current() { return g_toasts; }

void Toasts::push(const std::string& text) {
    toasts_.push_back({text, now()});
    if (toasts_.size() > 3) toasts_.erase(toasts_.begin());
}

void Toasts::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    float t = now();
    toasts_.erase(std::remove_if(toasts_.begin(), toasts_.end(), [t](const Toast& m) { return t - m.start > kToastLife; }),
                  toasts_.end());
    float top = y + 128;
    for (const auto& m : toasts_) {
        float age = t - m.start;
        float in = easeOut(age / 0.25f), out = easeOut((kToastLife - age) / 0.3f);
        float slide = (1 - std::min(in, out)) * (kToastWidth + 60);
        float left = x + width - kToastWidth - 18 + slide;

        // the text, wrapped, sets the card's height
        nvgFontFaceId(vg, fontBody());
        nvgFontSize(vg, 17);
        nvgTextLineHeight(vg, 1.15f);
        float bounds[4];
        float textW = kToastWidth - 120;
        nvgTextBoxBounds(vg, 0, 0, textW, m.text.c_str(), nullptr, bounds);
        float h = std::max(84.0f, bounds[3] - bounds[1] + 62);

        nvgSave(vg);
        nvgGlobalAlpha(vg, std::min(in, out));
        // a red phone banner with a white rim
        nvgBeginPath(vg);
        nvgRoundedRect(vg, left - 3, top - 3, kToastWidth + 6, h + 6, 16);
        nvgFillColor(vg, black());
        nvgFill(vg);
        nvgBeginPath(vg);
        nvgRoundedRect(vg, left, top, kToastWidth, h, 14);
        nvgFillColor(vg, white());
        nvgFill(vg);
        nvgBeginPath(vg);
        nvgRoundedRect(vg, left + 5, top + 5, kToastWidth - 10, h - 10, 10);
        nvgFillColor(vg, red());
        nvgFill(vg);
        halftone(vg, left + 5, top + 5, 120, h - 10, 9, withAlpha(redDeep(), 0.9f));
        // the app's picture in a tilted white frame
        float ax = left + 18, ay = top + h / 2 - 26;
        nvgSave(vg);
        nvgTranslate(vg, ax + 26, ay + 26);
        nvgRotate(vg, -0.08f);
        slant(vg, -30, -30, 60, 60, 0, white());
        int icon = image(vg, "icon.jpg");
        nvgBeginPath(vg);
        nvgRect(vg, -26, -26, 52, 52);
        if (icon > 0) nvgFillPaint(vg, nvgImagePattern(vg, -26, -26, 52, 52, 0, icon, 1));
        else nvgFillColor(vg, black());
        nvgFill(vg);
        nvgRestore(vg);
        // the message in a black bubble
        float bx = left + 92, by = top + 12, bw = kToastWidth - 106, bh = h - 24;
        bubble(vg, bx, by, bw, bh, ax + 58, top + h / 2, black(), white(), 0);
        text(vg, fontLabel(), 15, bx + 14, by + 19, "COMPENDIUM", red(), Left, -0.18f);
        nvgFontFaceId(vg, fontBody());
        nvgFontSize(vg, 17);
        nvgTextLineHeight(vg, 1.15f);
        nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
        nvgFillColor(vg, white());
        nvgTextBox(vg, bx + 14, by + 26, textW, m.text.c_str(), nullptr);
        nvgRestore(vg);
        top += h + 12;
    }
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

void notify(const std::string& text) {
    if (auto* t = Toasts::current()) t->push(text);
    else brls::Application::notify(text);
}

// ================================================================== NowPlaying

namespace {
constexpr float kSongShown = 5.5f;

// `s` cut to fit `maxWidth`, with "…" when it's cut.
std::string fit(NVGcontext* vg, int font, float size, const std::string& s, float maxWidth) {
    if (textWidth(vg, font, size, s) <= maxWidth) return s;
    std::string cut = s;
    while (!cut.empty() && textWidth(vg, font, size, cut + "…") > maxWidth) {
        cut.pop_back();
        while (!cut.empty() && (static_cast<unsigned char>(cut.back()) & 0xC0) == 0x80) cut.pop_back();  // whole letters
    }
    return cut + "…";
}
}  // namespace

NowPlaying::NowPlaying() : brls::Box(brls::Axis::ROW) {
    // A dot in the corner, so it never takes taps meant for the page; it draws past its edges.
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionTop(0);
    setPositionLeft(0);
    setWidth(1);
    setHeight(1);
}

void NowPlaying::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    const float t = now();
    if (song) {
        auto s = song();
        if (s.playing && s.serial != shown_) {
            shown_ = s.serial;
            since_ = t;
            title_ = s.title;
            artist_ = s.artist;
        }
        if (!s.playing && t - since_ < kSongShown - 0.4f) since_ = t - kSongShown + 0.4f;  // stopped: slide out now
    }
    const float age = t - since_;
    if (age < 0 || age > kSongShown) return;
    const float in = easeOut(age / 0.35f), out = easeOut((kSongShown - age) / 0.4f);
    const float shown = std::min(in, out);

    auto* parent = getParent();
    const float screenH = parent ? parent->getHeight() : brls::Application::ORIGINAL_WINDOW_HEIGHT;
    const float h = 70;
    const float top = (parent ? parent->getY() : 0) + screenH - 50 - 16 - h;

    nvgFontFaceId(vg, fontTitle());
    const float titleSize = 30;
    std::string title = fit(vg, fontTitle(), titleSize, mm::toUpper(title_), 470);
    std::string label = artist_.empty() ? "NOW PLAYING" : "NOW PLAYING  ·  " + mm::toUpper(artist_);
    label = fit(vg, fontLabel(), 16, label, 470);
    const float w = std::max(textWidth(vg, fontTitle(), titleSize, title), textWidth(vg, fontLabel(), 16, label)) + 126;
    const float left = x - (w + 40) * (1 - shown);

    nvgSave(vg);
    nvgGlobalAlpha(vg, std::max(0.0f, shown));
    // a red slash behind, a black band, a thin white edge
    slant(vg, left - 20 + 10, top + 8, w + 24, h, 18, red());
    slant(vg, left - 20, top, w + 20, h, 18, black());
    nvgBeginPath(vg);
    nvgMoveTo(vg, left - 20 + 18, top);
    nvgLineTo(vg, left + w, top);
    nvgStrokeColor(vg, withAlpha(white(), 0.9f));
    nvgStrokeWidth(vg, 2);
    nvgStroke(vg);

    // a record, turning
    const float cx = left + 44, cy = top + h / 2, r = 27;
    const float turn = t * 3.2f;
    nvgBeginPath(vg);
    nvgCircle(vg, cx, cy, r);
    nvgFillColor(vg, nvgRGB(0x1C, 0x1C, 0x20));
    nvgFill(vg);
    for (float g = 12; g < r; g += 4) {
        nvgBeginPath(vg);
        nvgCircle(vg, cx, cy, g);
        nvgStrokeColor(vg, withAlpha(white(), 0.10f));
        nvgStrokeWidth(vg, 1);
        nvgStroke(vg);
    }
    nvgBeginPath(vg);  // light on the grooves, going round
    nvgArc(vg, cx, cy, r - 3, turn, turn + 0.9f, NVG_CW);
    nvgStrokeColor(vg, withAlpha(white(), 0.45f));
    nvgStrokeWidth(vg, 3);
    nvgStroke(vg);
    nvgBeginPath(vg);
    nvgCircle(vg, cx, cy, 10);
    nvgFillColor(vg, red());
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgMoveTo(vg, cx + std::cos(turn) * 3, cy + std::sin(turn) * 3);
    nvgLineTo(vg, cx + std::cos(turn) * 9, cy + std::sin(turn) * 9);
    nvgStrokeColor(vg, white());
    nvgStrokeWidth(vg, 2);
    nvgStroke(vg);
    nvgBeginPath(vg);
    nvgCircle(vg, cx, cy, 2.5f);
    nvgFillColor(vg, black());
    nvgFill(vg);

    text(vg, fontLabel(), 16, left + 86, top + 25, label, red(), Left, -0.18f);
    text(vg, fontTitle(), titleSize, left + 84, top + 57, title, white(), Left, -0.2f);
    nvgRestore(vg);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

// ================================================================== Card

Card::Card() : brls::Box(brls::Axis::ROW) {
    setAlignItems(brls::AlignItems::CENTER);
    setFocusable(true);
    setHideHighlight(true);
    setHideClickAnimation(true);
}

void Card::recolor(bool focused) {
    if (focused) {
        std::vector<brls::Label*> labels;
        collectLabels(this, labels);
        swapped_.clear();
        for (auto* l : labels) {
            auto c = l->getTextColor();
            // grey and red text don't read on red: show them white while selected
            const bool reddish = c.r > 0.85f && c.g < 0.4f && c.b < 0.4f;  // red icons and accents vanish on red
            if (sameColor(c, grey()) || reddish || (c.r < 0.8f && c.r > 0.4f && std::abs(c.r - c.g) < 0.1f)) {
                swapped_.push_back({l, c});
                l->setTextColor(white());
            }
        }
    } else {
        for (auto& [l, c] : swapped_) l->setTextColor(c);
        swapped_.clear();
    }
}

void Card::onFocusGained() {
    brls::Box::onFocusGained();
    recolor(true);
}

void Card::onFocusLost() {
    brls::Box::onFocusLost();
    recolor(false);
}

void Card::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    if (isFocused()) {
        slant(vg, x + 7, y + 6, width, height, skew, black());
        slant(vg, x - 3, y - 3, width + 6, height + 6, skew, white());
        slant(vg, x, y, width, height, skew, red());
        // a pointer at the left, as in a menu
        nvgBeginPath(vg);
        nvgMoveTo(vg, x - 14, y + height / 2 - 11);
        nvgLineTo(vg, x + 6, y + height / 2);
        nvgLineTo(vg, x - 14, y + height / 2 + 11);
        nvgClosePath(vg);
        nvgFillColor(vg, white());
        nvgFill(vg);
    } else {
        slant(vg, x, y, width, height, skew, shade(0.78f));
        if (AppState::get().look().redEdges) {  // on the left, slanted as the card
            nvgBeginPath(vg);
            nvgMoveTo(vg, x + skew, y);
            nvgLineTo(vg, x + skew + 4, y);
            nvgLineTo(vg, x + 4, y + height);
            nvgLineTo(vg, x, y + height);
            nvgClosePath(vg);
            nvgFillColor(vg, withAlpha(red(), 0.8f));
            nvgFill(vg);
        }
    }
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

// ================================================================== Panel, Chip, Framed, Heading

Panel::Panel() : brls::Box(brls::Axis::COLUMN) {}

void Panel::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    nvgBeginPath(vg);
    nvgMoveTo(vg, x + 14, y);
    nvgLineTo(vg, x + width, y);
    nvgLineTo(vg, x + width, y + height);
    nvgLineTo(vg, x, y + height);
    nvgClosePath(vg);
    nvgFillColor(vg, shade(0.8f));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgMoveTo(vg, x + 14, y);
    nvgLineTo(vg, x, y + height);
    nvgStrokeColor(vg, withAlpha(white(), 0.85f));
    nvgStrokeWidth(vg, 3);
    nvgStroke(vg);
    // a red corner, top left
    nvgBeginPath(vg);
    nvgMoveTo(vg, x + 14, y);
    nvgLineTo(vg, x + 130, y);
    nvgLineTo(vg, x + 9, y + 34);
    nvgClosePath(vg);
    nvgFillColor(vg, red());
    nvgFill(vg);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

Tag::Tag(const std::string& text, NVGcolor fill, NVGcolor ink, float size) : brls::Box(brls::Axis::ROW), fill_(fill) {
    setAlignItems(brls::AlignItems::CENTER);
    setHeight(size + 9);
    setPadding(0, 14, 0, 14);
    setMarginRight(8);
    label_ = new Text(fontLabel(), size, ink);
    label_->setText(text);
    addView(label_);
}

void Tag::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    slant(vg, x, y, width, height, 7, fill_);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

Note::Note(const std::string& icon, const std::string& text, NVGcolor color) : brls::Box(brls::Axis::ROW), color_(color) {
    setAlignItems(brls::AlignItems::FLEX_START);
    setPadding(10, 14, 11, 20);
    setMarginBottom(8);
    auto* i = new brls::Label();
    i->setFontSize(17);
    i->setTextColor(color);
    i->setText(icon);
    i->setWidth(26);
    i->setMarginTop(1);
    addView(i);
    auto* l = new brls::Label();
    l->setFontSize(17);
    l->setTextColor(paper());
    l->setText(text);
    l->setSingleLine(false);
    l->setGrow(1);
    l->setShrink(1);
    addView(l);
}

void Note::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    slant(vg, x, y, width, height, 6, shade(0.62f));
    slant(vg, x, y, 6, height, 6, color_);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

Chip::Chip(const std::string& text) : brls::Box(brls::Axis::ROW) {
    setJustifyContent(brls::JustifyContent::CENTER);
    setAlignItems(brls::AlignItems::CENTER);
    setHeight(34);
    setPadding(0, 18, 0, 18);
    label_ = new Text(fontLabel(), 20, grey());
    label_->setText(text);
    addView(label_);
}

void Chip::setOn(bool on) {
    on_ = on;
    label_->setTextColor(on ? white() : grey());
}

void Chip::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    if (on_) {
        slant(vg, x + 4, y + 4, width, height, 10, black());
        slant(vg, x, y, width, height, 10, red());
    } else {
        slant(vg, x, y, width, height, 10, shade(0.6f));
    }
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

Framed::Framed(brls::View* content) : brls::Box(brls::Axis::COLUMN) {
    setPadding(6, 6, 6, 6);
    addView(content);
}

void Framed::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    nvgSave(vg);
    nvgTranslate(vg, x + width / 2, y + height / 2);
    nvgRotate(vg, -0.012f);
    slant(vg, -width / 2 + 10, -height / 2 + 10, width, height, 0, black());
    slant(vg, -width / 2, -height / 2, width, height, 0, white());
    nvgRestore(vg);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

Heading::Heading(const std::string& text) : brls::Box(brls::Axis::ROW), text_(text) {
    setHeight(40);
    setMarginTop(14);
    setMarginBottom(10);
}

void Heading::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    float w = textWidth(vg, fontLabel(), 24, text_) + 44;
    slant(vg, x + 6, y + 6, w, 32, 12, red());
    slant(vg, x, y + 2, w, 32, 12, black());
    text(vg, fontLabel(), 24, x + 22, y + 28, text_, white(), Left, -0.2f);
    // a rule across the rest of the row, fading out
    if (AppState::get().look().headingRules && width > w + 40) {
        nvgBeginPath(vg);
        nvgRect(vg, x + w + 18, y + 18, width - w - 18, 2);
        nvgFillPaint(vg, nvgLinearGradient(vg, x + w + 18, 0, x + width, 0, withAlpha(red(), 0.75f), withAlpha(red(), 0)));
        nvgFill(vg);
    }
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

// ================================================================== DetailCell, BoolCell

DetailCell::DetailCell() {
    setPadding(12, 24, 12, 26);
    setMarginBottom(8);
    setMarginLeft(14);
    title_ = new Text(fontUi(), 22, white());
    title_->setGrow(1);
    title_->setShrink(1);
    detail_ = new Text(fontLabel(), 20, grey());
    detail_->setMarginLeft(16);
    addView(title_);
    addView(detail_);
}

BoolCell::BoolCell() {
    registerClickAction([this](brls::View*) {
        setOn(!on_);
        if (changed_) changed_(on_);
        return true;
    });
}

void BoolCell::init(const std::string& title, bool on, std::function<void(bool)> changed) {
    setText(title);
    changed_ = std::move(changed);
    setOn(on, false);
}

void BoolCell::setOn(bool on, bool) {
    on_ = on;
    setDetailText(on ? "ON" : "OFF");
    setDetailTextColor(on ? nvgRGB(0xFF, 0x5A, 0x64) : grey());
    updateActionHint(brls::BUTTON_A, on ? "Turn off" : "Turn on");
}

// ================================================================== Phone

Phone::Phone(const std::string& title) : brls::Box(brls::Axis::COLUMN), title_(title) {
    setPadding(86, 34, 34, 34);
}

void Phone::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    // the body: black edge, white rim, red shell
    nvgBeginPath(vg);
    nvgRoundedRect(vg, x + 2, y + 2, width - 4, height - 4, 38);
    nvgFillColor(vg, black());
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, x + 7, y + 7, width - 14, height - 14, 33);
    nvgFillColor(vg, white());
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, x + 13, y + 13, width - 26, height - 26, 28);
    nvgFillColor(vg, red());
    nvgFill(vg);
    // the screen, a shade deeper, with dots fading in from the corner
    float sx = x + 22, sy = y + 22, sw = width - 44, sh = height - 44;
    nvgBeginPath(vg);
    nvgRoundedRect(vg, sx, sy, sw, sh, 20);
    nvgFillPaint(vg, nvgLinearGradient(vg, sx, sy, sx, sy + sh, nvgRGB(0xD0, 0x0E, 0x1C), nvgRGB(0xB4, 0x0A, 0x18)));
    nvgFill(vg);
    nvgSave(vg);
    nvgIntersectScissor(vg, sx, sy, sw, sh);
    halftone(vg, sx, sy + sh * 0.55f, sw * 0.6f, sh * 0.45f, 12, withAlpha(redDeep(), 0.55f));
    // the title, cut out letter by letter, and a black line under it
    ransom(vg, sx + 18, sy + 44, 34, title_, unsigned(title_.size()) * 17u);
    nvgBeginPath(vg);
    nvgMoveTo(vg, sx, sy + 62);
    nvgLineTo(vg, sx + sw, sy + 56);
    nvgStrokeColor(vg, black());
    nvgStrokeWidth(vg, 4);
    nvgStroke(vg);
    nvgRestore(vg);
    nvgSave(vg);
    nvgIntersectScissor(vg, sx, sy + 64, sw, sh - 64);
    brls::Box::draw(vg, x, y, width, height, style, ctx);
    nvgRestore(vg);
}

// ================================================================== Bubble

Bubble::Bubble(Speaker who, const std::string& name, const std::string& text) : brls::Box(brls::Axis::ROW), who_(who) {
    setAlignItems(brls::AlignItems::FLEX_START);
    setMarginBottom(14);
    if (who != Speaker::You) {
        avatar_ = new brls::Image();
        avatar_->setDimensions(54, 54);
        avatar_->setScalingType(brls::ImageScalingType::FILL);
        avatar_->setMarginTop(4);
        if (who == Speaker::App) avatar_->setImageFromFile(platform::resourcePath("img/icon.jpg").string());
        addView(avatar_);
    } else {
        setJustifyContent(brls::JustifyContent::FLEX_END);
    }
    body_ = new brls::Box(brls::Axis::COLUMN);
    body_->setShrink(1);
    body_->setPadding(10, 18, 12, 20);
    body_->setMarginLeft(who == Speaker::You ? 60 : 20);
    if (!name.empty() && who != Speaker::You) {
        auto* n = new Text(fontLabel(), 16, who == Speaker::App ? red() : grey());
        n->setText(name);
        n->setMarginBottom(3);
        body_->addView(n);
    }
    text_ = new Text(fontBody(), 18, who == Speaker::You ? black() : white(), false);
    text_->setText(text);
    body_->addView(text_);
    addView(body_);
}

void Bubble::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    float bx = body_->getX(), by = body_->getY(), bw = body_->getWidth(), bh = body_->getHeight();
    if (progress_ >= 0) bh += 16;
    if (who_ == Speaker::You) {
        bubble(vg, bx, by, bw, bh, bx + bw + 14, by + bh / 2, white(), black(), 2);
    } else {
        float ax = avatar_->getX(), ay = avatar_->getY();
        // the picture in a tilted white frame with a black edge
        nvgSave(vg);
        nvgTranslate(vg, ax + 27, ay + 27);
        nvgRotate(vg, -0.07f);
        slant(vg, -33, -33, 66, 66, 0, black());
        slant(vg, -31, -31, 62, 62, 0, white());
        nvgRestore(vg);
        bubble(vg, bx, by, bw, bh, ax + 58, ay + 24, black(), white(), 2);
    }
    if (progress_ >= 0) {
        float px = bx + 20, py = by + bh - 18, pw = bw - 40;
        slant(vg, px, py, pw, 8, 4, withAlpha(white(), 0.2f));
        slant(vg, px, py, std::max(8.0f, pw * std::clamp(progress_, 0.0f, 1.0f)), 8, 4, red());
    }
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

// ================================================================== Reply

Reply::Reply(const std::string& text, const std::string& note) : brls::Box(brls::Axis::COLUMN) {
    setFocusable(true);
    setHideHighlight(true);
    setHideClickAnimation(true);
    setMarginLeft(70);
    setMarginBottom(10);
    setPadding(10, 22, 10, 40);
    label_ = new Text(fontLabel(), 22, black(), false);
    label_->setText(text);
    addView(label_);
    if (!note.empty()) {
        note_ = new Text(fontBody(), 15, nvgRGB(0x55, 0x52, 0x58), false);
        note_->setText(note);
        note_->setMarginTop(2);
        addView(note_);
    }
}

void Reply::onFocusGained() {
    brls::Box::onFocusGained();
    label_->setTextColor(white());
    if (note_) {
        noteColor_ = note_->getTextColor();
        note_->setTextColor(paper());
    }
}

void Reply::onFocusLost() {
    brls::Box::onFocusLost();
    label_->setTextColor(black());
    if (note_) note_->setTextColor(noteColor_.a > 0 ? noteColor_ : nvgRGB(0x55, 0x52, 0x58));
}

void Reply::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) {
    bool on = isFocused();
    if (on) {
        slant(vg, x + 6, y + 5, width, height, 10, black());
        slant(vg, x - 3, y - 3, width + 6, height + 6, 10, white());
        slant(vg, x, y, width, height, 10, black());
        burst(vg, x + 18, y + height / 2, 13, 6, 6, now() * 1.5f, red());
    } else {
        slant(vg, x + 4, y + 4, width, height, 10, shade(0.5f));
        slant(vg, x, y, width, height, 10, white());
    }
    if (checked_ >= 0) {
        float cx = x + width - 30, cy = y + height / 2;
        nvgBeginPath(vg);
        nvgRect(vg, cx - 10, cy - 10, 20, 20);
        nvgStrokeColor(vg, on ? white() : black());
        nvgStrokeWidth(vg, 3);
        nvgStroke(vg);
        if (checked_ > 0) {
            nvgBeginPath(vg);
            nvgMoveTo(vg, cx - 8, cy);
            nvgLineTo(vg, cx - 2, cy + 7);
            nvgLineTo(vg, cx + 11, cy - 11);
            nvgStrokeColor(vg, red());
            nvgStrokeWidth(vg, 5);
            nvgStroke(vg);
        }
    }
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

// ================================================================== Dialog

namespace {

class DialogActivity : public brls::Activity {
public:
    explicit DialogActivity(brls::View* v) : brls::Activity(v) {}
    bool isTranslucent() override { return true; }
};

class DialogView : public brls::Box {
public:
    DialogView() : brls::Box(brls::Axis::COLUMN) {
        setDimensions(brls::Application::ORIGINAL_WINDOW_WIDTH, brls::Application::ORIGINAL_WINDOW_HEIGHT);
        setAlignItems(brls::AlignItems::CENTER);
        setJustifyContent(brls::JustifyContent::CENTER);
    }
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) override {
        nvgBeginPath(vg);
        nvgRect(vg, x, y, width, height);
        nvgFillColor(vg, shade(0.62f));
        nvgFill(vg);
        brls::Box::draw(vg, x, y, width, height, style, ctx);
    }
};

}  // namespace

Dialog::Dialog(const std::string& text, const std::string& title) : text_(text), title_(title) {}

void Dialog::addButton(const std::string& label, std::function<void()> action) {
    buttons_.push_back({label, std::move(action)});
}

void Dialog::open() {
    auto* root = new DialogView();
    auto* phone = new Phone(title_);
    phone->setWidth(660);
    // Taller for longer messages, as far as the screen allows (it scrolls past that).
    size_t lines = 1;
    for (char c : text_) lines += c == '\n';
    float guess = 300 + 26.0f * float(lines + text_.size() / 60) + 64.0f * float(buttons_.size());
    phone->setHeight(std::clamp(guess, 340.0f, 610.0f));
    auto* chat = new brls::Box(brls::Axis::COLUMN);
    chat->setPaddingRight(14);
    chat->addView(new Bubble(Speaker::App, "Compendium", text_));
    auto* scroll = new brls::ScrollingFrame();
    scroll->setContentView(chat);
    scroll->setGrow(1);
    scroll->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
    phone->addView(scroll);
    auto close = [] { brls::Application::popActivity(brls::TransitionAnimation::FADE); };
    if (buttons_.empty()) buttons_.push_back({"OK", [] {}});
    brls::View* first = nullptr;
    for (auto& [label, action] : buttons_) {
        auto* r = new Reply(label);
        r->setMarginLeft(150);
        auto run = action;
        r->registerClickAction([close, run](brls::View*) {
            close();
            // after the dialog is gone, so a new dialog or page can take focus
            brls::sync([run] { if (run) run(); });
            return true;
        });
        r->addGestureRecognizer(new brls::TapGestureRecognizer(r));
        chat->addView(r);
        if (!first) first = r;
    }
    bool cancelable = cancelable_;
    root->registerAction(cancelable ? "Close" : "", brls::BUTTON_B, [cancelable, close](brls::View*) {
        if (cancelable) close();
        return true;
    }, !cancelable);
    root->addView(phone);
    auto* hints = new HintBar();
    hints->setPositionType(brls::PositionType::ABSOLUTE);
    hints->setPositionBottom(0);
    hints->setPositionLeft(0);
    hints->setWidth(brls::Application::ORIGINAL_WINDOW_WIDTH);
    root->addView(hints);
    brls::Application::pushActivity(new DialogActivity(root), brls::TransitionAnimation::FADE);
    if (first) brls::Application::giveFocus(first);
}

}  // namespace app::p5
