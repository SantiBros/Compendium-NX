// Persona 5's sprite files (.spd): read, written back, localized, merged and patched with loose pieces.
#include <cstring>

#include "spd.hpp"
#include "test.hpp"

using namespace mm;

namespace {

void put32(uint8_t* p, uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (8 * i));
}

// A DDS-looking texture of `size` bytes, its width and height in its header.
std::vector<uint8_t> dds(uint8_t fill, size_t size = 64, uint32_t w = 8, uint32_t h = 4) {
    std::vector<uint8_t> d(size, fill);
    std::memcpy(d.data(), "DDS ", 4);
    put32(&d[4], 124);
    put32(&d[12], h);
    put32(&d[16], w);
    return d;
}

spd::Texture tex(uint32_t id, std::vector<uint8_t> data, const char* desc = "tex") {
    spd::Texture t;
    t.id = id;
    put32(&t.entry[0], id);
    put32(&t.entry[16], 8);
    put32(&t.entry[20], 4);
    std::strncpy(reinterpret_cast<char*>(&t.entry[32]), desc, 15);
    t.data = std::move(data);
    return t;
}

spd::Sprite spr(uint32_t id, uint32_t texture, uint32_t x, const char* name = "sprite") {
    spd::Sprite s;
    s.id = id;
    s.texture = texture;
    put32(&s.entry[0], id);
    put32(&s.entry[4], texture);
    put32(&s.entry[0x20], x);
    std::strncpy(reinterpret_cast<char*>(&s.entry[0x70]), name, 47);
    return s;
}

std::vector<uint8_t> file(std::vector<spd::Texture> t, std::vector<spd::Sprite> s) {
    spd::Spd f;
    std::memcpy(f.header.data(), "SPR0", 4);
    put32(&f.header[4], 2);
    f.textures = std::move(t);
    f.sprites = std::move(s);
    return spd::write(f);
}

// The game's English and Spanish files: texture 2 has the words, so it differs.
std::vector<uint8_t> en() { return file({tex(1, dds(0x11)), tex(2, dds(0xE2))}, {spr(1, 1, 0), spr(2, 1, 8), spr(3, 2, 0)}); }
std::vector<uint8_t> es() { return file({tex(1, dds(0x11)), tex(2, dds(0x52))}, {spr(1, 1, 0), spr(2, 1, 8), spr(3, 2, 0)}); }

}  // namespace

TEST("spd: read and written back as it was") {
    auto bytes = en();
    auto s = spd::read(bytes);
    CHECK(s.has_value());
    if (!s) return;
    CHECK_EQ(s->textures.size(), size_t(2));
    CHECK_EQ(s->sprites.size(), size_t(3));
    CHECK_EQ(s->sprite(3)->texture, uint32_t(2));
    CHECK(s->texture(2)->data == dds(0xE2));
    CHECK(spd::write(*s) == bytes);
    // Header: magic, file size, counts, where the lists start.
    CHECK(std::memcmp(bytes.data(), "SPR0", 4) == 0);
    CHECK_EQ(uint32_t(bytes[8] | bytes[9] << 8), uint32_t(bytes.size()));
    CHECK_EQ(int(bytes[20]), 2);
    CHECK_EQ(int(bytes[22]), 3);
    // A bigger texture: laid out anew, still readable.
    s->texture(1)->data = dds(0x33, 128);
    auto bigger = spd::write(*s);
    auto again = spd::read(bigger);
    CHECK(again.has_value());
    if (again) {
        CHECK(again->texture(1)->data == dds(0x33, 128));
        CHECK(again->texture(2)->data == dds(0xE2));
    }
    std::string why;
    CHECK(!spd::read(std::vector<uint8_t>(40, 0), &why));
    auto cut = bytes;
    cut.resize(100);
    CHECK(!spd::read(cut, &why));
}

TEST("spd: the game's language for textures the mod didn't change") {
    // The mod recolors texture 1 (and moves a sprite on it); texture 2, with the words, it leaves.
    auto mod = file({tex(1, dds(0x99)), tex(2, dds(0xE2))}, {spr(1, 1, 0), spr(2, 1, 9), spr(3, 2, 0)});
    spd::Stats st;
    std::string why;
    auto out = spd::localize(mod, en(), es(), st, &why);
    CHECK(out.has_value());
    if (!out) return;
    auto s = *spd::read(*out);
    CHECK(s.texture(1)->data == dds(0x99));  // the mod's
    CHECK(s.texture(2)->data == dds(0x52));  // Spanish
    CHECK_EQ(s.sprite(2)->entry[0x20], uint8_t(9));
    CHECK_EQ(st.fromGame, size_t(1));
    CHECK_EQ(st.fromMod, size_t(1));
    // A sprite moved on texture 2 makes texture 2 the mod's too (its sprites fit its own picture).
    auto mod2 = file({tex(1, dds(0x11)), tex(2, dds(0xE2))}, {spr(1, 1, 0), spr(2, 1, 8), spr(3, 2, 4)});
    auto out2 = *spd::localize(mod2, en(), es(), st);
    CHECK(spd::read(out2)->texture(2)->data == dds(0xE2));
    // Languages laid out differently: left to the caller.
    auto odd = file({tex(1, dds(0x11)), tex(2, dds(0x52))}, {spr(1, 1, 0), spr(2, 2, 8), spr(3, 2, 0)});
    CHECK(!spd::localize(mod, en(), odd, st, &why));
}

