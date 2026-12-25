#pragma once
// Songs from a MEGA folder for the background music: the player connects a folder link (read-only), picks a
// folder of it for each section of the app, and the app downloads those songs to the SD card and plays them with
// the ones in the section's own folder.
//
// Sections: "Compendium NX" (used by any section without a folder of its own), then every game the app supports,
// then the Persona games it will support later, so a folder can be picked for them already.
//
// What's kept, and how: the link only in switch/Compendium/mega.json, encrypted with a key tied to this console
// (see mm::secret), and never written to the log; the folders picked, by their path in the MEGA folder (so a new
// link to the same folder keeps them); the songs, in switch/Compendium/music/mega/. Disconnecting deletes the link
// (and, if asked, the songs). Nothing is ever uploaded, changed or deleted in MEGA.

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "games.hpp"
#include "util.hpp"

namespace app::megamusic {

struct Section {
    std::string key;   // "compendium", "p5r", "p4g"…
    std::string name;  // "Compendium NX", "Persona 5 Royal"…
    bool supported = true;  // false: a game the app doesn't support yet
};
std::vector<Section> sections();

// After AppState::init. Reads what's kept and, when a link is there, looks at the folder and downloads what's missing.
void init();
// Stop downloading (the app is closing).
void shutdown();

bool connected();
std::string folderName();  // the MEGA folder's name ("" until it has been looked at)

struct Status {
    bool working = false;  // looking at the folder or downloading
    std::string text;      // what's going on, or how it ended
    bool problem = false;  // `text` is an error
    bool linkGone = false; // the link doesn't open the folder any more
};
Status status();

// Look at the link's folder and, if it opens, keep the link (sealed). `done` on the UI thread with an error or "".
void connect(const std::string& linkText, std::function<void(const std::string& error)> done);
// Forget the link (and the downloaded songs if `deleteSongs`). The folders picked are kept for a new link.
void disconnect(bool deleteSongs);
// Look at the folder again (new songs); downloads what's missing.
void refresh(std::function<void(const std::string& error)> done = {});

struct FolderInfo {
    std::string path;  // "" for the shared folder itself
    size_t songs = 0;
    uint64_t bytes = 0;
};
std::vector<FolderInfo> folders();  // from the last look, the shared folder first

std::string assignment(const std::string& sectionKey);  // the folder's path, or nothing (no folder)
bool hasAssignment(const std::string& sectionKey);
// Pick a folder for a section (nullopt: none); downloads its songs.
void assign(const std::string& sectionKey, std::optional<std::string> path);

// Where the songs of the folder a game's section uses are kept (its own, or Compendium NX's), if it has one.
std::optional<mm::fs::path> songsFolderFor(mm::Game game);
uint64_t downloadedBytes();
void deleteDownloaded();

}  // namespace app::megamusic
