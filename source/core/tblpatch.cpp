#include "tblpatch.hpp"

#include <algorithm>
#include <map>
#include <nlohmann/json.hpp>

#include "util.hpp"

namespace mm::tbl {

namespace {

const std::map<std::string, std::string> kCodes = {
    {"SKL", "SKILL"}, {"UNT", "UNIT"},  {"PSA", "PERSONA"}, {"ENC", "ENCOUNT"}, {"AIC", "AICALC"}, {"EAI", "ELSAI"},
    {"EXT", "EXIST"}, {"ITM", "ITEM"},  {"NME", "NAME"},    {"PLY", "PLAYER"},  {"TKI", "TALKINFO"}, {"VSL", "VISUAL"},
};
const std::set<std::string> kTables = {"AICALC", "ELSAI",  "ENCOUNT", "EXIST", "ITEM", "NAME",
                                       "PERSONA", "PLAYER", "SKILL",   "TALKINFO", "UNIT", "VISUAL"};

uint32_t be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
void putBe32(std::vector<uint8_t>& o, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) o.push_back(uint8_t(v >> s));
}
void pad16(std::vector<uint8_t>& o) { o.resize((o.size() + 15) / 16 * 16, 0); }

bool hexBytes(const std::string& s, std::vector<uint8_t>& out) {
    out.clear();
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        if (i >= s.size()) break;
        size_t j = i;
        while (j < s.size() && !std::isspace(static_cast<unsigned char>(s[j]))) ++j;
        auto tok = s.substr(i, j - i);
        if (tok.size() != 2 || !std::isxdigit(static_cast<unsigned char>(tok[0])) ||
            !std::isxdigit(static_cast<unsigned char>(tok[1])))
            return false;
        out.push_back(uint8_t(std::stoi(tok, nullptr, 16)));
        i = j;
    }
    return true;
}

// "Joker[0A 0B]" -> the bytes, with the bracketed hex as raw bytes (Aemulus' ConvertName).
bool nameBytes(const std::string& s, std::vector<uint8_t>& out) {
    out.clear();
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '[') {
            auto close = s.find(']', i);
            if (close == std::string::npos) return false;
            std::vector<uint8_t> hex;
            if (!hexBytes(s.substr(i + 1, close - i - 1), hex)) return false;
            out.insert(out.end(), hex.begin(), hex.end());
            i = close + 1;
        } else {
            out.push_back(uint8_t(s[i++]));
        }
    }
    return true;
}

struct Sections {
    std::vector<std::vector<uint8_t>> data;
};

bool readSections(const std::vector<uint8_t>& b, Sections& s) {
    size_t pos = 0;
    while (pos < b.size()) {
        if (pos + 4 > b.size()) return false;
        uint32_t size = be32(&b[pos]);
        pos += 4;
        if (size > b.size() - pos) return false;
        s.data.emplace_back(b.begin() + long(pos), b.begin() + long(pos + size));
        pos += size;
        pos = (pos + 15) / 16 * 16;
    }
    return true;
}

std::vector<uint8_t> writeSections(const Sections& s) {
    std::vector<uint8_t> o;
    for (const auto& d : s.data) {
        putBe32(o, uint32_t(d.size()));
        o.insert(o.end(), d.begin(), d.end());
        pad16(o);
    }
    return o;
}

struct NameSection {
    std::vector<uint16_t> pointers;
    std::vector<std::vector<uint8_t>> names;
};

bool readNames(const std::vector<uint8_t>& b, std::vector<NameSection>& out) {
    size_t pos = 0;
    while (pos < b.size()) {
        NameSection s;
        if (pos + 4 > b.size()) return false;
        uint32_t psize = be32(&b[pos]);
        if (psize > b.size() - pos - 4) return false;
        for (size_t j = 0; j + 1 < psize; j += 2) s.pointers.push_back(uint16_t(b[pos + 4 + j] << 8 | b[pos + 5 + j]));
        pos += 4 + psize;
        pos = (pos + 15) / 16 * 16;
        if (pos + 4 > b.size()) return false;
        uint32_t nsize = be32(&b[pos]);
        if (nsize > b.size() - pos - 4) return false;
        std::vector<uint8_t> name;
        for (size_t j = 0; j < nsize; ++j) {
            uint8_t c = b[pos + 4 + j];
            if (c == 0) {
                s.names.push_back(name);
                name.clear();
            } else {
                name.push_back(c);
            }
        }
        pos += 4 + nsize;
        pos = (pos + 15) / 16 * 16;
        out.push_back(std::move(s));
    }
    return true;
}

