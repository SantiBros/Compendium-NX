#include "textloc.hpp"

#include <algorithm>

#include "atlusmsg.hpp"
#include "spd.hpp"
#include "tblpatch.hpp"
#include "util.hpp"

namespace mm::loc {

namespace {

std::string fileName(const std::string& path) {
    auto l = toLower(path);
    std::replace(l.begin(), l.end(), '\\', '/');
    auto slash = l.rfind('/');
    return slash == std::string::npos ? l : l.substr(slash + 1);
}

std::optional<std::vector<uint8_t>> localizeNames(const std::vector<uint8_t>& mod, const std::vector<uint8_t>& ml,
                                                  const std::vector<uint8_t>& gl, msg::Charset from, msg::Charset to,
                                                  Stats& stats, std::string* why) {
    auto fail = [&](const char* w) -> std::optional<std::vector<uint8_t>> {
        if (why) *why = w;
        return std::nullopt;
    };
    std::vector<tbl::NameSection> m, a, g;
    if (!tbl::readNames(mod, m)) return fail("the mod's NAME.TBL can't be read");
    if (!tbl::readNames(ml, a) || !tbl::readNames(gl, g)) return fail("the game's NAME.TBL can't be read");
    if (m.size() != a.size() || a.size() != g.size()) return fail("the tables have different sections");
    {
        // Already in the player's language: as it is (its names are that language's, in its charset).
        size_t asMod = 0, asGame = 0;
        for (size_t s = 0; s < m.size(); ++s)
            for (size_t i = 0; i < m[s].names.size(); ++i) {
                if (i < a[s].names.size() && m[s].names[i] == a[s].names[i]) ++asMod;
                if (i < g[s].names.size() && m[s].names[i] == g[s].names[i]) ++asGame;
            }
        if (asGame > asMod) {
            ++stats.already;
            return mod;
        }
    }
    for (size_t s = 0; s < m.size(); ++s) {
        auto& sec = m[s];
        // Names one after another, as the game's are; anything else is left as it is.
        uint32_t at = 0;
        bool sequential = sec.pointers.size() == sec.names.size();
        for (size_t i = 0; sequential && i < sec.names.size(); ++i) {
            sequential = sec.pointers[i] == at;
            at += uint32_t(sec.names[i].size()) + 1;
        }
        if (!sequential) return fail("its names aren't laid out as the game's are");
        for (size_t i = 0; i < sec.names.size(); ++i) {
            if (i < a[s].names.size() && i < g[s].names.size() && sec.names[i] == a[s].names[i]) {
                sec.names[i] = g[s].names[i];
                ++stats.fromGame;
            } else {
                sec.names[i] = msg::transcode(sec.names[i], from, to);
                ++stats.fromMod;
            }
        }
        at = 0;
        for (size_t i = 0; i < sec.names.size(); ++i) {
            if (at > 0xFFFF) return fail("the names don't fit in the table");
            sec.pointers[i] = uint16_t(at);
            at += uint32_t(sec.names[i].size()) + 1;
        }
    }
    return tbl::writeNames(m);
}

// FTD tables (.ftd, .ctd, .ttd; as Meloman19's PersonaEditor reads them): a header (0x00010000, "FTD0", the file
// size, type << 16 | entry count), the entries' offsets, and each entry's records, all the same size.
struct Ftd {
    struct Entry {
        size_t data = 0, size = 0, count = 0;  // where its records start, their total size, how many
    };
    uint32_t type = 0;
    std::vector<Entry> entries;
};

std::optional<Ftd> readFtd(const std::vector<uint8_t>& b) {
    if (b.size() < 16) return std::nullopt;
    bool be;
    if (std::equal(b.begin() + 4, b.begin() + 8, "FTD0")) be = true;
    else if (std::equal(b.begin() + 4, b.begin() + 8, "0DTF")) be = false;
    else return std::nullopt;
    auto u32 = [&](size_t at) -> uint32_t {
        return be ? uint32_t(b[at]) << 24 | uint32_t(b[at + 1]) << 16 | uint32_t(b[at + 2]) << 8 | b[at + 3]
                  : uint32_t(b[at + 3]) << 24 | uint32_t(b[at + 2]) << 16 | uint32_t(b[at + 1]) << 8 | b[at];
    };
    if (u32(0) != 0x00010000 || u32(8) > b.size()) return std::nullopt;
    Ftd f;
    const uint32_t tc = u32(12);
    f.type = tc >> 16;
    const size_t n = tc & 0xFFFF;
    if (f.type > 1 || 16 + n * 4 > b.size()) return std::nullopt;
    for (size_t i = 0; i < n; ++i) {
        const size_t at = u32(16 + i * 4);
        Ftd::Entry e;
        if (f.type == 0) {
            if (at + 16 > b.size()) return std::nullopt;
            e.size = u32(at + 4);
            e.count = u32(at + 8);
            e.data = at + 16;
        } else {
            if (at + 4 > b.size()) return std::nullopt;
            e.size = b[at];
            e.count = b[at + 1];
            e.data = at + 4;
        }
        if (e.count == 0 || e.size % e.count != 0 || e.data > b.size() || e.size > b.size() - e.data) return std::nullopt;
        f.entries.push_back(e);
    }
    return f;
}

std::optional<std::vector<uint8_t>> localizeFtd(const std::vector<uint8_t>& mod, const std::vector<uint8_t>& ml,
                                                const std::vector<uint8_t>& gl, Stats& stats, std::string* why) {
    auto fail = [&](const char* w) -> std::optional<std::vector<uint8_t>> {
        if (why) *why = w;
        return std::nullopt;
    };
    auto m = readFtd(mod), a = readFtd(ml), g = readFtd(gl);
    if (!m || !a || !g) return fail("a table the app can't read");
    auto alike = [](const Ftd& x, const Ftd& y) {
        if (x.type != y.type || x.entries.size() != y.entries.size()) return false;
        for (size_t i = 0; i < x.entries.size(); ++i)
            if (x.entries[i].size != y.entries[i].size || x.entries[i].count != y.entries[i].count) return false;
        return true;
    };
    if (!alike(*m, *a) || !alike(*a, *g)) return fail("the tables are laid out differently");
    std::vector<uint8_t> out = mod;
    for (size_t i = 0; i < m->entries.size(); ++i) {
        const size_t rec = m->entries[i].size / m->entries[i].count;
        for (size_t j = 0; j < m->entries[i].count; ++j) {
            auto pm = mod.begin() + long(m->entries[i].data + j * rec);
            auto pa = ml.begin() + long(a->entries[i].data + j * rec);
            auto pg = gl.begin() + long(g->entries[i].data + j * rec);
            if (std::equal(pm, pm + long(rec), pa)) {
                std::copy(pg, pg + long(rec), out.begin() + long(m->entries[i].data + j * rec));
                ++stats.fromGame;
            } else {
                ++stats.fromMod;
            }
        }
    }
    return out;
}

}  // namespace

Kind kindOf(const std::string& path) {
    auto n = fileName(path);
    if (endsWithI(n, ".bmd") || endsWithI(n, ".bf")) return Kind::Messages;
    if (n == "name.tbl") return Kind::Names;
    if (endsWithI(n, ".spd")) return Kind::Sprites;
    if (endsWithI(n, ".ftd") || endsWithI(n, ".ctd") || endsWithI(n, ".ttd")) return Kind::Tables;
    if (endsWithI(n, ".fnt")) return Kind::Font;
    return Kind::None;
}

const char* what(Kind k) {
    switch (k) {
        case Kind::Messages: return "text";
        case Kind::Names: return "names";
        case Kind::Sprites: return "sprites";
        case Kind::Tables: return "tables";
        case Kind::Font: return "font";
        default: return "files";
    }
}

std::optional<std::vector<uint8_t>> localize(Kind kind, const std::vector<uint8_t>& mod, const std::vector<uint8_t>& ml,
                                             const std::vector<uint8_t>& gl, const std::string& modLanguage,
                                             const std::string& gameLanguage, Stats& stats, std::string* why) {
    const auto from = msg::charsetOf(modLanguage), to = msg::charsetOf(gameLanguage);
    switch (kind) {
        case Kind::Messages: {
            msg::Stats st;
            auto out = msg::localizeFile(mod, ml, gl, st, why, from, to);
            stats.fromGame += st.fromGame;
            stats.fromMod += st.fromMod;
            stats.already += st.already;
            return out;
        }
        case Kind::Names:
            if (mod == ml) {  // the game's own table, unchanged: its names, in the player's language
                std::vector<tbl::NameSection> secs;
                size_t n = 0;
                if (tbl::readNames(gl, secs))
                    for (const auto& s : secs) n += s.names.size();
                stats.fromGame += std::max<size_t>(1, n);
                return gl;
            }
            return localizeNames(mod, ml, gl, from, to, stats, why);
        case Kind::Tables:
            if (mod == ml) {  // the game's own table, unchanged: its records, in the player's language
                size_t n = 0;
                if (auto f = readFtd(gl))
                    for (const auto& e : f->entries) n += e.count;
                stats.fromGame += std::max<size_t>(1, n);
                return gl;
            }
            return localizeFtd(mod, ml, gl, stats, why);
        case Kind::Sprites: {
            spd::Stats st;
            auto out = spd::localize(mod, ml, gl, st, why);
            stats.fromGame += st.fromGame;
            stats.fromMod += st.fromMod;
            return out;
        }
        default:
            if (why) *why = "not a kind of file the app puts in another language";
            return std::nullopt;
    }
}

bool mergeable(const std::string& path) {
    auto n = fileName(path);
    return endsWithI(n, ".bmd") || endsWithI(n, ".bf") || endsWithI(n, ".spd");
}

std::optional<std::vector<uint8_t>> merge(const std::string& path, const std::vector<uint8_t>& original,
                                          const std::vector<std::vector<uint8_t>>& mods, size_t& changes, std::string* why) {
    auto n = fileName(path);
    if (endsWithI(n, ".bmd")) return msg::mergeFiles(original, mods, changes, why);
    if (endsWithI(n, ".bf")) return msg::mergeBfFiles(original, mods, changes, why);
    if (endsWithI(n, ".spd")) return spd::merge(original, mods, changes, why);
    if (why) *why = "not a kind of file the app puts together";
    return std::nullopt;
}

bool fontFits(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) { return a == b; }

}  // namespace mm::loc
