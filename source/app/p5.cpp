#include "p5.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

#include "platform.hpp"

namespace app::p5 {

namespace {

int g_title = -1, g_label = -1, g_ui = -1;

int loadFont(const char* name, const char* file) {
    auto path = platform::resourcePath(std::string("fonts/") + file).string();
    if (!brls::Application::loadFontFromFile(name, path)) return -1;
    int id = brls::Application::getFont(name);
    auto* vg = brls::Application::getNVGContext();
    // Glyphs Barlow doesn't have (buttons, icons, other alphabets) come from the system's fonts.
    for (const auto& fallback : {brls::FONT_REGULAR, brls::FONT_SWITCH_ICONS, brls::FONT_MATERIAL_ICONS,
                                 brls::FONT_KOREAN_REGULAR, brls::FONT_CHINESE_SIMPLIFIED})
        if (int f = brls::Application::getFont(fallback); f >= 0) nvgAddFallbackFontId(vg, id, f);
    return id;
}

// A small, fast, repeatable random sequence for the shapes.
struct Rng {
    unsigned s;
    float next() {
        s = s * 1664525u + 1013904223u;
        return float((s >> 8) & 0xFFFF) / 65535.0f;
    }
};

}  // namespace

NVGcolor withAlpha(NVGcolor c, float a) {
    c.a = a;
    return c;
}

void loadFonts() {
    g_title = loadFont("p5-title", "BarlowCondensed-900-italic.ttf");
    g_label = loadFont("p5-label", "BarlowCondensed-800-italic.ttf");
    g_ui = loadFont("p5-ui", "BarlowCondensed-700-normal.ttf");
}

int fontBody() { return brls::Application::getDefaultFont(); }
int fontTitle() { return g_title >= 0 ? g_title : fontBody(); }
int fontLabel() { return g_label >= 0 ? g_label : fontBody(); }
int fontUi() { return g_ui >= 0 ? g_ui : fontBody(); }

Text::Text(int font, float size, NVGcolor color, bool singleLine) {
    this->font = font;
    setFontSize(size);
    setTextColor(color);
    setSingleLine(singleLine);
    if (!singleLine) setIsWrapping(true);
}

void slant(NVGcontext* vg, float x, float y, float w, float h, float skew, NVGcolor fill) {
    // Inside the box: leaning right (skew > 0) the top edge starts `skew` in from the left and
    // the bottom edge ends `skew` in from the right.
    nvgBeginPath(vg);
    if (skew >= 0) {
        nvgMoveTo(vg, x + skew, y);
        nvgLineTo(vg, x + w, y);
        nvgLineTo(vg, x + w - skew, y + h);
        nvgLineTo(vg, x, y + h);
    } else {
        nvgMoveTo(vg, x, y);
        nvgLineTo(vg, x + w + skew, y);
        nvgLineTo(vg, x + w, y + h);
        nvgLineTo(vg, x - skew, y + h);
    }
    nvgClosePath(vg);
    nvgFillColor(vg, fill);
    nvgFill(vg);
}

void jagged(NVGcontext* vg, float x, float y, float w, float h, float amp, unsigned seed, NVGcolor fill) {
    Rng r{seed * 2654435761u + 7};
    nvgBeginPath(vg);
    // Walk the four edges, pushing every other point out.
    const int perW = std::max(3, int(w / 46)), perH = std::max(2, int(h / 40));
    auto edge = [&](float x0, float y0, float x1, float y1, int n, float nx, float ny, bool first) {
        for (int i = 0; i < n; ++i) {
            float t = float(i) / n;
            float px = x0 + (x1 - x0) * t, py = y0 + (y1 - y0) * t;
            float out = (i % 2 ? 0.35f : 1.0f) * amp * (0.55f + 0.45f * r.next());
            float jitter = (r.next() - 0.5f) * (std::abs(x1 - x0) + std::abs(y1 - y0)) / n * 0.5f;
            px += nx * out + (ny != 0 ? jitter : 0);
            py += ny * out + (nx != 0 ? jitter : 0);
            if (first && i == 0) nvgMoveTo(vg, px, py);
            else nvgLineTo(vg, px, py);
        }
    };
    edge(x, y, x + w, y, perW, 0, -1, true);
    edge(x + w, y, x + w, y + h, perH, 1, 0, false);
    edge(x + w, y + h, x, y + h, perW, 0, 1, false);
    edge(x, y + h, x, y, perH, -1, 0, false);
    nvgClosePath(vg);
    nvgFillColor(vg, fill);
    nvgFill(vg);
}

void burst(NVGcontext* vg, float cx, float cy, float rOuter, float rInner, int points, float turn, NVGcolor fill) {
    nvgBeginPath(vg);
    for (int i = 0; i < points * 2; ++i) {
        float a = turn + 3.14159265f * i / points;
        float r = i % 2 ? rInner : rOuter;
        if (i == 0) nvgMoveTo(vg, cx + std::cos(a) * r, cy + std::sin(a) * r);
        else nvgLineTo(vg, cx + std::cos(a) * r, cy + std::sin(a) * r);
    }
    nvgClosePath(vg);
    nvgFillColor(vg, fill);
    nvgFill(vg);
}

void halftone(NVGcontext* vg, float x, float y, float w, float h, float step, NVGcolor color, bool fadeRight) {
    nvgBeginPath(vg);
    int row = 0;
    for (float py = y + step / 2; py < y + h; py += step, ++row)
        for (float px = x + (row % 2 ? step / 2 : 0); px < x + w; px += step) {
            float t = (px - x) / w;
            float r = step * 0.42f * (fadeRight ? 1 - t : t);
            if (r > 0.4f) nvgCircle(vg, px, py, r);
        }
    nvgFillColor(vg, color);
    nvgFill(vg);
}

void bubble(NVGcontext* vg, float x, float y, float w, float h, float tx, float ty, NVGcolor fill, NVGcolor edge,
            float edgeWidth) {
    // A box leaning a little, and a tail from the side nearest the point.
    const float lean = 6;
    float midY = std::clamp(ty, y + 12, y + h - 12);
    bool tailLeft = tx < x + w / 2;
    nvgBeginPath(vg);
    nvgMoveTo(vg, x + lean, y);
    nvgLineTo(vg, x + w, y + 2);
    if (!tailLeft) {
        nvgLineTo(vg, x + w - 2, midY - 9);
        nvgLineTo(vg, tx, ty);
        nvgLineTo(vg, x + w - 3, midY + 7);
    }
    nvgLineTo(vg, x + w - lean, y + h);
    nvgLineTo(vg, x, y + h - 2);
    if (tailLeft) {
        nvgLineTo(vg, x + 2, midY + 7);
        nvgLineTo(vg, tx, ty);
        nvgLineTo(vg, x + 3, midY - 9);
    }
    nvgClosePath(vg);
    if (edgeWidth > 0) {
        nvgStrokeColor(vg, edge);
        nvgStrokeWidth(vg, edgeWidth * 2);
        nvgLineJoin(vg, NVG_MITER);
        nvgStroke(vg);
    }
    nvgFillColor(vg, fill);
    nvgFill(vg);
}

float textWidth(NVGcontext* vg, int font, float size, const std::string& s) {
    nvgFontFaceId(vg, font);
    nvgFontSize(vg, size);
    float bounds[4];
    return nvgTextBounds(vg, 0, 0, s.c_str(), nullptr, bounds);
}

void text(NVGcontext* vg, int font, float size, float x, float y, const std::string& s, NVGcolor color, Align align,
          float skew, NVGcolor outline, float outlineWidth) {
    nvgSave(vg);
    nvgFontFaceId(vg, font);
    nvgFontSize(vg, size);
    nvgTextAlign(vg, align | NVG_ALIGN_BASELINE);
    nvgTranslate(vg, x, y);
    if (skew != 0) nvgSkewX(vg, skew);
    if (outlineWidth > 0) {
        nvgFillColor(vg, outline);
        const int steps = 12;
        for (int i = 0; i < steps; ++i) {
            float a = 2 * 3.14159265f * i / steps;
            nvgText(vg, std::cos(a) * outlineWidth, std::sin(a) * outlineWidth, s.c_str(), nullptr);
        }
    }
    nvgFillColor(vg, color);
    nvgText(vg, 0, 0, s.c_str(), nullptr);
    nvgRestore(vg);
}

float ransom(NVGcontext* vg, float x, float y, float size, const std::string& word, unsigned seed) {
    Rng r{seed * 7919u + 13};
    float at = x;
    int i = 0;
    for (char c : word) {
        std::string ch(1, c);
        if (c == ' ') {
            at += size * 0.35f;
            continue;
        }
        bool dark = i % 2 == 0;
        int font = r.next() < 0.5f ? fontTitle() : fontLabel();
        float s = size * (0.86f + 0.28f * r.next());
        float w = textWidth(vg, font, s, ch) + s * 0.22f;
        float h = s * 1.02f;
        float angle = (r.next() - 0.5f) * 0.32f;
        nvgSave(vg);
        nvgTranslate(vg, at + w / 2, y - h * 0.36f);
        nvgRotate(vg, angle);
        nvgBeginPath(vg);
        nvgRect(vg, -w / 2, -h / 2, w, h);
        nvgFillColor(vg, dark ? black() : white());
        nvgFill(vg);
        nvgFontFaceId(vg, font);
        nvgFontSize(vg, s);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        nvgFillColor(vg, dark ? white() : black());
        nvgText(vg, 0, s * 0.04f, ch.c_str(), nullptr);
        nvgRestore(vg);
        at += w - s * 0.05f;
        ++i;
    }
    return at - x;
}

int image(NVGcontext* vg, const std::string& name) {
    static std::map<std::string, int> loaded;
    auto it = loaded.find(name);
    if (it != loaded.end()) return it->second;
    int id = nvgCreateImage(vg, platform::resourcePath("img/" + name).string().c_str(), 0);
    loaded[name] = id;
    return id;
}

std::string buttonGlyph(brls::ControllerButton button) {
    switch (brls::InputManager::mapControllerState(button)) {
        case brls::BUTTON_A: return "";
        case brls::BUTTON_B: return "";
        case brls::BUTTON_X: return "";
        case brls::BUTTON_Y: return "";
        case brls::BUTTON_LT: return "";
        case brls::BUTTON_RT: return "";
        case brls::BUTTON_LB: return "";
        case brls::BUTTON_RB: return "";
        case brls::BUTTON_START: return "";
        case brls::BUTTON_BACK: return "";
        case brls::BUTTON_LSB: return "";
        case brls::BUTTON_RSB: return "";
        case brls::BUTTON_LEFT:
        case brls::BUTTON_NAV_LEFT: return "";
        case brls::BUTTON_RIGHT:
        case brls::BUTTON_NAV_RIGHT: return "";
        default: return "";
    }
}

float now() {
    static const auto start = std::chrono::steady_clock::now();
    return std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();
}

}  // namespace app::p5
