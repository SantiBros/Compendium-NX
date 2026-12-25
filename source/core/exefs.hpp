#pragma once
// Patches to the game's program (its "exefs"). Atmosphère applies .ips files in atmosphere/exefs_patches/<name>/,
// named by the build id of the program they change, so a patch only works on the game version it was made for.
// Emulators (Yuzu, Ryujinx) use the same patches written as text (.pchtxt, IPSwitch's format); the app turns
// those into .ips files so they work on a Switch too.
//
// .pchtxt (IPSwitch):
//   @nsobid-708BCACA873EA32BD82E00E83A1E26BE   the build id
//   @flag offset_shift 0x100                    added to every offset (the NSO header)
//   @enabled / @disabled                        whether the lines below are applied
//   @little-endian / @big-endian                how values are written (big-endian: bytes as written)
//   0012A4B8 1F2003D5                           offset and bytes; "text" for a string
//   @stop                                       the rest is ignored
// .ips here is IPS32: "IPS32", then records of a 4-byte offset, 2-byte size and the bytes, then "EEOF".

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "games.hpp"

namespace mm::exefs {

struct Converted {
    std::string buildId;       // upper-case hex, as written in the file
    std::vector<uint8_t> ips;  // IPS32
    size_t patches = 0;        // lines applied
    std::vector<std::string> warnings;
};

// Nothing if the text has no build id or no patch to apply (the reason in `why`).
std::optional<Converted> pchtxtToIps(const std::string& text, std::string* why = nullptr);

// The records of an IPS or IPS32 patch (offset, bytes); nothing if it isn't one.
struct Record {
    uint32_t offset = 0;
    std::vector<uint8_t> data;
};
std::optional<std::vector<Record>> readIps(const std::vector<uint8_t>& ips);

// The game version a program build id belongs to ("1.0.0"), or "" if the app doesn't know it. Matched on the
// first 16 hex digits.
std::string versionOfBuild(Game game, const std::string& buildIdHex);
// The build id (16 hex digits) of a game version, or "" if unknown.
std::string buildOfVersion(Game game, const std::string& version);
// "708BCACA873EA32BD82E….ips" -> "708BCACA873EA32BD82E…", or "" if the file isn't named by a build id.
std::string buildIdFromFileName(const std::string& fileName);

}  // namespace mm::exefs
