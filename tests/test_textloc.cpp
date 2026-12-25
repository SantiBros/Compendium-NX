// Mods made for the game in another language, in the player's (text, names, sprites, fonts), and files several
// mods bring put together, as the archive is built.
#include <cstring>

#include "atlusmsg.hpp"
#include "cpk.hpp"
#include "gamefiles.hpp"
#include "helpers.hpp"
#include "library.hpp"
#include "pak.hpp"
#include "spd.hpp"
#include "tblpatch.hpp"
#include "test.hpp"
#include "textloc.hpp"

using namespace mm;

namespace {

const std::string kPatch = "atmosphere/contents/01005CA01580E000/romfs/CPK/PATCH1.CPK";

std::string fixture(const std::string& name) { return th::read(fs::path(MM_FIXTURES) / "msg" / name); }
std::vector<uint8_t> v(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }
std::string s(const std::vector<uint8_t>& b) { return std::string(b.begin(), b.end()); }

std::string names(const std::vector<std::vector<std::string>>& sections) {
    std::vector<tbl::NameSection> out;
    for (const auto& sec : sections) {
        tbl::NameSection ns;
        uint16_t at = 0;
        for (const auto& n : sec) {
            ns.pointers.push_back(at);
            ns.names.push_back(v(n));
            at = uint16_t(at + n.size() + 1);
        }
        out.push_back(ns);
    }
    return s(tbl::writeNames(out));
}

std::vector<std::string> section(const std::string& table, size_t i) {
    std::vector<tbl::NameSection> secs;
    if (!tbl::readNames(v(table), secs) || i >= secs.size()) return {"<unreadable>"};
    std::vector<std::string> out;
    for (const auto& n : secs[i].names) out.push_back(s(n));
    return out;
}

void put32(uint8_t* p, uint32_t x) {
    for (int i = 0; i < 4; ++i) p[i] = uint8_t(x >> (8 * i));
}

std::string sprites(uint8_t t1, uint8_t t2) {
    spd::Spd f;
    std::memcpy(f.header.data(), "SPR0", 4);
    for (uint32_t id : {1u, 2u}) {
        spd::Texture t;
        t.id = id;
        put32(&t.entry[0], id);
        t.data.assign(32, id == 1 ? t1 : t2);
        std::memcpy(t.data.data(), "DDS ", 4);
        f.textures.push_back(t);
        spd::Sprite p;
        p.id = id;
        p.texture = id;
        put32(&p.entry[0], id);
        put32(&p.entry[4], id);
        f.sprites.push_back(p);
    }
    return s(spd::write(f));
}

std::string pakOf(const std::vector<std::pair<std::string, std::string>>& members) {
    pak::Pak p;
    p.layout = pak::Layout::V2;
    p.bigEndian = true;
    for (const auto& [n, d] : members) {
        auto b = v(d);
        b.resize((b.size() + 31) / 32 * 32, 0);
        p.entries.push_back({n, b});
    }
    return s(pak::write(p));
}

std::string member(const std::string& pakBytes, const std::string& name) {
    auto p = pak::read(v(pakBytes));
    auto* e = p.find(name);
    return e ? s(e->data) : "<missing>";
}

// A page of a dialog in a message script (its terminators left out), or "<none>".
std::string text(const std::string& bmdOrBf, const std::string& dialog, size_t page = 0) {
    auto bytes = v(bmdOrBf);
    if (msg::isBf(bytes)) bytes = *msg::bfMessages(bytes);
    auto m = msg::read(bytes);
    if (!m) return "<unreadable>";
    for (const auto& d : m->dialogs) {
        if (d.name != dialog || page >= d.pages.size()) continue;
        size_t a = d.pages[page], e = page + 1 < d.pages.size() ? d.pages[page + 1] : d.text.size();
        std::string out(d.text.begin() + long(a), d.text.begin() + long(e));
        while (!out.empty() && out.back() == '\0') out.pop_back();
        return out;
    }
    return "<none>";
}

struct Env {
    t::TempDir tmp;
    fs::path sd = tmp.path / "sd";
    fs::path data = tmp.path / "sd/switch/Compendium";
    fs::path src = tmp.path / "src";
    fs::path game = tmp.path / "game";
    Library lib{sd, data};
    int n = 0;
    std::shared_ptr<GameFileList> list = std::make_shared<GameFileList>();
    std::vector<std::string> gamePaths;

