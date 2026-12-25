// compcli: the manager's core on a computer, for testing mods and archives.
//
//   compcli list <file.cpk>                 files in a CPK
//   compcli extract <file.cpk> <folder>     unpack a CPK
//   compcli pack <folder> <out.cpk>         pack a folder (its paths become the CPK's)
//   compcli detect <archive|folder>         what a mod archive holds and where it would go
//   compcli install <sd root> <archive>     install into a fake SD card (all options, on)
//   compcli status <sd root>                the mods installed there and the built archive
//   compcli unpack <archive> <folder>       unpack a zip / 7z / rar, as the app does
//   compcli build <sd root>                 build the installed mods' archive again
//
// With $MM_GAME_ROMFS_P5R set to a copy of the game's romfs (its CPK/ folder), install and build
// read the game's files from it, as the app does when opened from the game; $MM_GAME_LANGUAGE
// (EN, ES, FR…) is the language the game is played in (EN if unset).

#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>

#include "adapt.hpp"
#include "archive.hpp"
#include "cpk.hpp"
#include "gamefiles.hpp"
#include "installer.hpp"
#include "library.hpp"
#include "log.hpp"
#include "tblpatch.hpp"

using namespace mm;

namespace {

// The game's files from $MM_GAME_ROMFS_P5R, as the app reads them when opened from the game.
struct GameCopy {
    std::shared_ptr<GameFileList> list;
    std::map<std::string, std::pair<fs::path, cpk::Entry>> byPath;  // pathKey -> CPK and entry
};

std::unique_ptr<GameCopy> readGameCopy(const fs::path& dataDir) {
    const char* root = std::getenv("MM_GAME_ROMFS_P5R");
    if (!root) return nullptr;
    auto g = std::make_unique<GameCopy>();
    std::vector<std::string> paths;
    for (const auto& e : fs::directory_iterator(fs::path(root) / "CPK")) {
        auto name = e.path().filename().string();
        if (!endsWithI(name, ".cpk") || iequals(name, "PATCH1.CPK")) continue;
        for (auto& entry : cpk::read(e.path()).entries) {
            paths.push_back(entry.path());
            auto key = cpk::pathKey(entry.path());
            g->byPath.emplace(key, std::make_pair(e.path(), std::move(entry)));
        }
    }
    auto listFile = dataDir / "original" / "p5r" / "files.txt";
    GameFileList::save(listFile, paths);
    g->list = std::make_shared<GameFileList>();
    g->list->load(listFile);
    return g;
}

void useGameCopy(Library& lib, GameCopy* g) {
    const char* lang = std::getenv("MM_GAME_LANGUAGE");
    lib.setGameLanguage(Game::P5R, lang ? lang : "EN");
    if (!g) return;
    auto list = g->list;
    lib.setPathResolver([list](const std::string& p) { return list->resolve(p); });
    lib.setGameFileList(list);
    lib.setOriginalReader([g](const std::string& path, const fs::path& dest) {
        auto it = g->byPath.find(cpk::pathKey(path));
        if (std::getenv("COMPCLI_TRACE")) std::cerr << "game file " << path << (it == g->byPath.end() ? ": none\n" : "\n");
        if (it == g->byPath.end()) return false;
        fs::create_directories(dest.parent_path());
        cpk::extract(it->second.first, it->second.second, dest);
        return true;
    });
}

}  // namespace

