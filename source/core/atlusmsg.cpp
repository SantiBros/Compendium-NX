#include "atlusmsg.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <map>
#include <stdexcept>

namespace mm::msg {

namespace {

struct CharMap {
    int from, to;       // charset indexes; to -1: write `plain` instead
    const char* plain;
};
#include "atlus_charsets.inc"

void putGlyph(std::vector<uint8_t>& out, int index) {
    // Atlus Script Tools' AtlusEncoding: 0x00-0x7F are one byte; the rest two, from a table of 0x80 glyphs.
    if (index < 0x80) {
        out.push_back(uint8_t(index));
        return;
    }
    const int glyph = index + 0x60;
    out.push_back(uint8_t(0x80 | (glyph / 0x80 - 1)));
    out.push_back(uint8_t(glyph % 0x80 + 0x80));
}

constexpr size_t kHeader = 32;
constexpr size_t kNameLength = 24;

struct Reader {
    const std::vector<uint8_t>& b;
    bool be;
    void need(size_t at, size_t n) const {
        if (at > b.size() || n > b.size() - at) throw std::runtime_error("it ends too early");
    }
    uint32_t u32(size_t at) const {
        need(at, 4);
        return be ? (uint32_t(b[at]) << 24 | uint32_t(b[at + 1]) << 16 | uint32_t(b[at + 2]) << 8 | b[at + 3])
                  : (uint32_t(b[at + 3]) << 24 | uint32_t(b[at + 2]) << 16 | uint32_t(b[at + 1]) << 8 | b[at]);
    }
    int32_t i32(size_t at) const { return int32_t(u32(at)); }
    uint16_t u16(size_t at) const {
        need(at, 2);
        return be ? uint16_t(b[at] << 8 | b[at + 1]) : uint16_t(b[at + 1] << 8 | b[at]);
    }
};

struct Writer {
    std::vector<uint8_t> b;
    bool be;
    void u32(uint32_t v) {
        if (be)
            for (int s = 24; s >= 0; s -= 8) b.push_back(uint8_t(v >> s));
        else
            for (int s = 0; s <= 24; s += 8) b.push_back(uint8_t(v >> s));
    }
    void u16(uint16_t v) {
        if (be) {
            b.push_back(uint8_t(v >> 8));
            b.push_back(uint8_t(v));
        } else {
            b.push_back(uint8_t(v));
            b.push_back(uint8_t(v >> 8));
        }
    }
    void put32(size_t at, uint32_t v) {
        for (int i = 0; i < 4; ++i) b[at + size_t(i)] = uint8_t(be ? v >> (24 - 8 * i) : v >> (8 * i));
    }
    void align4() {
        while (b.size() % 4) b.push_back(0);
    }
};

// The relocation table (Atlus Script Tools' RelocationTableEncoding.Encode): where every address in the file is,
// as deltas from the previous one, two bytes for big ones, and one byte for runs of addresses next to each other.
std::vector<uint8_t> encodeRelocations(const std::vector<int>& locations, int base) {
    constexpr int kAddr = 4, kSeqBase = 0x07, kMinRun = 2, kMaxRun = 33;
    std::vector<uint8_t> out;
    int prev = 0;
    auto single = [&](int reloc) {
        if ((reloc & 1) == 0 && (reloc >> 1) <= 0xFF) {
            out.push_back(uint8_t(reloc >> 1));
        } else {
            out.push_back(uint8_t((reloc & 0xFF) + 1));
            out.push_back(uint8_t((reloc & 0xFF00) >> 8));
        }
        prev += reloc;
    };
    for (size_t i = 0; i < locations.size();) {
        size_t run = 0;
        while (i + run < locations.size() && locations[i + run] - base == prev + kAddr * int(run + 1)) ++run;
        if (run < size_t(kMinRun)) {
            single(locations[i] - prev - base);
            ++i;
            continue;
        }
        while (run >= size_t(kMinRun)) {
            size_t count = std::min(run, size_t(kMaxRun));
            out.push_back(uint8_t((count - kMinRun) << 3 | kSeqBase));
            prev += int(count) * kAddr;
            run -= count;
            i += count;
        }
    }
    return out;
}

// Dialogs by name: the k-th dialog called `name`.
struct ByName {
    std::map<std::string, std::vector<size_t>> at;
    explicit ByName(const Bmd& b) {
        for (size_t i = 0; i < b.dialogs.size(); ++i) at[b.dialogs[i].name].push_back(i);
    }
    long find(const std::string& name, size_t k) const {
        auto it = at.find(name);
        if (it == at.end() || k >= it->second.size()) return -1;
        return long(it->second[k]);
    }
};

// Put `d` (from `from`) into `into`, its speaker found or added in `into`'s table.
Dialog adopt(const Dialog& d, const Bmd& from, Bmd& into) {
    Dialog out = d;
    if (!d.selection) {
        if (const auto* name = from.speakerName(d)) {
            auto it = std::find(into.speakers.begin(), into.speakers.end(), *name);
            if (it == into.speakers.end()) {
                into.speakers.push_back(*name);
                it = into.speakers.end() - 1;
            }
            out.speakerId = uint16_t(it - into.speakers.begin());
        }
    }
    return out;
}

// A dialog's text in another charset, each page (or option) on its own so their starts move with it.
void transcodeDialog(Dialog& d, Charset from, Charset to) {
    if (from == to || d.text.empty()) return;
    std::vector<uint8_t> text;
    std::vector<uint32_t> pages;
    for (size_t i = 0; i < d.pages.size(); ++i) {
        const size_t a = d.pages[i], b = i + 1 < d.pages.size() ? d.pages[i + 1] : d.text.size();
        pages.push_back(uint32_t(text.size()));
        if (a >= b) continue;
        auto part = transcode(std::vector<uint8_t>(d.text.begin() + long(a), d.text.begin() + long(b)), from, to);
        text.insert(text.end(), part.begin(), part.end());
    }
    // What comes before the first page (nothing, from the app's and Atlus Script Tools' builders) stays.
    if (!d.pages.empty() && d.pages[0] > 0) {
        std::vector<uint8_t> head(d.text.begin(), d.text.begin() + d.pages[0]);
        for (auto& p : pages) p += uint32_t(head.size());
        text.insert(text.begin(), head.begin(), head.end());
    }
    d.text = std::move(text);
    d.pages = std::move(pages);
}

}  // namespace

Charset charsetOf(const std::string& languageFolder) {
    std::string f;
    for (char c : languageFolder) f += char(std::toupper(static_cast<unsigned char>(c)));
    return f == "EN" || f.empty() ? Charset::English : Charset::Efigs;
}

std::vector<uint8_t> transcode(const std::vector<uint8_t>& t, Charset from, Charset to) {
    // English text is EFIGS text too; only EFIGS text has characters the English charset keeps elsewhere.
    if (from == to || from != Charset::Efigs) return t;
    std::vector<uint8_t> out;
    out.reserve(t.size());
    for (size_t i = 0; i < t.size();) {
        const uint8_t b = t[i];
        if ((b & 0xF0) == 0xF0) {  // a function token: its id and arguments as they are
            const int args = std::max(0, (b & 0x0F) - 1);
            const size_t len = std::min(t.size() - i, size_t(2 + 2 * args));
            out.insert(out.end(), t.begin() + long(i), t.begin() + long(i + len));
            i += len;
            continue;
        }
        if ((b & 0x80) && i + 1 < t.size()) {
            const int index = (b & 0x7F) * 0x80 + t[i + 1] - 0x60;
            const CharMap* m = nullptr;
            for (const auto& c : kEfigsToP5)
                if (c.from == index) {
                    m = &c;
                    break;
                }
            if (!m) {
                out.push_back(b);
                out.push_back(t[i + 1]);
            } else if (m->to >= 0) {
                putGlyph(out, m->to);
            } else {
                for (const char* p = m->plain; *p; ++p) out.push_back(uint8_t(*p));
            }
            i += 2;
            continue;
        }
        out.push_back(b);
        ++i;
    }
    return out;
}

const std::vector<uint8_t>* Bmd::speakerName(const Dialog& d) const {
    // A dialog without pages keeps 0 there, not a speaker (Atlus Script Tools' builder).
    if (d.selection || d.pages.empty() || d.speakerId >= 0x8000 || d.speakerId >= speakers.size()) return nullptr;
    return &speakers[d.speakerId];
}

std::optional<Bmd> read(const std::vector<uint8_t>& b, std::string* why) {
    auto fail = [&](const std::string& w) -> std::optional<Bmd> {
        if (why) *why = w;
        return std::nullopt;
    };
    if (b.size() < kHeader) return fail("too small to be a message script");
    Bmd out;
    if (std::memcmp(&b[8], "1GSM", 4) == 0) out.bigEndian = true;
    else if (std::memcmp(&b[8], "MSG1", 4) == 0) out.bigEndian = false;
    else if (std::memcmp(&b[8], "MSG0", 4) == 0) return fail("an older kind of message script (MSG0)");
    else return fail("not a message script");
    if (b[0] != 7) return fail("not a message script (file type)");
    Reader r{b, out.bigEndian};
    try {
        out.format = b[1];
        out.userId = int16_t(r.u16(2));
        const uint32_t count = r.u32(24);
        if (b[28] != 0) return fail("a relocated message script, which the app doesn't rewrite");
        out.version = int16_t(r.u16(30));
        if (count > 100000) return fail("an impossible number of dialogs");
        const size_t speakerHeader = kHeader + size_t(count) * 8;
        for (uint32_t i = 0; i < count; ++i) {
            const size_t h = kHeader + size_t(i) * 8;
            const uint32_t kind = r.u32(h);
            const uint32_t offset = r.u32(h + 4);
            if (offset == 0) return fail("a dialog without its data");
            Dialog d;
            const size_t at = kHeader + offset;
            if (kind == 0) {
                r.need(at, 28);
                d.name.assign(reinterpret_cast<const char*>(&b[at]), strnlen(reinterpret_cast<const char*>(&b[at]), kNameLength));
                const uint16_t pages = r.u16(at + 24);
                d.speakerId = r.u16(at + 26);
                if (pages > 0) {
                    const size_t textAt = at + 0x1C + size_t(pages) * 4 + 4;
                    int32_t size = r.i32(at + 0x1C + size_t(pages) * 4);
                    if (size < 0 || size > (1 << 24)) size = int32_t(__builtin_bswap32(uint32_t(size)));
                    r.need(textAt, size_t(size));
                    d.text.assign(b.begin() + long(textAt), b.begin() + long(textAt + size_t(size)));
                    for (uint16_t p = 0; p < pages; ++p) {
                        const uint32_t addr = r.u32(at + 0x1C + size_t(p) * 4);
                        const int64_t rel = int64_t(addr) - int64_t(textAt - kHeader);
                        if (rel < 0 || rel > size) return fail("a page outside its dialog");
                        d.pages.push_back(uint32_t(rel));
                    }
                }
            } else if (kind == 1) {
                r.need(at, 32);
                d.selection = true;
                d.name.assign(reinterpret_cast<const char*>(&b[at]), strnlen(reinterpret_cast<const char*>(&b[at]), kNameLength));
                d.ext = int16_t(r.u16(at + 24));
                const uint16_t options = r.u16(at + 26);
                d.pattern = int16_t(r.u16(at + 28));
                d.reserved = int16_t(r.u16(at + 30));
                const size_t textAt = at + 0x20 + size_t(options) * 4 + 4;
                const int32_t size = r.i32(at + 0x20 + size_t(options) * 4);
                if (size < 0 || size > (1 << 24)) return fail("a selection with an impossible size");
                r.need(textAt, size_t(size));
                d.text.assign(b.begin() + long(textAt), b.begin() + long(textAt + size_t(size)));
                for (uint16_t p = 0; p < options; ++p) {
                    const uint32_t addr = r.u32(at + 0x20 + size_t(p) * 4);
                    const int64_t rel = int64_t(addr) - int64_t(textAt - kHeader);
                    if (rel < 0 || rel > size) return fail("an option outside its dialog");
                    d.pages.push_back(uint32_t(rel));
                }
            } else {
                return fail("a dialog of an unknown kind");
            }
            out.dialogs.push_back(std::move(d));
        }
        const uint32_t namesOffset = r.u32(speakerHeader);
        const uint32_t speakerCount = r.u32(speakerHeader + 4);
        if (speakerCount > 65535) return fail("an impossible number of speakers");
        if (namesOffset != 0) {
            for (uint32_t i = 0; i < speakerCount; ++i) {
                size_t at = kHeader + r.u32(kHeader + namesOffset + size_t(i) * 4);
                std::vector<uint8_t> name;
                for (;; ++at) {
                    r.need(at, 1);
                    if (b[at] == 0) break;
                    name.push_back(b[at]);
                }
                out.speakers.push_back(std::move(name));
            }
        } else if (speakerCount) {
            return fail("speakers without names");
        }
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    return out;
}

// The layout Atlus Script Tools' MessageScriptBinaryBuilder makes.
std::vector<uint8_t> write(const Bmd& bmd) {
    Writer w{{}, bmd.bigEndian};
    std::vector<int> relocs;
    w.b.resize(kHeader, 0);
    std::vector<size_t> dialogOffsetFields;
    for (const auto& d : bmd.dialogs) {
        w.u32(d.selection ? 1 : 0);
        relocs.push_back(int(w.b.size()));
        dialogOffsetFields.push_back(w.b.size());
        w.u32(0);
    }
    const size_t speakerHeader = w.b.size();
    relocs.push_back(int(speakerHeader));
    w.u32(0);
    w.u32(uint32_t(bmd.speakers.size()));
    w.u32(0);
    w.u32(0);
    for (size_t i = 0; i < bmd.dialogs.size(); ++i) {
        const auto& d = bmd.dialogs[i];
        w.align4();
        const uint32_t at = uint32_t(w.b.size() - kHeader);
        w.put32(dialogOffsetFields[i], at);
        std::string name = d.name.substr(0, kNameLength);
        name.resize(kNameLength, '\0');
        w.b.insert(w.b.end(), name.begin(), name.end());
        if (!d.selection) {
            w.u16(uint16_t(d.pages.size()));
            w.u16(d.speakerId);
            if (!d.pages.empty()) {
                const uint32_t textAt = at + 0x1C + uint32_t(d.pages.size()) * 4 + 4;
                for (auto p : d.pages) {
                    relocs.push_back(int(w.b.size()));
                    w.u32(textAt + p);
                }
                w.u32(uint32_t(d.text.size()));
                w.b.insert(w.b.end(), d.text.begin(), d.text.end());
            }
        } else {
            w.u16(uint16_t(d.ext));
            w.u16(uint16_t(d.pages.size()));
            w.u16(uint16_t(d.pattern));
            w.u16(uint16_t(d.reserved));
            const uint32_t textAt = at + 0x20 + uint32_t(d.pages.size()) * 4 + 4;
            for (auto p : d.pages) {
                relocs.push_back(int(w.b.size()));
                w.u32(textAt + p);
            }
            w.u32(uint32_t(d.text.size()));
            w.b.insert(w.b.end(), d.text.begin(), d.text.end());
        }
    }
    w.align4();
    w.put32(speakerHeader, uint32_t(w.b.size() - kHeader));
    std::vector<size_t> nameFields;
    for (size_t i = 0; i < bmd.speakers.size(); ++i) {
        relocs.push_back(int(w.b.size()));
        nameFields.push_back(w.b.size());
        w.u32(0);
    }
    for (size_t i = 0; i < bmd.speakers.size(); ++i) {
        w.put32(nameFields[i], uint32_t(w.b.size() - kHeader));
        w.b.insert(w.b.end(), bmd.speakers[i].begin(), bmd.speakers[i].end());
        w.b.push_back(0);
    }
    w.align4();
    const size_t relocAt = w.b.size();
    auto table = encodeRelocations(relocs, int(kHeader));
    w.b.insert(w.b.end(), table.begin(), table.end());
    // The header.
    Writer h{{}, bmd.bigEndian};
    h.b.push_back(7);
    h.b.push_back(bmd.format);
    h.u16(uint16_t(bmd.userId));
    h.u32(uint32_t(w.b.size()));
    const char* magic = bmd.bigEndian ? "1GSM" : "MSG1";
    h.b.insert(h.b.end(), magic, magic + 4);
    h.u32(0);
    h.u32(uint32_t(relocAt));
    h.u32(uint32_t(table.size()));
    h.u32(uint32_t(bmd.dialogs.size()));
    h.b.push_back(0);
    h.b.push_back(0);
    h.u16(uint16_t(bmd.version));
    std::copy(h.b.begin(), h.b.end(), w.b.begin());
    return w.b;
}

bool sameDialog(const Bmd& a, const Dialog& da, const Bmd& b, const Dialog& db) {
    if (da.selection != db.selection || da.pages != db.pages || da.text != db.text) return false;
    if (da.selection) return da.pattern == db.pattern;
    const auto* na = a.speakerName(da);
    const auto* nb = b.speakerName(db);
    if (!na || !nb) return na == nb && (na || da.speakerId == db.speakerId);
    return *na == *nb;
}

Bmd localize(const Bmd& mod, const Bmd& modLanguage, const Bmd& gameLanguage, Stats& stats, Charset from, Charset to) {
    Bmd out = mod;
    ByName inMod(modLanguage), inGame(gameLanguage);
    // Speaker names: the same dialog's speaker in both languages, the most common pairing for each name.
    std::map<std::vector<uint8_t>, std::map<std::vector<uint8_t>, size_t>> pairs;
    for (const auto& [name, list] : inMod.at)
        for (size_t k = 0; k < list.size(); ++k) {
            long g = inGame.find(name, k);
            if (g < 0) continue;
            const auto* a = modLanguage.speakerName(modLanguage.dialogs[list[k]]);
            const auto* b = gameLanguage.speakerName(gameLanguage.dialogs[size_t(g)]);
            if (a && b) ++pairs[*a][*b];
        }
    for (auto& s : out.speakers) {
        auto it = pairs.find(s);
        if (it == pairs.end()) {
            s = transcode(s, from, to);
            continue;
        }
        const std::vector<uint8_t>* best = nullptr;
        size_t n = 0;
        for (const auto& [name, count] : it->second)
            if (count > n) best = &name, n = count;
        s = *best;
    }
    std::map<std::string, size_t> seen;
    for (size_t i = 0; i < mod.dialogs.size(); ++i) {
        const auto& d = mod.dialogs[i];
        const size_t k = seen[d.name]++;
        const long e = inMod.find(d.name, k);
        if (e >= 0 && sameDialog(mod, d, modLanguage, modLanguage.dialogs[size_t(e)])) {
            const long g = inGame.find(d.name, k);
            if (g >= 0) {
                out.dialogs[i] = adopt(gameLanguage.dialogs[size_t(g)], gameLanguage, out);
                ++stats.fromGame;
                continue;
            }
        }
        transcodeDialog(out.dialogs[i], from, to);
        ++stats.fromMod;
    }
    return out;
}

Bmd merge(const Bmd& original, const std::vector<const Bmd*>& mods, size_t& changes) {
    Bmd out = original;
    ByName pristine(original);
    std::map<std::pair<std::string, size_t>, size_t> where;  // (name, k) -> index in out
    for (const auto& [name, list] : pristine.at)
        for (size_t k = 0; k < list.size(); ++k) where[{name, k}] = list[k];
    changes = 0;
    for (const auto* m : mods) {
        std::map<std::string, size_t> seen;
        for (const auto& d : m->dialogs) {
            const size_t k = seen[d.name]++;
            const long o = pristine.find(d.name, k);
            if (o >= 0 && sameDialog(original, original.dialogs[size_t(o)], *m, d)) continue;  // not changed by it
            auto it = where.find({d.name, k});
            if (it == where.end()) {
                where[{d.name, k}] = out.dialogs.size();
                out.dialogs.push_back(adopt(d, *m, out));
                ++changes;
            } else if (!sameDialog(out, out.dialogs[it->second], *m, d)) {
                out.dialogs[it->second] = adopt(d, *m, out);
                ++changes;
            }
        }
    }
    return out;
}

// ---- .bf

namespace {

struct BfLayout {
    bool be = false;
    uint32_t sections = 0;
    long msgIndex = -1;
    uint32_t msgStart = 0, msgSize = 0;
};

std::optional<BfLayout> bfLayout(const std::vector<uint8_t>& b) {
    if (b.size() < 32) return std::nullopt;
    if (std::memcmp(&b[8], "FLW0", 4) != 0 && std::memcmp(&b[8], "0WLF", 4) != 0) return std::nullopt;
    BfLayout l;
    Reader le{b, false};
    uint32_t count = le.u32(16);
    l.be = (count & 0xFF000000u) != 0;
    Reader r{b, l.be};
    l.sections = r.u32(16);
    if (l.sections > 64 || 32 + size_t(l.sections) * 16 > b.size()) return std::nullopt;
    for (uint32_t i = 0; i < l.sections; ++i) {
        const size_t h = 32 + size_t(i) * 16;
        const uint32_t type = r.u32(h), elem = r.u32(h + 4), n = r.u32(h + 8), first = r.u32(h + 12);
        if (uint64_t(first) + uint64_t(elem) * n > b.size()) return std::nullopt;
        if (type == 3) {
            if (elem != 1) return std::nullopt;
            l.msgIndex = long(i);
            l.msgStart = first;
            l.msgSize = n;
        }
    }
    return l;
}

}  // namespace

bool isBf(const std::vector<uint8_t>& b) { return bfLayout(b).has_value(); }

std::optional<std::vector<uint8_t>> bfMessages(const std::vector<uint8_t>& bf) {
    auto l = bfLayout(bf);
    if (!l) return std::nullopt;
    if (l->msgIndex < 0 || l->msgSize == 0) return std::vector<uint8_t>{};
    return std::vector<uint8_t>(bf.begin() + l->msgStart, bf.begin() + l->msgStart + l->msgSize);
}

std::optional<std::vector<uint8_t>> bfWithMessages(const std::vector<uint8_t>& bf, const std::vector<uint8_t>& bmd) {
    auto l = bfLayout(bf);
    if (!l || l->msgIndex < 0) return std::nullopt;
    const long delta = long(bmd.size()) - long(l->msgSize);
    std::vector<uint8_t> out(bf.begin(), bf.begin() + l->msgStart);
    out.insert(out.end(), bmd.begin(), bmd.end());
    out.insert(out.end(), bf.begin() + l->msgStart + l->msgSize, bf.end());
    Reader r{bf, l->be};
    Writer w{std::move(out), l->be};
    w.put32(4, uint32_t(long(r.u32(4)) + delta));
    for (uint32_t i = 0; i < l->sections; ++i) {
        const size_t h = 32 + size_t(i) * 16;
        const uint32_t first = r.u32(h + 12);
        if (long(i) == l->msgIndex) w.put32(h + 8, uint32_t(bmd.size()));
        else if (first >= l->msgStart + l->msgSize) w.put32(h + 12, uint32_t(long(first) + delta));
    }
    return w.b;
}

std::optional<std::vector<uint8_t>> localizeFile(const std::vector<uint8_t>& mod, const std::vector<uint8_t>& modLanguage,
                                                 const std::vector<uint8_t>& gameLanguage, Stats& stats, std::string* why,
                                                 Charset from, Charset to) {
    auto fail = [&](const std::string& w) -> std::optional<std::vector<uint8_t>> {
        if (why) *why = w;
        return std::nullopt;
    };
    if (mod == modLanguage) {
        // The mod brings the game's own file unchanged: the player's language's file is the same thing (counted in
        // dialogs, as the others are).
        size_t n = 1;
        auto text = isBf(gameLanguage) ? bfMessages(gameLanguage) : std::optional<std::vector<uint8_t>>(gameLanguage);
        if (text && !text->empty())
            if (auto b = read(*text)) n = std::max<size_t>(1, b->dialogs.size());
        stats.fromGame += n;
        return gameLanguage;
    }
    const bool bf = isBf(mod);
    std::vector<uint8_t> m = mod, e = modLanguage, g = gameLanguage;
    if (bf) {
        auto mm = bfMessages(mod), me = bfMessages(modLanguage), mg = bfMessages(gameLanguage);
        if (!mm || !me || !mg) return fail("a flow script the app can't read");
        if (mm->empty()) return mod;  // no text in it
        if (me->empty() || mg->empty()) return fail("the game's script has no text to take");
        m = std::move(*mm), e = std::move(*me), g = std::move(*mg);
    }
    std::string w;
    auto bm = read(m, &w);
    if (!bm) return fail("the mod's text: " + w);
    auto be = read(e, &w);
    if (!be) return fail("the game's text in the mod's language: " + w);
    auto bg = read(g, &w);
    if (!bg) return fail("the game's text in the player's language: " + w);
    // Already in the player's language (a mod written for it, kept in the other language's folder): as it is.
    // Its text is that language's, so rewriting it for another charset would break its letters.
    {
        ByName inMod(*be), inGame(*bg);
        size_t asMod = 0, asGame = 0;
        std::map<std::string, size_t> seen;
        for (const auto& d : bm->dialogs) {
            const size_t k = seen[d.name]++;
            long e = inMod.find(d.name, k), gi = inGame.find(d.name, k);
            if (e >= 0 && sameDialog(*bm, d, *be, be->dialogs[size_t(e)])) ++asMod;
            if (gi >= 0 && sameDialog(*bm, d, *bg, bg->dialogs[size_t(gi)])) ++asGame;
        }
        if (asGame > asMod) {
            ++stats.already;
            return mod;
        }
    }
    auto out = write(localize(*bm, *be, *bg, stats, from, to));
    if (!bf) return out;
    auto withText = bfWithMessages(mod, out);
    if (!withText) return fail("the flow script couldn't take the text back");
    return withText;
}

std::optional<std::vector<uint8_t>> mergeBfFiles(const std::vector<uint8_t>& original,
                                                 const std::vector<std::vector<uint8_t>>& mods, size_t& changes,
                                                 std::string* why) {
    auto fail = [&](const std::string& w) -> std::optional<std::vector<uint8_t>> {
        if (why) *why = w;
        return std::nullopt;
    };
    // A script without its text: what's left is its code (procedures, labels, instructions, strings).
    auto codeOf = [](const std::vector<uint8_t>& bf) { return bfWithMessages(bf, {}); };
    auto origCode = codeOf(original);
    auto origText = bfMessages(original);
    if (!origCode || !origText || origText->empty()) return fail("the game's script can't be read or has no text");
    std::string w;
    auto o = read(*origText, &w);
    if (!o) return fail("the game's script's text: " + w);
    std::vector<Bmd> texts;
    long codeMod = -1;  // the highest mod with changed code
    for (size_t i = 0; i < mods.size(); ++i) {
        auto code = codeOf(mods[i]);
        auto text = bfMessages(mods[i]);
        if (!code || !text) return fail("a mod's script can't be read");
        if (text->empty()) return fail("a mod's script has no text");
        auto b = read(*text, &w);
        if (!b) return fail("a mod's script's text: " + w);
        texts.push_back(std::move(*b));
        if (*code != *origCode) {
            if (codeMod >= 0 && *codeOf(mods[size_t(codeMod)]) != *code)
                return fail("two of them change the script's code, which only Atlus' script compiler (a PC program) can put "
                            "together");
            codeMod = long(i);
        }
    }
    // Where the code shows messages by number, they must stay where they are.
    auto names = [](const Bmd& b) {
        std::vector<std::string> v;
        for (const auto& d : b.dialogs) v.push_back(d.name);
        return v;
    };
    const auto on = names(*o);
    const bool codeModAdds = codeMod >= 0 && texts[size_t(codeMod)].dialogs.size() > on.size();
    for (size_t i = 0; i < texts.size(); ++i) {
        auto n = names(texts[i]);
        bool prefix = n.size() >= on.size() && std::equal(on.begin(), on.end(), n.begin());
        if (!prefix) return fail("a mod moved or removed messages its script shows by number");
        // Messages another mod adds would come before the changed code's own new ones, which it shows by number.
        if (codeModAdds && long(i) != codeMod && n.size() != on.size())
            return fail("two of them add messages to the script, and its code would no longer find its own");
    }
    // The code-changing mod's added dialogs go last, so they keep its numbers: it's merged last.
    std::vector<const Bmd*> ptrs;
    for (size_t i = 0; i < texts.size(); ++i)
        if (long(i) != codeMod) ptrs.push_back(&texts[i]);
    if (codeMod >= 0) ptrs.push_back(&texts[size_t(codeMod)]);
    auto merged = merge(*o, ptrs, changes);
    if (codeMod >= 0) {
        // Two mods changing one dialog: the higher one's, whatever order they were merged in.
        ByName byName(merged);
        for (size_t i = size_t(codeMod) + 1; i < texts.size(); ++i) {
            std::map<std::string, size_t> seen;
            ByName pristine(*o);
            for (const auto& d : texts[i].dialogs) {
                const size_t k = seen[d.name]++;
                long po = pristine.find(d.name, k);
                if (po >= 0 && sameDialog(*o, o->dialogs[size_t(po)], texts[i], d)) continue;
                long at = byName.find(d.name, k);
                if (at >= 0) merged.dialogs[size_t(at)] = adopt(d, texts[i], merged);
            }
        }
    }
    auto base = codeMod >= 0 ? mods[size_t(codeMod)] : original;
    auto out = bfWithMessages(base, write(merged));
    if (!out) return fail("the script couldn't take the text back");
    return out;
}

std::optional<std::vector<uint8_t>> mergeFiles(const std::vector<uint8_t>& original, const std::vector<std::vector<uint8_t>>& mods,
                                               size_t& changes, std::string* why) {
    std::string w;
    auto o = read(original, &w);
    if (!o) {
        if (why) *why = "the game's file: " + w;
        return std::nullopt;
    }
    std::vector<Bmd> parsed;
    for (const auto& m : mods) {
        auto b = read(m, &w);
        if (!b) {
            if (why) *why = "a mod's file: " + w;
            return std::nullopt;
        }
        parsed.push_back(std::move(*b));
    }
    std::vector<const Bmd*> ptrs;
    for (const auto& p : parsed) ptrs.push_back(&p);
    return write(merge(*o, ptrs, changes));
}

}  // namespace mm::msg
