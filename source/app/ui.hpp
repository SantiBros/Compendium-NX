#pragma once
// Shared look: colors, sizes and small view-building helpers.

#include <borealis.hpp>

#include <string>

namespace app::ui {

// Palette: black, red and white over the city at night (see p5.hpp).
inline NVGcolor bg() { return nvgRGB(0x0A, 0x0A, 0x0C); }
inline NVGcolor sidebarBg() { return nvgRGBA(0x0A, 0x0A, 0x0C, 0xD8); }
inline NVGcolor panelBg() { return nvgRGBA(0x0A, 0x0A, 0x0C, 0xC4); }
inline NVGcolor rowBg() { return nvgRGBA(0x00, 0x00, 0x00, 0xC0); }
inline NVGcolor line() { return nvgRGB(0x3A, 0x38, 0x3E); }
inline NVGcolor text() { return nvgRGB(0xF5, 0xF5, 0xF2); }
inline NVGcolor muted() { return nvgRGB(0x9C, 0x9A, 0xA0); }
inline NVGcolor accent() { return nvgRGB(0xFF, 0x3B, 0x47); }
inline NVGcolor accentDim() { return nvgRGB(0x5A, 0x08, 0x10); }
inline NVGcolor ok() { return nvgRGB(0x8F, 0xE3, 0xB0); }
inline NVGcolor warn() { return nvgRGB(0xFF, 0xD2, 0x3F); }
inline NVGcolor warnBg() { return nvgRGB(0x3A, 0x30, 0x20); }
inline NVGcolor thumbBg() { return nvgRGB(0x1C, 0x1C, 0x22); }

// Material Icons code points (rendered through Borealis' icon fallback font).
namespace icon {
inline constexpr const char* browse = "\uE80B";    // public
inline constexpr const char* search = "\uE8B6";    // search
inline constexpr const char* myMods = "\uE896";    // list
inline constexpr const char* settings = "\uE8B8";  // settings
inline constexpr const char* game = "\uE338";      // sports_esports
inline constexpr const char* check = "\uE86C";     // check_circle
inline constexpr const char* warning = "\uE8B2";   // report_problem (E002 is a button glyph in the Switch font)
inline constexpr const char* pc = "\uE30A";        // computer
inline constexpr const char* heart = "\uE87D";     // favorite
inline constexpr const char* file = "\uE24D";      // insert_drive_file
inline constexpr const char* boxOn = "\uE834";     // check_box
inline constexpr const char* boxOff = "\uE835";    // check_box_outline_blank
inline constexpr const char* radioOn = "\uE837";   // radio_button_checked
inline constexpr const char* radioOff = "\uE836";  // radio_button_unchecked
inline constexpr const char* image = "\uE3F4";     // image
inline constexpr const char* folder = "\uE2C7";    // folder
inline constexpr const char* add = "\uE2C4";       // file_download
inline constexpr const char* info = "\uE88E";      // info
}  // namespace icon

// Borealis keeps pointing at the focused view after it's deleted, and crashes drawing its
// highlight on the next frame. Before clearing anything that may contain focus, park focus
// on a FocusSink that outlives the cleared views; move it back once the new views exist.
// A sink only accepts focus while parked, so navigation never lands on it.
class FocusSink : public brls::Box {
public:
    FocusSink();
    brls::View* getDefaultFocus() override { return parked_ ? this : nullptr; }
    void onFocusLost() override;
    void park();

private:
    bool parked_ = false;
};

bool focusInside(brls::View* container);
bool focusParked();  // focus is on some FocusSink, waiting for content
// Park focus on `sink` if it is currently inside `container`.
void parkFocusIfInside(brls::View* container, FocusSink* sink);
// Give focus to `target` if it can take it; returns false otherwise.
bool tryFocus(brls::View* target);

// Thin horizontal bar showing 0..1 progress.
class ProgressBar : public brls::Box {
public:
    explicit ProgressBar(float width);
    void setProgress(float fraction);

private:
    float width_;
    brls::Box* fill_;
};

// A full-pane "please wait" view that holds focus and swallows every button (B and + say
// `pleaseWait`) until it is removed, so nothing else can start while files are changing.
struct BusyBox {
    brls::Box* box;
    brls::Label* status;
    ProgressBar* bar;     // hidden until the first update
    brls::Label* count;   // "3 / 10 files"
    void update(size_t done, size_t total);
};
BusyBox busyBox(const std::string& status, const std::string& hint, const std::string& pleaseWait);

brls::Label* label(const std::string& text, float size, NVGcolor color, bool singleLine = true);
// In the app's slanted type: a list's title, a pane's big title, a small caption.
brls::Label* title(const std::string& text);
brls::Label* paneTitle(const std::string& text);
brls::Label* caption(const std::string& text, NVGcolor color = muted());
brls::Label* rowTitle(const std::string& text);
// A pane on the right of a page (the dark slanted card).
brls::Box* pane();
brls::Box* hbox();
brls::Box* vbox();
// The rows of a page's list (they lean, in designs where lists do).
brls::Box* rows();
// A page's two halves, in the order the design has them: list left and details right, or the other way round.
void addHalves(brls::Box* page, brls::Box* list, brls::View* details);
// "Press → to read the full description", with the arrow that leads to the details.
std::string readMoreHint();
// Spacer that eats the remaining room in a flex row/column.
brls::View* grow();
// A focusable row with the app's highlight style.
brls::Box* focusRow();

// Touch support: Borealis views only react to taps if they carry a tap recognizer.
// Lists work like the HOME menu: the first tap selects (shows the preview), a second tap
// on the selected item presses A. Toggles and navigation act on the first tap.
// Taps are ignored while an install or file job holds the screen.
enum class Tap { SelectThenAct, Act };
void tappable(brls::View* view, Tap mode = Tap::SelectThenAct);

}  // namespace app::ui
