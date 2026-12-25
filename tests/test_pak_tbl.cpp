#include "pak.hpp"
#include "tblpatch.hpp"
#include "test.hpp"

using namespace mm;

namespace {

std::vector<uint8_t> bytes(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

void be32(std::vector<uint8_t>& o, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) o.push_back(uint8_t(v >> s));
}
void pad16(std::vector<uint8_t>& o) { o.resize((o.size() + 15) / 16 * 16, 0); }

// A table with the given sections, laid out like the game's.
std::vector<uint8_t> table(const std::vector<std::vector<uint8_t>>& sections) {
    std::vector<uint8_t> o;
    for (const auto& s : sections) {
        be32(o, uint32_t(s.size()));
        o.insert(o.end(), s.begin(), s.end());
        pad16(o);
    }
    return o;
}

// NAME.TBL with one section per list of names.
std::vector<uint8_t> nameTable(const std::vector<std::vector<std::string>>& sections) {
    std::vector<uint8_t> o;
    for (const auto& names : sections) {
        be32(o, uint32_t(names.size() * 2));
        uint32_t at = 0;
        for (const auto& n : names) {
            o.push_back(uint8_t(at >> 8));
            o.push_back(uint8_t(at));
            at += uint32_t(n.size()) + 1;
        }
        pad16(o);
        be32(o, at);
        for (const auto& n : names) {
            o.insert(o.end(), n.begin(), n.end());
            o.push_back(0);
        }
        pad16(o);
    }
    return o;
}

}  // namespace

TEST("pak: version 2 big-endian round trip, replace and add") {
    pak::Pak p;
    p.layout = pak::Layout::V2;
    p.bigEndian = true;
    p.entries.push_back({"datItemHelp.bmd", std::vector<uint8_t>(64, 0x11)});
    p.entries.push_back({"field/fldName.bmd", std::vector<uint8_t>(32, 0x22)});
    auto b = pak::write(p);
    CHECK_EQ(int(b[3]), 2);  // count, big-endian
    auto kind = pak::detect(b);
    CHECK(kind.has_value());
    CHECK(kind->first == pak::Layout::V2);
    CHECK(kind->second);
    auto back = pak::read(b);
    CHECK_EQ(back.entries.size(), size_t(2));
    CHECK_EQ(back.entries[1].name, std::string("field/fldName.bmd"));
    CHECK(back.entries[0].data == std::vector<uint8_t>(64, 0x11));

    std::string err;
    CHECK(pak::replaceMember(b, "DATITEMHELP.BMD", bytes("new help"), &err));
    auto after = pak::read(b);
    CHECK_EQ(after.entries.size(), size_t(2));
    CHECK_EQ(after.entries[0].name, std::string("datItemHelp.bmd"));  // the game's own name and place
    CHECK_EQ(after.entries[0].data.size(), size_t(32));               // padded to 32
    CHECK(std::equal(after.entries[0].data.begin(), after.entries[0].data.begin() + 8, bytes("new help").begin()));
    CHECK(after.entries[1].data == std::vector<uint8_t>(32, 0x22));  // untouched

    CHECK(pak::replaceMember(b, "added.bmd", bytes("x"), &err));
    CHECK_EQ(pak::read(b).entries.size(), size_t(3));
    CHECK_EQ(pak::read(b).entries[2].name, std::string("added.bmd"));
}

