#pragma once
// Updating the app itself from its GitHub releases: find a newer release, download its zip,
// check the app inside against the SHA-256 the release lists, and put it in place of the
// running one. The app then starts the new one.

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "http.hpp"
#include "util.hpp"

namespace mm::selfupdate {

inline constexpr const char* kReleasesApi = "https://api.github.com/repos/SantiBros/Compendium-NX/releases?per_page=20";

struct Release {
    std::string version;    // "0.0.6"
    std::string tag;        // "v0.0.6"
    std::string pageUrl;    // the release's page
    std::string zipUrl;     // Compendium-<version>.zip
    uint64_t zipSize = 0;
    std::string nroSha256;  // what the release notes list for Compendium.nro ("" if they don't)
    std::vector<std::string> changes;  // the notes' "What's new" lines, as plain text
    std::string publishedAt;           // "2026-11-29T…"
    bool prerelease = false;
};

// Compare "0.0.5" with "0.0.10" number by number: -1, 0 or 1. A leading "v" is ignored.
int compareVersions(const std::string& a, const std::string& b);

// The releases in GitHub's answer that have the app's zip, newest first. Drafts are skipped.
std::vector<Release> parseReleases(const std::string& json);

// The newest release newer than `current`, if there's one.
std::optional<Release> newerRelease(const std::vector<Release>& releases, const std::string& current);

// Ask GitHub. Throws on network errors.
std::optional<Release> check(HttpClient& http, const std::string& current);

// The "What's new" list and the app's SHA-256 out of a release's notes (Markdown).
std::vector<std::string> changesFromNotes(const std::string& markdown);
std::string nroShaFromNotes(const std::string& markdown);

using ProgressFn = std::function<void(uint64_t done, uint64_t total, const std::string& step)>;

// Download the release's zip into `work`, check it, and put its Compendium.nro at `nroPath`
// (with its README.txt and LICENSES.txt next to it). The app that was there is kept as
// "<nroPath>.old" until cleanOld(). Throws with a message the player can read if anything
// is wrong; then the app at `nroPath` is the one that was there before.
void install(HttpClient& http, const Release& release, const fs::path& nroPath, const fs::path& work,
             const ProgressFn& progress = {});

// Remove "<nroPath>.old" left by an update (at the next start).
void cleanOld(const fs::path& nroPath);

}  // namespace mm::selfupdate
