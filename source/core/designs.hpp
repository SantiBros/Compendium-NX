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
    Slips,    // pages as slips on the black band, with counts; the one shown a white card on a red burst
    Classic,  // pages as plain slanted words; the one shown on a red shout
};

// What a design draws its own way. The views read these; none of them asks which design it is.
struct Look {
    HeaderStyle header = HeaderStyle::Classic;
    bool framedPictures = false;   // mod lists: larger pictures in a white frame
    bool cutLongNames = false;     // lists: names cut with "…" (otherwise they scroll while selected)
    bool redEdges = false;         // rows: a red edge on the left
    bool factSlips = false;        // a mod's facts on slips (otherwise a line of text)
    bool noteCards = false;        // My mods: notes on dark cards (otherwise tinted boxes)
    bool redSections = false;      // Add mods: section names in red
    bool headingRules = false;     // Settings: a rule after each heading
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

inline constexpr Look kP5NewLook{HeaderStyle::Slips, true, true, true, true, true, true, true, true, true};
inline constexpr Look kP5ClassicLook{};

// A game's first design is the one it starts with.
inline constexpr std::array<Design, 2> kDesigns = {{
    {Game::P5R, "new", "New Design", "the redesigned menu", kP5NewLook},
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
