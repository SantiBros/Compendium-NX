// Mods adapted while the archive is built: the game's language, Aemulus' patches, files inside containers.
#include "adapt.hpp"
#include "cpk.hpp"
#include "exefs.hpp"
#include "gamefiles.hpp"
#include "helpers.hpp"
#include "library.hpp"
#include "pak.hpp"
#include "test.hpp"

using namespace mm;

namespace {

const std::string kPatch = "atmosphere/contents/01005CA01580E000/romfs/CPK/PATCH1.CPK";

std::string str(const std::vector<uint8_t>& v) { return std::string(v.begin(), v.end()); }
std::vector<uint8_t> bytes(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

std::string pakOf(const std::vector<std::pair<std::string, std::string>>& members) {
    pak::Pak p;
    p.layout = pak::Layout::V2;
    p.bigEndian = true;
    for (const auto& [n, d] : members) {
        auto b = bytes(d);
        b.resize((b.size() + 31) / 32 * 32, 0);
        p.entries.push_back({n, b});
    }
    return str(pak::write(p));
}

// The member's data without the padding to 32 bytes.
std::string member(const std::string& pakBytes, const std::string& name) {
    auto p = pak::read(bytes(pakBytes));
    auto* e = p.find(name);
    if (!e) return "<missing>";
    auto s = str(e->data);
    while (!s.empty() && s.back() == '\0') s.pop_back();
    return s;
}

std::string table(const std::vector<std::string>& sections) {
    std::string o;
    for (const auto& s : sections) {
        uint32_t n = uint32_t(s.size());
        o += char(n >> 24);
        o += char(n >> 16);
        o += char(n >> 8);
        o += char(n);
        o += s;
        while (o.size() % 16) o += '\0';
    }
    return o;
}

// A game whose own files live in a folder (as the app reads them from the game's CPKs).
struct Env {
    t::TempDir tmp;
    fs::path sd = tmp.path / "sd";
    fs::path data = tmp.path / "sd/switch/Compendium";
    fs::path src = tmp.path / "src";
    fs::path game = tmp.path / "game";  // the game's files, by CPK path
    Library lib{sd, data};
    int n = 0;
    std::shared_ptr<GameFileList> list = std::make_shared<GameFileList>();
    std::vector<std::string> gamePaths;
    int reads = 0;

    void gameFile(const std::string& path, const std::string& contents) {
        th::write(game / path, contents);
        gamePaths.push_back(path);
        GameFileList::save(tmp.path / "files.txt", gamePaths);
        list->load(tmp.path / "files.txt");
        lib.setGameFileList(list);
    }
    void readable(bool yes) {
        if (!yes) return lib.setOriginalReader({});
        lib.setOriginalReader([this](const std::string& path, const fs::path& dest) {
            std::error_code ec;
            for (const auto& p : gamePaths)
                if (cpk::pathKey(p) == cpk::pathKey(path)) {
                    ++reads;
                    fs::create_directories(dest.parent_path());
                    fs::copy_file(game / p, dest, fs::copy_options::overwrite_existing, ec);
                    return !ec;
                }
            return false;
        });
    }
    InstallSet files(std::vector<std::pair<std::string, std::string>> cpkFiles,
                     std::vector<std::pair<std::string, std::string>> patches = {}) {
        InstallSet s;
        for (auto& [path, d] : cpkFiles) {
            auto f = src / std::to_string(n++);
            th::write(f, d);
            s.files.push_back({f, path});
        }
        for (auto& [path, d] : patches) {
            auto f = src / std::to_string(n++);
            th::write(f, d);
            s.patches.push_back({f, path});
        }
        return s;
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
    const ModRecord& mod(const std::string& id) { return *lib.find(id); }
    bool noted(const std::string& id, const std::string& part) {
        for (const auto& n : mod(id).buildNotes)
            if (n.find(part) != std::string::npos) return true;
        return false;
    }
};

}  // namespace

TEST("adapt: an English-only mod is used with the game in Spanish") {
    Env env;
    // The game's own PATCH1.CPK, with the update's opening.
    th::makeCpk(env.lib.originalPatchCpk(Game::P5R), {{"PATCH1/MOVIE/MOV000.USM", "1.0.2 opening"}}, env.tmp.path);
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.lib.add(env.rec("og"), env.files({{"EN/MOVIE/MOV000.USM", "P5 opening"}, {"EN/MOVIE/MOV050.USM", "50"},
                                          {"BASE/X.BIN", "x"}}),
                true);
    CHECK_EQ(env.inCpk("EN/MOVIE/MOV000.USM"), std::string("P5 opening"));
    CHECK_EQ(env.inCpk("ES/MOVIE/MOV000.USM"), std::string("P5 opening"));
    CHECK_EQ(env.inCpk("ES/MOVIE/MOV050.USM"), std::string("50"));
    CHECK(!env.has("PATCH1/MOVIE/MOV000.USM"));  // it would hide the mod's opening
    CHECK(!env.has("ES/X.BIN"));
    CHECK(!env.has("ES/BASE/X.BIN"));
    CHECK(env.noted("og", "with the game in Spanish"));
    CHECK_EQ(env.lib.buildStatus(Game::P5R).language, std::string("ES"));

    // A mod that has its own Spanish file keeps it.
    env.lib.add(env.rec("es"), env.files({{"EN/MENU.BMD", "english"}, {"ES/MENU.BMD", "spanish"}}), true);
    CHECK_EQ(env.inCpk("ES/MENU.BMD"), std::string("spanish"));

    // Turned off, nothing is copied either.
    env.lib.setLanguageCopies(Game::P5R, false);
    env.lib.apply();
    CHECK(!env.has("ES/MOVIE/MOV000.USM"));
    CHECK(env.mod("og").buildNotes.empty());
    env.lib.setLanguageCopies(Game::P5R, true);

    // In English, nothing is copied.
    env.lib.setGameLanguage(Game::P5R, "EN");
    env.lib.apply();
    CHECK(!env.has("ES/MOVIE/MOV000.USM"));
    CHECK(env.mod("og").buildNotes.empty());
}

TEST("adapt: Aemulus table patches go onto the game's table, once the app has it") {
    Env env;
    env.gameFile("BASE/BATTLE/TABLE/SKILL.TBL", table({std::string(8, '\0'), std::string(4, '\x07')}));
    env.gameFile("ES/BATTLE/TABLE/NAME.TBL", "");
    const std::string tbp = R"({"Version":1,"Patches":[{"tbl":"SKILL","section":0,"offset":2,"data":"AA BB"}]})";
    env.lib.add(env.rec("exp"), env.files({}, {{"tblpatches/exp.tbp", tbp}}), true);
    // The app can't read the game's files yet: the mod waits and says so.
    CHECK(env.lib.buildStatus(Game::P5R).waitingForGameFiles);
    CHECK(env.noted("exp", "open the app from the game"));
    CHECK(!fs::exists(env.sd / kPatch) || !env.has("BASE/BATTLE/TABLE/SKILL.TBL"));

    env.readable(true);
    env.lib.apply();
    CHECK(!env.lib.buildStatus(Game::P5R).waitingForGameFiles);
    CHECK_EQ(env.inCpk("BASE/BATTLE/TABLE/SKILL.TBL"),
             table({std::string("\0\0\xAA\xBB\0\0\0\0", 8), std::string(4, '\x07')}));
    CHECK(env.noted("exp", "Table patches applied to SKILL.TBL"));
    // Kept: the patch still applies without the game, and after a restart.
    env.readable(false);
    env.lib.rebuild(Game::P5R);
    CHECK_EQ(env.inCpk("BASE/BATTLE/TABLE/SKILL.TBL").substr(6, 2), std::string("\xAA\xBB"));
    Library again{env.sd, env.data};
    CHECK(again.load());
    CHECK_EQ(again.find("exp")->patchFiles.size(), size_t(1));

    // On top of a mod that brings the whole table: theirs, patched.
    env.lib.add(env.rec("full"), env.files({{"BASE/BATTLE/TABLE/SKILL.TBL", table({std::string(8, '\x01')})}}), true);
    env.lib.move("full", -1);  // below the patch
    CHECK_EQ(env.inCpk("BASE/BATTLE/TABLE/SKILL.TBL"), table({std::string("\x01\x01\xAA\xBB\x01\x01\x01\x01", 8)}));
}

TEST("adapt: Aemulus binary patches") {
    Env env;
    env.gameFile("BASE/FIELD/F.BIN", "0123456789");
    env.readable(true);
    const std::string bp = R"({"Version":1,"Patches":[{"file":"BASE/FIELD/F.BIN","offset":3,"data":"41 42"},
                                                      {"file":"BASE/FIELD/F.BIN","offset":12,"data":"5A"}]})";
    env.lib.add(env.rec("bp"), env.files({}, {{"binarypatches/f.bp", bp}}), true);
    CHECK_EQ(env.inCpk("BASE/FIELD/F.BIN"), std::string("012AB56789\0\0Z", 13));
    CHECK(env.noted("bp", "Binary patches applied"));
}

