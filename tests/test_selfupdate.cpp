#include <archive.h>
#include <archive_entry.h>

#include "helpers.hpp"
#include "nlohmann/json.hpp"
#include "selfupdate.hpp"
#include "sha256.hpp"
#include "test.hpp"

using namespace mm;

namespace {

// A zip with the given files (path -> contents), as the release workflow makes.
void makeZip(const fs::path& out, const std::vector<std::pair<std::string, std::string>>& files) {
    auto* a = archive_write_new();
    archive_write_set_format_zip(a);
    archive_write_open_filename(a, out.string().c_str());
    for (const auto& [path, data] : files) {
        auto* e = archive_entry_new();
        archive_entry_set_pathname(e, path.c_str());
        archive_entry_set_size(e, la_int64_t(data.size()));
        archive_entry_set_filetype(e, AE_IFREG);
        archive_entry_set_perm(e, 0644);
        archive_write_header(a, e);
        archive_write_data(a, data.data(), data.size());
        archive_entry_free(e);
    }
    archive_write_close(a);
    archive_write_free(a);
}

std::string fakeNro(const std::string& tag) {
    std::string s(0x10, '\0');
    s += "NRO0";
    s += std::string(0x100, 'x') + tag;
    return s;
}

// Serves one file for every download.
struct FakeHttp : HttpClient {
    fs::path file;
    std::string body;
    std::string get(const std::string&) override { return body; }
    void download(const std::string&, const fs::path& dest, const DownloadProgressFn& p) override {
        fs::create_directories(dest.parent_path());
        fs::copy_file(file, dest, fs::copy_options::overwrite_existing);
        if (p) p(fs::file_size(dest), fs::file_size(dest));
    }
    int64_t contentLength(const std::string&) override { return -1; }
    std::string getRange(const std::string&, uint64_t, uint64_t, std::string*) override { return {}; }
};

const char* kNotes =
    "**Big change.** Intro.\n\n### Which file do I download?\n\n| File | What |\n\n### What's new\n"
    "- **Fixed:** the [opening](https://x) mod.\n- New look,\n  in two lines.\n\nAll the details.\n\n"
    "`Compendium.nro` SHA-256: `@SHA@`\n\n---\n\n### Qué hay de nuevo\n- Arreglado\n";

}  // namespace

TEST("self-update: versions compare number by number") {
    CHECK(selfupdate::compareVersions("0.0.10", "0.0.9") > 0);
    CHECK(selfupdate::compareVersions("v0.1.0", "0.0.12") > 0);
    CHECK_EQ(selfupdate::compareVersions("0.0.5", "0.0.5"), 0);
    CHECK(selfupdate::compareVersions("0.0.4", "0.0.5") < 0);
    CHECK_EQ(selfupdate::compareVersions("1.0", "1.0.0"), 0);
}

TEST("self-update: GitHub's release list, newest first, with the notes read") {
    std::string notes = kNotes;
    notes.replace(notes.find("@SHA@"), 5, std::string(64, 'a'));
    nlohmann::json j = nlohmann::json::array();
    auto rel = [&](const char* tag, bool draft, bool zip) {
        nlohmann::json r = {{"tag_name", tag}, {"draft", draft}, {"prerelease", true},
                            {"html_url", std::string("https://github.com/x/releases/tag/") + tag}, {"body", notes},
                            {"assets", nlohmann::json::array()}};
        if (zip)
            r["assets"].push_back({{"name", std::string("Compendium-") + (tag + 1) + ".zip"},
                                   {"size", 1234},
                                   {"browser_download_url", std::string("https://github.com/dl/") + tag + ".zip"}});
        r["assets"].push_back({{"name", "Source.tar.gz"}, {"size", 1}, {"browser_download_url", "https://x"}});
        return r;
    };
    j.push_back(rel("v0.0.4", false, true));
    j.push_back(rel("v0.0.7", true, true));   // a draft: not published
    j.push_back(rel("v0.0.6", false, true));
    j.push_back(rel("v0.0.5", false, false));  // no app in it
    auto all = selfupdate::parseReleases(j.dump());
    CHECK_EQ(all.size(), size_t(2));
    CHECK_EQ(all[0].version, std::string("0.0.6"));
    CHECK_EQ(all[0].zipSize, uint64_t(1234));
    CHECK_EQ(all[0].nroSha256, std::string(64, 'a'));
    CHECK_EQ(all[0].changes.size(), size_t(2));
    CHECK_EQ(all[0].changes[0], std::string("Fixed: the opening mod."));
    CHECK_EQ(all[0].changes[1], std::string("New look, in two lines."));
    auto newer = selfupdate::newerRelease(all, "0.0.5");
    CHECK(newer && newer->version == "0.0.6");
    CHECK(!selfupdate::newerRelease(all, "0.0.6"));
    CHECK(selfupdate::parseReleases("{\"message\":\"API rate limit exceeded\"}").empty());
}

TEST("self-update: the new app is checked and put in place of the old one") {
    t::TempDir tmp;
    auto nro = tmp.path / "sd/switch/Compendium/Compendium.nro";
    th::write(nro, fakeNro("old"));
    auto zip = tmp.path / "rel.zip";
    auto newNro = fakeNro("new");
    makeZip(zip, {{"switch/Compendium/Compendium.nro", newNro},
                  {"switch/Compendium/README.txt", "guide"},
                  {"switch/Compendium/inbox/.keep", ""}});
    FakeHttp http;
    http.file = zip;
    selfupdate::Release r;
    r.version = "0.0.6";
    r.zipUrl = "https://github.com/dl/v0.0.6.zip";
    r.nroSha256 = sha256String(newNro);
    selfupdate::install(http, r, nro, tmp.path / "work", {});
    CHECK_EQ(th::read(nro), newNro);
    CHECK_EQ(th::read(nro.parent_path() / "README.txt"), std::string("guide"));
    auto old = nro;
    old += ".old";
    CHECK(fs::exists(old));
    CHECK(!fs::exists(tmp.path / "work"));
    selfupdate::cleanOld(nro);
    CHECK(!fs::exists(old));

    // A download that doesn't match the release's SHA-256 changes nothing.
    r.nroSha256 = std::string(64, '0');
    makeZip(zip, {{"switch/Compendium/Compendium.nro", fakeNro("evil")}});
    bool threw = false;
    try {
        selfupdate::install(http, r, nro, tmp.path / "work", {});
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_EQ(th::read(nro), newNro);

    // Something that isn't a Switch app is refused too.
    r.nroSha256.clear();
    makeZip(zip, {{"switch/Compendium/Compendium.nro", "not an app"}});
    threw = false;
    try {
        selfupdate::install(http, r, nro, tmp.path / "work", {});
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_EQ(th::read(nro), newNro);
}

TEST("sha256: known answers") {
    CHECK_EQ(sha256String(""), std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECK_EQ(sha256String("abc"), std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    CHECK_EQ(sha256String(std::string(1000, 'a')),
             std::string("41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3"));
}