    void gameFile(const std::string& path, const std::string& contents) {
        th::write(game / path, contents);
        gamePaths.push_back(path);
        GameFileList::save(tmp.path / "files.txt", gamePaths);
        list->load(tmp.path / "files.txt");
        lib.setGameFileList(list);
    }
    void readable() {
        lib.setOriginalReader([this](const std::string& path, const fs::path& dest) {
            std::error_code ec;
            for (const auto& p : gamePaths)
                if (cpk::pathKey(p) == cpk::pathKey(path)) {
                    fs::create_directories(dest.parent_path());
                    fs::copy_file(game / p, dest, fs::copy_options::overwrite_existing, ec);
                    return !ec;
                }
            return false;
        });
    }
    InstallSet files(std::vector<std::pair<std::string, std::string>> cpkFiles,
                     std::vector<std::pair<std::string, std::string>> patches = {}) {
        InstallSet set;
        for (auto& [path, d] : cpkFiles) {
            auto f = src / std::to_string(n++);
            th::write(f, d);
            set.files.push_back({f, path});
        }
        for (auto& [path, d] : patches) {
            auto f = src / std::to_string(n++);
            th::write(f, d);
            set.patches.push_back({f, path});
        }
        return set;
    }
    ModRecord rec(const std::string& id) {
        ModRecord r;
        r.id = id;
        r.name = id;
        r.game = Game::P5R;
        return r;
    }
    bool has(const std::string& path) {
        for (const auto& e : cpk::read(sd / kPatch).entries)
            if (cpk::pathKey(e.path()) == cpk::pathKey(path)) return true;
        return false;
    }
    std::string inCpk(const std::string& path) {
        auto archive = sd / kPatch;
        for (const auto& e : cpk::read(archive).entries)
            if (cpk::pathKey(e.path()) == cpk::pathKey(path)) {
                auto out = tmp.path / "peek";
                cpk::extract(archive, e, out);
                return th::read(out);
            }
        return "<missing>";
    }
    bool noted(const std::string& id, const std::string& part) {
        for (const auto& note : lib.find(id)->buildNotes)
            if (note.find(part) != std::string::npos) return true;
        return false;
    }
    void dumpNotes(const std::string& id) {
        for (const auto& note : lib.find(id)->buildNotes) std::cerr << "    note: " << note << "\n";
    }
};

}  // namespace

TEST("textloc: NAME.TBL names the mod didn't change are the game's") {
    auto en = names({{"Fire", "Ice", "Wind"}, {"Arsene", "Pixie"}});
    auto es = names({{"Fuego", "Hielo", "Viento"}, {"Arsene", "Pixie"}});
    auto mod = names({{"Fire", "Frost", "Wind", "Light"}, {"Arsene", "Pixie"}});
    loc::Stats st;
    std::string why;
    auto out = loc::localize(loc::Kind::Names, v(mod), v(en), v(es), "EN", "ES", st, &why);
    CHECK(out.has_value());
    if (!out) return;
    CHECK(section(s(*out), 0) == std::vector<std::string>({"Fuego", "Frost", "Viento", "Light"}));
    CHECK(section(s(*out), 1) == std::vector<std::string>({"Arsene", "Pixie"}));
    CHECK_EQ(st.fromGame, size_t(4));
    CHECK_EQ(st.fromMod, size_t(2));
    CHECK(loc::kindOf("ES/BATTLE/TABLE/NAME.TBL") == loc::Kind::Names);
    CHECK(loc::kindOf("BASE/BATTLE/TABLE/SKILL.TBL") == loc::Kind::None);
    CHECK(loc::kindOf("EN/FONT/FONT0.FNT") == loc::Kind::Font);
    CHECK(loc::mergeable("x/y.BMD") && loc::mergeable("x/y.spd") && loc::mergeable("x/y.bf") && !loc::mergeable("x/y.tbl"));
}

