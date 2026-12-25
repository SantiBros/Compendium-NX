#include "adapt.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>

#include "log.hpp"
#include "pak.hpp"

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

fs::path storedPath(const std::string& cpkPath) {
    fs::path out;
    for (const auto& part : pathParts(fs::path(cpkPath))) out /= fatSafeName(part);
    return out;
}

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
                ++fromCount[toUpper(c.carriedFrom.substr(0, c.carriedFrom.find('/')))];
                copies.push_back(std::move(c));
            }
            for (const auto& [from, n] : fromCount)
                addNote(p, owner,
                        "Made for the game in " + languageName(from) + ": " + plural(n, "file is", "files are") +
                            " also used with the game in " + languageName(G) + " (its text stays in " + languageName(from) +
                            ").");
        }
        inputs.insert(inputs.end(), copies.begin(), copies.end());
    }

    // 2. Patches, lowest owner first; in each mod, .tblpatch files before .tbp files (as Aemulus).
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
        for (const auto& n : job.needs) p.needed.insert(n);
        p.jobs.push_back(job);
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

    // 3. Files inside containers, and containers several mods bring whole.
    if (!game.find) return (p.inputs = std::move(inputs), p);
    struct Entry {
        std::string path;
        int owner;
        std::string carriedFrom;
        bool local;  // a file on disk (not a CPK entry)
        fs::path file;
    };
    std::vector<Entry> entries;  // what the archive will have once the jobs above have run
    {
        std::set<std::string> replaced;
        for (const auto& j : p.jobs) replaced.insert(key(j.path));
        for (const auto& in : inputs)
            if (!replaced.count(key(in.source.path)))
                entries.push_back({in.source.path, in.owner, in.carriedFrom, !in.source.fromArchive(), in.source.file});
        for (const auto& j : p.jobs) entries.push_back({j.path, j.owner, "", false, {}});
    }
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
        if (folder.empty() || folder == "patch1") continue;
        auto spelled = game.find(e.path);
        if (!spelled.empty()) {
            if (!containerExt(spelled)) continue;
            if (e.local && extOf(spelled) == ".bin" && !pak::fileLooksLikePak(e.file)) continue;
            Job::Part pt{e.owner, e.path, "", ""};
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
            part(found, {e.owner, e.path, joinParts(parts, k, parts.size()), ""});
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
        for (const auto& pt : job.parts)
            if (!pt.diffBase.empty() && std::find(job.needs.begin(), job.needs.end(), pt.diffBase) == job.needs.end())
                job.needs.push_back(pt.diffBase);
        for (const auto& n : job.needs) p.needed.insert(n);
        p.jobs.push_back(std::move(job));
    }
    p.inputs = std::move(inputs);
    return p;
}