TEST("pak: version 1 and version 3 little-endian") {
    pak::Pak v1;
    v1.layout = pak::Layout::V1;
    v1.entries.push_back({"a.tmx", std::vector<uint8_t>(100, 1)});
    v1.entries.push_back({"b.tmx", std::vector<uint8_t>(10, 2)});
    auto b1 = pak::write(v1);
    CHECK_EQ(b1.size() % 64, size_t(0));
    auto r1 = pak::read(b1);
    CHECK(r1.layout == pak::Layout::V1);
    CHECK_EQ(r1.entries.size(), size_t(2));
    CHECK(r1.entries[1].data == std::vector<uint8_t>(10, 2));

    pak::Pak v3;
    v3.layout = pak::Layout::V3;
    v3.bigEndian = false;
    v3.entries.push_back({"short.bf", std::vector<uint8_t>(32, 3)});
    auto b3 = pak::write(v3);
    auto r3 = pak::read(b3);
    CHECK(r3.layout == pak::Layout::V3);
    CHECK(!r3.bigEndian);
    CHECK_EQ(r3.entries[0].name, std::string("short.bf"));

    // A name too long for the layout is refused rather than cut.
    v3.entries.push_back({"a_name_that_is_far_too_long_for_v3.bf", {1}});
    bool threw = false;
    try {
        pak::write(v3);
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
}

TEST("pak: nested containers and things that aren't containers") {
    pak::Pak inner;
    inner.layout = pak::Layout::V2;
    inner.entries.push_back({"mini_tv.tmx", std::vector<uint8_t>(32, 5)});
    pak::Pak outer;
    outer.layout = pak::Layout::V2;
    outer.entries.push_back({"loading.arc", pak::write(inner)});
    outer.entries.push_back({"other.bin", std::vector<uint8_t>(32, 6)});
    auto b = pak::write(outer);
    CHECK(pak::replaceMember(b, "loading.arc/mini_tv.tmx", std::vector<uint8_t>(32, 9)));
    auto o = pak::read(b);
    auto in = pak::read(o.find("loading.arc")->data);
    CHECK(in.entries[0].data == std::vector<uint8_t>(32, 9));

    std::string err;
    auto before = b;
    CHECK(!pak::replaceMember(b, "other.bin/x.bmd", {1}, &err));  // other.bin isn't a PAK
    CHECK(b == before);
    std::vector<uint8_t> notPak = bytes("just some text, not a container at all");
    CHECK(!pak::looksLikePak(notPak));
    CHECK(!pak::replaceMember(notPak, "x", {1}, &err));
}

TEST("tblpatch: binary .tblpatch onto a table") {
    auto tbl = table({std::vector<uint8_t>(40, 0), std::vector<uint8_t>(20, 0)});
    // "SKL", offset 4 + 2 (inside the first section), bytes AA BB
    std::vector<uint8_t> f = bytes("SKL");
    for (int i = 0; i < 7; ++i) f.push_back(0);
    f.push_back(6);
    f.push_back(0xAA);
    f.push_back(0xBB);
    std::vector<std::string> w;
    auto ops = tbl::parseFile("battle.tblpatch", f, w);
    CHECK_EQ(ops.size(), size_t(1));
    CHECK_EQ(ops[0].table, std::string("SKILL"));
    CHECK(tbl::apply(tbl, "SKILL", ops, w));
    CHECK_EQ(int(tbl[6]), 0xAA);
    CHECK_EQ(int(tbl[7]), 0xBB);
    CHECK(w.empty());

    // Past the end: skipped with a warning, the table unchanged.
    std::vector<uint8_t> far = bytes("SKL");
    for (int i = 0; i < 6; ++i) far.push_back(0);
    far.push_back(0x10);
    far.push_back(0);
    far.push_back(1);
    auto ops2 = tbl::parseTblpatch(far, w);
    auto copy = tbl;
    CHECK(tbl::apply(copy, "SKILL", ops2, w));
    CHECK(copy == tbl);
    CHECK(!w.empty());

    // A table P5R doesn't have.
    w.clear();
    CHECK(tbl::parseTblpatch(bytes("ZZZ00000000000"), w).empty());
    CHECK(!w.empty());
}

TEST("tblpatch: .tbp sections grow when a patch goes past them") {
    auto tbl = table({std::vector<uint8_t>(8, 0), std::vector<uint8_t>(4, 7)});
    std::vector<std::string> w;
    auto ops = tbl::parseTbp(R"({"Version":1,"Patches":[
        {"tbl":"UNIT","section":0,"offset":2,"data":"01 02"},
        {"tbl":"UNIT","section":1,"offset":6,"data":"FF EE"},
        {"tbl":"SKILL","section":0,"offset":0,"data":"99"}]})",
                             w);
    CHECK_EQ(ops.size(), size_t(3));
    CHECK(tbl::apply(tbl, "UNIT", ops, w));
    // Section 0: 8 bytes, 01 02 at 2. Section 1 grew from 4 to 8 bytes.
    auto want = table({{0, 0, 1, 2, 0, 0, 0, 0}, {7, 7, 7, 7, 0, 0, 0xFF, 0xEE}});
    CHECK(tbl == want);
    CHECK(w.empty());

    // Bad JSON, wrong version, bad hex.
    CHECK(tbl::parseTbp("{", w).empty());
    CHECK(tbl::parseTbp(R"({"Version":2,"Patches":[]})", w).empty());
    w.clear();
    CHECK(tbl::parseTbp(R"({"Version":1,"Patches":[{"tbl":"UNIT","section":0,"offset":0,"data":"0G"}]})", w).empty());
    CHECK_EQ(w.size(), size_t(1));
    // A section the table doesn't have.
    w.clear();
    auto bad = tbl::parseTbp(R"({"Version":1,"Patches":[{"tbl":"UNIT","section":5,"offset":0,"data":"01"}]})", w);
    auto copy = tbl;
    CHECK(tbl::apply(copy, "UNIT", bad, w));
    CHECK(copy == tbl);
    CHECK_EQ(w.size(), size_t(1));
}

