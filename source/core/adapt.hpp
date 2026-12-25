#pragma once
// What the app changes while it builds the game's archive, so that mods made for another setup work:
//
//   - Language: the game reads a file from its language's folder (ES/…, FR/…) before BASE/, and most mods
//     only bring EN/. A mod's EN/<file> is also put in the game's language folder when the mod has no file
//     there, so the mod works with the game in Spanish, French… Its text, names and sprites are then the game's
//     own in the player's language wherever the mod didn't change them (textloc.hpp): only what the mod itself
//     wrote shows in English. A font made for another language is used only if the game's fonts for both are
//     the same (the English charset keeps other characters where the others have á, é, ñ…).
//   - Aemulus' table patches (tblpatches/*.tbp, *.tblpatch) and binary patches (binarypatches/*.bp): applied
//     onto the game's own table or file, or onto the one a mod brings.
//   - Files several mods bring, put together as Aemulus does: .bmd text dialog by dialog, .spd sprites texture
//     by texture; and loose textures and sprites for a sprite file (Aemulus' "<name>[<id>].dds", "<id>.spdspr";
//     the PC SPD emulator's "tex_<id>.dds", "spr_<id>.spdspr", "spr_<ids>.dds") put in the game's.
//   - Files inside containers: a mod's EN/INIT/DATMSG/datItemHelp.bmd goes into the game's EN/INIT/DATMSG.PAK,
//     as Aemulus and the PC version's FEmulator do. When several mods bring the same container whole, the
//     files each one changed are put together, so they all work (text and sprites inside them too).
//
// Nothing a mod brings is changed on the SD card: the results are new files in a work folder, built into the
// archive, and what each mod got is written in its notes. Jobs that need one of the game's own files the app
// doesn't have yet wait (and say so); the files the mods bring are then used as they are, as before.

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "cpk.hpp"
#include "tblpatch.hpp"

namespace mm::adapt {

constexpr int kGameOwner = -1;  // the game's own PATCH1.CPK

struct Input {
    cpk::Source source;
    int owner = 0;            // -1: the game's PATCH1.CPK; then the enabled mods, the lowest first
    std::string carriedFrom;  // on copies made for the game's language: the path the mod has it at
};

struct PatchFile {
    int owner = 0;
    fs::path file;
    std::string name;  // as the mod has it ("tblpatches/SKILL.tbp"), for messages
};

struct GameView {
    std::string language = "EN";  // the folder of the game's language: EN, ES, FR, IT, DE
    bool copyLanguages = true;    // copy mods' files made for another language (false: only patches and containers)
    // The game's spelling of a path in its CPKs, or "" if it doesn't have it. Unset when the game's file list
    // hasn't been read: files inside containers can't be found then.
    std::function<std::string(const std::string& path)> find;
    // The game's own file for a path (as the game reads it), or nothing if the app doesn't have it.
    std::function<std::optional<fs::path>(const std::string& path)> original;
};

// The language folders, upper-case.
const std::vector<std::string>& languageFolders();
// "es" -> "ES"; anything that isn't one of them -> "EN".
std::string languageFolder(const std::string& code);
// "patch1/movie/mov000.usm" -> {"patch1", "movie/mov000.usm"}; "" as the folder for other paths.
std::pair<std::string, std::string> splitLayer(const std::string& path);

struct Op {
    int owner = 0;
    std::string name;  // the patch file's
    int64_t offset = 0;
    std::vector<uint8_t> data;
};

struct Job {
    // Localize: a mod's file made for another language, in the game's (one part, from `carriedFrom`).
    // Merge: several mods' copies of one file put together, and loose textures and sprites put in a sprite file.
    enum class Kind { Localize, Table, Binary, Merge, Container } kind = Kind::Table;
    std::string path;     // the file it makes, at its path in the archive
    std::string table;    // Table: "SKILL"
    int owner = 0;        // the archive gets the result as this owner's file
    // Table / Binary: the file it starts from, the highest one a mod brings (path + owner), or the game's own.
    std::string basePath;
    int baseOwner = kGameOwner;
    std::vector<tbl::Op> tableOps;           // in order, lowest owner first
    std::vector<int> tableOpOwners;          // the owner of each
    std::vector<std::string> tableOpNames;   // the patch file of each
    std::vector<Op> binaryOps;
    // Container: what goes in, lowest owner first.
    struct Part {
        int owner = 0;
        std::string path;    // of the input
        std::string member;  // in the container ("" for the whole container)
        std::string diffBase;  // whole containers copied from another language: the original to compare with
        std::string carriedFrom;  // made for another language: the game's file there (to put it in the game's)
        std::string loose;        // Merge: a loose texture or sprite's file name ("tex_3.dds")
    };
    std::vector<Part> parts;
    std::vector<std::string> needs;  // the game's own files it needs
    std::string gameFile;  // Localize: the game's file the player's language shows there (the path, or BASE/…)
};

struct Plan {
    std::vector<Input> inputs;  // with the language copies
    std::vector<Job> jobs;      // in the order they run: Localize, Table and Binary, Merge, Container
    std::set<std::string> needed;  // every original the jobs need
    std::map<int, std::vector<std::string>> notes;  // per owner, what was done or couldn't be
    std::vector<std::string> warnings;  // patches that couldn't be read
};

// Work out what to do (cheap: patch files and the starts of some files are read, nothing is written).
Plan plan(std::vector<Input> inputs, const std::vector<PatchFile>& patches, const GameView& game);

// Run the jobs whose originals are there, writing their results under `workDir`. Returns what to build from;
// adds to plan.notes what each mod got and what's waiting.
std::vector<Input> run(Plan& plan, const GameView& game, const fs::path& workDir);

}  // namespace mm::adapt