TEST("adapt: a mod's file goes into the game's container") {
    Env env;
    env.gameFile("EN/INIT/DATMSG.PAK", pakOf({{"datItemHelp.bmd", "game help"}, {"datItemName.bmd", "game names"}}));
    env.gameFile("ES/INIT/DATMSG.PAK", pakOf({{"datItemHelp.bmd", "ayuda"}, {"datItemName.bmd", "nombres"}}));
    env.readable(true);
    env.lib.add(env.rec("help"), env.files({{"EN/INIT/DATMSG/datItemHelp.bmd", "mod help"}}), true);
    auto en = env.inCpk("EN/INIT/DATMSG.PAK");
    CHECK_EQ(member(en, "datItemHelp.bmd"), std::string("mod help"));
    CHECK_EQ(member(en, "datItemName.bmd"), std::string("game names"));
    CHECK(!env.has("EN/INIT/DATMSG/datItemHelp.bmd"));
    CHECK(env.noted("help", "put inside the game's EN/INIT/DATMSG.PAK"));

    // With the game in Spanish, it goes in the Spanish container too.
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.lib.apply();
    auto es = env.inCpk("ES/INIT/DATMSG.PAK");
    CHECK_EQ(member(es, "datItemHelp.bmd"), std::string("mod help"));
    CHECK_EQ(member(es, "datItemName.bmd"), std::string("nombres"));
}

