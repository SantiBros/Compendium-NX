#pragma once
// Atlus' PAK containers: the .PAK, .BIN, .PAC and .ARC files that hold several of a Persona game's
// files in one (EN/INIT/DATMSG.PAK holds the item descriptions, for example). Mods often bring only
// the files they change inside one ("EN/INIT/DATMSG/datItemHelp.bmd"), which Aemulus or the PC
// version's FEmulator put into the game's own container; the app does the same when it builds
// PATCH1.CPK.
//
// The three layouts (as in TGE's AtlusFileSystemLibrary, which reads and writes them for Amicitia):
//   1: every entry is a 252-byte name and a 4-byte size, then the data, aligned to 64 bytes;
//      256 zero bytes at the end.
//   2: a 4-byte entry count, then entries of a 32-byte name and a 4-byte size (padded to 32).
//   3: the same with 24-byte names.
// Versions 2 and 3 come in either byte order (Persona 5's are big-endian).

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "util.hpp"

namespace mm::pak {

enum class Layout { V1, V2, V3 };

struct Entry {
    std::string name;  // may contain '/' ("field/fldEff.tmx")
    std::vector<uint8_t> data;
};

struct Pak {
    Layout layout = Layout::V2;
    bool bigEndian = true;
    std::vector<Entry> entries;  // in the file's order

    Entry* find(const std::string& name);  // case-insensitive, '\\' as '/'
    // Replace the entry with that name (keeping its place), or add it at the end.
    void put(const std::string& name, std::vector<uint8_t> data);
};

// What layout the bytes look like, if any (the checks AtlusFileSystemLibrary uses).
std::optional<std::pair<Layout, bool>> detect(const std::vector<uint8_t>& bytes);
// The same from the start of a file and its whole size.
std::optional<std::pair<Layout, bool>> detectHead(const std::vector<uint8_t>& head, uint64_t totalSize);
bool looksLikePak(const std::vector<uint8_t>& bytes);
// From the start of the file only.
bool fileLooksLikePak(const fs::path& file);

// Throws std::runtime_error if the bytes aren't a PAK.
Pak read(const std::vector<uint8_t>& bytes);
std::vector<uint8_t> write(const Pak& pak);

// File extensions Atlus uses for PAKs.
bool isContainerExtension(const std::string& lowerExt);  // ".pak", ".bin", ".pac", ".arc"

// Put `data` at `innerPath` inside the container `bytes`: the entry with that name, or, when the path
// goes through a PAK inside it ("init/loading.arc/mini_tv.tmx"), inside that one. Returns false (and
// changes nothing) if `bytes` isn't a PAK, or the path names a nested container that isn't one.
bool replaceMember(std::vector<uint8_t>& bytes, const std::string& innerPath, const std::vector<uint8_t>& data,
                   std::string* error = nullptr);

}  // namespace mm::pak
