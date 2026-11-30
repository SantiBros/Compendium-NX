#include "selfupdate.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <regex>
#include <sstream>

#include "nlohmann/json.hpp"
#include "archive.hpp"
#include "log.hpp"
#include "sha256.hpp"

namespace mm::selfupdate {

namespace {

std::vector<int> parts(std::string v) {
    if (!v.empty() && (v[0] == 'v' || v[0] == 'V')) v.erase(0, 1);
    std::vector<int> out;
    std::stringstream ss(v);
    std::string p;
    while (std::getline(ss, p, '.')) out.push_back(std::atoi(p.c_str()));
    return out;
}

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

// Markdown to plain text for one line: links keep their text; **, `, > and the like go.
std::string plainLine(std::string s) {
    static const std::regex link(R"(\[([^\]]*)\]\([^)]*\))");
    s = std::regex_replace(s, link, "$1");
    std::string out;
    for (char c : s)
        if (c != '*' && c != '`') out += c;
    return trim(out);
}

fs::path findFile(const fs::path& dir, const std::string& lowerName) {
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file() && toLower(e.path().filename().string()) == lowerName) return e.path();
    return {};
}

bool looksLikeNro(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    char head[0x14] = {};
    in.read(head, sizeof head);
    return in.gcount() == sizeof head && std::string(head + 0x10, 4) == "NRO0";
}

}  // namespace

int compareVersions(const std::string& a, const std::string& b) {
    auto x = parts(a), y = parts(b);
    size_t n = std::max(x.size(), y.size());
    x.resize(n, 0);
    y.resize(n, 0);
    return x < y ? -1 : x > y ? 1 : 0;
}

std::vector<std::string> changesFromNotes(const std::string& md) {
    std::vector<std::string> out;
    std::istringstream in(md);
    std::string line;
    bool inSection = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto t = trim(line);
        if (t.rfind("#", 0) == 0) {
            if (inSection) break;
            inSection = toLower(t).find("what's new") != std::string::npos;
            continue;
        }
        if (t == "---" && inSection) break;
        if (!inSection) continue;
        if (t.rfind("- ", 0) == 0 || t.rfind("* ", 0) == 0) out.push_back(plainLine(t.substr(2)));
        else if (!t.empty() && !out.empty() && (line.rfind("  ", 0) == 0)) out.back() += " " + plainLine(t);
    }
    return out;
}

std::string nroShaFromNotes(const std::string& md) {
    static const std::regex re(R"(Compendium\.nro`?\s*SHA-256:\s*`?([0-9a-fA-F]{64}))");
    std::smatch m;
    return std::regex_search(md, m, re) ? toLower(m[1].str()) : std::string();
}

std::vector<Release> parseReleases(const std::string& json) {
    std::vector<Release> out;
    auto j = nlohmann::json::parse(json, nullptr, false);
    if (!j.is_array()) return out;
    for (const auto& r : j) {
        if (!r.is_object() || r.value("draft", false)) continue;
        Release rel;
        rel.tag = r.value("tag_name", "");
        rel.version = rel.tag;
        if (!rel.version.empty() && (rel.version[0] == 'v' || rel.version[0] == 'V')) rel.version.erase(0, 1);
        if (rel.version.empty() || !std::isdigit(static_cast<unsigned char>(rel.version[0]))) continue;
        rel.pageUrl = r.value("html_url", "");
        rel.prerelease = r.value("prerelease", false);
        rel.publishedAt = r.value("published_at", "");
        std::string body = r.contains("body") && r["body"].is_string() ? r["body"].get<std::string>() : "";
        rel.changes = changesFromNotes(body);
        rel.nroSha256 = nroShaFromNotes(body);
        if (r.contains("assets") && r["assets"].is_array())
            for (const auto& a : r["assets"]) {
                auto name = toLower(a.value("name", ""));
                if (name.rfind("compendium", 0) == 0 && name.size() > 4 && name.compare(name.size() - 4, 4, ".zip") == 0) {
                    rel.zipUrl = a.value("browser_download_url", "");
                    rel.zipSize = a.value("size", uint64_t(0));
                    break;
                }
            }
        if (rel.zipUrl.empty()) continue;  // nothing to install
        out.push_back(std::move(rel));
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const Release& a, const Release& b) { return compareVersions(a.version, b.version) > 0; });
    return out;
}

