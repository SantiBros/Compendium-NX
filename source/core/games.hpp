#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mm {

// Games the manager installs mods for. Only Persona 5 Royal is supported in this version;
// the other Persona games on Switch are listed in kPlannedGames so the app can say so.
enum class Game { P5R };

struct GameInfo {
    Game game;
    std::string_view key;          // short id used in folder names and state files
    std::string_view displayName;
    std::string_view shortName;    // for the menu's header
    std::string_view titleId;      // upper-case hex, as Atmosphère expects
    int gamebananaId;              // the game's Switch page on GameBanana
    int gamebananaPcId;            // its PC page (those mods are adapted when installed)
    // Where mods' CPK contents go when the manager builds the game's patch archive
    // (LayeredFS mode), relative to the game's romfs.
    std::string_view patchCpk;
    // Versions the game has shipped (for the version checks on mod pages).
    int maxMinorVersion;
    // Every version the game has had, oldest first. P5R's are written "1.0.2" or "1.02" by players
    // and mod authors alike.
    std::array<std::string_view, 3> knownVersions;
};

inline constexpr std::array<GameInfo, 1> kGames = {{
    {Game::P5R, "p5r", "Persona 5 Royal", "P5R", "01005CA01580E000", 17354, 16951, "CPK/PATCH1.CPK", 0,
     {"1.0.0", "1.0.1", "1.0.2"}},
}};

// Persona games on Switch (and Switch 2) that aren't supported yet (shown as "coming later"). The key names their
// folders, as GameInfo::key does, so settings for them (the music's MEGA folder) can be made already.
struct PlannedGame {
    std::string_view key;
    std::string_view displayName;
};
inline constexpr std::array<PlannedGame, 6> kPlannedGames = {{
    {"p4g", "Persona 4 Golden"},
    {"p3p", "Persona 3 Portable"},
    {"p4au", "Persona 4 Arena Ultimax"},
    {"p3r", "Persona 3 Reload"},
    {"p5s", "Persona 5 Strikers"},
    {"p5t", "Persona 5 Tactica"},
}};

const GameInfo& gameInfo(Game g);
std::optional<Game> gameFromKey(std::string_view key);
std::optional<Game> gameFromTitleId(std::string_view titleId);  // case-insensitive
std::vector<std::string> titleIdsFor(Game game);

// "atmosphere/contents/<title id>" for the game, relative to the SD root.
std::string contentsDir(Game game);

}  // namespace mm
