// Atlus' message scripts (.bmd) and flow scripts (.bf): read, written back, localized and merged.
// The fixtures are laid out as Atlus Script Tools lays them out (tests/fixtures/msg/make_fixture.py).
#include "atlusmsg.hpp"
#include "helpers.hpp"
#include "test.hpp"

using namespace mm;

namespace {

std::vector<uint8_t> fixture(const std::string& name) {
    auto s = th::read(fs::path(MM_FIXTURES) / "msg" / name);
    return std::vector<uint8_t>(s.begin(), s.end());
}

std::vector<uint8_t> b(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

// A page's text, its terminator (and the dialog's trailing one) left out.
std::string page(const msg::Dialog& d, size_t i) {
    size_t a = d.pages[i], e = i + 1 < d.pages.size() ? d.pages[i + 1] : d.text.size();
    std::string s(d.text.begin() + long(a), d.text.begin() + long(e));
    while (!s.empty() && s.back() == '\0') s.pop_back();
    return s;
}

std::string speaker(const msg::Bmd& m, const msg::Dialog& d) {
    auto* n = m.speakerName(d);
    return n ? std::string(n->begin(), n->end()) : std::string("<none>");
}

const msg::Dialog* named(const msg::Bmd& m, const std::string& name) {
    for (const auto& d : m.dialogs)
        if (d.name == name) return &d;
    return nullptr;
}

}  // namespace

TEST("bmd: reads Atlus Script Tools' layout and writes it back byte for byte") {
    for (const char* f : {"en.bmd", "es.bmd", "mod.bmd", "en_le.bmd", "mod_es.bmd"}) {
        auto bytes = fixture(f);
        std::string why;
        auto m = msg::read(bytes, &why);
        CHECK(m.has_value());
        if (!m) continue;
        CHECK(msg::write(*m) == bytes);
    }
    auto m = *msg::read(fixture("en.bmd"));
    CHECK(m.bigEndian);
    CHECK_EQ(m.dialogs.size(), size_t(5));
    CHECK_EQ(m.dialogs[0].name, std::string("MSG_000"));
    CHECK_EQ(m.dialogs[0].pages.size(), size_t(2));
    CHECK_EQ(page(m.dialogs[0], 0), std::string("Hello, \xF2\x01\x03\x01\nfriend."));
    CHECK_EQ(page(m.dialogs[0], 1), std::string("Bye\x82\x9D"));
    CHECK_EQ(speaker(m, m.dialogs[0]), std::string("Morgana"));
    CHECK_EQ(speaker(m, m.dialogs[1]), std::string("Student"));
    CHECK(m.dialogs[2].selection);
    CHECK_EQ(m.dialogs[2].pages.size(), size_t(3));
    CHECK_EQ(page(m.dialogs[2], 1), std::string("No"));
    CHECK_EQ(m.dialogs[2].pattern, int16_t(1));
    CHECK_EQ(m.dialogs[3].speakerId, uint16_t(0x8003));
    CHECK(m.dialogs[4].pages.empty());
    auto le = *msg::read(fixture("en_le.bmd"));
    CHECK(!le.bigEndian);
    CHECK_EQ(le.userId, int16_t(3));
    CHECK_EQ(page(le.dialogs[0], 0), page(m.dialogs[0], 0));
}

TEST("bmd: dialogs sharing a name read as the game reads them") {
    auto m = msg::read(fixture("dup.bmd"));
    CHECK(m.has_value());
    if (!m) return;
    CHECK_EQ(m->dialogs.size(), size_t(3));
    // The game follows the header, which points the second "SAME" at the first one's data.
    CHECK_EQ(page(m->dialogs[2], 0), std::string("First"));
    auto again = msg::read(msg::write(*m));
    CHECK(again.has_value());
    if (!again) return;
    CHECK_EQ(again->dialogs.size(), size_t(3));
    for (size_t i = 0; i < 3; ++i) CHECK(msg::sameDialog(*m, m->dialogs[i], *again, again->dialogs[i]));
}

TEST("bmd: refuses what it can't rewrite") {
    std::string why;
    CHECK(!msg::read(b("not a message script at all, just some bytes"), &why));
    auto bytes = fixture("en.bmd");
    bytes[28] = 1;  // relocated
    CHECK(!msg::read(bytes, &why));
    CHECK(why.find("relocated") != std::string::npos);
    auto cut = fixture("en.bmd");
    cut.resize(120);
    CHECK(!msg::read(cut, &why));
    auto msg0 = fixture("en.bmd");
    msg0[8] = 'M', msg0[9] = 'S', msg0[10] = 'G', msg0[11] = '0';
    CHECK(!msg::read(msg0, &why));
}

TEST("bmd: the game's language for every dialog the mod didn't change") {
    auto en = *msg::read(fixture("en.bmd"));
    auto es = *msg::read(fixture("es.bmd"));
    auto mod = *msg::read(fixture("mod.bmd"));
    msg::Stats st;
    auto out = msg::localize(mod, en, es, st, msg::Charset::English, msg::Charset::Efigs);
    CHECK_EQ(st.fromGame, size_t(4));
    CHECK_EQ(st.fromMod, size_t(2));
    CHECK_EQ(out.dialogs.size(), mod.dialogs.size());
    CHECK_EQ(page(out.dialogs[0], 0), std::string("Hola, \xF2\x01\x03\x01\namigo."));
    CHECK_EQ(page(out.dialogs[1], 0), std::string("Ramen?"));  // the mod's
    CHECK_EQ(page(out.dialogs[1], 1), std::string("My treat."));
    CHECK_EQ(speaker(out, out.dialogs[1]), std::string("Estudiante"));  // names are the game's
    CHECK(out.dialogs[2].selection);
    CHECK_EQ(page(out.dialogs[2], 0), std::string("S\x84\xA2"));  // "Sí"
    CHECK_EQ(out.dialogs[3].speakerId, uint16_t(0x8003));
    CHECK_EQ(out.dialogs[5].name, std::string("MOD_NEW"));
    CHECK_EQ(page(out.dialogs[5], 0), std::string("A new line."));
    CHECK_EQ(speaker(out, out.dialogs[5]), std::string("Morgana"));
    // And it's a file the reader takes.
    auto again = msg::read(msg::write(out));
    CHECK(again.has_value());
    if (again) CHECK(msg::sameDialog(out, out.dialogs[1], *again, again->dialogs[1]));
}

TEST("bmd: a mod that changes nothing becomes the game's own file") {
    msg::Stats st;
    auto out = msg::localizeFile(fixture("en.bmd"), fixture("en.bmd"), fixture("es.bmd"), st);
    CHECK(out.has_value());
    if (out) CHECK(*out == fixture("es.bmd"));
}

TEST("bmd: text written for Spanish loses its accents in the English game") {
    auto es = *msg::read(fixture("es.bmd"));
    auto en = *msg::read(fixture("en.bmd"));
    auto mod = *msg::read(fixture("mod_es.bmd"));
    msg::Stats st;
    auto out = msg::localize(mod, es, en, st, msg::Charset::Efigs, msg::Charset::English);
    CHECK_EQ(st.fromMod, size_t(1));
    CHECK_EQ(page(out.dialogs[1], 0), std::string("Ramen? Invito el."));  // "¿Ramen? Invito él."
    CHECK_EQ(page(out.dialogs[0], 0), std::string("Hello, \xF2\x01\x03\x01\nfriend."));
    // Function tokens and the characters both charsets have stay as they are.
    auto t = msg::transcode(b("a\xF3\x24\x05\x84\xA2\x82\x82\x9D\x84\xA2"), msg::Charset::Efigs, msg::Charset::English);
    CHECK_EQ(std::string(t.begin(), t.end()), std::string("a\xF3\x24\x05\x84\xA2\x82\x82\x9Di"));  // the token's arguments too
    CHECK(msg::transcode(b("\x84\xA2"), msg::Charset::English, msg::Charset::Efigs) == b("\x84\xA2"));
    CHECK(msg::charsetOf("es") == msg::Charset::Efigs);
    CHECK(msg::charsetOf("EN") == msg::Charset::English);
}

TEST("bmd: several mods' changes to one file add up, as Aemulus merges them") {
    size_t changes = 0;
    std::string why;
    auto merged = msg::mergeFiles(fixture("en.bmd"), {fixture("mod.bmd"), fixture("mod2.bmd")}, changes, &why);
    CHECK(merged.has_value());
    if (!merged) return;
    CHECK_EQ(changes, size_t(3));
    auto m = *msg::read(*merged);
    CHECK_EQ(page(*named(m, "MSG_001"), 1), std::string("My treat."));  // the first mod's
    CHECK_EQ(page(*named(m, "SEL_000"), 0), std::string("Sure"));       // the second's
    CHECK(named(m, "MOD_NEW") != nullptr);
    CHECK_EQ(page(*named(m, "MSG_000"), 0), std::string("Hello, \xF2\x01\x03\x01\nfriend."));
    // The higher mod wins where both change the same dialog; one that didn't change it doesn't undo it.
    auto mod3 = *msg::read(fixture("en.bmd"));
    mod3.dialogs[1].text = b("Curry?\0\0");
    mod3.dialogs[1].pages = {0};
    auto top = msg::mergeFiles(fixture("en.bmd"), {fixture("mod.bmd"), msg::write(mod3), fixture("mod2.bmd")}, changes);
    CHECK(top.has_value());
    if (top) CHECK_EQ(page(*named(*msg::read(*top), "MSG_001"), 0), std::string("Curry?"));
}

TEST("bf: the message script inside a flow script, swapped") {
    auto bf = fixture("en.bf");
    CHECK(msg::isBf(bf));
    auto inside = msg::bfMessages(bf);
    CHECK(inside.has_value());
    if (inside) CHECK(*inside == fixture("en.bmd"));
    auto bigger = msg::bfWithMessages(bf, fixture("mod.bmd"));
    CHECK(bigger.has_value());
    if (!bigger) return;
    CHECK(*bigger == fixture("mod.bf"));
    auto back = msg::bfWithMessages(*bigger, fixture("en.bmd"));
    CHECK(back.has_value());
    if (back) CHECK(*back == bf);
    CHECK(!msg::isBf(fixture("en.bmd")));
    // Localized: the code stays the mod's, the text the game's where the mod didn't change it.
    msg::Stats st;
    std::string why;
    auto out = msg::localizeFile(fixture("mod.bf"), fixture("en.bf"), fixture("es.bf"), st, &why);
    CHECK(out.has_value());
    if (!out) return;
    CHECK_EQ(st.fromGame, size_t(4));
    auto text = msg::read(*msg::bfMessages(*out));
    CHECK(text.has_value());
    if (text) CHECK_EQ(page(text->dialogs[0], 0), std::string("Hola, \xF2\x01\x03\x01\namigo."));
    CHECK_EQ(out->size(), fixture("mod.bf").size() + msg::write(*text).size() - fixture("mod.bmd").size());
}

namespace {
// The flow script with one byte of its code (a section that isn't its text) changed.
std::vector<uint8_t> withChangedCode(std::vector<uint8_t> bf, uint8_t x) {
    auto u32 = [&](size_t at, bool be) {
        return be ? uint32_t(bf[at]) << 24 | uint32_t(bf[at + 1]) << 16 | uint32_t(bf[at + 2]) << 8 | bf[at + 3]
                  : uint32_t(bf[at + 3]) << 24 | uint32_t(bf[at + 2]) << 16 | uint32_t(bf[at + 1]) << 8 | bf[at];
    };
    bool be = (u32(16, false) & 0xFF000000u) != 0;
    uint32_t n = u32(16, be);
    for (uint32_t i = 0; i < n; ++i) {
        size_t h = 32 + size_t(i) * 16;
        uint32_t type = u32(h, be), elem = u32(h + 4, be), count = u32(h + 8, be), first = u32(h + 12, be);
        if (type != 3 && elem * count > 0) {
            bf[first + elem * count - 1] ^= x;
            return bf;
        }
    }
    return bf;
}
}  // namespace

TEST("bf: mods' copies of one flow script are put together when at most one changed its code") {
    auto en = fixture("en.bf");
    auto modA = msg::bfWithMessages(en, fixture("mod.bmd"));   // text only
    auto modB = msg::bfWithMessages(en, fixture("mod2.bmd"));  // text only
    CHECK(modA.has_value() && modB.has_value());
    if (!modA || !modB) return;
    size_t changes = 0;
    std::string why;
    auto both = msg::mergeBfFiles(en, {*modA, *modB}, changes, &why);
    CHECK(both.has_value());
    if (both) {
        auto t = *msg::read(*msg::bfMessages(*both));
        CHECK_EQ(page(*named(t, "MSG_001"), 1), std::string("My treat."));  // A's
        CHECK_EQ(page(*named(t, "SEL_000"), 0), std::string("Sure"));       // B's
        CHECK(*msg::bfWithMessages(*both, {}) == *msg::bfWithMessages(en, {}));  // the game's code
    }
    // B's code changed too: its code, both mods' text.
    auto codeB = withChangedCode(*modB, 0x5A);
    CHECK(*msg::bfWithMessages(codeB, {}) != *msg::bfWithMessages(en, {}));
    auto withCode = msg::mergeBfFiles(en, {*modA, codeB}, changes, &why);
    CHECK(withCode.has_value());
    if (withCode) {
        CHECK(*msg::bfWithMessages(*withCode, {}) == *msg::bfWithMessages(codeB, {}));
        auto t = *msg::read(*msg::bfMessages(*withCode));
        CHECK_EQ(page(*named(t, "MSG_001"), 1), std::string("My treat."));
        CHECK_EQ(page(*named(t, "SEL_000"), 0), std::string("Sure"));
    }
    // Two different changes to the code: not without Atlus' compiler.
    auto codeA = withChangedCode(*modA, 0x33);
    CHECK(!msg::mergeBfFiles(en, {codeA, codeB}, changes, &why));
    CHECK(why.find("code") != std::string::npos);
    // The same change in both (one mod made on top of the other) counts once.
    CHECK(msg::mergeBfFiles(en, {codeB, withChangedCode(*modA, 0x5A)}, changes, &why).has_value());
}

TEST("bmd: a file already in the player's language is used as it is, wherever the mod put it") {
    msg::Stats st;
    std::string why;
    // A Spanish file in the mod's English folder (made for players of the Spanish game).
    auto out = msg::localizeFile(fixture("mod_es.bmd"), fixture("en.bmd"), fixture("es.bmd"), st, &why,
                                 msg::Charset::English, msg::Charset::Efigs);
    CHECK(out.has_value());
    if (out) CHECK(*out == fixture("mod_es.bmd"));
    CHECK_EQ(st.already, size_t(1));
    CHECK_EQ(st.fromGame, size_t(0));
}
