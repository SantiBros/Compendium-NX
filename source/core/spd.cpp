#include "spd.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <map>
#include <set>

namespace mm::spd {

namespace {

constexpr size_t kHeader = 32, kTexture = 48, kSprite = 160;

uint32_t le32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
void put32(uint8_t* p, uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (8 * i));
}
void put16(uint8_t* p, uint16_t v) {
    p[0] = uint8_t(v);
    p[1] = uint8_t(v >> 8);
}

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool digits(const std::string& s) {
    return !s.empty() && s.size() <= 9 && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// "3_5-7" -> 3, 5, 6, 7 (PersonaSpriteTools' file names); empty if it isn't that.
std::vector<uint32_t> idList(const std::string& s) {
    std::vector<uint32_t> out;
    size_t i = 0;
    while (i <= s.size()) {
        size_t j = s.find('_', i);
        if (j == std::string::npos) j = s.size();
        auto part = s.substr(i, j - i);
        auto dash = part.find('-');
        if (dash == std::string::npos) {
            if (!digits(part)) return {};
            out.push_back(uint32_t(std::stoul(part)));
        } else {
            auto a = part.substr(0, dash), b = part.substr(dash + 1);
            if (!digits(a) || !digits(b)) return {};
            uint32_t x = uint32_t(std::stoul(a)), y = uint32_t(std::stoul(b));
            if (y < x || y - x > 4096) return {};
            for (uint32_t k = x; k <= y; ++k) out.push_back(k);
        }
        i = j + 1;
    }
    return out;
}

struct Name {
    enum class Kind { None, AemulusTexture, AemulusSprite, EmuTexture, EmuSprite, EmuNewTexture } kind = Kind::None;
    std::vector<uint32_t> ids;
    std::vector<uint32_t> except;  // tex_<id>~<ids>.dds: sprites that keep the old texture
};

Name parseName(const std::string& fileName) {
    Name n;
    auto l = lower(fileName);
    auto dot = l.rfind('.');
    if (dot == std::string::npos) return n;
    auto stem = l.substr(0, dot), ext = l.substr(dot);
    if (ext == ".dds") {
        if (stem.rfind("tex_", 0) == 0) {
            auto rest = stem.substr(4);
            auto tilde = rest.find('~');
            auto id = rest.substr(0, tilde);
            if (digits(id)) {
                n.ids = {uint32_t(std::stoul(id))};
                if (tilde == std::string::npos || !(n.except = idList(rest.substr(tilde + 1))).empty()) n.kind = Name::Kind::EmuTexture;
            }
        } else if (stem.rfind("spr_", 0) == 0 && !(n.ids = idList(stem.substr(4))).empty()) {
            n.kind = Name::Kind::EmuNewTexture;
        } else if (!stem.empty() && stem.back() == ']') {
            auto open = stem.rfind('[');
            if (open != std::string::npos && digits(stem.substr(open + 1, stem.size() - open - 2))) {
                n.kind = Name::Kind::AemulusTexture;
                n.ids = {uint32_t(std::stoul(stem.substr(open + 1, stem.size() - open - 2)))};
            }
        }
    } else if (ext == ".spdspr") {
        if (digits(stem)) {
            n.kind = Name::Kind::AemulusSprite;
            n.ids = {uint32_t(std::stoul(stem))};
        } else if (stem.rfind("spr_", 0) == 0 && digits(stem.substr(4))) {
            n.kind = Name::Kind::EmuSprite;
            n.ids = {uint32_t(std::stoul(stem.substr(4)))};
        }
    }
    if (n.kind == Name::Kind::None) n.ids.clear(), n.except.clear();
    return n;
}

void setTexture(Spd& s, const Texture& t) {
    if (auto* e = s.texture(t.id)) *e = t;
    else s.textures.push_back(t);
}

void setSprite(Spd& s, const Sprite& p) {
    if (auto* e = s.sprite(p.id)) *e = p;
    else s.sprites.push_back(p);
}

}  // namespace

Texture* Spd::texture(uint32_t id) {
    for (auto& t : textures)
        if (t.id == id) return &t;
    return nullptr;
}
const Texture* Spd::texture(uint32_t id) const { return const_cast<Spd*>(this)->texture(id); }
Sprite* Spd::sprite(uint32_t id) {
    for (auto& s : sprites)
        if (s.id == id) return &s;
    return nullptr;
}
const Sprite* Spd::sprite(uint32_t id) const { return const_cast<Spd*>(this)->sprite(id); }

std::optional<Spd> read(const std::vector<uint8_t>& b, std::string* why) {
    auto fail = [&](const char* w) -> std::optional<Spd> {
        if (why) *why = w;
        return std::nullopt;
    };
    if (b.size() < kHeader || std::memcmp(b.data(), "SPR0", 4) != 0) return fail("not a sprite file");
    Spd s;
    std::copy(b.begin(), b.begin() + kHeader, s.header.begin());
    const size_t nt = le16(&b[20]), ns = le16(&b[22]);
    const size_t ts = le32(&b[24]), ss = le32(&b[28]);
    if (ts > b.size() || nt * kTexture > b.size() - ts) return fail("its texture list goes past its end");
    if (ss > b.size() || ns * kSprite > b.size() - ss) return fail("its sprite list goes past its end");
    std::set<uint32_t> ids;
    for (size_t i = 0; i < nt; ++i) {
        Texture t;
        const uint8_t* e = &b[ts + i * kTexture];
        std::copy(e, e + kTexture, t.entry.begin());
        t.id = le32(e);
        const size_t off = le32(e + 8), size = le32(e + 12);
        if (off > b.size() || size > b.size() - off) return fail("a texture goes past its end");
        if (!ids.insert(t.id).second) return fail("two textures with one id");
        t.data.assign(b.begin() + long(off), b.begin() + long(off + size));
        s.textures.push_back(std::move(t));
    }
    ids.clear();
    for (size_t i = 0; i < ns; ++i) {
        Sprite p;
        const uint8_t* e = &b[ss + i * kSprite];
        std::copy(e, e + kSprite, p.entry.begin());
        p.id = le32(e);
        p.texture = le32(e + 4);
        if (!ids.insert(p.id).second) return fail("two sprites with one id");
        s.sprites.push_back(p);
    }
    s.raw = b;
    return s;
}

std::vector<uint8_t> write(const Spd& s) {
    // The file it came from, with the same pieces in the same places and only their contents changed: as it was.
    if (!s.raw.empty()) {
        if (auto r = read(s.raw)) {
            bool fits = r->textures.size() == s.textures.size() && r->sprites.size() == s.sprites.size();
            for (size_t i = 0; fits && i < s.textures.size(); ++i)
                fits = r->textures[i].id == s.textures[i].id && r->textures[i].data.size() == s.textures[i].data.size();
            for (size_t i = 0; fits && i < s.sprites.size(); ++i) fits = r->sprites[i].id == s.sprites[i].id;
            if (fits) {
                std::vector<uint8_t> out = s.raw;
                const size_t ts = le32(&out[24]), ss = le32(&out[28]);
                for (size_t i = 0; i < s.textures.size(); ++i) {
                    uint8_t* e = &out[ts + i * kTexture];
                    const uint32_t off = le32(e + 8), size = le32(e + 12);
                    std::copy(s.textures[i].entry.begin(), s.textures[i].entry.end(), e);
                    put32(e + 8, off);
                    put32(e + 12, size);
                    std::copy(s.textures[i].data.begin(), s.textures[i].data.end(), out.begin() + off);
                }
                for (size_t i = 0; i < s.sprites.size(); ++i)
                    std::copy(s.sprites[i].entry.begin(), s.sprites[i].entry.end(), out.begin() + long(ss + i * kSprite));
                return out;
            }
        }
    }
    // Otherwise laid out anew, as PersonaSpriteTools builds them: entries, then the textures one after another.
    const size_t ts = kHeader, ss = ts + s.textures.size() * kTexture, ds = ss + s.sprites.size() * kSprite;
    size_t total = ds;
    for (const auto& t : s.textures) total += t.data.size();
    std::vector<uint8_t> out(total, 0);
    std::copy(s.header.begin(), s.header.end(), out.begin());
    std::memcpy(out.data(), "SPR0", 4);
    put32(&out[8], uint32_t(total));
    put16(&out[20], uint16_t(s.textures.size()));
    put16(&out[22], uint16_t(s.sprites.size()));
    put32(&out[24], uint32_t(ts));
    put32(&out[28], uint32_t(ss));
    size_t at = ds;
    for (size_t i = 0; i < s.textures.size(); ++i) {
        uint8_t* e = &out[ts + i * kTexture];
        std::copy(s.textures[i].entry.begin(), s.textures[i].entry.end(), e);
        put32(e, s.textures[i].id);
        put32(e + 8, uint32_t(at));
        put32(e + 12, uint32_t(s.textures[i].data.size()));
        std::copy(s.textures[i].data.begin(), s.textures[i].data.end(), out.begin() + long(at));
        at += s.textures[i].data.size();
    }
    for (size_t i = 0; i < s.sprites.size(); ++i) {
        uint8_t* e = &out[ss + i * kSprite];
        std::copy(s.sprites[i].entry.begin(), s.sprites[i].entry.end(), e);
        put32(e, s.sprites[i].id);
        put32(e + 4, s.sprites[i].texture);
    }
    return out;
}

bool sameTexture(const Texture& a, const Texture& b) {
    if (a.id != b.id || a.data != b.data) return false;
    for (size_t i = 0; i < kTexture; ++i)
        if ((i < 8 || i >= 16) && a.entry[i] != b.entry[i]) return false;
    return true;
}

bool sameSprite(const Sprite& a, const Sprite& b) { return a.entry == b.entry; }

std::optional<std::vector<uint8_t>> localize(const std::vector<uint8_t>& modBytes, const std::vector<uint8_t>& modLangBytes,
                                             const std::vector<uint8_t>& gameLangBytes, Stats& stats, std::string* why) {
    auto fail = [&](const std::string& w) -> std::optional<std::vector<uint8_t>> {
        if (why) *why = w;
        return std::nullopt;
    };
    std::string w;
    auto mod = read(modBytes, &w);
    if (!mod) return fail("the mod's file: " + w);
    auto ml = read(modLangBytes, &w);
    if (!ml) return fail("the game's file in the mod's language: " + w);
    auto gl = read(gameLangBytes, &w);
    if (!gl) return fail("the game's file in the player's language: " + w);
    if (modBytes == modLangBytes) {
        stats.fromGame += gl->textures.size();
        return gameLangBytes;
    }
    // The two languages' files must have the same pieces, each sprite on the same texture.
    bool alike = ml->textures.size() == gl->textures.size() && ml->sprites.size() == gl->sprites.size();
    for (const auto& t : ml->textures)
        if (alike && !gl->texture(t.id)) alike = false;
    for (const auto& p : ml->sprites) {
        if (!alike) break;
        auto* q = gl->sprite(p.id);
        alike = q && q->texture == p.texture;
    }
    if (!alike) return fail("the game's sprite files in the two languages are laid out differently");
    // The textures the mod changed, or changed a sprite on: those come from the mod, with their sprites.
    std::set<uint32_t> mine;
    for (const auto& t : mod->textures) {
        auto* o = ml->texture(t.id);
        if (!o || !sameTexture(*o, t)) mine.insert(t.id);
    }
    for (const auto& p : mod->sprites) {
        auto* o = ml->sprite(p.id);
        if (!o || !sameSprite(*o, p)) {
            mine.insert(p.texture);
            if (o) mine.insert(o->texture);
        }
    }
    Spd out = *gl;
    for (const auto& t : mod->textures)
        if (mine.count(t.id)) setTexture(out, t);
    for (const auto& p : mod->sprites)
        if (mine.count(p.texture)) setSprite(out, p);
    for (const auto& t : mod->textures) (mine.count(t.id) ? stats.fromMod : stats.fromGame) += 1;
    return write(out);
}

std::optional<std::vector<uint8_t>> merge(const std::vector<uint8_t>& original, const std::vector<std::vector<uint8_t>>& mods,
                                          size_t& changes, std::string* why) {
    std::string w;
    auto o = read(original, &w);
    if (!o) {
        if (why) *why = "the game's file: " + w;
        return std::nullopt;
    }
    Spd out = *o;
    changes = 0;
    for (const auto& bytes : mods) {
        auto m = read(bytes, &w);
        if (!m) {
            if (why) *why = "a mod's file: " + w;
            return std::nullopt;
        }
        for (const auto& t : m->textures) {
            auto* base = o->texture(t.id);
            if (base && sameTexture(*base, t)) continue;
            auto* cur = out.texture(t.id);
            if (cur && sameTexture(*cur, t)) continue;
            setTexture(out, t);
            ++changes;
        }
        for (const auto& p : m->sprites) {
            auto* base = o->sprite(p.id);
            if (base && sameSprite(*base, p)) continue;
            auto* cur = out.sprite(p.id);
            if (cur && sameSprite(*cur, p)) continue;
            setSprite(out, p);
            ++changes;
        }
    }
    return write(out);
}

bool isLooseName(const std::string& name) { return parseName(name).kind != Name::Kind::None; }

std::optional<PatchResult> patch(const std::vector<uint8_t>& base, const std::vector<Loose>& files, std::string* why) {
    auto s = read(base, why);
    if (!s) return std::nullopt;
    PatchResult r;
    auto ddsSize = [](const std::vector<uint8_t>& d, uint32_t& width, uint32_t& height) {
        if (d.size() < 20 || std::memcmp(d.data(), "DDS ", 4) != 0) return false;
        height = le32(&d[12]);
        width = le32(&d[16]);
        return true;
    };
    std::vector<std::pair<const Loose*, Name>> named;
    std::map<uint32_t, const Loose*> emuSprites;  // spr_<id>.spdspr, for the spr_ textures that list them
    for (const auto& f : files) {
        auto n = parseName(f.name);
        if (n.kind == Name::Kind::None) r.skipped.push_back(f.name + ": not a texture or sprite name the app knows");
        else if (n.kind == Name::Kind::EmuSprite) emuSprites[n.ids[0]] = &f;
        else named.push_back({&f, n});
    }
    uint32_t next = 0;  // the id a new texture gets
    for (const auto& t : s->textures) next = std::max(next, t.id + 1);
    auto newTexture = [&](const Loose& f, const std::string& desc) -> uint32_t {
        Texture t;
        t.id = next++;
        put32(t.entry.data(), t.id);
        uint32_t wd = 0, ht = 0;
        if (ddsSize(f.data, wd, ht)) {
            put32(&t.entry[16], wd);
            put32(&t.entry[20], ht);
        }
        std::copy(desc.begin(), desc.begin() + long(std::min<size_t>(desc.size(), 15)), t.entry.begin() + 32);
        t.data = f.data;
        s->textures.push_back(std::move(t));
        return s->textures.back().id;
    };
    auto pointAt = [](Sprite& p, uint32_t texture) {
        p.texture = texture;
        put32(&p.entry[4], texture);
    };
    std::set<uint32_t> usedEmuSprites;
    for (const auto& [f, n] : named) {
        switch (n.kind) {
            case Name::Kind::AemulusTexture:
            case Name::Kind::EmuTexture: {
                auto* t = s->texture(n.ids[0]);
                if (!t) {
                    r.skipped.push_back(f->name + ": the game's file has no texture " + std::to_string(n.ids[0]));
                    break;
                }
                if (n.except.empty()) {
                    // Aemulus replaces the texture's data; the SPD emulator gives every sprite on it the new texture,
                    // which looks the same: its size is the new one's.
                    t->data = f->data;
                    uint32_t wd = 0, ht = 0;
                    if (n.kind == Name::Kind::EmuTexture && ddsSize(f->data, wd, ht)) {
                        put32(&t->entry[16], wd);
                        put32(&t->entry[20], ht);
                    }
                } else {
                    const uint32_t old = n.ids[0];
                    const uint32_t id = newTexture(*f, "texture_" + std::to_string(next));
                    for (auto& p : s->sprites)
                        if (p.texture == old && std::find(n.except.begin(), n.except.end(), p.id) == n.except.end()) pointAt(p, id);
                }
                ++r.applied;
                break;
            }
            case Name::Kind::AemulusSprite: {
                if (f->data.size() < kSprite) {
                    r.skipped.push_back(f->name + ": too short for a sprite");
                    break;
                }
                auto* p = s->sprite(n.ids[0]);
                if (!p) {
                    r.skipped.push_back(f->name + ": the game's file has no sprite " + std::to_string(n.ids[0]));
                    break;
                }
                std::copy(f->data.begin(), f->data.begin() + kSprite, p->entry.begin());
                put32(p->entry.data(), p->id);
                p->texture = le32(&p->entry[4]);
                ++r.applied;
                break;
            }
            case Name::Kind::EmuNewTexture: {
                // A new texture for these sprites: each one's entry from spr_<id>.spdspr if there's one (a new sprite
                // needs it), or the game's.
                std::vector<uint32_t> ids;
                for (auto id : n.ids) {
                    auto e = emuSprites.find(id);
                    if (e != emuSprites.end() && e->second->data.size() >= kSprite) {
                        Sprite p;
                        std::copy(e->second->data.begin(), e->second->data.begin() + kSprite, p.entry.begin());
                        p.id = id;
                        put32(p.entry.data(), id);
                        setSprite(*s, p);
                        usedEmuSprites.insert(id);
                    }
                    if (s->sprite(id)) ids.push_back(id);
                }
                if (ids.empty()) {
                    r.skipped.push_back(f->name + ": the game's file has none of those sprites");
                    break;
                }
                const uint32_t id = newTexture(*f, "texture_" + std::to_string(next));
                for (auto sid : ids) pointAt(*s->sprite(sid), id);
                ++r.applied;
                break;
            }
            default: break;
        }
    }
    for (const auto& [id, f] : emuSprites)
        if (!usedEmuSprites.count(id))
            r.skipped.push_back(f->name + ": a sprite entry is used with a texture named for it (spr_" + std::to_string(id) +
                                ".dds), and there isn't one");
    r.bytes = write(*s);
    return r;
}

}  // namespace mm::spd
