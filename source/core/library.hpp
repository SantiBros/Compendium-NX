#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "cpk.hpp"
#include "gamefiles.hpp"
#include "games.hpp"
#include "pak.hpp"
#include "persona_layout.hpp"
#include "util.hpp"

namespace mm {

// How the mods reach the game.
enum class DeployMode {
    // Build the game's PATCH1.CPK (with the game's own PATCH1 files kept) and let
    // Atmosphère's LayeredFS load it. Works on its own, on any game version. The default.
    Patch1,
    // Build one CPK into sd:/p5r/bind/, which the p5rcbt plugin (Skyline) adds to the game's
    // files. Leaves PATCH1.CPK alone; needs p5rcbt installed and game version 1.0.2.
    P5rcbt,
};
const char* deployModeKey(DeployMode m);

struct ModRecord {
    std::string id;  // "gb<modId>-<fileId>" for GameBanana, "local-<slug>" otherwise
    Game game = Game::P5R;
    std::string name;
    std::string author;
    std::string version;
    std::string sourceFile;  // archive it came from
    std::string profileUrl;
    std::string sourceKey;  // "gb:<id>", "url:<link>", "file:<name>"
    int64_t gamebananaModId = 0;
    int64_t gamebananaFileId = 0;
    int64_t installedAt = 0;  // unix seconds
    std::vector<std::string> variants;  // the archive's options that were installed
    std::string format;                 // what kind of mod it was (formatName)
    bool pcMod = false;                 // adapted from the PC version
    std::vector<std::string> notes;     // what was left out or guessed when installing
    bool enabled = false;
    int priority = 0;  // higher wins when mods change the same file
    std::vector<std::string> cpkFiles;  // archive paths of its loose files (kept under files/)
    std::vector<std::string> bundles;   // CPKs it came with (kept under cpk/, by file name)
    std::vector<std::string> sdFiles;   // files copied to the SD card, relative to its root (kept under sd/)
    // Aemulus' table and binary patches ("tblpatches/SKILL.tbp", "binarypatches/x.bp"; kept under patches/),
    // applied when the archive is built.
    std::vector<std::string> patchFiles;
    // What the last build did with the mod's files (copies for the game's language, patches applied, files put
    // in containers) and what's waiting for the game's own files.
    std::vector<std::string> buildNotes;
};

struct Conflict {
    std::string path;                 // CPK path, or SD card path for sdFiles
    std::vector<std::string> modIds;  // highest priority (the one used) first
    bool inCpk = true;
    // A file the build puts together from every mod's changes (text, sprites, containers: adapt.hpp), once the
    // app has the game's own copy; only where two mods change the same piece does the higher one win.
    bool combined = false;
};

// What a mod's chosen options install (see mergeVariants).
struct InstallSet {
    std::vector<CpkFile> files;
    std::vector<CpkBundle> cpks;
    std::vector<SdFile> sdFiles;
    std::vector<ModPatch> patches;
};

// The CPK the library built for a game, as last applied.
struct BuildStatus {
    std::string target;     // SD-relative path of the archive ("" when there's none)
    size_t files = 0;       // files in it
    uint64_t bytes = 0;
    bool withOriginals = false;    // the game's own PATCH1 files are in it (PATCH1 mode)
    bool missingOriginals = false; // PATCH1 mode without the game's own PATCH1.CPK kept
    // The kept PATCH1.CPK came from another version of the game than the one installed (it was
    // updated since): it's left out, so files of two versions aren't mixed.
    bool staleOriginals = false;
    std::string originalsVersion;  // the version the kept files came from ("" if unknown)
    std::string language;          // the game language it was built for ("ES")
    // Some mods need files of the game the app hasn't read yet to be adapted (see Library::setOriginalReader).
    bool waitingForGameFiles = false;
};

using ProgressFn = std::function<void(uint64_t done, uint64_t total, const std::string& current)>;

// The SD card doesn't have room for a change, worked out before anything was written.
struct NotEnoughSpaceError : std::runtime_error {
    NotEnoughSpaceError(uint64_t needed, uint64_t free);
    uint64_t needed, free;
};

// Owns the mod library on the SD card and keeps what the game loads in sync with which
// mods are on. Layout under `dataDir`:
//   state.json                          records, settings and what's deployed
//   library/<game>/<id>/files/<path>    a mod's loose files, at their CPK paths
//   library/<game>/<id>/cpk/<name>      CPKs a mod came with
//   library/<game>/<id>/sd/<target>     a mod's files for the SD card
//   library/<game>/<id>/patches/<path>  a mod's Aemulus table and binary patches
//   original/<game>/PATCH1.CPK          the game's own PATCH1.CPK (PATCH1 mode keeps its files)
//   original/<game>/files/<path>        other files of the game, read when a mod needs them adapted
//   build/<game>/                       files made while building the archive (deleted afterwards)
//   backup/<target>                     files that were on the SD card before (restored later)
class Library {
public:
    Library(fs::path sdRoot, fs::path dataDir);