std::vector<uint8_t> writeNames(const std::vector<NameSection>& sections) {
    std::vector<uint8_t> o;
    for (const auto& s : sections) {
        putBe32(o, uint32_t(s.pointers.size() * 2));
        for (auto p : s.pointers) {
            o.push_back(uint8_t(p >> 8));
            o.push_back(uint8_t(p));
        }
        pad16(o);
        size_t names = 0;
        for (const auto& n : s.names) names += n.size() + 1;
        putBe32(o, uint32_t(names));
        for (const auto& n : s.names) {
            o.insert(o.end(), n.begin(), n.end());
            o.push_back(0);
        }
        pad16(o);
    }
    return o;
}

}  // namespace

bool isP5Table(const std::string& table) { return kTables.count(toUpper(table)) > 0; }

std::string tablePath(const std::string& table, const std::string& lang) {
    auto t = toUpper(table);
    if (t == "NAME") return toUpper(lang.empty() ? std::string("en") : lang) + "/BATTLE/TABLE/NAME.TBL";
    return "BASE/BATTLE/TABLE/" + t + ".TBL";
}

std::vector<Op> parseTblpatch(const std::vector<uint8_t>& f, std::vector<std::string>& warnings) {
    if (f.size() < 3) {
        warnings.push_back("a .tblpatch file is too short");
        return {};
    }
    std::string code(f.begin(), f.begin() + 3);
    auto it = kCodes.find(code);
    if (it == kCodes.end()) {
        warnings.push_back("a .tblpatch file is for a table Persona 5 Royal doesn't have (" + code + ")");
        return {};
    }
    Op op;
    op.table = it->second;
    if (op.table == "NAME") {
        if (f.size() < 6) {
            warnings.push_back("a NAME .tblpatch file is too short");
            return {};
        }
        op.kind = Op::Kind::Name;
        op.section = f[3];
        op.index = int16_t(uint16_t(f[4] << 8 | f[5]));
        op.data.assign(f.begin() + 6, f.end());
    } else {
        if (f.size() < 12) {
            warnings.push_back("a .tblpatch file is too short");
            return {};
        }
        op.kind = Op::Kind::Raw;
        uint64_t off = 0;
        for (int i = 3; i < 11; ++i) off = off << 8 | f[size_t(i)];
        op.offset = int64_t(off);
        op.data.assign(f.begin() + 11, f.end());
    }
    return {op};
}

std::vector<Op> parseTbp(const std::string& text, std::vector<std::string>& warnings) {
    std::vector<Op> out;
    nlohmann::json j;
    try {
        j = nlohmann::json::parse(text);
    } catch (const std::exception&) {
        warnings.push_back("a .tbp file isn't valid JSON");
        return out;
    }
    if (!j.is_object() || !j.contains("Version") || !j["Version"].is_number_integer() || j["Version"].get<int>() != 1) {
        warnings.push_back("a .tbp file has a version the app doesn't know");
        return out;
    }
    if (!j.contains("Patches") || !j["Patches"].is_array()) return out;
    for (const auto& p : j["Patches"]) {
        if (!p.is_object() || !p.contains("tbl") || !p["tbl"].is_string()) continue;
        Op op;
        op.table = toUpper(p["tbl"].get<std::string>());
        if (!isP5Table(op.table)) {
            warnings.push_back("a patch is for " + op.table + ", which Persona 5 Royal doesn't have");
            continue;
        }
        auto num = [&](const char* k, int& v) {
            if (!p.contains(k) || !p[k].is_number_integer()) return false;
            v = p[k].get<int>();
            return true;
        };
        if (op.table == "NAME") {
            op.kind = Op::Kind::Name;
            if (!num("section", op.section) || !num("index", op.index) || !p.contains("name") || !p["name"].is_string() ||
                !nameBytes(p["name"].get<std::string>(), op.data)) {
                warnings.push_back("a NAME patch is incomplete");
                continue;
            }
        } else {
            op.kind = Op::Kind::Section;
            int offset = 0;
            if (!num("section", op.section) || !num("offset", offset) || !p.contains("data") || !p["data"].is_string() ||
                !hexBytes(p["data"].get<std::string>(), op.data)) {
                warnings.push_back("a " + op.table + " patch is incomplete");
                continue;
            }
            op.offset = offset;
        }
        out.push_back(std::move(op));
    }
    return out;
}

