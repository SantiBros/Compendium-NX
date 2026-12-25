#include "adapt.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>

#include "log.hpp"
#include "pak.hpp"
#include "spd.hpp"
#include "textloc.hpp"

namespace mm::adapt {

namespace {

const std::set<std::string> kLayerFolders = {"patch1", "base", "en", "fr", "it", "de", "es"};

std::string languageName(const std::string& folder) {
    auto f = toUpper(folder);
    if (f == "EN") return "English";
    if (f == "ES") return "Spanish";
    if (f == "FR") return "French";
    if (f == "IT") return "Italian";
    if (f == "DE") return "German";
    return f;
}

std::string extOf(const std::string& path) {
    auto slash = path.rfind('/');
    auto dot = path.rfind('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return {};
    return toLower(path.substr(dot));
}

bool containerExt(const std::string& path) { return pak::isContainerExtension(extOf(path)); }

std::string key(const std::string& path) { return cpk::pathKey(path); }

std::vector<uint8_t> toBytes(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

std::vector<uint8_t> readInput(const Input& in, const fs::path& workDir) {
    if (!in.source.fromArchive()) return toBytes(readFile(in.source.file));
    auto tmp = workDir / ".entry";
    cpk::extract(in.source.fromCpk, in.source.entry, tmp);
    auto bytes = toBytes(readFile(tmp));
    std::error_code ec;
    fs::remove(tmp, ec);
    return bytes;
}

std::string joinParts(const std::vector<std::string>& parts, size_t from, size_t to) {
    std::string out;
    for (size_t i = from; i < to; ++i) out += (out.empty() ? "" : "/") + parts[i];
    return out;
}

std::string plural(size_t n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); }

void addNote(Plan& p, int owner, const std::string& note) {
    if (owner < 0) return;
    auto& v = p.notes[owner];
    if (std::find(v.begin(), v.end(), note) == v.end()) v.push_back(note);
}

// Aemulus' binary patches: {"Version": 1, "Patches": [{"file": "BASE/…", "offset": 16, "data": "0A 0B"}]}.
struct BinaryPatch {
    std::string file;
    int64_t offset = 0;
    std::vector<uint8_t> data;
};

bool parseHex(const std::string& s, std::vector<uint8_t>& out) {
    out.clear();
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        if (i >= s.size()) break;
        size_t j = i;
        while (j < s.size() && !std::isspace(static_cast<unsigned char>(s[j]))) ++j;
        auto t = s.substr(i, j - i);
        if (t.size() != 2 || !isHex(t)) return false;
        out.push_back(uint8_t(std::stoi(t, nullptr, 16)));
        i = j;
    }
    return true;
}

std::vector<BinaryPatch> parseBp(const std::string& text, std::vector<std::string>& warnings, const std::string& name) {
    std::vector<BinaryPatch> out;
    nlohmann::json j;
    try {
        j = nlohmann::json::parse(text);
    } catch (const std::exception&) {
        warnings.push_back(name + " isn't valid JSON");
        return out;
    }
    if (!j.is_object() || !j.contains("Version") || !j["Version"].is_number_integer() || j["Version"].get<int>() != 1) {
        warnings.push_back(name + " has a version the app doesn't know");
        return out;
    }
    if (!j.contains("Patches") || !j["Patches"].is_array()) return out;
    for (const auto& p : j["Patches"]) {
        BinaryPatch b;
        if (!p.is_object() || !p.contains("file") || !p["file"].is_string() || !p.contains("offset") ||
            !p["offset"].is_number_integer() || !p.contains("data") || !p["data"].is_string() ||
            !parseHex(p["data"].get<std::string>(), b.data) || p["offset"].get<int64_t>() < 0) {
            warnings.push_back("a patch in " + name + " is incomplete");
            continue;
        }
        b.file = p["file"].get<std::string>();
        std::replace(b.file.begin(), b.file.end(), '\\', '/');
        while (!b.file.empty() && b.file.front() == '/') b.file.erase(b.file.begin());
        b.offset = p["offset"].get<int64_t>();
        out.push_back(std::move(b));
    }
    return out;
}

// The input the game reads for a file: of those at `path` or at PATCH1/<the same>, the highest owner's (PATCH1/
// first when they're even). Returns its index or -1.
long topInput(const std::vector<Input>& inputs, const std::string& path) {
    auto [folder, rest] = splitLayer(path);
    const auto k = key(path);
    const auto kp = folder.empty() || folder == "patch1" ? std::string() : "patch1/" + rest;
    long best = -1;
    for (size_t i = 0; i < inputs.size(); ++i) {
        auto ik = key(inputs[i].source.path);
        bool atPath = ik == k, atPatch = !kp.empty() && ik == kp;
        if (!atPath && !atPatch) continue;
        if (best < 0 || inputs[i].owner > inputs[size_t(best)].owner ||
            (inputs[i].owner == inputs[size_t(best)].owner && atPatch))
            best = long(i);
    }
    return best;
}

// A container member's name to compare by: "../../INIT/x.bmd" and "init/x.bmd" are the same file.
std::string memberKey(std::string name) {
    std::replace(name.begin(), name.end(), '\\', '/');
    while (name.rfind("../", 0) == 0) name.erase(0, 3);
    return toLower(name);
}

std::string fileNameOf(const std::string& path) {
    auto slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

std::string folderOf(const std::string& path) { return toUpper(path.substr(0, path.find('/'))); }

std::string number(size_t n) {
    auto s = std::to_string(n);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return s;
}

// What the build put in the player's language, per mod and kind, for its notes.
struct Tally {
    size_t files = 0, fromGame = 0, fromMod = 0, failed = 0, waiting = 0, fontsLeftOut = 0;  // files: fonts that fit
    size_t already = 0;      // files already in the player's language
    std::string from;        // the mod's language folder
    std::string firstFail;   // a file and why
};

}  // namespace

const std::vector<std::string>& languageFolders() {
    static const std::vector<std::string> v = {"EN", "FR", "IT", "DE", "ES"};
    return v;
}

std::string languageFolder(const std::string& code) {
    auto c = toUpper(code);
    for (const auto& f : languageFolders())
        if (c == f) return f;
    return "EN";
}

std::pair<std::string, std::string> splitLayer(const std::string& path) {
    std::string l = toLower(path);
    std::replace(l.begin(), l.end(), '\\', '/');
    auto slash = l.find('/');
    if (slash == std::string::npos || !kLayerFolders.count(l.substr(0, slash))) return {"", l};
    return {l.substr(0, slash), l.substr(slash + 1)};
}

Plan plan(std::vector<Input> inputs, const std::vector<PatchFile>& patches, const GameView& game) {
    Plan p;
    const std::string G = languageFolder(game.language);
    const std::string g = toLower(G);

    // 0. Text, names, tables and sprites a mod put in PATCH1/ (read before any language's folder, so whatever the
    //    language), where the game has them per language: made for the English game (the one mods are made for;
    //    one already in the player's language is told apart when it's localized). They go in EN/, where the
    //    English game reads them all the same, and get the player's language's copy below. Not when the game's
    //    own update has the file in PATCH1/, which would come before them.
    if (game.copyLanguages && game.find && G != "EN") {
        std::map<int, std::set<std::string>> own;  // owner -> paths it has
        for (const auto& in : inputs)
            if (in.owner >= 0) own[in.owner].insert(key(in.source.path));
        std::map<int, size_t> moved;
        for (auto& in : inputs) {
            if (in.owner < 0) continue;
            auto [folder, rest] = splitLayer(in.source.path);
            if (folder != "patch1") continue;
            const auto kind = loc::kindOf(in.source.path);
            if (kind == loc::Kind::None || kind == loc::Kind::Font) continue;
            auto en = game.find("EN/" + rest);
            if (en.empty() || game.find(G + "/" + rest).empty() || !game.find(in.source.path).empty()) continue;
            if (own[in.owner].count(key(en)) || own[in.owner].count(key(G + "/" + rest))) continue;
            in.source.path = en;
            ++moved[in.owner];
        }
        for (const auto& [owner, n] : moved)
            addNote(p, owner, plural(n, "of its files in PATCH1/ (which every language reads) is", "of its files in PATCH1/ "
                                     "(which every language reads) are") +
                                  " text, names or pictures of the English game: used for English, and put in " +
                                  languageName(G) + " like its other files.");
    }

    // 1. Copies for the game's language.
    if (game.copyLanguages) {
        // owner -> rest -> language folder -> input
        std::map<int, std::map<std::string, std::map<std::string, size_t>>> have;
        for (size_t i = 0; i < inputs.size(); ++i) {
            if (inputs[i].owner < 0) continue;
            auto [folder, rest] = splitLayer(inputs[i].source.path);
            if (folder.empty() || folder == "patch1" || folder == "base") continue;
            have[inputs[i].owner][rest][folder] = i;
        }
        std::vector<Input> copies;
        for (const auto& [owner, rests] : have) {
            std::map<std::string, size_t> fromCount;
            for (const auto& [rest, folders] : rests) {
                if (folders.count(g)) continue;
                size_t from = SIZE_MAX;
                for (const auto& f : languageFolders())
                    if (auto it = folders.find(toLower(f)); it != folders.end()) {
                        from = it->second;
                        break;
                    }
                if (from == SIZE_MAX) continue;
                Input c = inputs[from];
                c.carriedFrom = c.source.path;
                c.source.path = G + c.source.path.substr(c.source.path.find('/'));
                // A font is told about once the build knows whether it fits (run()).
                if (loc::kindOf(c.source.path) != loc::Kind::Font)
                    ++fromCount[toUpper(c.carriedFrom.substr(0, c.carriedFrom.find('/')))];
                copies.push_back(std::move(c));
            }
            for (const auto& [from, n] : fromCount)
                addNote(p, owner,
                        "Made for the game in " + languageName(from) + ": " + plural(n, "file is", "files are") +
                            " also used with the game in " + languageName(G) + ".");
        }
        inputs.insert(inputs.end(), copies.begin(), copies.end());
    }

    // 2. Patches, lowest owner first; in each mod, .tblpatch files before .tbp files (as Aemulus).
    std::vector<Job> patchJobs;
    std::vector<PatchFile> sorted = patches;
    std::stable_sort(sorted.begin(), sorted.end(), [](const PatchFile& a, const PatchFile& b) {
        if (a.owner != b.owner) return a.owner < b.owner;
        int ra = endsWithI(a.name, ".tblpatch") ? 0 : 1, rb = endsWithI(b.name, ".tblpatch") ? 0 : 1;
        if (ra != rb) return ra < rb;
        return toLower(a.name) < toLower(b.name);
    });
    std::map<std::string, Job> tableJobs;   // by table
    std::map<std::string, Job> binaryJobs;  // by path key
    std::vector<std::string> tableOrder, binaryOrder;
    for (const auto& pf : sorted) {
        std::vector<uint8_t> contents;
        try {
            contents = toBytes(readFile(pf.file));
        } catch (const std::exception&) {
            addNote(p, pf.owner, pf.name + " couldn't be read.");
            continue;
        }
        if (endsWithI(pf.name, ".bp")) {
            std::vector<std::string> w;
            for (auto& b : parseBp(std::string(contents.begin(), contents.end()), w, pf.name)) {
                auto [folder, rest] = splitLayer(b.file);
                if (folder.empty()) {
                    addNote(p, pf.owner, "A binary patch in " + pf.name + " is for " + b.file +
                                             ", which isn't in the game's CPK folders (BASE, EN…); it was left out.");
                    continue;
                }
                auto k = key(b.file);
                auto& job = binaryJobs[k];
                if (job.path.empty()) {
                    job.kind = Job::Kind::Binary;
                    job.path = b.file;
                    binaryOrder.push_back(k);
                }
                job.binaryOps.push_back({pf.owner, pf.name, b.offset, std::move(b.data)});
            }
            for (const auto& x : w) addNote(p, pf.owner, x + ".");
            continue;
        }
        std::vector<std::string> w;
        auto ops = tbl::parseFile(pf.name, contents, w);
        for (const auto& x : w) addNote(p, pf.owner, "In " + pf.name + ": " + x + ".");
        for (auto& op : ops) {
            auto& job = tableJobs[op.table];
            if (job.table.empty()) {
                job.kind = Job::Kind::Table;
                job.table = op.table;
                job.path = tbl::tablePath(op.table, G);
                tableOrder.push_back(op.table);
            }
            job.tableOps.push_back(std::move(op));
            job.tableOpOwners.push_back(pf.owner);
            job.tableOpNames.push_back(pf.name);
        }
    }
    auto settle = [&](Job& job, int opsTop) {
        long top = topInput(inputs, job.path);
        if (top >= 0) {
            job.basePath = inputs[size_t(top)].source.path;
            job.baseOwner = inputs[size_t(top)].owner;
            job.path = job.basePath;
        } else {
            job.needs.push_back(job.path);
        }
        job.owner = std::max(opsTop, job.baseOwner);
        patchJobs.push_back(job);
    };
    for (const auto& t : tableOrder) {
        auto& job = tableJobs[t];
        settle(job, *std::max_element(job.tableOpOwners.begin(), job.tableOpOwners.end()));
    }
    for (const auto& k : binaryOrder) {
        auto& job = binaryJobs[k];
        int top = kGameOwner;
        for (const auto& o : job.binaryOps) top = std::max(top, o.owner);
        settle(job, top);
    }
    auto finish = [&](std::vector<Job> jobs) {
        for (auto& j : jobs) {
            for (const auto& n : j.needs) p.needed.insert(n);
            p.jobs.push_back(std::move(j));
        }
    };
    if (!game.find) {
        finish(std::move(patchJobs));
        p.inputs = std::move(inputs);
        return p;
    }

    // 3. Files made for another language, in the game's: their text, names and sprites (and whether a font fits).
    std::vector<Job> localizeJobs;
    for (const auto& in : inputs) {
        if (in.owner < 0 || in.carriedFrom.empty()) continue;
        if (loc::kindOf(in.source.path) == loc::Kind::None) continue;
        auto [folder, rest] = splitLayer(in.source.path);
        auto spelled = game.find(in.source.path);
        if (!spelled.empty() && containerExt(spelled)) continue;
        auto shown = spelled.empty() ? game.find("BASE/" + rest) : spelled;
        auto from = game.find(in.carriedFrom);
        if (shown.empty() || from.empty()) continue;  // a file of the mod's own, or inside a container (step 5)
        Job j;
        j.kind = Job::Kind::Localize;
        j.path = in.source.path;
        j.owner = in.owner;
        j.gameFile = shown;
        Job::Part pt;
        pt.owner = in.owner;
        pt.path = in.source.path;
        pt.carriedFrom = from;
        j.parts.push_back(pt);
        j.needs = {from, shown};
        localizeJobs.push_back(std::move(j));
    }

    // What the archive will have once the jobs above have run.
    struct Entry {
        std::string path;
        int owner;
        std::string carriedFrom;
        bool local;  // a file on disk (not a CPK entry)
        fs::path file;
    };
    std::vector<Entry> entries;
    {
        std::set<std::string> replaced;
        for (const auto& j : patchJobs) replaced.insert(key(j.path));
        for (const auto& in : inputs)
            if (!replaced.count(key(in.source.path)))
                entries.push_back({in.source.path, in.owner, in.carriedFrom, !in.source.fromArchive(), in.source.file});
        for (const auto& j : patchJobs) entries.push_back({j.path, j.owner, "", false, {}});
    }

    // 4. Files several mods bring, and loose textures and sprites for a sprite file: put together.
    std::vector<Job> mergeJobs;
    {
        std::map<std::string, Job> byFile;
        std::vector<std::string> order;
        auto job = [&](const std::string& file) -> Job& {
            auto k = key(file);
            auto& j = byFile[k];
            if (j.path.empty()) {
                j.kind = Job::Kind::Merge;
                j.path = file;
                order.push_back(k);
            }
            return j;
        };
        for (const auto& e : entries) {
            if (e.owner < 0) continue;
            auto [folder, rest] = splitLayer(e.path);
            if (folder != g && folder != "base") continue;  // what the game reads (PATCH1/ files aren't merged)
            auto spelled = game.find(e.path);
            if (!spelled.empty()) {
                if (loc::mergeable(spelled) && !containerExt(spelled)) job(spelled).parts.push_back({e.owner, e.path, "", "", "", ""});
                continue;
            }
            // "<folder>/X/tex_3.dds" or "<folder>/X.SPD/tex_3.dds": for the game's <folder>/X.SPD.
            auto name = fileNameOf(e.path);
            if (!spd::isLooseName(name)) continue;
            auto dir = e.path.substr(0, e.path.size() - name.size());
            if (dir.size() < 2) continue;
            dir.pop_back();
            auto found = endsWithI(dir, ".spd") ? game.find(dir) : game.find(dir + ".SPD");
            if (found.empty()) continue;
            job(found).parts.push_back({e.owner, e.path, "", "", "", name});
        }
        for (const auto& k : order) {
            auto& j = byFile[k];
            std::set<int> wholeOwners;
            bool loose = false;
            for (const auto& pt : j.parts) {
                if (pt.loose.empty()) wholeOwners.insert(pt.owner);
                else loose = true;
            }
            if (wholeOwners.size() < 2 && !loose) continue;
            std::stable_sort(j.parts.begin(), j.parts.end(), [](const Job::Part& a, const Job::Part& b) {
                if (a.owner != b.owner) return a.owner < b.owner;
                return a.loose.empty() && !b.loose.empty();  // a mod's whole file before its loose pieces
            });
            j.owner = j.parts.back().owner;
            j.needs.push_back(j.path);
            mergeJobs.push_back(std::move(j));
        }
    }

    // 5. Files inside containers, and containers several mods bring whole.
    std::vector<Job> containerJobs;
    std::map<std::string, Job> containers;
    std::vector<std::string> containerOrder;
    auto part = [&](const std::string& container, Job::Part pt) {
        auto k = key(container);
        auto& job = containers[k];
        if (job.path.empty()) {
            job.kind = Job::Kind::Container;
            job.path = container;
            containerOrder.push_back(k);
        }
        job.parts.push_back(std::move(pt));
    };
    for (const auto& e : entries) {
        if (e.owner < 0) continue;
        auto [folder, rest] = splitLayer(e.path);
        if (folder != g && folder != "base") continue;  // what the game reads: other languages' folders it doesn't
        auto spelled = game.find(e.path);
        if (!spelled.empty()) {
            if (!containerExt(spelled)) continue;
            if (e.local && extOf(spelled) == ".bin" && !pak::fileLooksLikePak(e.file)) continue;
            Job::Part pt{e.owner, e.path, "", "", "", ""};
            if (!e.carriedFrom.empty()) {
                auto from = game.find(e.carriedFrom);
                pt.diffBase = from.empty() ? e.carriedFrom : from;
            }
            part(spelled, pt);
            continue;
        }
        // Not a file of the game: inside one of its containers? The deepest folder that is one.
        auto parts = pathParts(fs::path(e.path));
        if (parts.size() < 3) continue;
        for (size_t k = parts.size() - 1; k >= 2; --k) {
            auto prefix = joinParts(parts, 0, k);
            std::string found;
            if (containerExt(prefix)) found = game.find(prefix);  // "…/init_free.bin/…", as FEmulator's folders
            for (const char* x : {".PAK", ".BIN", ".PAC", ".ARC"})
                if (found.empty()) found = game.find(prefix + x);
            if (found.empty()) continue;
            Job::Part pt{e.owner, e.path, joinParts(parts, k, parts.size()), "", "", ""};
            const auto kind = loc::kindOf(e.path);
            if (!e.carriedFrom.empty() && kind != loc::Kind::None && kind != loc::Kind::Font) pt.carriedFrom = e.carriedFrom;
            part(found, pt);
            break;
        }
    }
    for (const auto& k : containerOrder) {
        auto& job = containers[k];
        size_t whole = 0;
        bool member = false, carried = false;
        for (const auto& pt : job.parts) {
            if (pt.member.empty()) ++whole;
            else member = true;
            if (!pt.diffBase.empty()) carried = true;
        }
        if (!member && whole < 2 && !carried) continue;  // one mod's container, as it is
        std::stable_sort(job.parts.begin(), job.parts.end(), [](const Job::Part& a, const Job::Part& b) {
            if (a.owner != b.owner) return a.owner < b.owner;
            return a.member.empty() && !b.member.empty();  // a mod's whole container before its loose files
        });
        job.owner = job.parts.back().owner;
        job.needs.push_back(job.path);
        for (const auto& pt : job.parts) {
            for (const auto* n : {&pt.diffBase, &pt.carriedFrom})
                if (!n->empty() && std::find(job.needs.begin(), job.needs.end(), *n) == job.needs.end()) job.needs.push_back(*n);
        }
        containerJobs.push_back(std::move(job));
    }
    finish(std::move(localizeJobs));
    finish(std::move(patchJobs));
    finish(std::move(mergeJobs));
    finish(std::move(containerJobs));
    p.inputs = std::move(inputs);
    return p;
}

std::vector<Input> run(Plan& p, const GameView& game, const fs::path& workDir) {
    const std::string G = languageFolder(game.language);
    std::vector<Input> inputs = std::move(p.inputs);
    std::vector<char> dead(inputs.size(), 0);
    // (path key, owner) -> the input, the latest one; path key -> every input there.
    std::map<std::pair<std::string, int>, size_t> at;
    std::map<std::string, std::vector<size_t>> byKey;
    auto index = [&](size_t i) {
        auto k = key(inputs[i].source.path);
        at[{k, inputs[i].owner}] = i;
        byKey[k].push_back(i);
    };
    for (size_t i = 0; i < inputs.size(); ++i) index(i);
    fs::create_directories(workDir);
    auto original = [&](const std::string& path) -> std::optional<std::vector<uint8_t>> {
        if (!game.original || path.empty()) return std::nullopt;
        auto f = game.original(path);
        if (!f) return std::nullopt;
        try {
            return toBytes(readFile(*f));
        } catch (const std::exception&) {
            return std::nullopt;
        }
    };
    auto findInput = [&](const std::string& path, int owner) -> long {
        auto it = at.find({key(path), owner});
        if (it == at.end() || dead[it->second]) return -1;
        return long(it->second);
    };
    size_t outputs = 0;
    // The job's result in place of what was at its path (and of the inputs it used); a Localize job's only in place
    // of the one mod's file it changed.
    auto output = [&](const Job& job, const std::vector<uint8_t>& bytes, const std::set<size_t>& consumed) {
        // Its own file: two jobs can make the same path (two mods' copies, then those put together).
        const size_t n = outputs++;
        auto file = workDir / std::to_string(n / 500) / (std::to_string(n) + "-" + fatSafeName(fileNameOf(job.path)));
        fs::create_directories(file.parent_path());
        writeFileAtomic(file, std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
        for (size_t i : consumed) dead[i] = 1;
        if (job.kind != Job::Kind::Localize)
            for (size_t i : byKey[key(job.path)])
                if (inputs[i].owner >= kGameOwner) dead[i] = 1;
        Input out;
        out.source.path = job.path;
        out.source.file = file;
        out.owner = job.owner;
        inputs.push_back(std::move(out));
        dead.push_back(0);
        index(inputs.size() - 1);
    };
    const std::string waiting =
        "Needs some of the game's own files to finish adapting; open the app from the game once (hold R while "
        "starting Persona 5 Royal) and it reads them.";
    // Files a mod's changes wait for, and files that couldn't be adapted: one note per mod, with an example.
    std::map<int, std::pair<size_t, std::string>> waitingFor, failedJobs, notMerged;
    auto count = [](std::map<int, std::pair<size_t, std::string>>& m, int owner, const std::string& what) {
        auto& e = m[owner];
        if (!e.first++) e.second = what;
    };
    // A mod's file for a merge or a container; nothing if it can't be read (compressed some way the app doesn't know),
    // noted once per mod.
    std::map<int, std::pair<size_t, std::string>> unreadable;
    // Containers: per mod, how many of its files went in how many of them (and the first), and the ones made for
    // another language whose changes were put in the player's language's (and the first).
    struct InContainers {
        size_t files = 0, containers = 0;
        std::string first;
    };
    std::map<int, InContainers> putInside;
    std::map<int, std::pair<size_t, std::string>> carriedContainers;
    auto tryRead = [&](size_t idx) -> std::optional<std::vector<uint8_t>> {
        try {
            return readInput(inputs[idx], workDir);
        } catch (const std::exception& e) {
            count(unreadable, inputs[idx].owner, e.what());
            return std::nullopt;
        }
    };
    std::set<std::pair<std::string, int>> foreign;  // made for another language and still in it (path key, owner)
    std::map<std::pair<int, loc::Kind>, Tally> tallies;
    std::map<int, std::pair<size_t, std::vector<std::string>>> mergedFiles;  // owner -> files put together
    auto tally = [&](int owner, loc::Kind kind, const std::string& from) -> Tally& {
        auto& t = tallies[{owner, kind}];
        if (t.from.empty()) t.from = from;
        return t;
    };
    // A file made for another language in the game's. Nothing (noted in its tally) if it can't be done.
    auto localize = [&](int owner, const std::string& path, const std::vector<uint8_t>& mod, const std::vector<uint8_t>& inMod,
                        const std::vector<uint8_t>& inGame, const std::string& fromFolder) -> std::optional<std::vector<uint8_t>> {
        const auto kind = loc::kindOf(path);
        auto& t = tally(owner, kind, fromFolder);
        loc::Stats st;
        std::string why;
        auto out = loc::localize(kind, mod, inMod, inGame, fromFolder, G, st, &why);
        if (!out) {
            if (!t.failed++) t.firstFail = path + " (" + why + ")";
            return std::nullopt;
        }
        if (st.already) {
            t.already += st.already;
            return out;
        }
        ++t.files;
        t.fromGame += st.fromGame;
        t.fromMod += st.fromMod;
        return out;
    };

    for (auto& job : p.jobs) {
        try {
            if (job.kind == Job::Kind::Localize) {
                const auto& pt = job.parts[0];
                long idx = findInput(pt.path, pt.owner);
                if (idx < 0) continue;
                const auto kind = loc::kindOf(job.path);
                const auto fromFolder = folderOf(pt.carriedFrom);
                auto inMod = original(pt.carriedFrom), inGame = original(job.gameFile);
                if (!inMod || !inGame) {
                    ++tally(pt.owner, kind, fromFolder).waiting;
                    foreign.insert({key(job.path), pt.owner});
                    // A font made for another language could show the wrong letters: not until it's known to fit.
                    if (kind == loc::Kind::Font) dead[size_t(idx)] = 1;
                    continue;
                }
                if (kind == loc::Kind::Font) {
                    if (loc::fontFits(*inMod, *inGame)) {
                        ++tally(pt.owner, kind, fromFolder).files;
                    } else {
                        dead[size_t(idx)] = 1;
                        ++tally(pt.owner, kind, fromFolder).fontsLeftOut;
                        log::info("left out " + job.path + ": made for the game in " + languageName(fromFolder) +
                                  ", whose font differs from the " + languageName(G) + " one");
                    }
                    continue;
                }
                auto bytes = readInput(inputs[size_t(idx)], workDir);
                auto out = localize(pt.owner, job.path, bytes, *inMod, *inGame, fromFolder);
                if (!out) {
                    foreign.insert({key(job.path), pt.owner});
                    continue;
                }
                output(job, *out, {size_t(idx)});
                continue;
            }

            if (job.kind == Job::Kind::Table || job.kind == Job::Kind::Binary) {
                std::vector<uint8_t> base;
                long bi = job.basePath.empty() ? -1 : findInput(job.basePath, job.baseOwner);
                if (bi >= 0) {
                    base = readInput(inputs[size_t(bi)], workDir);
                } else if (auto o = original(job.path)) {
                    base = std::move(*o);
                } else {
                    std::set<int> owners;
                    if (job.kind == Job::Kind::Table) owners.insert(job.tableOpOwners.begin(), job.tableOpOwners.end());
                    for (const auto& o : job.binaryOps) owners.insert(o.owner);
                    for (int o : owners) count(waitingFor, o, job.path);
                    log::warn("waiting for the game's " + job.path + " to apply patches to it");
                    continue;
                }
                std::set<int> applied;
                if (job.kind == Job::Kind::Table) {
                    for (size_t i = 0; i < job.tableOps.size(); ++i) {
                        std::vector<std::string> w;
                        if (!tbl::apply(base, job.table, {job.tableOps[i]}, w)) {
                            addNote(p, job.tableOpOwners[i], job.table + ".TBL couldn't be read as a table; " +
                                                                 job.tableOpNames[i] + " wasn't applied.");
                            continue;
                        }
                        for (const auto& x : w) addNote(p, job.tableOpOwners[i], "In " + job.tableOpNames[i] + ": " + x + ".");
                        if (w.empty()) applied.insert(job.tableOpOwners[i]);
                    }
                    for (int o : applied)
                        addNote(p, o, "Table patches applied to " + job.table + ".TBL" +
                                          (job.baseOwner >= 0 && job.baseOwner != o ? " (on top of another mod's table)" : "") + ".");
                } else {
                    for (const auto& op : job.binaryOps) {
                        // Past the end: zeros up to it, as Aemulus.
                        if (uint64_t(op.offset) + op.data.size() > base.size()) base.resize(size_t(op.offset) + op.data.size(), 0);
                        std::copy(op.data.begin(), op.data.end(), base.begin() + long(op.offset));
                        applied.insert(op.owner);
                    }
                    for (int o : applied) addNote(p, o, "Binary patches applied to " + job.path + ".");
                }
                output(job, base, {});
                log::info("patched " + job.path);
                continue;
            }

            if (job.kind == Job::Kind::Merge) {
                auto orig = original(job.path);
                std::set<int> owners;
                for (const auto& pt : job.parts) owners.insert(pt.owner);
                if (!orig) {
                    for (int o : owners) count(waitingFor, o, job.path);
                    log::warn("waiting for the game's " + job.path + " to put mods' changes to it together");
                    continue;
                }
                std::vector<std::vector<uint8_t>> wholes;
                std::vector<int> wholeOwners;
                std::vector<spd::Loose> loose;
                std::vector<int> looseOwners;
                std::set<size_t> consumed;
                bool stillForeign = false, blocked = false;
                for (const auto& pt : job.parts) {
                    long idx = findInput(pt.path, pt.owner);
                    if (idx < 0) continue;
                    auto bytes = tryRead(size_t(idx));
                    if (!bytes) {
                        // Left as it is: below others, they're used over it; on top, nothing can go on it.
                        if (pt.owner == job.owner && pt.loose.empty()) blocked = true;
                        continue;
                    }
                    consumed.insert(size_t(idx));
                    if (pt.loose.empty()) {
                        wholes.push_back(std::move(*bytes));
                        wholeOwners.push_back(pt.owner);
                        if (foreign.count({key(pt.path), pt.owner})) stillForeign = true;
                    } else {
                        // The same name twice: the higher mod's.
                        auto n = toLower(pt.loose);
                        for (size_t i = 0; i < loose.size(); ++i)
                            if (toLower(loose[i].name) == n) {
                                loose.erase(loose.begin() + long(i));
                                looseOwners.erase(looseOwners.begin() + long(i));
                                break;
                            }
                        loose.push_back({pt.loose, std::move(*bytes)});
                        looseOwners.push_back(pt.owner);
                    }
                }
                if (blocked) {
                    // The highest mod's copy can't be read: it's used as it is, over the others'.
                    for (int o : owners)
                        if (o != job.owner) count(notMerged, o, job.path + " (the highest mod's copy can't be read)");
                    continue;
                }
                std::vector<uint8_t> result = *orig;
                if (wholes.size() >= 2 && !stillForeign) {
                    size_t changes = 0;
                    std::string why;
                    if (auto merged = loc::merge(job.path, *orig, wholes, changes, &why)) {
                        result = std::move(*merged);
                        for (int o : std::set<int>(wholeOwners.begin(), wholeOwners.end())) {
                            auto& m = mergedFiles[o];
                            if (m.first++ < 3) m.second.push_back(job.path);
                        }
                        log::info("put " + std::to_string(wholes.size()) + " mods' " + job.path + " together (" +
                                  std::to_string(changes) + " changes)");
                    } else {
                        result = wholes.back();
                        log::warn("couldn't put the mods' " + job.path + " together (" + why + "): the highest one's is used");
                        for (int o : std::set<int>(wholeOwners.begin(), wholeOwners.end()))
                            count(notMerged, o, job.path + " (" + why + ")");
                    }
                } else if (!wholes.empty()) {
                    result = wholes.back();
                }
                if (!loose.empty()) {
                    std::string why;
                    auto r = spd::patch(result, loose, &why);
                    if (!r) {
                        for (int o : std::set<int>(looseOwners.begin(), looseOwners.end()))
                            addNote(p, o, "Its textures and sprites for " + job.path + " couldn't be put in it (" + why + ").");
                    } else {
                        result = std::move(r->bytes);
                        std::map<int, size_t> n;
                        for (int o : looseOwners) ++n[o];
                        for (const auto& [o, count] : n)
                            addNote(p, o, plural(count, "texture or sprite was", "textures and sprites were") + " put in the game's " +
                                              job.path + ".");
                        for (const auto& s : r->skipped) addNote(p, looseOwners.back(), "Not put in " + job.path + ": " + s + ".");
                    }
                }
                output(job, result, consumed);
                continue;
            }

            // A container.
            auto orig = original(job.path);
            if (!orig) {
                for (const auto& pt : job.parts) {
                    count(waitingFor, pt.owner, job.path);
                    // A whole container copied from another language would hide every file of this language's: no.
                    if (!pt.diffBase.empty())
                        if (long i = findInput(pt.path, pt.owner); i >= 0) dead[size_t(i)] = 1;
                }
                log::warn("waiting for the game's " + job.path + " to put mods' files in it");
                continue;
            }
            if (!pak::looksLikePak(*orig)) {
                log::info(job.path + " isn't a container; mods' copies are used as they are");
                continue;
            }
            pak::Pak origPak = pak::read(*orig);
            auto origMember = [&](const pak::Pak& pk, const std::string& name) -> const pak::Entry* {
                const auto k = memberKey(name);
                for (const auto& e : pk.entries)
                    if (memberKey(e.name) == k) return &e;
                return nullptr;
            };
            std::vector<uint8_t> result = *orig;
            bool resultIsPak = true;
            std::set<size_t> consumed;
            std::map<int, size_t> merged;
            struct Change {
                int owner;
                std::string member;
                std::vector<uint8_t> data;
                long input;     // a loose file's input, used up once it's in
                bool foreign;   // still in another language
            };
            std::vector<Change> pending;
            bool blockedContainer = false;
            for (const auto& pt : job.parts) {
                long idx = findInput(pt.path, pt.owner);
                if (idx < 0) continue;
                auto read = tryRead(size_t(idx));
                if (!read) {
                    if (pt.member.empty() && pt.owner == job.owner) blockedContainer = true;
                    continue;  // left as it is
                }
                auto bytes = std::move(*read);
                if (pt.member.empty()) {
                    consumed.insert(size_t(idx));
                    if (!pak::looksLikePak(bytes)) {
                        result = std::move(bytes);  // not something to merge: it replaces what's below, as before
                        resultIsPak = false;
                        pending.clear();
                        continue;
                    }
                    pak::Pak basePak = origPak;
                    if (!pt.diffBase.empty()) {
                        auto b = original(pt.diffBase);
                        if (!b || !pak::looksLikePak(*b)) {
                            count(waitingFor, pt.owner, pt.diffBase);
                            continue;
                        }
                        basePak = pak::read(*b);
                    }
                    auto modPak = pak::read(bytes);
                    if (!resultIsPak) {
                        result = std::move(bytes);
                        resultIsPak = true;
                        pending.clear();
                        continue;
                    }
                    for (const auto& e : modPak.entries) {
                        auto* be = basePak.find(e.name);
                        if (be && be->data == e.data) continue;
                        Change c{pt.owner, e.name, e.data, -1, false};
                        // Made for another language: what it didn't change inside the file is the game's.
                        if (!pt.diffBase.empty() && be && loc::kindOf(e.name) != loc::Kind::None && loc::kindOf(e.name) != loc::Kind::Font) {
                            auto* ge = origMember(origPak, e.name);
                            auto out = ge ? localize(pt.owner, e.name, e.data, be->data, ge->data, folderOf(pt.diffBase))
                                          : std::nullopt;
                            if (out) c.data = std::move(*out);
                            else c.foreign = true;
                        }
                        pending.push_back(std::move(c));
                    }
                    if (!pt.diffBase.empty()) count(carriedContainers, pt.owner, pt.diffBase);
                } else {
                    if (!resultIsPak) {
                        addNote(p, pt.owner, pt.path + " couldn't be put in " + job.path + ": a mod replaces it with a file that isn't a container.");
                        continue;
                    }
                    Change c{pt.owner, pt.member, std::move(bytes), idx, false};
                    if (!pt.carriedFrom.empty()) {
                        auto inMod = original(pt.carriedFrom);
                        auto* ge = origMember(origPak, pt.member);
                        std::optional<std::vector<uint8_t>> out;
                        if (inMod && ge) out = localize(pt.owner, pt.path, c.data, *inMod, ge->data, folderOf(pt.carriedFrom));
                        else if (!inMod) ++tally(pt.owner, loc::kindOf(pt.path), folderOf(pt.carriedFrom)).waiting;
                        if (out) c.data = std::move(*out);
                        else c.foreign = true;
                    }
                    pending.push_back(std::move(c));
                }
            }
            if (blockedContainer) {
                for (const auto& pt : job.parts)
                    if (pt.owner != job.owner) count(notMerged, pt.owner, job.path + " (the highest mod's copy can't be read)");
                continue;
            }
            // Each file in the container: the one change, or several mods' put together (text, sprites).
            std::vector<std::string> order;
            std::map<std::string, std::vector<size_t>> byMember;
            for (size_t i = 0; i < pending.size(); ++i) {
                auto k = memberKey(pending[i].member);
                if (!byMember.count(k)) order.push_back(k);
                byMember[k].push_back(i);
            }
            for (const auto& k : order) {
                const auto& list = byMember[k];
                const auto& top = pending[list.back()];
                std::vector<uint8_t> data = top.data;
                std::set<int> owners;
                bool anyForeign = false;
                for (size_t i : list) owners.insert(pending[i].owner), anyForeign |= pending[i].foreign;
                if (owners.size() >= 2 && loc::mergeable(top.member) && !anyForeign) {
                    if (auto* oe = origMember(origPak, top.member)) {
                        std::vector<std::vector<uint8_t>> mods;
                        for (size_t i : list) mods.push_back(pending[i].data);
                        size_t changes = 0;
                        std::string why;
                        if (auto m = loc::merge(top.member, oe->data, mods, changes, &why)) {
                            data = std::move(*m);
                            for (int o : owners) {
                                auto& mf = mergedFiles[o];
                                if (mf.first++ < 3) mf.second.push_back(job.path + "/" + top.member);
                            }
                        } else {
                            log::warn("couldn't put the mods' " + top.member + " in " + job.path + " together (" + why + ")");
                        }
                    }
                }
                std::string err;
                if (pak::replaceMember(result, top.member, data, &err)) {
                    for (size_t i : list) {
                        if (pending[i].input >= 0) consumed.insert(size_t(pending[i].input));
                        ++merged[pending[i].owner];
                    }
                } else {
                    for (int o : owners) addNote(p, o, top.member + " couldn't be put in " + job.path + ": " + err + ".");
                }
            }
            for (const auto& [owner, n] : merged)
                if (n) {
                    auto& in = putInside[owner];
                    in.files += n;
                    if (!in.containers++) in.first = job.path;
                }
            output(job, result, consumed);
            log::info("built " + job.path + " with mods' files in it");
        } catch (const std::exception& e) {
            log::error("adapting " + job.path + ": " + e.what());
            std::set<int> owners;
            for (const auto& pt : job.parts) owners.insert(pt.owner);
            for (int o : job.tableOpOwners) owners.insert(o);
            for (const auto& o : job.binaryOps) owners.insert(o.owner);
            for (int o : owners) count(failedJobs, o, job.path + ": " + e.what());
        }
    }
    for (const auto& [owner, w] : waitingFor)
        addNote(p, owner, waiting + " (" + (w.first == 1 ? w.second : plural(w.first, "file", "files") + ", such as " + w.second) + ")");
    for (const auto& [owner, c] : carriedContainers)
        addNote(p, owner, "The files it changes in " + (c.first == 1 ? c.second : plural(c.first, "", "of the game's containers") +
                                                                               " (such as " + c.second + ")") +
                              " were put in the " + languageName(G) + (c.first == 1 ? " one" : " ones") +
                              " too, keeping the rest of the game's " + languageName(G) + " files.");
    for (const auto& [owner, in] : putInside)
        addNote(p, owner, plural(in.files, "file was", "files were") + " put inside " +
                              (in.containers == 1 ? "the game's " + in.first : plural(in.containers, "", "of the game's containers") +
                                                                                    " (such as " + in.first + ")") +
                              ".");
    for (const auto& [owner, f] : unreadable)
        addNote(p, owner, (f.first == 1 ? std::string("A file of it") : plural(f.first, "", "of its files")) +
                              " couldn't be read to put other mods' changes together with it (" + f.second +
                              "): used as the mod has " + (f.first == 1 ? "it." : "them."));
    for (const auto& [owner, f] : notMerged)
        addNote(p, owner, f.first == 1 ? "A file it shares with other mods couldn't be put together with theirs, so the highest mod's "
                                         "copy is used: " + f.second + "."
                                       : plural(f.first, "", "files it shares with other mods couldn't be put together with theirs, "
                                                             "so the highest mod's copies are used. For example: ") +
                                             f.second + ".");
    for (const auto& [owner, f] : failedJobs)
        addNote(p, owner, "Couldn't adapt " + (f.first == 1 ? f.second : plural(f.first, "file", "files") + ", such as " + f.second) +
                              (f.first == 1 ? "" : "; they're used as the mod has them") + ".");

    // What each mod got, in its notes.
    for (const auto& [k, t] : tallies) {
        const auto [owner, kind] = k;
        const auto from = languageName(t.from), to = languageName(G);
        if (kind == loc::Kind::Font) {
            if (t.fontsLeftOut)
                addNote(p, owner, "Its font was made for the game in " + from + ", and the game's " + to +
                                      " font has other letters in places (á, é, ñ…): it isn't used with the game in " + to +
                                      ", where it would show the wrong letters.");
            if (t.waiting)
                addNote(p, owner, waiting + " (its font: until then it isn't used with the game in " + to +
                                      ", where it could show the wrong letters)");
            if (t.files)
                addNote(p, owner, "Its font, made for the game in " + from + ", is used with the game in " + to +
                                      " too: the game's fonts for both are the same.");
            continue;
        }
        if (t.files) {
            const char* piece = kind == loc::Kind::Messages ? "dialog"
                                : kind == loc::Kind::Names  ? "name"
                                : kind == loc::Kind::Tables ? "entry"
                                                            : "texture";
            auto count = [&](size_t n, const char* one, const char* many) {
                std::string word = piece;
                if (n != 1) word = word == "entry" ? "entries" : word + "s";
                return number(n) + " " + word + " " + (n == 1 ? one : many);
            };
            std::string n = "In " + to + " (" + loc::what(kind) + "): in its " +
                            (t.files == 1 ? std::string("file") : number(t.files) + " files") + " made for the game in " + from +
                            ", " + count(t.fromGame, "is", "are") + " the game's own";
            if (t.fromMod)
                n += "; " + number(t.fromMod) + " the mod wrote or changed " + (t.fromMod == 1 ? "stays as it has it" : "stay as it has them");
            addNote(p, owner, n + ".");
        }
        if (t.already)
            addNote(p, owner, "In " + to + " (" + loc::what(kind) + "): " +
                                  plural(t.already, "file it has in the folder for", "files it has in the folder for") + " " +
                                  from + (t.already == 1 ? " is" : " are") + " already written in " + to +
                                  ", so " + (t.already == 1 ? "it is" : "they are") + " used as the mod has " +
                                  (t.already == 1 ? "it." : "them."));
        if (t.failed)
            addNote(p, owner, plural(t.failed, "file", "files") + " couldn't be put in " + to + " and stay in " + from +
                                  (t.failed == 1 ? ": " : ", such as ") + t.firstFail + ".");
        if (t.waiting)
            addNote(p, owner, waiting + " (" + plural(t.waiting, "file", "files") + " to put in " + to + ")");
    }
    for (const auto& [owner, m] : mergedFiles) {
        std::string list;
        for (size_t i = 0; i < m.second.size(); ++i) list += (i ? ", " : "") + m.second[i];
        if (m.first > m.second.size()) list += "…";
        addNote(p, owner, plural(m.first, "file it shares with other mods was", "files it shares with other mods were") +
                              " put together with theirs, keeping every mod's changes, as Aemulus does (" + list + ").");
    }

    std::vector<Input> out;
    out.reserve(inputs.size());
    for (size_t i = 0; i < inputs.size(); ++i)
        if (!dead[i]) out.push_back(std::move(inputs[i]));
    return out;
}

}  // namespace mm::adapt