namespace {
// An FTD table (big-endian, type 0) with one entry of 8-byte records.
std::string ftd(const std::vector<std::string>& records) {
    std::string body;
    for (auto r : records) body += r.append(8 - r.size(), '\0');
    auto be = [](uint32_t x) {
        std::string o(4, '\0');
        for (int i = 0; i < 4; ++i) o[size_t(i)] = char(x >> (24 - 8 * i));
        return o;
    };
    std::string head = be(0x00010000) + "FTD0" + be(uint32_t(32 + 16 + body.size())) + be(1) + be(32);
    head.resize(32, '\0');
    return head + be(0) + be(uint32_t(body.size())) + be(uint32_t(records.size())) + be(0) + body;
}
}  // namespace

TEST("textloc: table records the mod didn't change are the game's") {
    auto en = ftd({"Leblanc", "Shibuya", "Mementos"});
    auto es = ftd({"Leblanc", "Shibuya", "Memento"});
    auto mod = ftd({"Leblanc", "Akiba", "Mementos"});
    loc::Stats st;
    std::string why;
    auto out = loc::localize(loc::Kind::Tables, v(mod), v(en), v(es), "EN", "ES", st, &why);
    CHECK(out.has_value());
    if (!out) return;
    CHECK(s(*out) == ftd({"Leblanc", "Akiba", "Memento"}));
    CHECK_EQ(st.fromGame, size_t(2));
    CHECK_EQ(st.fromMod, size_t(1));
    CHECK(loc::kindOf("EN/INIT/CMPTABLE/chatTitleName.ctd") == loc::Kind::Tables);
    CHECK(!loc::localize(loc::Kind::Tables, v(ftd({"a", "b"})), v(en), v(es), "EN", "ES", st, &why));
}

TEST("adapt: an English mod's text shows the game's Spanish wherever the mod didn't change it") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.gameFile("EN/EVENT_DATA/MESSAGE/E100.BMD", fixture("en.bmd"));
    env.gameFile("ES/EVENT_DATA/MESSAGE/E100.BMD", fixture("es.bmd"));
    env.gameFile("EN/FIELD/SCRIPT/F100.BF", fixture("en.bf"));
    env.gameFile("ES/FIELD/SCRIPT/F100.BF", fixture("es.bf"));
    env.lib.add(env.rec("talk"), env.files({{"EN/EVENT_DATA/MESSAGE/E100.BMD", fixture("mod.bmd")},
                                            {"EN/FIELD/SCRIPT/F100.BF", fixture("mod.bf")}}),
                true);
    // Without the game's own files: as before, the English copy, and the mod says what it waits for.
    CHECK_EQ(env.inCpk("ES/EVENT_DATA/MESSAGE/E100.BMD"), fixture("mod.bmd"));
    CHECK(env.noted("talk", "open the app from the game"));

    env.readable();
    env.lib.apply();
    const auto bmd = env.inCpk("ES/EVENT_DATA/MESSAGE/E100.BMD");
    CHECK_EQ(text(bmd, "MSG_000"), std::string("Hola, \xF2\x01\x03\x01\namigo."));  // the game's Spanish
    CHECK_EQ(text(bmd, "MSG_001", 1), std::string("My treat."));                      // what the mod wrote
    CHECK_EQ(text(bmd, "MOD_NEW"), std::string("A new line."));
    const auto bf = env.inCpk("ES/FIELD/SCRIPT/F100.BF");
    CHECK_EQ(text(bf, "MSG_000"), std::string("Hola, \xF2\x01\x03\x01\namigo."));
    CHECK_EQ(bf.substr(bf.size() - 14), fixture("mod.bf").substr(fixture("mod.bf").size() - 14));  // the mod's code and strings
    CHECK_EQ(env.inCpk("EN/EVENT_DATA/MESSAGE/E100.BMD"), fixture("mod.bmd"));  // English stays the mod's own
    CHECK(env.noted("talk", "In Spanish (text): in its 2 files made for the game in English"));
    CHECK(env.noted("talk", "stay as it has them"));
    CHECK(env.noted("talk", "8 dialogs are the game's own; 4 the mod wrote or changed stay as it has them"));
    CHECK(!env.noted("talk", "open the app from the game"));

    // In English, nothing to do.
    env.lib.setGameLanguage(Game::P5R, "EN");
    env.lib.apply();
    CHECK_EQ(env.inCpk("EN/EVENT_DATA/MESSAGE/E100.BMD"), fixture("mod.bmd"));
    CHECK(!env.has("ES/EVENT_DATA/MESSAGE/E100.BMD"));
}