    // Reads state.json. An unreadable file is kept as state.json.corrupt and the library
    // starts empty (returns false).
    bool load();
    // After load(): files of mods installed by an older version that were filed under the wrong CPK path and
    // were moved to the right one, and whether something built by an older version should be built again.
    // Either way, apply() brings the SD card up to date.
    size_t pathsFixedOnLoad() const { return fixedPaths_; }
    bool outdatedBuild() const;
    void save() const;

    std::vector<const ModRecord*> mods(Game game) const;  // highest priority first
    const ModRecord* find(const std::string& id) const;

    // Store a mod (replacing one with the same id, keeping its place) and optionally turn it on.
    const ModRecord& add(ModRecord record, const InstallSet& files, bool enable, const ProgressFn& progress = {});
    void setEnabled(const std::string& id, bool enabled, const ProgressFn& progress = {});
    void remove(const std::string& id, const ProgressFn& progress = {});
    void move(const std::string& id, int delta, const ProgressFn& progress = {});  // +1 = up (wins more)

    std::vector<Conflict> conflicts(Game game) const;

    DeployMode mode(Game game) const;
    void setMode(Game game, DeployMode mode, const ProgressFn& progress = {});

    // Where the game's own PATCH1.CPK is kept, and whether it is.
    fs::path originalPatchCpk(Game game) const;
    bool hasOriginalPatch(Game game) const;
    // The game version the kept PATCH1.CPK was read from ("" if unknown: read before 0.0.5).
    std::string originalsVersion(Game game) const;
    void setOriginalsVersion(Game game, const std::string& version);
    // The installed version of the game ("1.0.2"; "" if unknown). Kept files read from another
    // version aren't used.
    void setGameVersion(Game game, std::string version) { gameVersions_[game] = std::move(version); }
    std::string gameVersion(Game game) const {
        auto it = gameVersions_.find(game);
        return it == gameVersions_.end() ? std::string() : it->second;
    }
    // The kept files are from another version than the installed one.
    bool originalsStale(Game game) const;

    // Where the built archive goes in a mode, relative to the SD root.
    static std::string outputTarget(Game game, DeployMode mode);

    // A PATCH1.CPK (or p5rcbt CPK) on the SD card that this library didn't build: mods
    // installed by hand or by another tool. Empty if none.
    std::string unmanagedOutput(Game game) const;
    // Adopt it as a mod (lowest priority, on), so it can be turned off and back on.
    const ModRecord& importUnmanagedOutput(Game game, const std::string& name, const ProgressFn& progress = {});

    // Make the SD card match the enabled mods. Called by the mutators above; also a "repair".
    void apply(const ProgressFn& progress = {});
    // Build the game's archive again even if nothing seems to have changed.
    void rebuild(Game game, const ProgressFn& progress = {});

    const BuildStatus& buildStatus(Game game) const;

    using FreeSpaceFn = std::function<uint64_t()>;
    void setFreeSpace(FreeSpaceFn fn) { freeSpace_ = std::move(fn); }

    // Finds a file's CPK folder from the game's file list (for mods missing it).
    void setPathResolver(PathResolver r) { resolver_ = std::move(r); }
    const PathResolver& pathResolver() const { return resolver_; }
    // The game's file list: which of the mods' files go inside the game's containers.
    void setGameFileList(std::shared_ptr<const GameFileList> list) {
        fileList_ = std::move(list);
        lookup_.clear();
    }

