#include "exefs.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <sstream>

#include "util.hpp"

namespace mm::exefs {

namespace {

// Persona 5 Royal's program, by version: build ids from players' cheat and patch files (the program changed
// with each update). 1.0.1's isn't known.
struct KnownBuild {
    Game game;
    const char* version;
    const char* build;  // first 16 hex digits
};
const KnownBuild kBuilds[] = {
    {Game::P5R, "1.0.0", "708BCACA873EA32B"},
    {Game::P5R, "1.0.2", "D4B150B29A931CD3"},
};

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

bool parseNumber(const std::string& s, uint64_t& out) {
    std::string t = toLower(trim(s));
    int base = 10;
    if (t.rfind("0x", 0) == 0) {
        t = t.substr(2);
        base = 16;
    }
    if (t.empty()) return false;
    for (char c : t)
        if (!(base == 16 ? std::isxdigit(static_cast<unsigned char>(c)) : std::isdigit(static_cast<unsigned char>(c))))
            return false;
    out = std::stoull(t, nullptr, base);
    return true;
}

// The string between quotes, with IPSwitch's escapes (\n \r \t \0 \\ \" \xNN).
bool parseString(const std::string& s, size_t open, std::vector<uint8_t>& out) {
    out.clear();
    for (size_t i = open + 1; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"') return true;
        if (c != '\\') {
            out.push_back(uint8_t(c));
            continue;
        }
        if (++i >= s.size()) return false;
        switch (s[i]) {
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case '0': out.push_back(0); break;
            case '\\': out.push_back('\\'); break;
            case '"': out.push_back('"'); break;
            case 'x':
                if (i + 2 >= s.size() || !isHex(s.substr(i + 1, 2))) return false;
                out.push_back(uint8_t(std::stoi(s.substr(i + 1, 2), nullptr, 16)));
                i += 2;
                break;
            default: return false;
        }
    }
    return false;
}

void put32be(std::vector<uint8_t>& o, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) o.push_back(uint8_t(v >> s));
}

}  // namespace

std::optional<Converted> pchtxtToIps(const std::string& text, std::string* why) {
    auto fail = [&](const std::string& w) -> std::optional<Converted> {
        if (why) *why = w;
        return std::nullopt;
    };
    Converted out;
    uint64_t shift = 0;
    bool enabled = true, little = false;
    std::map<uint32_t, std::vector<uint8_t>> writes;  // offset -> bytes (later lines win)
    std::istringstream in(text);
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        // Comments: "#" or "//" outside a string.
        bool inStr = false;
        for (size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '"' && (i == 0 || line[i - 1] != '\\')) inStr = !inStr;
            if (!inStr && (line[i] == '#' || (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '/'))) {
                line.resize(i);
                break;
            }
        }
        line = trim(line);
        if (line.empty()) continue;
        if (line[0] == '@') {
            auto l = toLower(line);
            if (l.rfind("@nsobid-", 0) == 0) {
                out.buildId = toUpper(trim(line.substr(8)));
                if (out.buildId.empty() || !isHex(out.buildId)) return fail("its build id isn't readable");
            } else if (l == "@enabled") {
                enabled = true;
            } else if (l == "@disabled") {
                enabled = false;
            } else if (l == "@little-endian") {
                little = true;
            } else if (l == "@big-endian") {
                little = false;
            } else if (l == "@stop") {
                break;
            } else if (l.rfind("@flag", 0) == 0) {
                std::istringstream f(line.substr(5));
                std::string name, value;
                f >> name >> value;
                if (toLower(name) == "offset_shift") {
                    if (!parseNumber(value, shift)) out.warnings.push_back("line " + std::to_string(lineNo) + ": an offset shift that isn't a number");
                }
            }
            continue;
        }
        if (!enabled) continue;
        auto space = line.find_first_of(" \t");
        if (space == std::string::npos) {
            out.warnings.push_back("line " + std::to_string(lineNo) + " isn't a patch");
            continue;
        }
        auto offText = line.substr(0, space);
        auto value = trim(line.substr(space));
        if (!isHex(offText) || offText.size() > 8) {
            out.warnings.push_back("line " + std::to_string(lineNo) + " has an offset that isn't hex");
            continue;
        }
        uint64_t offset = std::stoull(offText, nullptr, 16) + shift;
        std::vector<uint8_t> bytes;
        if (!value.empty() && value[0] == '"') {
            if (!parseString(value, 0, bytes)) {
                out.warnings.push_back("line " + std::to_string(lineNo) + " has a string that isn't closed");
                continue;
            }
        } else {
            std::string hex;
            for (char c : value)
                if (!std::isspace(static_cast<unsigned char>(c))) hex += c;
            if (hex.empty() || hex.size() % 2 || !isHex(hex)) {
                out.warnings.push_back("line " + std::to_string(lineNo) + " has bytes that aren't hex");
                continue;
            }
            for (size_t i = 0; i < hex.size(); i += 2) bytes.push_back(uint8_t(std::stoi(hex.substr(i, 2), nullptr, 16)));
            if (little) std::reverse(bytes.begin(), bytes.end());
        }
        if (bytes.empty()) continue;
        if (offset + bytes.size() > 0xFFFFFFFFull) {
            out.warnings.push_back("line " + std::to_string(lineNo) + " is past what an .ips file can reach");
            continue;
        }
        writes[uint32_t(offset)] = std::move(bytes);
        ++out.patches;
    }
    if (out.buildId.empty()) return fail("it doesn't say which program it's for (no @nsobid line)");
    if (writes.empty()) return fail("it has no patch turned on");
    out.ips = {'I', 'P', 'S', '3', '2'};
    for (const auto& [off, bytes] : writes) {
        for (size_t done = 0; done < bytes.size();) {
            uint32_t at = off + uint32_t(done);
            size_t n = std::min<size_t>(bytes.size() - done, 0xFFFF);
            // An offset that reads as "EEOF" would end the file early.
            if (at == 0x45454F46u) return fail("a patch lands at an offset an .ips file can't hold");
            put32be(out.ips, at);
            out.ips.push_back(uint8_t(n >> 8));
            out.ips.push_back(uint8_t(n));
            out.ips.insert(out.ips.end(), bytes.begin() + long(done), bytes.begin() + long(done + n));
            done += n;
        }
    }
    out.ips.insert(out.ips.end(), {'E', 'E', 'O', 'F'});
    return out;
}