TEST("adapt: two mods' text for one file is put together, in any language") {
    Env env;
    env.gameFile("EN/EVENT_DATA/MESSAGE/E100.BMD", fixture("en.bmd"));
    env.gameFile("ES/EVENT_DATA/MESSAGE/E100.BMD", fixture("es.bmd"));
    env.readable();
    env.lib.setGameLanguage(Game::P5R, "EN");
    env.lib.add(env.rec("a"), env.files({{"EN/EVENT_DATA/MESSAGE/E100.BMD", fixture("mod.bmd")}}), true);
    env.lib.add(env.rec("b"), env.files({{"EN/EVENT_DATA/MESSAGE/E100.BMD", fixture("mod2.bmd")}}), true);
    auto en = env.inCpk("EN/EVENT_DATA/MESSAGE/E100.BMD");
    CHECK_EQ(text(en, "MSG_001", 1), std::string("My treat."));  // a's
    CHECK_EQ(text(en, "SEL_000"), std::string("Sure"));          // b's
    CHECK(env.noted("a", "as Aemulus does"));
    CHECK(env.noted("b", "as Aemulus does"));

    env.lib.setGameLanguage(Game::P5R, "ES");
    env.lib.apply();
    auto es = env.inCpk("ES/EVENT_DATA/MESSAGE/E100.BMD");
    CHECK_EQ(text(es, "MSG_001", 1), std::string("My treat."));
    CHECK_EQ(text(es, "SEL_000"), std::string("Sure"));
    CHECK_EQ(text(es, "MSG_000"), std::string("Hola, \xF2\x01\x03\x01\namigo."));
    CHECK_EQ(text(es, "SEL_000", 1), std::string("Nope"));
}

TEST("adapt: NAME.TBL from an English mod, in Spanish, with table patches on top") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.gameFile("EN/BATTLE/TABLE/NAME.TBL", names({{"Fire", "Ice", "Wind"}}));
    env.gameFile("ES/BATTLE/TABLE/NAME.TBL", names({{"Fuego", "Hielo", "Viento"}}));
    env.readable();
    env.lib.add(env.rec("names"), env.files({{"EN/BATTLE/TABLE/NAME.TBL", names({{"Fire", "Frost", "Wind"}})}}), true);
    CHECK(section(env.inCpk("ES/BATTLE/TABLE/NAME.TBL"), 0) == std::vector<std::string>({"Fuego", "Frost", "Viento"}));
    const std::string tbp = R"({"Version":1,"Patches":[{"tbl":"NAME","section":0,"index":2,"name":"Brisa"}]})";
    env.lib.add(env.rec("patch"), env.files({}, {{"tblpatches/name.tbp", tbp}}), true);
    CHECK(section(env.inCpk("ES/BATTLE/TABLE/NAME.TBL"), 0) == std::vector<std::string>({"Fuego", "Frost", "Brisa"}));
    CHECK(env.noted("names", "In Spanish (names): in its file made for the game in English, 2 names are the game's own; 1 the mod"));
}