TEST("adapt: containers several mods bring whole are put together") {
    Env env;
    env.gameFile("EN/INIT/DATMSG.PAK", pakOf({{"a.bmd", "A"}, {"b.bmd", "B"}, {"c.bmd", "C"}}));
    env.gameFile("ES/INIT/DATMSG.PAK", pakOf({{"a.bmd", "a-es"}, {"b.bmd", "b-es"}, {"c.bmd", "c-es"}}));
    env.readable(true);
    env.lib.add(env.rec("one"), env.files({{"EN/INIT/DATMSG.PAK", pakOf({{"a.bmd", "A1"}, {"b.bmd", "B"}, {"c.bmd", "C"}})}}), true);
    // Only one mod: its container as it is.
    CHECK_EQ(member(env.inCpk("EN/INIT/DATMSG.PAK"), "a.bmd"), std::string("A1"));
    env.lib.add(env.rec("two"), env.files({{"EN/INIT/DATMSG.PAK", pakOf({{"a.bmd", "A"}, {"b.bmd", "B2"}, {"c.bmd", "C"}})}}), true);
    auto merged = env.inCpk("EN/INIT/DATMSG.PAK");
    CHECK_EQ(member(merged, "a.bmd"), std::string("A1"));  // from "one", which "two" left as the game has it
    CHECK_EQ(member(merged, "b.bmd"), std::string("B2"));
    CHECK_EQ(member(merged, "c.bmd"), std::string("C"));

    // In Spanish: only what each mod changed goes over the Spanish files.
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.lib.apply();
    auto es = env.inCpk("ES/INIT/DATMSG.PAK");
    CHECK_EQ(member(es, "a.bmd"), std::string("A1"));
    CHECK_EQ(member(es, "b.bmd"), std::string("B2"));
    CHECK_EQ(member(es, "c.bmd"), std::string("c-es"));
    CHECK(env.noted("one", "keeping the rest of the game's Spanish files"));
}

