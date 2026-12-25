#include "mega.hpp"

#include <mbedtls/aes.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <nlohmann/json.hpp>
#include <thread>

#include "music.hpp"

namespace mm::mega {

namespace {

void ecbDecrypt(const uint8_t key[16], uint8_t* data, size_t n) {
    mbedtls_aes_context c;
    mbedtls_aes_init(&c);
    mbedtls_aes_setkey_dec(&c, key, 128);
    for (size_t i = 0; i + 16 <= n; i += 16) mbedtls_aes_crypt_ecb(&c, MBEDTLS_AES_DECRYPT, data + i, data + i);
    mbedtls_aes_free(&c);
}

void fileAesKey(const std::array<uint8_t, 32>& k, uint8_t out[16]) {
    for (int i = 0; i < 16; ++i) out[i] = k[size_t(i)] ^ k[size_t(i) + 16];
}

std::string errorMessage(int code) {
    switch (code) {
        case -2: return "MEGA didn't accept the request";
        case -3: return "MEGA is busy; try again in a moment";
        case -4: return "MEGA is limiting requests from this connection; try again in a few minutes";
        case -9: return "the folder of this link doesn't exist any more (deleted, or the link was copied wrong)";
        case -11: return "this link doesn't give access to the folder any more";
        case -14: return "the link's key doesn't open this folder (copy the whole link, with the part after #)";
        case -16: return "MEGA has taken this folder down";
        case -17: return "MEGA's transfer limit for this connection has been reached; try again later";
        case -18: return "MEGA can't give this file right now; try again later";
        default: return "MEGA answered with error " + std::to_string(code);
    }
}

nlohmann::json call(HttpClient& http, const Link& link, const nlohmann::json& request, const Options& opt) {
    static std::atomic<uint32_t> seq{uint32_t(std::chrono::steady_clock::now().time_since_epoch().count() & 0xFFFFFF)};
    const std::string body = nlohmann::json::array({request}).dump();
    for (int attempt = 0;; ++attempt) {
        auto url = opt.api + "?id=" + std::to_string(seq.fetch_add(1)) + "&n=" + link.folderId;
        auto answer = http.post(url, body, "application/json");
        auto j = nlohmann::json::parse(answer, nullptr, false);
        if (j.is_discarded()) throw std::runtime_error("MEGA's answer couldn't be read");
        const nlohmann::json& r = j.is_array() && !j.empty() ? j[0] : j;
        if (r.is_number_integer()) {
            int code = r.get<int>();
            if (code == 0) return r;
            if ((code == -3 || code == -4) && attempt + 1 < opt.retries) {
                int ms = 500 << attempt;
                if (opt.sleep) opt.sleep(ms);
                else std::this_thread::sleep_for(std::chrono::milliseconds(ms));
                continue;
            }
            throw Error(code, errorMessage(code));
        }
        return r;
    }
}

bool isFolderId(const std::string& s) {
    return !s.empty() && s.size() <= 16 &&
           std::all_of(s.begin(), s.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'; });
}

}  // namespace

std::vector<uint8_t> base64Decode(const std::string& s) {
    std::vector<uint8_t> out;
    uint32_t acc = 0;
    int bits = 0;
    for (char ch : s) {
        int v;
        if (ch >= 'A' && ch <= 'Z') v = ch - 'A';
        else if (ch >= 'a' && ch <= 'z') v = ch - 'a' + 26;
        else if (ch >= '0' && ch <= '9') v = ch - '0' + 52;
        else if (ch == '-' || ch == '+') v = 62;
        else if (ch == '_' || ch == '/') v = 63;
        else continue;
        acc = (acc << 6) | uint32_t(v);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(uint8_t(acc >> bits));
        }
    }
    return out;
}

std::string base64Encode(const std::vector<uint8_t>& b) {
    static const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    uint32_t acc = 0;
    int bits = 0;
    for (uint8_t c : b) {
        acc = (acc << 8) | c;
        bits += 8;
        while (bits >= 6) {
            bits -= 6;
            out += k[(acc >> bits) & 63];
        }
    }
    if (bits) out += k[(acc << (6 - bits)) & 63];
    return out;
}

std::optional<Link> parseLink(const std::string& text) {
    std::string t = text;
    // Whatever came around it (a message pasted whole): from the link to the first space.
    auto start = t.find("mega.");
    if (start == std::string::npos) return std::nullopt;
    t = t.substr(start);
    auto end = t.find_first_of(" \t\r\n\"'<>");
    if (end != std::string::npos) t.resize(end);
    std::string id, key, rest;
    if (auto f = t.find("/folder/"); f != std::string::npos) {
        auto hash = t.find('#', f);
        if (hash == std::string::npos) return std::nullopt;
        id = t.substr(f + 8, hash - f - 8);
        key = t.substr(hash + 1);
    } else if (auto v = t.find("#F!"); v != std::string::npos) {
        auto bang = t.find('!', v + 3);
        if (bang == std::string::npos) return std::nullopt;
        id = t.substr(v + 3, bang - v - 3);
        key = t.substr(bang + 1);
        if (auto b2 = key.find('!'); b2 != std::string::npos) {  // #F!id!key!subfolder
            rest = key.substr(b2 + 1);
            key.resize(b2);
        }
    } else {
        return std::nullopt;
    }
    if (auto q = id.find_first_of("?/"); q != std::string::npos) id.resize(q);
    if (auto cut = key.find('/'); cut != std::string::npos) {  // #key/folder/<handle>
        rest = key.substr(cut + 1);
        key.resize(cut);
    }
    if (auto cut = key.find_first_of("?&"); cut != std::string::npos) key.resize(cut);
    auto bytes = base64Decode(key);
    if (!isFolderId(id) || bytes.size() != 16 || key.size() < 22) return std::nullopt;
    Link l;
    l.folderId = id;
    std::copy(bytes.begin(), bytes.end(), l.key.begin());
    if (rest.rfind("folder/", 0) == 0) rest = rest.substr(7);
    if (isFolderId(rest)) l.subfolder = rest;
    return l;
}

std::string linkText(const Link& link) {
    return "https://mega.nz/folder/" + link.folderId + "#" +
           base64Encode(std::vector<uint8_t>(link.key.begin(), link.key.end())) +
           (link.subfolder.empty() ? std::string() : "/folder/" + link.subfolder);
}

std::string decryptAttributes(const std::string& a, const uint8_t key16[16]) {
    auto enc = base64Decode(a);
    enc.resize(enc.size() / 16 * 16);
    if (enc.empty()) return {};
    std::vector<uint8_t> plain(enc.size());
    uint8_t iv[16] = {};
    mbedtls_aes_context c;
    mbedtls_aes_init(&c);
    mbedtls_aes_setkey_dec(&c, key16, 128);
    mbedtls_aes_crypt_cbc(&c, MBEDTLS_AES_DECRYPT, enc.size(), iv, enc.data(), plain.data());
    mbedtls_aes_free(&c);
    std::string text(plain.begin(), plain.end());
    while (!text.empty() && text.back() == '\0') text.pop_back();
    if (text.compare(0, 4, "MEGA") != 0) return {};
    auto j = nlohmann::json::parse(text.substr(4), nullptr, false);
    if (!j.is_object() || !j.contains("n") || !j["n"].is_string()) return {};
    return j["n"].get<std::string>();
}

Folder list(HttpClient& http, const Link& link, const Options& opt) {
    auto r = call(http, link, {{"a", "f"}, {"c", 1}, {"ca", 1}, {"r", 1}}, opt);
    if (!r.is_object() || !r.contains("f") || !r["f"].is_array()) throw std::runtime_error("MEGA didn't send the folder's list");
    Folder out;
    std::map<std::string, std::string> parentOf;
    for (const auto& n : r["f"]) {
        if (!n.is_object() || !n.contains("h") || !n["h"].is_string() || !n.contains("t") || !n["t"].is_number_integer() ||
            !n.contains("k") || !n["k"].is_string() || !n.contains("a") || !n["a"].is_string())
            continue;
        int type = n["t"].get<int>();
        if (type != 0 && type != 1) continue;
        const std::string all = n["k"].get<std::string>(), attrs = n["a"].get<std::string>();
        Node node;
        node.folder = type == 1;
        // "owner:key[/owner:key]": the one encrypted with this folder's key opens the attributes.
        for (size_t from = 0; from <= all.size() && node.name.empty();) {
            size_t slash = std::min(all.find('/', from), all.size());
            auto part = all.substr(from, slash - from);
            from = slash + 1;
            auto colon = part.find(':');
            auto key = base64Decode(colon == std::string::npos ? part : part.substr(colon + 1));
            if (key.size() != (node.folder ? 16u : 32u)) continue;
            ecbDecrypt(link.key.data(), key.data(), key.size());
            uint8_t aes[16];
            if (node.folder) {
                std::memcpy(aes, key.data(), 16);
            } else {
                std::array<uint8_t, 32> k32{};
                std::copy(key.begin(), key.end(), k32.begin());
                fileAesKey(k32, aes);
            }
            node.name = decryptAttributes(attrs, aes);
            if (!node.name.empty()) std::copy(key.begin(), key.end(), node.key.begin());
        }
        if (node.name.empty()) continue;  // a node this link's key can't open
        node.handle = n["h"].get<std::string>();
        node.parent = n.contains("p") && n["p"].is_string() ? n["p"].get<std::string>() : std::string();
        node.size = n.contains("s") && n["s"].is_number_unsigned() ? n["s"].get<uint64_t>() : 0;
        out.nodes.push_back(std::move(node));
    }
    // The root: the folder whose parent isn't in the list.
    std::map<std::string, bool> present;
    for (const auto& n : out.nodes) present[n.handle] = true;
    for (const auto& n : out.nodes)
        if (n.folder && !present.count(n.parent)) {
            out.root = n.handle;
            break;
        }
    if (!link.subfolder.empty() && present.count(link.subfolder)) out.root = link.subfolder;
    if (out.root.empty()) throw std::runtime_error("this MEGA folder is empty, or the link's key doesn't open it");
    return out;
}

const Node* Folder::find(const std::string& handle) const {
    for (const auto& n : nodes)
        if (n.handle == handle) return &n;
    return nullptr;
}

std::map<std::string, std::string> Folder::folderPaths() const {
    std::map<std::string, std::string> out;
    out[root] = "";
    // Parents before children: repeat until nothing new (folders are few).
    for (bool more = true; more;) {
        more = false;
        for (const auto& n : nodes) {
            if (!n.folder || out.count(n.handle)) continue;
            auto p = out.find(n.parent);
            if (p == out.end()) continue;
            out[n.handle] = p->second.empty() ? n.name : p->second + "/" + n.name;
            more = true;
        }
    }
    return out;
}

std::string Folder::handleOfPath(const std::string& path) const {
    for (const auto& [h, p] : folderPaths())
        if (toLower(p) == toLower(path)) return h;
    return {};
}

std::vector<const Node*> Folder::songs(const std::string& folderHandle) const {
    std::vector<const Node*> out;
    for (const auto& n : nodes)
        if (!n.folder && n.parent == folderHandle && music::isSongFile(fs::path(n.name))) out.push_back(&n);
    std::sort(out.begin(), out.end(), [](const Node* a, const Node* b) { return toLower(a->name) < toLower(b->name); });
    return out;
}

bool decryptFile(const fs::path& encrypted, const fs::path& out, const std::array<uint8_t, 32>& k,
                 const DownloadProgressFn& progress) {
    std::error_code ec;
    const uint64_t size = fs::file_size(encrypted, ec);
    if (ec) return false;
    std::unique_ptr<FILE, int (*)(FILE*)> in(std::fopen(encrypted.string().c_str(), "rb"), &std::fclose);
    std::unique_ptr<FILE, int (*)(FILE*)> dst(std::fopen(out.string().c_str(), "wb"), &std::fclose);
    if (!in || !dst) return false;
    uint8_t key[16];
    fileAesKey(k, key);
    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    mbedtls_aes_setkey_enc(&aes, key, 128);
    struct Free {
        mbedtls_aes_context* a;
        ~Free() { mbedtls_aes_free(a); }
    } freeAes{&aes};
    uint8_t counter[16] = {}, stream[16] = {};
    std::memcpy(counter, k.data() + 16, 8);
    size_t streamOff = 0;
    const uint8_t* nonce = k.data() + 16;
    uint8_t fileMac[16] = {};
    // MEGA's chunks: 128 KB, 256 KB, … up to 1 MB, then 1 MB each.
    uint64_t pos = 0, chunk = 0x20000;
    std::vector<uint8_t> buf;
    while (pos < size || (size == 0 && pos == 0)) {
        uint64_t n = std::min<uint64_t>(chunk, size - pos);
        buf.resize(size_t(n));
        if (n && std::fread(buf.data(), 1, size_t(n), in.get()) != n) return false;
        mbedtls_aes_crypt_ctr(&aes, size_t(n), &streamOff, counter, stream, buf.data(), buf.data());
        if (n && std::fwrite(buf.data(), 1, size_t(n), dst.get()) != n) return false;
        // The chunk's CBC-MAC, from an IV of the nonce twice.
        uint8_t mac[16];
        std::memcpy(mac, nonce, 8);
        std::memcpy(mac + 8, nonce, 8);
        for (size_t i = 0; i < n; i += 16) {
            uint8_t block[16] = {};
            std::memcpy(block, buf.data() + i, std::min<size_t>(16, size_t(n) - i));
            for (int j = 0; j < 16; ++j) mac[j] ^= block[j];
            mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_ENCRYPT, mac, mac);
        }
        for (int j = 0; j < 16; ++j) fileMac[j] ^= mac[j];
        mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_ENCRYPT, fileMac, fileMac);
        pos += n;
        if (chunk < 0x100000) chunk += 0x20000;
        if (progress && !progress(pos, size)) return false;
        if (size == 0) break;
    }
    if (std::fflush(dst.get()) != 0) return false;
    uint8_t meta[8];
    for (int i = 0; i < 4; ++i) {
        meta[i] = fileMac[i] ^ fileMac[i + 4];
        meta[i + 4] = fileMac[i + 8] ^ fileMac[i + 12];
    }
    return std::memcmp(meta, k.data() + 24, 8) == 0;
}

