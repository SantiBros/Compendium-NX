#include "mega_music.hpp"

#include <borealis.hpp>

#include <atomic>
#include <cstdlib>
#include <map>
#include <mutex>
#include <nlohmann/json.hpp>
#include <set>
#include <thread>

#include "app_state.hpp"
#include "background_music.hpp"
#include "log.hpp"
#include "mega.hpp"
#include "music.hpp"
#include "platform.hpp"
#include "secret.hpp"

namespace app::megamusic {

namespace {

using json = nlohmann::json;

struct State {
    std::mutex mutex;
    std::optional<mm::mega::Link> link;   // only in memory, and sealed in mega.json
    std::optional<mm::mega::Folder> folder;  // the last look at it
    std::string rootName;
    std::map<std::string, std::string> assigned;  // section -> folder path
    Status status;
    std::thread worker;
    std::atomic<bool> stop{false};
    std::atomic<bool> busy{false};
    bool again = false;      // more work asked for while busy
    bool lookAgain = false;  // …and it should look at the folder again first
};
State& st() {
    static State s;
    return s;
}

// MEGA's API. On desktop, $MM_MEGA_API points the app at a local stand-in (tools/mega_mock.py) for testing.
mm::mega::Options apiOptions() {
    mm::mega::Options o;
#ifndef __SWITCH__
    if (const char* api = std::getenv("MM_MEGA_API")) {
        o.api = api;
        o.allowPlainHttp = true;
    }
#endif
    return o;
}

mm::fs::path stateFile() { return AppState::get().dataDir() / "mega.json"; }
mm::fs::path songsRoot() { return AppState::get().dataDir() / "music" / "mega"; }
mm::fs::path saltFile() { return AppState::get().dataDir() / "secret.bin"; }

// The key the link is sealed with: the console's serial and a random value made once.
mm::secret::Key sealingKey() {
    std::string salt;
    try {
        salt = mm::readFile(saltFile());
    } catch (const std::exception&) {
    }
    if (salt.size() != 64) {
        salt.clear();
        static const char* hex = "0123456789abcdef";
        for (int i = 0; i < 4; ++i) {
            uint64_t r = platform::randomSeed();
            for (int j = 0; j < 16; ++j) salt += hex[(r >> (j * 4)) & 15];
        }
        mm::writeFileAtomic(saltFile(), salt);
    }
    return mm::secret::deriveKey(platform::consoleSerial() + "|" + salt);
}

mm::secret::Nonce freshNonce() {
    mm::secret::Nonce n{};
    uint64_t a = platform::randomSeed(), b = platform::randomSeed();
    for (int i = 0; i < 8; ++i) n[size_t(i)] = uint8_t(a >> (i * 8));
    for (int i = 0; i < 4; ++i) n[size_t(8 + i)] = uint8_t(b >> (i * 8));
    return n;
}

// Under the mutex.
void save(State& s) {
    json j{{"version", 1}, {"folders", s.assigned}, {"name", s.rootName}};
    if (s.link) j["link"] = mm::secret::seal(mm::mega::linkText(*s.link), sealingKey(), freshNonce());
    try {
        mm::writeFileAtomic(stateFile(), j.dump(1));
    } catch (const std::exception& e) {
        mm::log::warn(std::string("MEGA: couldn't save the settings: ") + e.what());
    }
}

std::string sectionName(const std::string& key) {
    for (const auto& s : sections())
        if (s.key == key) return s.name;
    return key;
}

// switch/Compendium/music/mega/<folder path, made safe>
mm::fs::path songsDir(const std::string& path) {
    mm::fs::path out = songsRoot();
    if (path.empty()) return out / "_whole_folder";
    for (const auto& part : mm::pathParts(mm::fs::path(path))) out /= mm::slugify(part, 60);
    return out;
}

void setStatus(const std::string& text, bool working, bool problem = false, bool gone = false) {
    auto& s = st();
    std::lock_guard lock(s.mutex);
    s.status = {working, text, problem, gone};
}

std::string describe(const std::exception& e) {
    std::string t = e.what();
    if (!t.empty()) t[0] = char(std::toupper(static_cast<unsigned char>(t[0])));
    if (!t.empty() && t.back() != '.') t += '.';
    return t;
}

// The worker: look at the folder (if not looked at yet, or asked), then download what the sections picked and is
// missing. One at a time, on a thread of its own (downloads can take long).
void work(bool look) {
    auto& s = st();
    for (;;) {
        std::optional<mm::mega::Link> link;
        std::map<std::string, std::string> assigned;
        bool haveFolder;
        {
            std::lock_guard lock(s.mutex);
            link = s.link;
            assigned = s.assigned;
            haveFolder = s.folder.has_value();
            look = look || s.lookAgain;
            s.again = s.lookAgain = false;
        }
        if (!link) break;
        auto& http = AppState::get().http();
        if (look || !haveFolder) {
            setStatus("Looking at the MEGA folder…", true);
            try {
                auto folder = mm::mega::list(http, *link, apiOptions());
                std::lock_guard lock(s.mutex);
                s.rootName = folder.find(folder.root) ? folder.find(folder.root)->name : "";
                s.folder = std::move(folder);
                save(s);
                mm::log::info("MEGA: looked at the folder (" + std::to_string(s.folder->nodes.size()) + " items)");
            } catch (const mm::mega::Error& e) {
                mm::log::warn("MEGA: " + std::string(e.what()));
                setStatus(describe(e) + (e.linkGone() ? " Connect a new link; the folders you picked are kept." : ""), false, true,
                          e.linkGone());
                break;
            } catch (const std::exception& e) {
                mm::log::warn("MEGA: couldn't look at the folder: " + std::string(e.what()));
                setStatus("Couldn't reach MEGA: " + describe(e), false, true);
                break;
            }
        }
        look = false;
        // What to download: every picked folder's songs not on the SD card yet.
        struct Want {
            const mm::mega::Node* node;
            mm::fs::path dest;
        };
        std::vector<Want> want;
        std::set<std::string> paths;
        std::vector<std::string> missingFolders;
        mm::mega::Folder folder;
        {
            std::lock_guard lock(s.mutex);
            folder = *s.folder;
        }
        for (const auto& [section, path] : assigned) paths.insert(path);
        uint64_t bytes = 0;
        for (const auto& path : paths) {
            auto handle = path.empty() ? folder.root : folder.handleOfPath(path);
            if (handle.empty()) {
                missingFolders.push_back(path);
                continue;
            }
            auto dir = songsDir(path);
            std::set<std::string> keep;
            for (const auto* n : folder.songs(handle)) {
                auto dest = dir / mm::fatSafeName(n->name);
                keep.insert(dest.filename().string());
                std::error_code ec;
                if (mm::fs::exists(dest, ec) && mm::fs::file_size(dest, ec) == n->size) continue;
                want.push_back({n, dest});
                bytes += n->size;
            }
            // Songs taken out of the MEGA folder go from the SD card too (only in the app's own folder for them).
            std::error_code ec;
            for (mm::fs::directory_iterator it(dir, ec), end; it != end; it.increment(ec)) {
                auto name = it->path().filename().string();
                if (it->is_regular_file(ec) && !keep.count(name) && !mm::endsWithI(name, ".part")) mm::fs::remove(it->path(), ec);
            }
        }
        uint64_t free = platform::freeSpaceBytes();
        if (free && bytes + (200ull << 20) > free) {
            setStatus("There isn't room on the SD card for the songs (" + mm::formatSize(bytes) + " needed, " +
                          mm::formatSize(free) + " free).",
                      false, true);
            break;
        }
        size_t done = 0, failed = 0;
        bool firstSong = true, overQuota = false;
        for (const auto& w : want) {
            if (s.stop) return;
            auto label = "Downloading songs from MEGA: " + std::to_string(done + 1) + " of " + std::to_string(want.size());
            setStatus(label + " · " + w.node->name, true);
            try {
                mm::mega::download(http, *link, *w.node, w.dest, [&](uint64_t got, uint64_t total) {
                    if (total) setStatus(label + " · " + w.node->name + " · " + std::to_string(got * 100 / total) + "%", true);
                    return !s.stop.load();
                }, apiOptions());
                ++done;
                // The first song of a section with nothing to play starts the music.
                if (firstSong) {
                    firstSong = false;
                    brls::sync([] {
                        if (!music::now().playing && AppState::get().settings().music) music::enter(AppState::get().game());
                    });
                }
            } catch (const mm::mega::Error& e) {
                mm::log::warn("MEGA: " + w.node->name + ": " + e.what());
                ++failed;
                if (e.code() == -17 || e.code() == -4) {  // over quota: no use trying the others now
                    setStatus(describe(e), false, true);
                    overQuota = true;
                    break;
                }
            } catch (const std::exception& e) {
                if (s.stop) return;
                mm::log::warn("MEGA: " + w.node->name + ": " + e.what());
                ++failed;
            }
        }
        if (!overQuota) {
            std::string text;
            if (want.empty()) text = "All the songs are on the SD card.";
            else if (!failed) text = "Downloaded " + std::to_string(done) + (done == 1 ? " song." : " songs.");
            else text = "Downloaded " + std::to_string(done) + " of " + std::to_string(want.size()) + " songs; the others couldn't be: try again later.";
            for (const auto& m : missingFolders)
                text += " The folder \"" + (m.empty() ? std::string("(whole)") : m) + "\" isn't in the MEGA folder any more.";
            setStatus(text, false, failed > 0 || !missingFolders.empty());
            if (!want.empty()) mm::log::info("MEGA: " + text);
        }
        std::lock_guard lock(s.mutex);
        if (!s.again) break;
    }
    s.busy = false;
}

void startWorker(bool look) {
    auto& s = st();
    {
        std::lock_guard lock(s.mutex);
        if (s.busy) {
            s.again = true;
            s.lookAgain = s.lookAgain || look;
            return;
        }
        s.busy = true;
    }
    if (s.worker.joinable()) s.worker.join();
    s.worker = std::thread([look] {
        try {
            work(look);
        } catch (const std::exception& e) {
            mm::log::error(std::string("MEGA: ") + e.what());
            setStatus(describe(e), false, true);
        }
        st().busy = false;
    });
}

}  // namespace

std::vector<Section> sections() {
    std::vector<Section> out;
    out.push_back({"compendium", "Compendium NX", true});
    for (const auto& g : mm::kGames) out.push_back({std::string(g.key), std::string(g.displayName), true});
    for (const auto& g : mm::kPlannedGames) out.push_back({std::string(g.key), std::string(g.displayName), false});
    return out;
}

void init() {
    auto& s = st();
    {
        std::lock_guard lock(s.mutex);
        try {
            auto j = json::parse(mm::readFile(stateFile()));
            if (j.contains("folders") && j["folders"].is_object())
                for (const auto& [k, v] : j["folders"].items())
                    if (v.is_string()) s.assigned[k] = v.get<std::string>();
            s.rootName = j.value("name", std::string());
            if (j.contains("link") && j["link"].is_string()) {
                auto plain = mm::secret::open(j["link"].get<std::string>(), sealingKey());
                if (plain) s.link = mm::mega::parseLink(*plain);
                if (!s.link) {
                    // Sealed on another console, or changed: it can't be used here.
                    s.status = {false, "The MEGA link kept here can't be opened on this console. Connect it again.", true, true};
                    mm::log::warn("MEGA: the kept link couldn't be opened (another console, or the file changed)");
                }
            }
        } catch (const std::exception&) {
            // nothing kept yet
        }
    }
    if (connected()) {
        mm::log::info("MEGA: a folder is connected (" + std::to_string(s.assigned.size()) + " sections with a folder)");
        // Looked at even with no folder picked yet, so Settings can offer its folders.
        startWorker(true);
    }
}

void shutdown() {
    auto& s = st();
    s.stop = true;
    if (s.worker.joinable()) {
        if (s.busy) AppState::get().http().cancelAll();
        s.worker.join();
    }
}

bool connected() {
    std::lock_guard lock(st().mutex);
    return st().link.has_value();
}

std::string folderName() {
    std::lock_guard lock(st().mutex);
    return st().rootName;
}

Status status() {
    std::lock_guard lock(st().mutex);
    return st().status;
}

void connect(const std::string& linkText, std::function<void(const std::string&)> done) {
    auto link = mm::mega::parseLink(linkText);
    if (!link) {
        done("That isn't a MEGA folder link. It looks like https://mega.nz/folder/… with # and a key at the end; copy "
             "the whole link.");
        return;
    }
    setStatus("Looking at the MEGA folder…", true);
    AppState::get().runNetwork([link = *link, done] {
        std::string error;
        try {
            auto folder = mm::mega::list(AppState::get().http(), link, apiOptions());
            auto& s = st();
            std::lock_guard lock(s.mutex);
            s.link = link;
            s.rootName = folder.find(folder.root) ? folder.find(folder.root)->name : "";
            s.folder = std::move(folder);
            s.status = {false, "Connected.", false, false};
            save(s);
            mm::log::info("MEGA: connected a folder (" + std::to_string(s.folder->nodes.size()) + " items)");
        } catch (const std::exception& e) {
            error = describe(e);
            setStatus(error, false, true);
            mm::log::warn(std::string("MEGA: connecting failed: ") + e.what());
        }
        if (error.empty()) startWorker(false);  // the folders picked before (with an older link) download now
        brls::sync([done, error] { done(error); });
    });
}

void disconnect(bool deleteSongs) {
    auto& s = st();
    {
        std::lock_guard lock(s.mutex);
        s.link.reset();
        s.folder.reset();
        s.status = {false, "Not connected.", false, false};
        save(s);
    }
    // The download in progress stops at its next progress report.
    s.stop = true;
    if (s.worker.joinable()) s.worker.join();
    s.stop = false;
    s.busy = false;
    if (deleteSongs) deleteDownloaded();
    mm::log::info(std::string("MEGA: disconnected") + (deleteSongs ? ", downloaded songs deleted" : ""));
}

void refresh(std::function<void(const std::string&)> done) {
    startWorker(true);
    if (done) done("");
}

std::vector<FolderInfo> folders() {
    std::lock_guard lock(st().mutex);
    std::vector<FolderInfo> out;
    if (!st().folder) return out;
    const auto& f = *st().folder;
    std::vector<std::pair<std::string, std::string>> byPath;  // path, handle
    for (const auto& [h, p] : f.folderPaths()) byPath.push_back({p, h});
    std::sort(byPath.begin(), byPath.end(), [](const auto& a, const auto& b) { return mm::toLower(a.first) < mm::toLower(b.first); });
    for (const auto& [p, h] : byPath) {
        FolderInfo info{p, 0, 0};
        for (const auto* n : f.songs(h)) {
            ++info.songs;
            info.bytes += n->size;
        }
        out.push_back(info);
    }
    return out;
}

std::string assignment(const std::string& key) {
    std::lock_guard lock(st().mutex);
    auto it = st().assigned.find(key);
    return it == st().assigned.end() ? std::string() : it->second;
}

bool hasAssignment(const std::string& key) {
    std::lock_guard lock(st().mutex);
    return st().assigned.count(key) > 0;
}

void assign(const std::string& key, std::optional<std::string> path) {
    {
        auto& s = st();
        std::lock_guard lock(s.mutex);
        if (path) s.assigned[key] = *path;
        else s.assigned.erase(key);
        save(s);
    }
    mm::log::info("MEGA: " + sectionName(key) + (path ? " plays a folder of it" : " plays no MEGA folder"));
    if (path && connected()) startWorker(false);
}

std::optional<mm::fs::path> songsFolderFor(mm::Game game) {
    std::lock_guard lock(st().mutex);
    const auto& a = st().assigned;
    auto it = a.find(std::string(mm::gameInfo(game).key));
    if (it == a.end()) it = a.find("compendium");
    if (it == a.end()) return std::nullopt;
    return songsDir(it->second);
}

uint64_t downloadedBytes() {
    uint64_t total = 0;
    std::error_code ec;
    for (mm::fs::recursive_directory_iterator it(songsRoot(), ec), end; it != end; it.increment(ec))
        if (it->is_regular_file(ec)) total += it->file_size(ec);
    return total;
}

void deleteDownloaded() {
    mm::removeTree(songsRoot());
    mm::log::info("MEGA: downloaded songs deleted");
}

}  // namespace app::megamusic
