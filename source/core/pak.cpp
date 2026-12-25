#include "pak.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>

#include "util.hpp"

namespace mm::pak {

namespace {

uint32_t rd32(const uint8_t* p, bool be) {
    return be ? (uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3])
              : (uint32_t(p[3]) << 24 | uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0]);
}

void wr32(std::vector<uint8_t>& out, uint32_t v, bool be) {
    if (be) {
        out.push_back(uint8_t(v >> 24));
        out.push_back(uint8_t(v >> 16));
        out.push_back(uint8_t(v >> 8));
        out.push_back(uint8_t(v));
    } else {
        out.push_back(uint8_t(v));
        out.push_back(uint8_t(v >> 8));
        out.push_back(uint8_t(v >> 16));
        out.push_back(uint8_t(v >> 24));
    }
}

int32_t swap32(int32_t v) {
    uint32_t u = uint32_t(v);
    return int32_t((u >> 24) | ((u >> 8) & 0xFF00) | ((u << 8) & 0xFF0000) | (u << 24));
}

size_t nameLength(Layout l) { return l == Layout::V1 ? 252 : l == Layout::V2 ? 32 : 24; }

std::string norm(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    return toLower(s);
}

// `b` may be only the start of the file; `total` is its whole size.
bool validV1(const std::vector<uint8_t>& b, uint64_t total) {
    if (total <= 256 || b.size() < 256 || b[0] == 0) return false;
    bool terminated = false;
    for (size_t i = 0; i < 252; ++i) {
        if (b[i] == 0) terminated = true;
        else if (terminated) return false;
    }
    int32_t len = int32_t(rd32(&b[252], false));
    return len >= 0 && uint64_t(len) < total;
}

bool validV23(const std::vector<uint8_t>& b, size_t entrySize, uint64_t total, bool& bigEndian) {
    bigEndian = false;
    if (total <= 4 + entrySize || b.size() < 4 + entrySize) return false;
    auto badCount = [&](int32_t n) { return n > 1024 || n < 1 || uint64_t(n) * entrySize > total; };
    int32_t n = int32_t(rd32(&b[0], false));
    if (badCount(n)) {
        n = swap32(n);
        if (badCount(n)) return false;
        bigEndian = true;
    }
    bool terminated = false;
    for (size_t i = 0; i < entrySize - 4; ++i) {
        uint8_t c = b[4 + i];
        if (c == 0) {
            if (i == 0) return false;
            terminated = true;
        } else if (terminated) {
            return false;
        }
    }
    int32_t len = int32_t(rd32(&b[entrySize], false));
    if (len < 0 || uint64_t(len) >= total) {
        len = swap32(len);
        if (len < 0 || uint64_t(len) >= total) return false;
        bigEndian = true;
    }
    return true;
}

}  // namespace

std::optional<std::pair<Layout, bool>> detectHead(const std::vector<uint8_t>& head, uint64_t total) {
    if (validV1(head, total)) return std::make_pair(Layout::V1, false);
    bool be = false;
    if (validV23(head, 36, total, be)) return std::make_pair(Layout::V2, be);
    if (validV23(head, 28, total, be)) return std::make_pair(Layout::V3, be);
    return std::nullopt;
}

std::optional<std::pair<Layout, bool>> detect(const std::vector<uint8_t>& bytes) { return detectHead(bytes, bytes.size()); }

bool fileLooksLikePak(const fs::path& file) {
    std::error_code ec;
    auto total = fs::file_size(file, ec);
    if (ec) return false;
    std::vector<uint8_t> head(size_t(std::min<uint64_t>(total, 512)));
    std::unique_ptr<FILE, int (*)(FILE*)> f(std::fopen(file.string().c_str(), "rb"), &std::fclose);
    if (!f || std::fread(head.data(), 1, head.size(), f.get()) != head.size()) return false;
    return detectHead(head, total).has_value();
}

bool looksLikePak(const std::vector<uint8_t>& bytes) {
    if (!detect(bytes)) return false;
    try {
        return !read(bytes).entries.empty();
    } catch (const std::exception&) {
        return false;
    }
}

Pak read(const std::vector<uint8_t>& b) {
    auto kind = detect(b);
    if (!kind) throw std::runtime_error("not a PAK container");
    Pak p;
    p.layout = kind->first;
    p.bigEndian = kind->second;
    const size_t nl = nameLength(p.layout);
    if (p.layout == Layout::V1) {
        size_t pos = 0;
        while (pos + 256 <= b.size()) {
            std::string name;
            for (size_t i = 0; i < nl && b[pos + i]; ++i) name += char(b[pos + i]);
            int32_t len = int32_t(rd32(&b[pos + 252], false));
            if (name.empty() || len <= 0 || len > 100 * 1024 * 1024) break;
            size_t data = pos + 256;
            if (data + size_t(len) > b.size()) throw std::runtime_error("PAK entry " + name + " runs past the end");
            p.entries.push_back({name, std::vector<uint8_t>(b.begin() + long(data), b.begin() + long(data + size_t(len)))});
            pos = (data + size_t(len) + 63) / 64 * 64;
        }
    } else {
        uint32_t count = rd32(&b[0], p.bigEndian);
        size_t pos = 4;
        for (uint32_t i = 0; i < count; ++i) {
            if (pos + nl + 4 > b.size()) break;
            std::string name;
            for (size_t j = 0; j < nl; ++j)
                if (b[pos + j]) name += char(b[pos + j]);
            int32_t len = int32_t(rd32(&b[pos + nl], p.bigEndian));
            if (name.empty() || len <= 0 || len > 100 * 1024 * 1024) break;
            size_t data = pos + nl + 4;
            if (data + size_t(len) > b.size()) throw std::runtime_error("PAK entry " + name + " runs past the end");
            p.entries.push_back({name, std::vector<uint8_t>(b.begin() + long(data), b.begin() + long(data + size_t(len)))});
            pos = data + size_t(len);
        }
    }
    if (p.entries.empty()) throw std::runtime_error("an empty PAK container");
    return p;
}

