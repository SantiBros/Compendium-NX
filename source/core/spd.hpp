#pragma once
// Persona 5's sprite files (.spd): the pictures of the interface (menus, the battle panel, loading screens…), as
// textures (DDS images) and sprites (pieces of a texture: which texture, where on it, how big).
//
// The layout (as Secre-C's PersonaSpriteTools reads and writes it, little-endian):
//   header (32 bytes): "SPR0", 2, file size, 0, 0, texture count (16), sprite count (16), where the texture
//                      entries start, where the sprite entries start
//   texture entries (48 bytes): id, ?, data offset, data size, width, height, ?, ?, a 16-byte description
//   sprite entries (160 bytes): id, texture id, …, position and size on the texture, …, a 48-byte name
//   then the textures' data.
//
// The app uses them to keep the game's language in sprites (a mod made for the English game brings the English
// file; the textures and sprites it didn't change are the game's own, in the player's language), to put several
// mods' changes to one file together, and to put loose textures and sprites in the game's file, as Aemulus and
// the PC version's SPD emulator do.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mm::spd {

struct Texture {
    uint32_t id = 0;
    std::array<uint8_t, 48> entry{};
    std::vector<uint8_t> data;
};

struct Sprite {
    uint32_t id = 0;
    uint32_t texture = 0;  // the texture's id
    std::array<uint8_t, 160> entry{};
};

struct Spd {
    std::array<uint8_t, 32> header{};
    std::vector<Texture> textures;
    std::vector<Sprite> sprites;
    std::vector<uint8_t> raw;  // the file it was read from: written back in its own layout when that still fits

    Texture* texture(uint32_t id);
    const Texture* texture(uint32_t id) const;
    Sprite* sprite(uint32_t id);
    const Sprite* sprite(uint32_t id) const;
};

std::optional<Spd> read(const std::vector<uint8_t>& bytes, std::string* why = nullptr);
std::vector<uint8_t> write(const Spd& spd);

// Two textures (or sprites) are the same picture: their entries (where the data is aside) and data.
bool sameTexture(const Texture& a, const Texture& b);
bool sameSprite(const Sprite& a, const Sprite& b);

struct Stats {
    size_t fromGame = 0;  // textures taken from the game's file in the player's language
    size_t fromMod = 0;   // textures the mod changed or added
};

// The mod's file with the textures it didn't change (nor any sprite on them) taken from `gameLanguage`, the
// game's file in the player's language; the mod's changes stay, each texture with its sprites. Nothing (and why)
// if the two languages' files aren't laid out alike, so their pieces can't be mixed.
std::optional<std::vector<uint8_t>> localize(const std::vector<uint8_t>& mod, const std::vector<uint8_t>& modLanguage,
                                             const std::vector<uint8_t>& gameLanguage, Stats& stats,
                                             std::string* why = nullptr);

// Several mods' copies of one file put together onto the game's: each mod's changed textures and sprites, the
// higher mod's where two change the same one. Nothing if one can't be read.
std::optional<std::vector<uint8_t>> merge(const std::vector<uint8_t>& original, const std::vector<std::vector<uint8_t>>& mods,
                                          size_t& changes, std::string* why = nullptr);

// Loose files for a sprite file, by their names:
//   Aemulus:            "<description>[<texture id>].dds" replaces that texture; "<sprite id>.spdspr" that sprite.
//   PC's SPD emulator:  "tex_<id>.dds" replaces a texture ("tex_<id>~<ids>.dds": but not for those sprites);
//                       "spr_<ids>.dds" is a new texture for those sprites ("spr_3_5-7.dds": sprites 3, 5, 6 and 7),
//                       each with its "spr_<id>.spdspr" if there's one (a new sprite needs it).
struct Loose {
    std::string name;  // the file name
    std::vector<uint8_t> data;
};
struct PatchResult {
    std::vector<uint8_t> bytes;
    size_t applied = 0;
    std::vector<std::string> skipped;  // names it couldn't use, and why
};
std::optional<PatchResult> patch(const std::vector<uint8_t>& base, const std::vector<Loose>& files, std::string* why = nullptr);
// Whether a file name is one patch() uses.
bool isLooseName(const std::string& name);

}  // namespace mm::spd