void download(HttpClient& http, const Link& link, const Node& file, const fs::path& dest, const DownloadProgressFn& progress,
              const Options& opt) {
    if (file.folder) throw std::runtime_error(file.name + " is a folder");
    auto r = call(http, link, {{"a", "g"}, {"g", 1}, {"ssl", 2}, {"n", file.handle}}, opt);
    if (r.is_object() && r.contains("e") && r["e"].is_number_integer()) {
        int code = r["e"].get<int>();
        throw Error(code, errorMessage(code));
    }
    if (!r.is_object() || !r.contains("g") || !r["g"].is_string())
        throw std::runtime_error("MEGA didn't give a download address for " + file.name);
    auto url = r["g"].get<std::string>();
    if (url.rfind("https://", 0) != 0 && !opt.allowPlainHttp)
        throw std::runtime_error("MEGA gave a download address that isn't secure");
    fs::create_directories(dest.parent_path());
    auto enc = dest;
    enc += ".enc";
    auto plain = dest;
    plain += ".tmp";
    struct Clean {
        fs::path a, b;
        ~Clean() {
            std::error_code ec;
            fs::remove(a, ec);
            fs::remove(b, ec);
        }
    } clean{enc, plain};
    // Downloading is most of the time; decrypting and checking the rest.
    http.download(url, enc, [&](uint64_t done, uint64_t total) {
        (void)total;
        return !progress || progress(done * 9 / 10, file.size ? file.size : total);
    });
    std::error_code ec;
    if (file.size && fs::file_size(enc, ec) != file.size)
        throw std::runtime_error(file.name + " didn't download whole; try again");
    const uint64_t total = file.size;
    if (!decryptFile(enc, plain, file.key, [&](uint64_t done, uint64_t all) {
            return !progress || progress(total * 9 / 10 + done / 10, total ? total : all);
        }))
        throw std::runtime_error(file.name + " didn't arrive intact (its check failed), so it wasn't kept; try again");
    fs::remove(dest, ec);
    fs::rename(plain, dest, ec);
    if (ec) throw std::runtime_error("couldn't keep " + file.name + " on the SD card");
}

}  // namespace mm::mega
