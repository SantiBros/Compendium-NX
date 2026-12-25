#pragma once
// Mods made for the game in another language, in the player's: what the mod didn't change is taken from the
// game's own file in the player's language, so only what the mod itself rewrote shows in the mod's language.
//
//   .bmd / .bf     dialog by dialog (atlusmsg.hpp)
//   NAME.TBL       name by name (the names of skills, items, Personas, enemies…)
//   .spd           texture by texture, each with its sprites (spd.hpp)
//   .ftd .ctd .ttd record by record (tables of fixed-size records: names, help text, chat titles…), when the
//                  mod's file and the game's in both languages are laid out alike
//
// And files several mods bring that can be put together the way Aemulus does: .bmd dialog by dialog, .spd
// texture and sprite by sprite. Fonts (.fnt) can't be mixed; whether one made for another language can be used
// at all is checkable (fontFits).

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mm::loc {

enum class Kind { None, Messages, Names, Sprites, Tables, Font };
// By the path's file name and extension.
Kind kindOf(const std::string& path);
// For notes: "text", "names", "sprites", "tables", "font".
const char* what(Kind k);

struct Stats {
    size_t fromGame = 0;  // pieces (dialogs, names, textures) in the player's language
    size_t fromMod = 0;   // pieces the mod changed or added, kept as the mod has them
    size_t already = 0;   // files that were already in the player's language (used as they are)
};

// The mod's file (made for the game in `modLanguage`, "EN"…) in `gameLanguage`, given the game's own file in both.
// Nothing (and why) if it can't be done; the mod's file is then used as it is.
std::optional<std::vector<uint8_t>> localize(Kind kind, const std::vector<uint8_t>& mod,
                                             const std::vector<uint8_t>& gameInModLanguage,
                                             const std::vector<uint8_t>& gameInGameLanguage,
                                             const std::string& modLanguage, const std::string& gameLanguage,
                                             Stats& stats, std::string* why = nullptr);

// Whether several mods' copies of a file of this kind (path: for its extension) are put together.
bool mergeable(const std::string& path);
// Put together onto the game's file, lowest mod first. Nothing if it can't be done (the highest mod's is used).
std::optional<std::vector<uint8_t>> merge(const std::string& path, const std::vector<uint8_t>& original,
                                          const std::vector<std::vector<uint8_t>>& mods, size_t& changes,
                                          std::string* why = nullptr);

// A font made for the game in one language can be used in another only if the game's own fonts for both are the
// same: the English game's charset keeps other characters where the others have á, é, ñ…
bool fontFits(const std::vector<uint8_t>& gameInModLanguage, const std::vector<uint8_t>& gameInGameLanguage);

}  // namespace mm::loc