TEST("adapt: a font for another language is used only where the game's fonts are the same") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.gameFile("EN/FONT/FONT0.FNT", "english font");
    env.gameFile("ES/FONT/FONT0.FNT", "efigs font");
    env.lib.add(env.rec("font"), env.files({{"EN/FONT/FONT0.FNT", "comic sans"}}), true);
    CHECK(!env.has("ES/FONT/FONT0.FNT"));  // not known yet: not risked
    env.readable();
    env.lib.apply();
    CHECK(!env.has("ES/FONT/FONT0.FNT"));
    CHECK_EQ(env.inCpk("EN/FONT/FONT0.FNT"), std::string("comic sans"));
    CHECK(env.noted("font", "would show the wrong letters"));

    Env same;
    same.lib.setGameLanguage(Game::P5R, "FR");
    same.gameFile("EN/FONT/FONT0.FNT", "one font");
    same.gameFile("FR/FONT/FONT0.FNT", "one font");
    same.readable();
    same.lib.add(same.rec("font"), same.files({{"EN/FONT/FONT0.FNT", "comic sans"}}), true);
    CHECK_EQ(same.inCpk("FR/FONT/FONT0.FNT"), std::string("comic sans"));
    CHECK(same.noted("font", "is used with the game in French too"));
    CHECK(!same.noted("font", "also used with the game in French"));
    CHECK(!env.noted("font", "also used with the game in Spanish"));
}

TEST("adapt: sprites from an English mod keep the game's Spanish textures it didn't change, and take loose pieces") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.gameFile("EN/BATTLE/GUI/PANEL.SPD", sprites(0x10, 0xE0));
    env.gameFile("ES/BATTLE/GUI/PANEL.SPD", sprites(0x10, 0x50));
    env.readable();
    env.lib.add(env.rec("color"), env.files({{"EN/BATTLE/GUI/PANEL.SPD", sprites(0x99, 0xE0)}}), true);
    auto out = spd::read(v(env.inCpk("ES/BATTLE/GUI/PANEL.SPD")));
    CHECK(out.has_value());
    if (!out) return;
    CHECK_EQ(int(out->texture(1)->data[8]), 0x99);
    CHECK_EQ(int(out->texture(2)->data[8]), 0x50);
    CHECK(env.noted("color", "In Spanish (sprites): in its file made for the game in English, 1 texture is the game's own; 1 the mod wrote or changed stays"));

    // Aemulus-style loose textures, in a folder named after the file: put in it.
    std::string tex(32, '\x77');
    std::memcpy(tex.data(), "DDS ", 4);
    env.lib.add(env.rec("loose"), env.files({{"ES/BATTLE/GUI/PANEL/texture[2].dds", tex}}), true);
    out = spd::read(v(env.inCpk("ES/BATTLE/GUI/PANEL.SPD")));
    CHECK(out.has_value());
    if (!out) return;
    CHECK_EQ(int(out->texture(1)->data[8]), 0x99);  // the first mod's, still
    CHECK_EQ(int(out->texture(2)->data[8]), 0x77);
    CHECK(!env.has("ES/BATTLE/GUI/PANEL/texture[2].dds"));
    CHECK(env.noted("loose", "put in the game's ES/BATTLE/GUI/PANEL.SPD"));
}

