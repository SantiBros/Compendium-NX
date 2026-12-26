#pragma once
// The menu designs each game has. The player picks one per game (Settings > Menu design); every design has the
// same pages and features, and only looks different.
//
// To add a design: a Look below, and a line in kDesigns with the game it's for. If it needs something no design
// draws yet, add a field to Look (off in the others, so they stay as they are) and draw it where that field is read.
// To add a game: its line in kGames (games.hpp) and at least one design here (checked when the app is compiled).

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "games.hpp"

namespace mm {

enum class HeaderStyle {
    Cutouts,  // the page's name in cut-out letters; the pages as tiles with an icon at the top right
    Classic,  // pages as plain slanted words; the one shown on a red shout
};

// What a design draws its own way. The views read these; none of them asks which design it is.
struct Look {
    HeaderStyle header = HeaderStyle::Classic;
    // the shape of the menu
    bool mainMenu = false;      // the app opens on a main menu with the pages as big words; B goes back to it
    bool redStage = false;      // red and black halves behind everything (otherwise the city), shapes that sweep across
                                // when the page changes, and the buttons on slips of their own at the bottom
    bool listOnRight = false;   // a page's list on the right, leaning, and its details on the left
    bool paperPane = false;     // details in black on a white sheet (otherwise light on a dark panel)
    bool strikeRows = false;    // the selected row is a white torn slip that jumps out (otherwise a red card)
    bool sectionIndex = false;  // Settings: the sections in a column, to jump to
    // details
    bool framedPictures = false;   // mod lists: larger pictures in a white frame
    bool cutLongNames = false;     // lists: names cut with "…" (otherwise they scroll while selected)
    bool factSlips = false;        // a mod's facts on slips (otherwise a line of text)
    bool noteCards = false;        // My mods: notes on dark cards (otherwise tinted boxes)
    bool redSections = false;      // Add mods: section names in red
    bool searchGuide = false;      // Search: how to search, and the last searches
    bool groupLaterGames = false;  // Settings: the games coming later share one MEGA row
};

struct Design {
    Game game;
    std::string_view id;    // kept in settings.json: never change one that was released
    std::string_view name;  // shown to the player
    std::string_view about;
    Look look;
};

inline constexpr Look kP5NewLook = [] {
    Look l;
    l.header = HeaderStyle::Cutouts;
    l.mainMenu = l.redStage = l.listOnRight = l.paperPane = l.strikeRows = l.sectionIndex = true;
    l.framedPictures = l.cutLongNames = l.factSlips = l.noteCards = l.redSections = l.searchGuide = l.groupLaterGames = true;
    return l;
}();
inline constexpr Look kP5ClassicLook{};

// A game's first design is the one it starts with.
inline constexpr std::array<Design, 2> kDesigns = {{
    {Game::P5R, "new", "New Design", "a main menu, red and black, with everything laid out anew", kP5NewLook},
    {Game::P5R, "classic", "Classic Design", "the menu as it was before the redesign", kP5ClassicLook},
}};

constexpr bool everyGameHasADesign() {
    for (const auto& g : kGames) {
        bool found = false;
        for (const auto& d : kDesigns) found = found || d.game == g.game;
        if (!found) return false;
    }
    return true;
}
static_assert(everyGameHasADesign(), "every game in kGames needs a design in kDesigns");

std::vector<const Design*> designsFor(Game game);

// The player's choices: a game's key ("p5r") -> a design's id. Choices this version doesn't know (from a newer one)
// are kept, and the game's first design is used meanwhile.
using DesignChoices = std::map<std::string, std::string>;
const Design& chosenDesign(Game game, const DesignChoices& choices);

}  // namespace mm