static int usage() {
    std::cerr << "usage: compcli list|extract|pack|detect|install|status …\n";
    return 2;
}

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    std::string cmd = argv[1];
    try {
        if (cmd == "list") {
            auto info = cpk::read(argv[2]);
            std::cout << info.entries.size() << " files, mode " << info.mode << ", align " << info.align << ", built by "
                      << (info.tool.empty() ? "?" : info.tool) << "\n";
            for (const auto& e : info.entries)
                std::cout << e.path() << "  " << e.size << (e.compressed() ? " (compressed " + std::to_string(e.storedSize) + ")" : "")
                          << "\n";
        } else if (cmd == "extract" && argc >= 4) {
            auto files = cpk::extractAll(argv[2], argv[3]);
            std::cout << files.size() << " files\n";
        } else if (cmd == "pack" && argc >= 4) {
            std::vector<cpk::Source> src;
            fs::path root = argv[2];
            for (const auto& e : fs::recursive_directory_iterator(root))
                if (e.is_regular_file()) src.push_back({fs::relative(e.path(), root).generic_string(), e.path(), {}, {}});
            cpk::BuildOptions opts;
            if (const char* t = std::getenv("COMPCLI_TOOL")) opts.tool = t;  // as if another program built it
            auto r = cpk::build(argv[3], src, opts);
            std::cout << r.files << " files, " << formatSize(r.bytes) << "\n";
        } else if (cmd == "unpack" && argc >= 4) {
            extractArchive(argv[2], argv[3]);
            extractNestedArchives(argv[3]);
        } else if (cmd == "detect") {
            auto work = fs::temp_directory_path() / "compcli-detect";
            auto game = readGameCopy(work.string() + "-data");
            PathResolver resolve;
            if (game) resolve = [l = game->list](const std::string& p) { return l->resolve(p); };
            auto prep = prepareArchive(argv[2], work, Game::P5R, resolve);
            const auto& l = prep.layout;
            if (!l.problem.empty()) std::cout << "can't install: " << l.problem << "\n";
            for (const auto& w : l.warnings) std::cout << "warning: " << w << "\n";
            for (const auto& v : l.variants) {
                std::cout << "option \"" << v.name << "\" (" << formatName(v.format) << "): " << v.files.size()
                          << " files, " << v.cpks.size() << " CPKs, " << v.sdFiles.size() << " SD card files\n";
                for (const auto& f : v.files) std::cout << "  cpk  " << f.cpkPath << "\n";
                for (const auto& c : v.cpks) std::cout << "  cpk  " << c.cpk.filename().string() << " (" << c.files << " files)\n";
                for (const auto& s : v.sdFiles) std::cout << "  sd   " << s.target << "\n";
                for (const auto& n : v.notes) std::cout << "  note " << n << "\n";
            }
            removeTree(work);
        } else if (cmd == "install" && argc >= 4) {
            fs::path sd = argv[2];
            log::open(sd / "switch/Compendium/log.txt");  // like the app
            Library lib(sd, sd / "switch/Compendium");
            auto game = readGameCopy(sd / "switch/Compendium");
            useGameCopy(lib, game.get());
            lib.load();
            auto work = sd / "switch/Compendium/work/cli";
            PathResolver resolve;
            if (game) resolve = [l = game->list](const std::string& p) { return l->resolve(p); };
            auto prep = prepareArchive(argv[3], work, Game::P5R, resolve);
            if (prep.layout.variants.empty()) throw std::runtime_error(prep.layout.problem);
            std::vector<size_t> all;
            for (size_t i = 0; i < prep.layout.variants.size(); ++i) all.push_back(i);
            ModRecord rec;
            rec.id = "local-" + slugify(fs::path(argv[3]).stem().string());
            rec.name = fs::path(argv[3]).stem().string();
            rec.notes = installNotes(prep.layout, all);
            rec.format = formatName(prep.layout.variants[0].format);
            lib.add(rec, mergeVariants(prep.layout, all), true);
            removeTree(work);
            std::cout << "installed " << rec.id << "\n";
        } else if (cmd == "build") {
            fs::path sd = argv[2];
            log::open(sd / "switch/Compendium/log.txt");
            Library lib(sd, sd / "switch/Compendium");
            auto game = readGameCopy(sd / "switch/Compendium");
            useGameCopy(lib, game.get());
            lib.load();
            if (game) {
                std::vector<std::string> tables;
                for (const char* t : {"AICALC", "ELSAI", "ENCOUNT", "EXIST", "ITEM", "PERSONA", "PLAYER", "SKILL", "TALKINFO", "UNIT", "VISUAL"})
                    tables.push_back(tbl::tablePath(t, "BASE"));
                for (const auto& l : adapt::languageFolders()) tables.push_back(tbl::tablePath("NAME", l));
                lib.keepOriginals(Game::P5R, tables);
            }
            lib.rebuild(Game::P5R);
            std::cout << "built\n";
        } else if (cmd == "status") {
            fs::path sd = argv[2];
            Library lib(sd, sd / "switch/Compendium");
            lib.load();
            for (const auto* m : lib.mods(Game::P5R))
                std::cout << (m->enabled ? "[on]  " : "[off] ") << m->priority << "  " << m->name << "  (" << m->cpkFiles.size()
                          << " files, " << m->bundles.size() << " CPKs)\n";
            const auto& s = lib.buildStatus(Game::P5R);
            std::cout << "built: " << (s.target.empty() ? "nothing" : s.target) << ", " << s.files << " files, "
                      << formatSize(s.bytes) << (s.missingOriginals ? " (without the game's own PATCH1 files)" : "") << "\n";
            for (const auto& c : lib.conflicts(Game::P5R))
                std::cout << "conflict: " << c.path << (c.combined ? " (put together)" : " (" + c.modIds[0] + " wins)") << "\n";
            for (const auto* m : lib.mods(Game::P5R))
                for (const auto& n : m->buildNotes) std::cout << "build note (" << m->name << "): " << n << "\n";
            if (s.waitingForGameFiles) std::cout << "waiting for some of the game's own files\n";
        } else {
            return usage();
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