TEST("spd: two mods' changes to one file, put together") {
    auto a = file({tex(1, dds(0x99)), tex(2, dds(0xE2))}, {spr(1, 1, 0), spr(2, 1, 8), spr(3, 2, 0)});
    auto b = file({tex(1, dds(0x11)), tex(2, dds(0x77))}, {spr(1, 1, 0), spr(2, 1, 8), spr(3, 2, 6)});
    size_t changes = 0;
    auto out = spd::merge(en(), {a, b}, changes);
    CHECK(out.has_value());
    if (!out) return;
    auto s = *spd::read(*out);
    CHECK(s.texture(1)->data == dds(0x99));
    CHECK(s.texture(2)->data == dds(0x77));
    CHECK_EQ(s.sprite(3)->entry[0x20], uint8_t(6));
    CHECK_EQ(changes, size_t(3));
}

TEST("spd: loose textures and sprites, Aemulus' and the SPD emulator's") {
    std::vector<spd::Loose> files;
    files.push_back({"tex[2].dds", dds(0x44)});                 // Aemulus: texture 2
    auto sp = spr(1, 1, 12);
    files.push_back({"1.spdspr", std::vector<uint8_t>(sp.entry.begin(), sp.entry.end())});
    files.push_back({"tex_1.dds", dds(0x55, 96, 16, 8)});       // the emulator: texture 1, its size from the DDS
    files.push_back({"spr_2_3.dds", dds(0x66)});                // a new texture for sprites 2 and 3
    files.push_back({"readme.txt", {}});
    files.push_back({"tex[9].dds", dds(0x01)});
    auto added = spr(9, 0, 30);
    files.push_back({"spr_9.spdspr", std::vector<uint8_t>(added.entry.begin(), added.entry.end())});  // a new sprite
    files.push_back({"spr_9.dds", dds(0x88)});
    files.push_back({"spr_7.spdspr", std::vector<uint8_t>(added.entry.begin(), added.entry.end())});  // no texture for it
    std::string why;
    auto r = spd::patch(en(), files, &why);
    CHECK(r.has_value());
    if (!r) return;
    CHECK_EQ(r->applied, size_t(5));
    CHECK_EQ(r->skipped.size(), size_t(3));
    auto s = *spd::read(r->bytes);
    CHECK(s.texture(2)->data == dds(0x44));
    CHECK(s.texture(1)->data == dds(0x55, 96, 16, 8));
    CHECK_EQ(s.texture(1)->entry[16], uint8_t(16));
    CHECK_EQ(s.sprite(1)->entry[0x20], uint8_t(12));
    CHECK_EQ(s.textures.size(), size_t(4));
    CHECK(s.texture(3) && s.texture(3)->data == dds(0x66));
    CHECK_EQ(s.sprite(2)->texture, uint32_t(3));
    CHECK_EQ(s.sprite(3)->texture, uint32_t(3));
    CHECK(s.sprite(9) && s.sprite(9)->texture == 4 && s.texture(4)->data == dds(0x88));
    CHECK_EQ(s.sprite(9)->entry[0x20], uint8_t(30));
    CHECK(!s.sprite(7));
    // A texture for all but some of its sprites: those keep the old one.
    auto r2 = spd::patch(en(), {{"tex_1~2.dds", dds(0x5A)}});
    CHECK(r2.has_value());
    if (r2) {
        auto s2 = *spd::read(r2->bytes);
        CHECK_EQ(s2.sprite(1)->texture, uint32_t(3));
        CHECK_EQ(s2.sprite(2)->texture, uint32_t(1));
        CHECK(s2.texture(3)->data == dds(0x5A));
        CHECK(s2.texture(1)->data == dds(0x11));
    }
    CHECK(spd::isLooseName("Texture [12].DDS"));
    CHECK(spd::isLooseName("spr_14.spdspr"));
    CHECK(spd::isLooseName("spr_1-4_9.dds"));
    CHECK(spd::isLooseName("tex_3~1-2.DDS"));
    CHECK(!spd::isLooseName("Texture 00 [p5_mapdata_01].dds"));
    CHECK(!spd::isLooseName("ICON.DDS"));
}