std::optional<Release> newerRelease(const std::vector<Release>& releases, const std::string& current) {
    for (const auto& r : releases)
        if (compareVersions(r.version, current) > 0) return r;
    return std::nullopt;
}

std::optional<Release> check(HttpClient& http, const std::string& current) {
    return newerRelease(parseReleases(http.get(kReleasesApi)), current);
}

void install(HttpClient& http, const Release& release, const fs::path& nroPath, const fs::path& work,
             const ProgressFn& progress) {
    removeTree(work);
    fs::create_directories(work);
    struct Cleanup {
        fs::path dir;
        ~Cleanup() { removeTree(dir); }
    } cleanup{work};

    auto zip = work / ("Compendium-" + release.version + ".zip");
    const std::string downloading = "Downloading Compendium " + release.version;
    http.download(release.zipUrl, zip, [&](uint64_t done, uint64_t total) {
        if (progress) progress(done, total ? total : release.zipSize, downloading);
        return true;
    });
    if (progress) progress(0, 0, "Unpacking");
    auto unpacked = work / "x";
    ExtractLimits limits;
    limits.maxTotalBytes = 256ull << 20;
    limits.maxEntries = 1000;
    extractArchive(zip, unpacked, limits);

    if (progress) progress(0, 0, "Checking the download");
    auto nro = findFile(unpacked, "compendium.nro");
    if (nro.empty()) throw std::runtime_error("the download doesn't have Compendium.nro in it");
    if (!looksLikeNro(nro)) throw std::runtime_error("the Compendium.nro in the download isn't a Switch app");
    if (!release.nroSha256.empty()) {
        auto got = sha256File(nro);
        if (got != release.nroSha256)
            throw std::runtime_error("the downloaded app doesn't match the one the release lists (it may be damaged). "
                                     "Try again later");
    }

    if (progress) progress(0, 0, "Putting the new version in place");
    fs::create_directories(nroPath.parent_path());
    auto fresh = nroPath;
    fresh += ".new";
    auto old = nroPath;
    old += ".old";
    std::error_code ec;
    fs::remove(fresh, ec);
    fs::copy_file(nro, fresh, fs::copy_options::overwrite_existing, ec);
    if (ec || fs::file_size(fresh, ec) != fs::file_size(nro)) {
        fs::remove(fresh, ec);
        throw std::runtime_error("couldn't write the new version to the SD card (is it full?)");
    }
    fs::remove(old, ec);
    bool hadOne = fs::exists(nroPath, ec);
    if (hadOne) {
        fs::rename(nroPath, old, ec);
        if (ec) {
            fs::remove(fresh, ec);
            throw std::runtime_error("couldn't replace the app on the SD card");
        }
    }
    fs::rename(fresh, nroPath, ec);
    if (ec) {
        std::error_code ignored;
        if (hadOne) fs::rename(old, nroPath, ignored);  // put the old one back
        fs::remove(fresh, ignored);
        throw std::runtime_error("couldn't put the new version in place");
    }
    // The guide and licenses that come with it.
    for (const char* name : {"readme.txt", "licenses.txt"}) {
        auto f = findFile(unpacked, name);
        if (!f.empty()) {
            std::error_code ignored;
            fs::copy_file(f, nroPath.parent_path() / f.filename(), fs::copy_options::overwrite_existing, ignored);
        }
    }
    log::info("updated the app to " + release.version + " (" + nroPath.filename().string() + ")");
}

void cleanOld(const fs::path& nroPath) {
    auto old = nroPath;
    old += ".old";
    std::error_code ec;
    if (fs::exists(old, ec)) fs::remove(old, ec);
}

}  // namespace mm::selfupdate
