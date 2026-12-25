#pragma once
// MEGA folder links, read-only: the app lists the folders and songs a link opens and downloads the songs a
// player picks for the background music. It never signs in to an account and never uploads, changes, moves or
// deletes anything: a folder link is MEGA's own way to give read access to one folder and nothing else.
//
// How MEGA's folder links work (as in MEGA's open-source SDK and web client, and in Steven ND's port of
// Need for Speed: Most Wanted, which plays songs from a MEGA folder the same way):
//   - The link: https://mega.nz/folder/<folder id>#<key>, or the old https://mega.nz/#F!<folder id>!<key>.
//     The key (16 bytes, base64url) decrypts the folder; MEGA's servers never see it.
//   - Listing: POST https://g.api.mega.co.nz/cs?id=<n>&n=<folder id> with [{"a":"f","c":1,"ca":1,"r":1}].
//     Every node has "h" (handle), "p" (parent), "t" (0 file, 1 folder), "s" (size), "k" ("<owner>:<key>[/…]",
//     the node's key encrypted with the folder key, AES-ECB) and "a" (attributes, AES-CBC with a zero IV:
//     'MEGA{"n":"name"}'). A file's key is 32 bytes: AES key = k[0..15] ^ k[16..31], nonce = k[16..23],
//     MAC = k[24..31].
//   - Download: [{"a":"g","g":1,"ssl":2,"n":<file handle>}] gives an https URL; the content is AES-128-CTR
//     (nonce, then a 64-bit block counter). Its integrity is checked with MEGA's chunked CBC-MAC.
//   - Errors are negative numbers: -3 try again, -9 not found, -11 no access, -16 taken down, -17/-18 over quota or
//     unavailable for now.

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "http.hpp"

namespace mm::mega {

struct Link {
    std::string folderId;
    std::array<uint8_t, 16> key{};
    std::string subfolder;  // "#key/folder/<handle>": a folder inside the shared one ("" for the whole)
};
// Nothing if it isn't a MEGA folder link (with its key).
std::optional<Link> parseLink(const std::string& text);
// The link written back, for storing ("https://mega.nz/folder/<id>#<key>").
std::string linkText(const Link& link);

struct Node {
    std::string handle, parent, name;
    bool folder = false;
    uint64_t size = 0;
    std::array<uint8_t, 32> key{};  // files: the whole key; folders: the first 16 bytes
};

struct Folder {
    std::string root;  // the handle of the shared folder
    std::vector<Node> nodes;
    const Node* find(const std::string& handle) const;
    // Folders below the root by their path ("Persona 5", "Persona 5/Battle"); the root is "".
    std::map<std::string, std::string> folderPaths() const;  // handle -> path
    std::string handleOfPath(const std::string& path) const;  // "" if there's no such folder
    // The songs right inside a folder (by file type), sorted by name.
    std::vector<const Node*> songs(const std::string& folderHandle) const;
};

// What MEGA answered instead of what was asked, with a message for the player.
class Error : public std::runtime_error {
public:
    Error(int code, const std::string& message) : std::runtime_error(message), code_(code) {}
    int code() const { return code_; }
    // The link doesn't open anything any more (deleted, taken down, or the key is wrong).
    bool linkGone() const { return code_ == -9 || code_ == -11 || code_ == -16 || code_ == -14; }

private:
    int code_;
};

struct Options {
    std::string api = "https://g.api.mega.co.nz/cs";
    int retries = 4;  // for -3 (busy)
    std::function<void(int ms)> sleep;  // between retries (tests skip the wait)
    bool allowPlainHttp = false;        // download addresses that aren't https (desktop tests against a local server)
};

// List the folder. Throws Error (MEGA's answer) or std::runtime_error (network).
Folder list(HttpClient& http, const Link& link, const Options& opt = {});

// Download a file of the folder to `dest` (written only once it's complete and its MAC matches).
// `progress` gets bytes done of the file's size; return false to stop.
void download(HttpClient& http, const Link& link, const Node& file, const fs::path& dest,
              const DownloadProgressFn& progress = {}, const Options& opt = {});

// ---- the pieces, for tests
std::vector<uint8_t> base64Decode(const std::string& text);  // MEGA's base64url (also takes + and /)
std::string base64Encode(const std::vector<uint8_t>& bytes);  // base64url without padding
std::string decryptAttributes(const std::string& a, const uint8_t key16[16]);  // the name, or "" if the key is wrong
// Decrypt a downloaded file in place (CTR) and check its MAC; false if the MAC doesn't match.
bool decryptFile(const fs::path& encrypted, const fs::path& out, const std::array<uint8_t, 32>& key,
                 const DownloadProgressFn& progress = {});

}  // namespace mm::mega