std::vector<uint8_t> write(const Pak& p) {
    std::vector<uint8_t> out;
    const size_t nl = nameLength(p.layout);
    const bool be = p.layout == Layout::V1 ? false : p.bigEndian;
    if (p.layout != Layout::V1) wr32(out, uint32_t(p.entries.size()), be);
    for (const auto& e : p.entries) {
        if (e.name.size() > nl || (p.layout == Layout::V1 && e.name.size() >= nl))
            throw std::runtime_error("the name " + e.name + " is too long for this container");
        size_t start = out.size();
        out.resize(start + nl, 0);
        std::memcpy(&out[start], e.name.data(), e.name.size());
        wr32(out, uint32_t(e.data.size()), be);
        out.insert(out.end(), e.data.begin(), e.data.end());
        if (p.layout == Layout::V1) out.resize((out.size() + 63) / 64 * 64, 0);
    }
    if (p.layout == Layout::V1) out.resize(out.size() + 256, 0);
    return out;
}

Entry* Pak::find(const std::string& name) {
    auto key = norm(name);
    for (auto& e : entries)
        if (norm(e.name) == key) return &e;
    return nullptr;
}

void Pak::put(const std::string& name, std::vector<uint8_t> data) {
    if (auto* e = find(name)) {
        e->data = std::move(data);
    } else {
        std::string n = name;
        std::replace(n.begin(), n.end(), '\\', '/');
        entries.push_back({n, std::move(data)});
    }
}

bool isContainerExtension(const std::string& e) { return e == ".pak" || e == ".bin" || e == ".pac" || e == ".arc"; }

namespace {

std::string extOf(const std::string& path) {
    auto slash = path.rfind('/');
    auto dot = path.rfind('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return {};
    return toLower(path.substr(dot));
}

// Versions 2 and 3 pad what they store to 32 bytes (as Amicitia's PAKPack does): the files the
// app puts in are padded the same way.
std::vector<uint8_t> padded(const Pak& p, std::vector<uint8_t> data) {
    if (p.layout != Layout::V1) data.resize((data.size() + 31) / 32 * 32, 0);
    return data;
}

}  // namespace

bool replaceMember(std::vector<uint8_t>& bytes, const std::string& innerPath, const std::vector<uint8_t>& data,
                   std::string* error) {
    auto fail = [&](const std::string& why) {
        if (error) *error = why;
        return false;
    };
    Pak p;
    try {
        p = read(bytes);
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    std::string path = innerPath;
    std::replace(path.begin(), path.end(), '\\', '/');
    while (!path.empty() && path.front() == '/') path.erase(path.begin());
    if (path.empty()) return fail("no file name");
    // Persona 5's event PAKs name some files "../../../event/…": a mod gives them without that.
    Entry* direct = p.find(path);
    for (const char* up : {"../", "../../", "../../../"})
        if (!direct) direct = p.find(up + path);
    if (direct) {
        direct->data = padded(p, data);
    } else {
        // Through a container inside this one? The longest leading part that names one.
        bool nested = false;
        for (size_t cut = path.rfind('/'); cut != std::string::npos && cut > 0; cut = path.rfind('/', cut - 1)) {
            auto prefix = path.substr(0, cut);
            // The container inside, by its name or, as Aemulus allows, by its name without the extension
            // ("loading/mini_tv.tmx" for loading.arc).
            Entry* e = isContainerExtension(extOf(prefix)) ? p.find(prefix) : nullptr;
            for (const char* x : {".arc", ".bin", ".pak", ".pac"})
                if (!e && extOf(prefix).empty()) e = p.find(prefix + x);
            if (!e) {
                if (p.find(prefix)) return fail(prefix + " isn't a container");
                continue;
            }
            if (!looksLikePak(e->data)) return fail(prefix + " isn't a container");
            auto inner = e->data;
            if (!replaceMember(inner, path.substr(cut + 1), data, error)) return false;
            e->data = std::move(inner);
            nested = true;
            break;
        }
        if (!nested) p.put(path, padded(p, data));  // a new file in the container
    }
    try {
        bytes = write(p);
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    return true;
}

}  // namespace mm::pak
