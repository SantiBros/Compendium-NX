// MEGA folder links, against a folder encrypted by mega.py (tests/fixtures/mega/make_fixture.py), served by a fake
// MEGA that answers as the real one does.
#include <nlohmann/json.hpp>

#include "helpers.hpp"
#include "mega.hpp"
#include "secret.hpp"
#include "sha256.hpp"
#include "test.hpp"

using namespace mm;
using json = nlohmann::json;

namespace {

std::string b64decode(const std::string& in) {
    static const std::string k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    uint32_t acc = 0;
    int bits = 0;
    for (char c : in) {
        auto p = k.find(c);
        if (p == std::string::npos) continue;
        acc = (acc << 6) | uint32_t(p);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += char((acc >> bits) & 0xFF);
        }
    }
    return out;
}

struct FakeMega : HttpClient {
    json fixture;
    std::vector<std::string> posts;  // bodies
    std::vector<std::string> urls;
    int busyFirst = 0;               // answer -3 this many times first
    int error = 0;                   // answer this error code to everything
    bool corrupt = false;            // flip a byte of downloads
    std::string downloadScheme = "https://";
    t::TempDir tmp;

    FakeMega() { fixture = json::parse(readFile(fs::path(MM_FIXTURES) / "mega" / "folder.json")); }
    std::string get(const std::string&) override { throw std::runtime_error("no GET expected"); }
    std::string post(const std::string& url, const std::string& body, const std::string& type) override {
        CHECK_EQ(type, std::string("application/json"));
        urls.push_back(url);
        posts.push_back(body);
        if (busyFirst > 0) {
            --busyFirst;
            return "-3";
        }
        if (error) return "[" + std::to_string(error) + "]";
        if (url.find("&n=" + fixture["folderId"].get<std::string>()) == std::string::npos) return "[-9]";
        auto req = json::parse(body)[0];
        if (req["a"] == "f") return fixture["listing"].dump();
        if (req["a"] == "g") {
            auto h = req["n"].get<std::string>();
            if (!fixture["files"].contains(h)) return "[-9]";
            CHECK_EQ(req["ssl"].get<int>(), 2);
            return json::array({{{"s", fixture["files"][h]["size"]}, {"g", downloadScheme + "gfs.example/dl/" + h}}}).dump();
        }
        return "[-2]";
    }
    void download(const std::string& url, const fs::path& dest, const DownloadProgressFn& progress) override {
        auto h = url.substr(url.rfind('/') + 1);
        auto data = b64decode(fixture["files"][h]["encrypted"].get<std::string>());
        if (corrupt && !data.empty()) data[data.size() / 2] ^= 0x01;
        th::write(dest, data);
        if (progress) progress(data.size(), data.size());
    }
    int64_t contentLength(const std::string&) override { return -1; }
    std::string getRange(const std::string&, uint64_t, uint64_t, std::string*) override { throw std::runtime_error("no"); }
};

mega::Options fast() {
    mega::Options o;
    o.sleep = [](int) {};
    return o;
}

}  // namespace

TEST("mega: links, new and old, and things that aren't") {
    auto l = mega::parseLink("Look: https://mega.nz/folder/FoLdEr12#n3Z8Rb3lwJnxf9N0piMyVQ thanks");
    CHECK(l.has_value());
    CHECK_EQ(l->folderId, std::string("FoLdEr12"));
    CHECK_EQ(mega::linkText(*l), std::string("https://mega.nz/folder/FoLdEr12#n3Z8Rb3lwJnxf9N0piMyVQ"));
    auto old = mega::parseLink("https://mega.nz/#F!FoLdEr12!n3Z8Rb3lwJnxf9N0piMyVQ");
    CHECK(old.has_value());
    CHECK(old->key == l->key);
    auto sub = mega::parseLink("https://mega.nz/folder/FoLdEr12#n3Z8Rb3lwJnxf9N0piMyVQ/folder/P5Folder");
    CHECK(sub.has_value());
    CHECK_EQ(sub->subfolder, std::string("P5Folder"));
    CHECK(!mega::parseLink("https://mega.nz/folder/FoLdEr12").has_value());          // no key
    CHECK(!mega::parseLink("https://mega.nz/file/AbCdEf#n3Z8Rb3lwJnxf9N0piMyVQ"));   // a file, not a folder
    CHECK(!mega::parseLink("https://gamebanana.com/mods/1").has_value());
    CHECK(!mega::parseLink("https://mega.nz/folder/FoLdEr12#short").has_value());
}