std::optional<std::vector<Record>> readIps(const std::vector<uint8_t>& b) {
    std::vector<Record> out;
    bool ips32 = b.size() >= 5 && std::equal(b.begin(), b.begin() + 5, "IPS32");
    bool ips = !ips32 && b.size() >= 5 && std::equal(b.begin(), b.begin() + 5, "PATCH");
    if (!ips32 && !ips) return std::nullopt;
    size_t pos = 5;
    const size_t offLen = ips32 ? 4 : 3;
    while (true) {
        if (pos + offLen > b.size()) return std::nullopt;
        if (ips32 && pos + 4 <= b.size() && std::equal(b.begin() + long(pos), b.begin() + long(pos + 4), "EEOF")) break;
        if (ips && std::equal(b.begin() + long(pos), b.begin() + long(pos + 3), "EOF")) break;
        uint32_t off = 0;
        for (size_t i = 0; i < offLen; ++i) off = off << 8 | b[pos + i];
        pos += offLen;
        if (pos + 2 > b.size()) return std::nullopt;
        size_t n = size_t(b[pos]) << 8 | b[pos + 1];
        pos += 2;
        Record r;
        r.offset = off;
        if (n == 0) {  // run of one byte
            if (pos + 3 > b.size()) return std::nullopt;
            size_t run = size_t(b[pos]) << 8 | b[pos + 1];
            r.data.assign(run, b[pos + 2]);
            pos += 3;
        } else {
            if (pos + n > b.size()) return std::nullopt;
            r.data.assign(b.begin() + long(pos), b.begin() + long(pos + n));
            pos += n;
        }
        out.push_back(std::move(r));
    }
    return out;
}

std::string versionOfBuild(Game game, const std::string& buildIdHex) {
    auto b = toUpper(buildIdHex).substr(0, 16);
    for (const auto& k : kBuilds)
        if (k.game == game && b == k.build) return k.version;
    return {};
}

std::string buildOfVersion(Game game, const std::string& version) {
    for (const auto& k : kBuilds)
        if (k.game == game && version == k.version) return k.build;
    return {};
}

std::string buildIdFromFileName(const std::string& fileName) {
    if (!endsWithI(fileName, ".ips")) return {};
    auto stem = fileName.substr(0, fileName.size() - 4);
    if (stem.size() < 16 || stem.size() > 64 || !isHex(stem)) return {};
    return toUpper(stem);
}

}  // namespace mm::exefs