std::vector<Input> run(Plan& p, const GameView& game, const fs::path& workDir) {
    std::vector<Input> inputs = std::move(p.inputs);
    fs::create_directories(workDir);
    auto original = [&](const std::string& path) -> std::optional<std::vector<uint8_t>> {
        if (!game.original) return std::nullopt;
        auto f = game.original(path);
        if (!f) return std::nullopt;
        try {
            return toBytes(readFile(*f));
        } catch (const std::exception&) {
            return std::nullopt;
        }
    };
    auto findInput = [&](const std::string& path, int owner) -> long {
        auto k = key(path);
        for (size_t i = inputs.size(); i-- > 0;)
            if (inputs[i].owner == owner && key(inputs[i].source.path) == k) return long(i);
        return -1;
    };
    auto output = [&](const Job& job, const std::vector<uint8_t>& bytes, const std::set<size_t>& consumed) {
        auto file = workDir / storedPath(job.path);
        fs::create_directories(file.parent_path());
        writeFileAtomic(file, std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
        auto k = key(job.path);
        std::vector<Input> kept;
        for (size_t i = 0; i < inputs.size(); ++i)
            if (!consumed.count(i) && !(key(inputs[i].source.path) == k && inputs[i].owner >= kGameOwner))
                kept.push_back(std::move(inputs[i]));
        inputs = std::move(kept);
        Input out;
        out.source.path = job.path;
        out.source.file = file;
        out.owner = job.owner;
        inputs.push_back(std::move(out));
    };
    const std::string waiting =
        "Needs some of the game's own files to finish adapting; open the app from the game once (hold R while "
        "starting Persona 5 Royal) and it reads them.";

    for (auto& job : p.jobs) {
        try {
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
                    for (int o : owners) addNote(p, o, waiting + " (" + job.path + ")");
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

            // A container.
            auto orig = original(job.path);
            if (!orig) {
                std::set<size_t> drop;
                for (const auto& pt : job.parts) {
                    addNote(p, pt.owner, waiting + " (" + job.path + ")");
                    // A whole container copied from another language would hide every file of this language's: no.
                    if (!pt.diffBase.empty())
                        if (long i = findInput(pt.path, pt.owner); i >= 0) drop.insert(size_t(i));
                }
                std::vector<Input> kept;
                for (size_t i = 0; i < inputs.size(); ++i)
                    if (!drop.count(i)) kept.push_back(std::move(inputs[i]));
                inputs = std::move(kept);
                log::warn("waiting for the game's " + job.path + " to put mods' files in it");
                continue;
            }
            if (!pak::looksLikePak(*orig)) {
                log::info(job.path + " isn't a container; mods' copies are used as they are");
                continue;
            }
            pak::Pak origPak = pak::read(*orig);
            std::vector<uint8_t> result = *orig;
            bool resultIsPak = true;
            std::set<size_t> consumed;
            std::map<int, size_t> merged;
            for (const auto& pt : job.parts) {
                long idx = findInput(pt.path, pt.owner);
                if (idx < 0) continue;
                auto bytes = readInput(inputs[size_t(idx)], workDir);
                if (pt.member.empty()) {
                    consumed.insert(size_t(idx));
                    if (!pak::looksLikePak(bytes)) {
                        result = std::move(bytes);  // not something to merge: it replaces what's below, as before
                        resultIsPak = false;
                        continue;
                    }
                    pak::Pak basePak = origPak;
                    if (!pt.diffBase.empty()) {
                        auto b = original(pt.diffBase);
                        if (!b || !pak::looksLikePak(*b)) {
                            addNote(p, pt.owner, waiting + " (" + pt.diffBase + ")");
                            continue;
                        }
                        basePak = pak::read(*b);
                    }
                    auto modPak = pak::read(bytes);
                    if (!resultIsPak) {
                        result = std::move(bytes);
                        resultIsPak = true;
                        continue;
                    }
                    size_t n = 0;
                    for (const auto& e : modPak.entries) {
                        auto* be = basePak.find(e.name);
                        if (be && be->data == e.data) continue;
                        std::string err;
                        if (pak::replaceMember(result, e.name, e.data, &err)) ++n;
                        else addNote(p, pt.owner, e.name + " couldn't be put in " + job.path + ": " + err + ".");
                    }
                    merged[pt.owner] += n;
                    if (!pt.diffBase.empty())
                        addNote(p, pt.owner, "The files it changes in " + pt.diffBase + " were put in " + job.path +
                                                 " too, keeping the rest of the game's " + languageName(splitLayer(job.path).first) +
                                                 " files.");
                } else {
                    if (!resultIsPak) {
                        addNote(p, pt.owner, pt.path + " couldn't be put in " + job.path + ": a mod replaces it with a file that isn't a container.");
                        continue;
                    }
                    std::string err;
                    if (pak::replaceMember(result, pt.member, bytes, &err)) {
                        consumed.insert(size_t(idx));
                        ++merged[pt.owner];
                    } else {
                        addNote(p, pt.owner, pt.path + " couldn't be put in " + job.path + ": " + err + ".");
                    }
                }
            }
            for (const auto& [owner, n] : merged)
                if (n) addNote(p, owner, plural(n, "file was", "files were") + " put inside the game's " + job.path + ".");
            output(job, result, consumed);
            log::info("built " + job.path + " with mods' files in it");
        } catch (const std::exception& e) {
            log::error("adapting " + job.path + ": " + e.what());
            std::set<int> owners;
            for (const auto& pt : job.parts) owners.insert(pt.owner);
            for (int o : job.tableOpOwners) owners.insert(o);
            for (const auto& o : job.binaryOps) owners.insert(o.owner);
            for (int o : owners) addNote(p, o, "Couldn't adapt " + job.path + ": " + e.what());
        }
    }
    return inputs;
}

}  // namespace mm::adapt