TEST("adapt: a whole container for another language waits for the game's files") {
    Env env;
    env.gameFile("EN/INIT/DATMSG.PAK", pakOf({{"a.bmd", "A"}, {"b.bmd", "B"}}));
    env.gameFile("ES/INIT/DATMSG.PAK", pakOf({{"a.bmd", "a-es"}, {"b.bmd", "b-es"}}));
    env.lib.setGameLanguage(Game::P5R, "ES");
    env.lib.add(env.rec("one"), env.files({{"EN/INIT/DATMSG.PAK", pakOf({{"a.bmd", "A1"}, {"b.bmd", "B"}})}}), true);
    // Without the game's files, the English container doesn't replace the Spanish one.
    CHECK(!env.has("ES/INIT/DATMSG.PAK"));
    CHECK_EQ(member(env.inCpk("EN/INIT/DATMSG.PAK"), "a.bmd"), std::string("A1"));
    CHECK(env.lib.buildStatus(Game::P5R).waitingForGameFiles);
    env.readable(true);
    env.lib.apply();
    CHECK_EQ(member(env.inCpk("ES/INIT/DATMSG.PAK"), "b.bmd"), std::string("b-es"));
    CHECK_EQ(member(env.inCpk("ES/INIT/DATMSG.PAK"), "a.bmd"), std::string("A1"));
}

TEST("adapt: the game's files are read again after an update") {
    Env env;
    env.gameFile("BASE/BATTLE/TABLE/SKILL.TBL", table({std::string(4, '\0')}));
    env.lib.setGameVersion(Game::P5R, "1.0.0");
    env.readable(true);
    CHECK_EQ(env.lib.keepOriginals(Game::P5R, {"BASE/BATTLE/TABLE/SKILL.TBL", "BASE/BATTLE/TABLE/NOPE.TBL"}), size_t(1));
    CHECK_EQ(env.reads, 1);
    env.lib.keepOriginals(Game::P5R, {"BASE/BATTLE/TABLE/SKILL.TBL"});
    CHECK_EQ(env.reads, 1);  // kept
    env.lib.setGameVersion(Game::P5R, "1.0.2");
    env.lib.keepOriginals(Game::P5R, {"BASE/BATTLE/TABLE/SKILL.TBL"});
    CHECK_EQ(env.reads, 2);  // read again for the new version
}

TEST("exefs: .pchtxt to IPS32 and back") {
    std::string why;
    auto c = exefs::pchtxtToIps("// 60 FPS\n@nsobid-708BCACA873EA32BD82E00E83A1E26BE\n@flag offset_shift 0x100\n\n"
                                "@enabled\n0001A2B0 1F2003D5 // nop\n0001A2B4 \"Hi\\n\"\n@little-endian\n00000010 0A0B\n"
                                "@disabled\n00000020 FFFF\n@stop\n00000030 EEEE\n",
                                &why);
    CHECK(c.has_value());
    CHECK_EQ(c->buildId, std::string("708BCACA873EA32BD82E00E83A1E26BE"));
    CHECK_EQ(c->patches, size_t(3));
    auto recs = exefs::readIps(c->ips);
    CHECK(recs.has_value());
    CHECK_EQ(recs->size(), size_t(3));
    CHECK_EQ((*recs)[0].offset, uint32_t(0x110));
    CHECK((*recs)[0].data == std::vector<uint8_t>({0x0B, 0x0A}));
    CHECK_EQ((*recs)[1].offset, uint32_t(0x1A3B0));
    CHECK((*recs)[1].data == std::vector<uint8_t>({0x1F, 0x20, 0x03, 0xD5}));
    CHECK_EQ(str((*recs)[2].data), std::string("Hi\n"));
    CHECK_EQ(exefs::versionOfBuild(Game::P5R, c->buildId), std::string("1.0.0"));
    CHECK_EQ(exefs::versionOfBuild(Game::P5R, "0123456789ABCDEF"), std::string());
    CHECK(!exefs::pchtxtToIps("00001000 00\n", &why));
    CHECK(why.find("nsobid") != std::string::npos);
    CHECK(!exefs::pchtxtToIps("@nsobid-AB\n@disabled\n00001000 00\n", &why));
    CHECK_EQ(exefs::buildIdFromFileName("708bcaca873ea32bd82e.ips"), std::string("708BCACA873EA32BD82E"));
    CHECK_EQ(exefs::buildIdFromFileName("patch.ips"), std::string());
}

TEST("adapt: language folders") {
    CHECK_EQ(adapt::languageFolder("es"), std::string("ES"));
    CHECK_EQ(adapt::languageFolder("ja"), std::string("EN"));
    CHECK_EQ(adapt::splitLayer("ES/MOVIE/X.USM").first, std::string("es"));
    CHECK_EQ(adapt::splitLayer("SOUND_E/X").first, std::string());
}