TEST("tblpatch: NAME.TBL names change, move the ones after, and get added") {
    auto tbl = nameTable({{"Arsene", "Zorro"}, {"Joker", "Skull", "Panther"}});
    std::vector<std::string> w;
    auto ops = tbl::parseTbp(R"({"Version":1,"Patches":[
        {"tbl":"NAME","section":1,"index":1,"name":"Ryuji"},
        {"tbl":"NAME","section":0,"index":4,"name":"Robin[0A]Hood"}]})",
                             w);
    CHECK_EQ(ops.size(), size_t(2));
    CHECK(tbl::apply(tbl, "NAME", ops, w));
    auto want = nameTable({{"Arsene", "Zorro", "RESERVE", "RESERVE", "Robin\nHood"}, {"Joker", "Ryuji", "Panther"}});
    CHECK(tbl == want);

    // The binary form: section 1, index 0.
    std::vector<uint8_t> f = bytes("NME");
    f.push_back(1);
    f.push_back(0);
    f.push_back(0);
    auto name = bytes("Ren");
    f.insert(f.end(), name.begin(), name.end());
    auto ops2 = tbl::parseTblpatch(f, w);
    CHECK(tbl::apply(tbl, "NAME", ops2, w));
    CHECK(tbl == nameTable({{"Arsene", "Zorro", "RESERVE", "RESERVE", "Robin\nHood"}, {"Ren", "Ryuji", "Panther"}}));
    CHECK(w.empty());
    CHECK_EQ(tbl::tablePath("NAME", "es"), std::string("ES/BATTLE/TABLE/NAME.TBL"));
    CHECK_EQ(tbl::tablePath("skill", "es"), std::string("BASE/BATTLE/TABLE/SKILL.TBL"));
}

TEST("tblpatch: .tbp saved as UTF-16 by a Windows editor, with comments and trailing commas") {
    // EXP Multiplier [Switch] (GameBanana 421767) ships its .tbp as UTF-16 with a byte order mark.
    std::string json = "{\r\n  // EXP\r\n  \"Version\": 1,\r\n  \"Patches\": [\r\n    {\"tbl\": \"SKILL\", \"section\": 0, "
                       "\"offset\": 2, \"data\": \"AA BB\"},\r\n  ],\r\n}";
    std::vector<uint8_t> le = {0xFF, 0xFE}, be = {0xFE, 0xFF}, u8 = {0xEF, 0xBB, 0xBF};
    for (char c : json) {
        le.push_back(uint8_t(c)), le.push_back(0);
        be.push_back(0), be.push_back(uint8_t(c));
        u8.push_back(uint8_t(c));
    }
    for (const auto* bytes : {&le, &be, &u8}) {
        std::vector<std::string> w;
        auto ops = tbl::parseFile("EXP_UNIT_Patches.tbp", *bytes, w);
        CHECK_EQ(ops.size(), size_t(1));
        CHECK(w.empty());
        if (!ops.empty()) CHECK_EQ(ops[0].table, std::string("SKILL"));
    }
}