TEST("mega: a folder encrypted by mega.py lists, with its folders and songs") {
    FakeMega http;
    auto link = *mega::parseLink(http.fixture["link"].get<std::string>());
    auto folder = mega::list(http, link, fast());
    CHECK_EQ(folder.root, std::string("R00tFold"));
    CHECK_EQ(folder.nodes.size(), size_t(8));
    auto paths = folder.folderPaths();
    CHECK_EQ(paths.size(), size_t(4));
    CHECK_EQ(paths["P5Folder"], std::string("Persona 5"));
    CHECK_EQ(paths["NestedFo"], std::string("Persona 5/Battle"));
    CHECK_EQ(folder.handleOfPath("persona 4 golden"), std::string("P4GFoldr"));
    auto songs = folder.songs("P5Folder");
    CHECK_EQ(songs.size(), size_t(2));  // not cover.jpg
    CHECK_EQ(songs[0]->name, std::string("Beneath the Mask.ogg"));  // its first key was for another share
    CHECK_EQ(songs[1]->name, std::string("Life Will Change.mp3"));
    // Only reading: the listing request, nothing that changes the folder.
    CHECK_EQ(http.posts.size(), size_t(1));
    CHECK_EQ(json::parse(http.posts[0])[0]["a"].get<std::string>(), std::string("f"));
    CHECK(http.urls[0].find("https://g.api.mega.co.nz/cs?id=") == 0);
}

TEST("mega: songs download, decrypt and pass MEGA's check") {
    FakeMega http;
    auto link = *mega::parseLink(http.fixture["link"].get<std::string>());
    auto folder = mega::list(http, link, fast());
    t::TempDir out;
    for (const auto* s : folder.songs("P5Folder")) {
        auto dest = out.path / s->name;
        uint64_t last = 0;
        mega::download(http, link, *s, dest, [&](uint64_t done, uint64_t) {
            CHECK(done >= last);
            last = done;
            return true;
        }, fast());
        CHECK_EQ(sha256File(dest), http.fixture["files"][s->handle]["sha256"].get<std::string>());
        CHECK(!fs::exists(out.path / (s->name + ".enc")));
        CHECK(!fs::exists(out.path / (s->name + ".tmp")));
    }
    // A song that arrives damaged isn't kept.
    http.corrupt = true;
    const auto* big = folder.songs("P5Folder")[1];
    auto dest = out.path / "damaged.mp3";
    bool threw = false;
    try {
        mega::download(http, link, *big, dest, {}, fast());
    } catch (const std::exception& e) {
        threw = std::string(e.what()).find("intact") != std::string::npos;
    }
    CHECK(threw);
    CHECK(!fs::exists(dest));
    // Only an https address is used.
    http.corrupt = false;
    http.downloadScheme = "http://";
    threw = false;
    try {
        mega::download(http, link, *big, dest, {}, fast());
    } catch (const std::exception& e) {
        threw = std::string(e.what()).find("secure") != std::string::npos;
    }
    CHECK(threw);
}

TEST("mega: busy, gone and wrong keys") {
    FakeMega http;
    auto link = *mega::parseLink(http.fixture["link"].get<std::string>());
    http.busyFirst = 2;
    CHECK_EQ(mega::list(http, link, fast()).nodes.size(), size_t(8));  // tried again
    http.error = -9;
    bool gone = false;
    try {
        mega::list(http, link, fast());
    } catch (const mega::Error& e) {
        gone = e.linkGone() && e.code() == -9;
    }
    CHECK(gone);
    http.error = 0;
    // The right folder with a wrong key: nothing opens.
    auto wrong = link;
    wrong.key[0] ^= 0xFF;
    bool threw = false;
    try {
        mega::list(http, wrong, fast());
    } catch (const std::exception& e) {
        threw = std::string(e.what()).find("key") != std::string::npos;
    }
    CHECK(threw);
}

TEST("secret: sealed text opens only with its key and unchanged") {
    auto key = secret::deriveKey("XAW10000000001|salt");
    secret::Nonce nonce{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    auto sealed = secret::seal("https://mega.nz/folder/FoLdEr12#n3Z8Rb3lwJnxf9N0piMyVQ", key, nonce);
    CHECK(sealed.rfind("CS1.", 0) == 0);
    CHECK(sealed.find("FoLdEr12") == std::string::npos);
    CHECK_EQ(secret::open(sealed, key).value_or(""), std::string("https://mega.nz/folder/FoLdEr12#n3Z8Rb3lwJnxf9N0piMyVQ"));
    CHECK(!secret::open(sealed, secret::deriveKey("another console")).has_value());
    auto changed = sealed;
    changed[10] = changed[10] == 'A' ? 'B' : 'A';
    CHECK(!secret::open(changed, key).has_value());
    CHECK(!secret::open("not sealed", key).has_value());
}