TEST("adapt: text inside containers, from an English mod, in Spanish; and two mods' merged") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.gameFile("EN/INIT/DATMSG.PAK", pakOf({{"datItemHelp.bmd", fixture("en.bmd")}, {"other.dat", "en other"}}));
    env.gameFile("ES/INIT/DATMSG.PAK", pakOf({{"datItemHelp.bmd", fixture("es.bmd")}, {"other.dat", "es other"}}));
    env.readable();
    // One mod brings the whole English container, another a loose file for it.
    env.lib.add(env.rec("whole"), env.files({{"EN/INIT/DATMSG.PAK", pakOf({{"datItemHelp.bmd", fixture("mod.bmd")},
                                                                          {"other.dat", "en other"}})}}),
                true);
    auto pk = env.inCpk("ES/INIT/DATMSG.PAK");
    CHECK_EQ(text(member(pk, "datItemHelp.bmd"), "MSG_000"), std::string("Hola, \xF2\x01\x03\x01\namigo."));
    CHECK_EQ(text(member(pk, "datItemHelp.bmd"), "MSG_001", 1), std::string("My treat."));
    CHECK_EQ(member(pk, "other.dat").substr(0, 8), std::string("es other"));
    env.lib.add(env.rec("loose"), env.files({{"EN/INIT/DATMSG/datItemHelp.bmd", fixture("mod2.bmd")}}), true);
    pk = env.inCpk("ES/INIT/DATMSG.PAK");
    auto help = member(pk, "datItemHelp.bmd");
    CHECK_EQ(text(help, "MSG_001", 1), std::string("My treat."));  // the first mod's
    CHECK_EQ(text(help, "SEL_000"), std::string("Sure"));          // the second's
    CHECK_EQ(text(help, "MSG_002"), std::string("Un \xF3\x44\x2D\x02\x02\x01 texto."));
    CHECK(env.noted("loose", "as Aemulus does"));
}

TEST("adapt: English text a mod put in PATCH1/ is put in Spanish too") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.gameFile("EN/EVENT_DATA/MESSAGE/E100.BMD", fixture("en.bmd"));
    env.gameFile("ES/EVENT_DATA/MESSAGE/E100.BMD", fixture("es.bmd"));
    env.readable();
    env.lib.add(env.rec("p1"), env.files({{"PATCH1/EVENT_DATA/MESSAGE/E100.BMD", fixture("mod.bmd")}}), true);
    CHECK(!env.has("PATCH1/EVENT_DATA/MESSAGE/E100.BMD"));  // read before Spanish: it would hide it
    CHECK_EQ(env.inCpk("EN/EVENT_DATA/MESSAGE/E100.BMD"), fixture("mod.bmd"));
    const auto es = env.inCpk("ES/EVENT_DATA/MESSAGE/E100.BMD");
    CHECK_EQ(text(es, "MSG_000"), std::string("Hola, \xF2\x01\x03\x01\namigo."));
    CHECK_EQ(text(es, "MSG_001", 1), std::string("My treat."));
    CHECK(env.noted("p1", "in PATCH1/"));
    // In English it stays where the mod put it.
    env.lib.setGameLanguage(Game::P5R, "EN");
    env.lib.apply();
    CHECK_EQ(env.inCpk("PATCH1/EVENT_DATA/MESSAGE/E100.BMD"), fixture("mod.bmd"));
}

TEST("adapt: flow scripts several mods change only the text of are put together") {
    Env env;
    env.lib.setGameLanguage(Game::P5R, "EN");
    env.gameFile("EN/FIELD/SCRIPT/F100.BF", fixture("en.bf"));
    env.readable();
    auto a = msg::bfWithMessages(v(fixture("en.bf")), v(fixture("mod.bmd")));
    auto b = msg::bfWithMessages(v(fixture("en.bf")), v(fixture("mod2.bmd")));
    env.lib.add(env.rec("a"), env.files({{"EN/FIELD/SCRIPT/F100.BF", s(*a)}}), true);
    env.lib.add(env.rec("b"), env.files({{"EN/FIELD/SCRIPT/F100.BF", s(*b)}}), true);
    auto bf = env.inCpk("EN/FIELD/SCRIPT/F100.BF");
    CHECK_EQ(text(bf, "MSG_001", 1), std::string("My treat."));
    CHECK_EQ(text(bf, "SEL_000"), std::string("Sure"));
    CHECK(env.noted("a", "as Aemulus does"));
}
