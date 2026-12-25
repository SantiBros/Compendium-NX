#pragma once

// The game's own file list: every path in its CPKs (ALL_USEU.CPK, PATCH1.CPK), read once
// from the game and kept as a text file. Used to put mod files that come without their CPK
// folder ("BATTLE/…") where the game has them ("BASE/BATTLE/…", "EN/BATTLE/…").

#include <string>
#include <unordered_map>
#include <vector>

#include "util.hpp"

namespace mm {

class GameFileList {
public:
    bool load(const fs::path& listFile);  // false if missing or empty
    static void save(const fs::path& listFile, const std::vector<std::string>& paths);
    // Every path in a CPK.
    static std::vector<std::string> fromCpk(const fs::path& cpk);

    bool empty() const { return byRest_.empty(); }
    size_t size() const { return count_; }
    // "BATTLE/x.bin" -> "BASE/BATTLE/x.bin" (the folder the game reads it from), or "". A path the game has as it
    // is ("SOUND_E/SOUND/…") comes back the same. A bare file name ("BGM.ACB") -> where the game has a file with
    // that name, if that's in one place only.
    std::string resolve(const std::string& pathWithoutRoot) const;
    // The game's spelling of a full path ("en/init/datmsg.pak" -> "EN/INIT/DATMSG.PAK"), or "" if it doesn't have it.
    std::string exact(const std::string& fullPath) const;
    // The path of a file the game has that ends with `tail` ("init/init_free.bin"), the one the game reads first
    // when there are several; "" if none.
    std::string endingWith(const std::string& tail) const;

private:
    // lower-case path below its top folder -> the full paths that end with it
    std::unordered_map<std::string, std::vector<std::string>> byRest_;
    // lower-case file name -> the full paths of the files with that name
    std::unordered_map<std::string, std::vector<std::string>> byName_;
    size_t count_ = 0;
};

}  // namespace mm
