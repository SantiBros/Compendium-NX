#pragma once
// The app's look: a city at night, red, black and white, slanted shapes and big italic type,
// and a phone whose chat bubbles carry installs and messages. Inspired by Persona 5's
// presentation; every picture and shape is drawn by the app (no art from the game), and the
// type is Barlow Condensed (SIL Open Font License).

#include <borealis.hpp>

#include <string>

namespace app::p5 {

// ------------------------------------------------------------------ colors
inline NVGcolor red() { return nvgRGB(0xE3, 0x12, 0x22); }
inline NVGcolor redDeep() { return nvgRGB(0x9E, 0x08, 0x14); }
inline NVGcolor redGlow() { return nvgRGBA(0xE3, 0x12, 0x22, 70); }
inline NVGcolor black() { return nvgRGB(0x0A, 0x0A, 0x0C); }
inline NVGcolor ink() { return nvgRGB(0x16, 0x16, 0x1A); }
inline NVGcolor white() { return nvgRGB(0xF5, 0xF5, 0xF2); }
inline NVGcolor paper() { return nvgRGB(0xE9, 0xE7, 0xE2); }
inline NVGcolor grey() { return nvgRGB(0x9C, 0x9A, 0xA0); }
inline NVGcolor shade(float a) { return nvgRGBA(0, 0, 0, static_cast<unsigned char>(a * 255)); }
NVGcolor withAlpha(NVGcolor c, float a);

// ------------------------------------------------------------------ type
// Load the fonts (after Borealis has started). Falls back to Borealis' own font if a file is missing.
void loadFonts();
int fontTitle();  // Barlow Condensed Black Italic: page titles, the date
int fontLabel();  // ExtraBold Italic: tabs, buttons, bubbles' names
int fontUi();     // Bold: list rows
int fontBody();   // the Switch's own font: long text

// A label that draws with one of the fonts above.
class Text : public brls::Label {
public:
    Text(int font, float size, NVGcolor color, bool singleLine = true);
    void setFontId(int font) { this->font = font; }
};

// ------------------------------------------------------------------ shapes
// A parallelogram whose top edge is moved right by `skew` (negative: left).
void slant(NVGcontext* vg, float x, float y, float w, float h, float skew, NVGcolor fill);
// A spiky outline around a box, like a shout: `amp` is how far the points stick out. The same
// `seed` gives the same shape every frame.
void jagged(NVGcontext* vg, float x, float y, float w, float h, float amp, unsigned seed, NVGcolor fill);
// A star burst around (cx, cy).
void burst(NVGcontext* vg, float cx, float cy, float rOuter, float rInner, int points, float turn, NVGcolor fill);
// Dots on a grid fading out along x: comic-book shading.
void halftone(NVGcontext* vg, float x, float y, float w, float h, float step, NVGcolor color, bool fadeRight = true);
// A speech bubble: a slanted black box with a pointed tail toward (tx, ty).
void bubble(NVGcontext* vg, float x, float y, float w, float h, float tx, float ty, NVGcolor fill, NVGcolor edge,
            float edgeWidth);

// ------------------------------------------------------------------ text
enum Align { Left = NVG_ALIGN_LEFT, Center = NVG_ALIGN_CENTER, Right = NVG_ALIGN_RIGHT };
float textWidth(NVGcontext* vg, int font, float size, const std::string& s);
// One line at baseline y, optionally slanted (skew in radians, negative leans right) and with a
// thick outline drawn around it.
void text(NVGcontext* vg, int font, float size, float x, float y, const std::string& s, NVGcolor color,
          Align align = Left, float skew = 0, NVGcolor outline = nvgRGBA(0, 0, 0, 0), float outlineWidth = 0);
// Letters cut out one by one, each on its own tilted box (alternating colors), like a ransom
// note. Returns the width used.
float ransom(NVGcontext* vg, float x, float y, float size, const std::string& word, unsigned seed);

// ------------------------------------------------------------------ pictures
// An image shipped with the app (romfs/img/…), loaded once.
int image(NVGcontext* vg, const std::string& name);

// The button glyph for a controller button, in the Switch's icon font.
std::string buttonGlyph(brls::ControllerButton b);

// Seconds since the app started (for animations).
float now();

}  // namespace app::p5