std::vector<Op> parseFile(const std::string& fileName, const std::vector<uint8_t>& contents,
                          std::vector<std::string>& warnings) {
    if (endsWithI(fileName, ".tbp")) return parseTbp(std::string(contents.begin(), contents.end()), warnings);
    if (endsWithI(fileName, ".tblpatch")) return parseTblpatch(contents, warnings);
    return {};
}

std::set<std::string> tables(const std::vector<Op>& ops) {
    std::set<std::string> out;
    for (const auto& o : ops) out.insert(o.table);
    return out;
}

bool apply(std::vector<uint8_t>& bytes, const std::string& table, const std::vector<Op>& ops,
           std::vector<std::string>& warnings) {
    const auto t = toUpper(table);
    for (const auto& op : ops) {
        if (op.table != t) continue;
        if (op.kind == Op::Kind::Raw) {
            if (op.offset < 0 || uint64_t(op.offset) + op.data.size() > bytes.size()) {
                warnings.push_back("a patch for " + t + ".TBL goes past its end and was skipped");
                continue;
            }
            std::copy(op.data.begin(), op.data.end(), bytes.begin() + long(op.offset));
        } else if (op.kind == Op::Kind::Section) {
            Sections s;
            if (!readSections(bytes, s)) return false;
            if (op.section < 0 || size_t(op.section) >= s.data.size() || op.offset < 0) {
                warnings.push_back("a patch for " + t + ".TBL names a section it doesn't have and was skipped");
                continue;
            }
            auto& d = s.data[size_t(op.section)];
            // A patch past the end makes the section longer (new entries), as Aemulus does.
            if (uint64_t(op.offset) + op.data.size() > d.size()) d.resize(size_t(op.offset) + op.data.size(), 0);
            std::copy(op.data.begin(), op.data.end(), d.begin() + long(op.offset));
            bytes = writeSections(s);
        } else {
            std::vector<NameSection> s;
            if (!readNames(bytes, s)) return false;
            if (op.section < 0 || size_t(op.section) >= s.size() || op.index < 0) {
                warnings.push_back("a NAME.TBL patch names a section it doesn't have and was skipped");
                continue;
            }
            auto& sec = s[size_t(op.section)];
            // As Aemulus does: names past the end are added (with "RESERVE" in between), each one's
            // offset right after the one before; a changed name moves the names after it.
            static const std::vector<uint8_t> kReserve = {'R', 'E', 'S', 'E', 'R', 'V', 'E'};
            auto nextOffset = [&]() -> uint32_t {
                if (sec.names.empty() || sec.pointers.empty()) return 0;
                return uint32_t(sec.pointers.back()) + uint32_t(sec.names.back().size()) + 1;
            };
            auto fits = [](uint32_t v) { return v <= 0xFFFF; };
            if (size_t(op.index) >= sec.names.size()) {
                const NameSection before = sec;
                bool ok = true;
                while (ok && sec.names.size() < size_t(op.index)) {
                    uint32_t at = nextOffset();
                    if (!(ok = fits(at))) break;
                    sec.pointers.push_back(uint16_t(at));
                    sec.names.push_back(kReserve);
                }
                uint32_t at = nextOffset();
                if (!ok || !fits(at + uint32_t(op.data.size()))) {
                    warnings.push_back("a NAME.TBL patch would make the table too big and was skipped");
                    sec = before;
                    continue;
                }
                sec.pointers.push_back(uint16_t(at));
                sec.names.push_back(op.data);
            } else {
                long delta = long(op.data.size()) - long(sec.names[size_t(op.index)].size());
                sec.names[size_t(op.index)] = op.data;
                for (size_t i = size_t(op.index) + 1; i < sec.pointers.size(); ++i)
                    sec.pointers[i] = uint16_t(long(sec.pointers[i]) + delta);
            }
            bytes = writeNames(s);
        }
    }
    return true;
}

}  // namespace mm::tbl