    // The folder of the language the game runs in ("EN", "ES", "FR", "IT", "DE"). Mods made only for another
    // language get copies of their files for this one when the archive is built.
    void setGameLanguage(Game game, const std::string& folder);
    std::string gameLanguage(Game game) const;
    // Whether those copies are made (on unless the player turns it off: some prefer a mod's text not to replace
    // their language's).
    void setLanguageCopies(Game game, bool on) { languageCopies_[game] = on; }
    bool languageCopies(Game game) const {
        auto it = languageCopies_.find(game);
        return it == languageCopies_.end() || it->second;
    }

    // Reads one of the game's own files, by its path in the game's CPKs, into `dest` (only possible while the app
    // runs in place of the game). The app keeps what it reads under original/<game>/files/, so mods that need the
    // game's tables or containers can be adapted later too.
    using OriginalReader = std::function<bool(const std::string& cpkPath, const fs::path& dest)>;
    void setOriginalReader(OriginalReader r) {
        reader_ = std::move(r);
        lookup_.clear();
    }
    // The game's own file at a CPK path, as the game reads it, if the app has it (or can read it now).
    std::optional<fs::path> gameOriginal(Game game, const std::string& cpkPath);
    // Read these now if possible (tables mods often patch); returns how many the app has.
    size_t keepOriginals(Game game, const std::vector<std::string>& cpkPaths);

    fs::path modDir(const ModRecord& m) const;
    const fs::path& sdRoot() const { return sdRoot_; }
    const fs::path& dataDir() const { return dataDir_; }

private:
    size_t fixedPaths_ = 0;
    struct GameState {
        DeployMode mode = DeployMode::Patch1;
        std::string output;     // SD-relative path of the archive we built ("" = none)
        std::string outputKey;  // what it was built from
        uint64_t outputSize = 0;
        int rules = 0;          // the build rules it was made with (kBuildRules)
        BuildStatus status;
    };
    ModRecord* findMut(const std::string& id);
    void renumber(std::vector<ModRecord*> ordered);
    std::vector<const ModRecord*> enabledAscending(Game game) const;
    std::vector<std::string> bundleEntries(const ModRecord& m, const std::string& bundle) const;
    void applySdFiles(const ProgressFn& progress);
    void applyCpk(Game game, bool force, const ProgressFn& progress);
    void removeOutput(GameState& gs);
    void backupFile(const std::string& target);
    void restoreBackup(const std::string& target);
    void checkSpace(uint64_t needed) const;
    GameState& gameState(Game g) { return games_[g]; }
    const GameState* gameStateIf(Game g) const {
        auto it = games_.find(g);
        return it == games_.end() ? nullptr : &it->second;
    }

    fs::path sdRoot_, dataDir_;
    std::vector<ModRecord> mods_;
    std::map<Game, GameState> games_;
    std::map<std::string, std::string> deployed_;  // lower-case SD target -> mod id
    std::map<std::string, std::string> backedUp_;  // lower-case target -> target as stored
    FreeSpaceFn freeSpace_;
    std::map<Game, std::string> gameVersions_;
    std::map<Game, std::string> languages_;
    std::map<Game, bool> languageCopies_;
    PathResolver resolver_;
    std::shared_ptr<const GameFileList> fileList_;
    OriginalReader reader_;
    fs::path originalsDir(Game game) const;
    std::optional<fs::path> findGameOriginal(Game game, const std::string& cpkPath);
    // Looking up the game's own files: what's known, checked again at the start of each build (and when the
    // game's file list or reader changes).
    struct OriginalsLookup {
        bool checked = false;
        std::string stamp;                          // what was known when it was checked
        std::map<std::string, cpk::Entry> patch;    // the game's own PATCH1.CPK, by path key
        std::set<std::string> missing;              // path keys found nowhere
        fs::path containerPath;                     // the last container read for a file inside it
        pak::Pak container;
    };
    std::map<Game, OriginalsLookup> lookup_;
    void recheckOriginals() {
        for (auto& [g, l] : lookup_) l.checked = false;
    }
    void checkOriginalsVersion(Game game);
    mutable std::map<std::string, std::vector<std::string>> bundleCache_;
};

}  // namespace mm
