#pragma once
// Aemulus' table patches: small changes to Persona 5's battle tables (SKILL.TBL, UNIT.TBL, NAME.TBL…)
// that mods bring in a "tblpatches" folder instead of a whole table, so several mods can change the
// same table and a mod keeps working whatever else the table has. Aemulus applies them on a PC when
// it builds; the app applies them when it builds PATCH1.CPK, onto the game's own tables.
//
// Two formats (Aemulus' TblPatch.cs):
//   .tblpatch  binary: a 3-letter table code ("SKL"), then for NAME.TBL a section byte, a big-endian
//              16-bit index and the name; for the others a big-endian 64-bit offset into the file
//              and the bytes to write there.
//   .tbp       JSON {"Version": 1, "Patches": [{"tbl": "SKILL", "section": 0, "offset": 16,
//              "data": "0A 0B"} or {"tbl": "NAME", "section": 2, "index": 5, "name": "Joker[0A]"}]}.
//
// A table is a list of sections, each a big-endian 32-bit size and that many bytes, padded to 16
// bytes. NAME.TBL is pairs of sections: 16-bit offsets of the names, and the names (zero-terminated).

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace mm::tbl {

struct Op {
    enum class Kind { Raw, Section, Name } kind = Kind::Raw;
    std::string table;    // "SKILL", "NAME"…
    int64_t offset = 0;   // Raw: into the file; Section: into the section
    int section = 0;      // Section, Name
    int index = 0;        // Name
    std::vector<uint8_t> data;  // the bytes, or the name
};

// The tables P5R has, by Aemulus' name.
bool isP5Table(const std::string& table);
// Where the game keeps a table: BASE/BATTLE/TABLE/SKILL.TBL, or <language>/BATTLE/TABLE/NAME.TBL.
std::string tablePath(const std::string& table, const std::string& languageFolder);

// Parse a patch file. Problems that make a patch (or the whole file) unusable go to `warnings`.
std::vector<Op> parseTblpatch(const std::vector<uint8_t>& file, std::vector<std::string>& warnings);
std::vector<Op> parseTbp(const std::string& json, std::vector<std::string>& warnings);
// Either, by the file name's extension.
std::vector<Op> parseFile(const std::string& fileName, const std::vector<uint8_t>& contents,
                          std::vector<std::string>& warnings);

// The tables some ops change.
std::set<std::string> tables(const std::vector<Op>& ops);

// Apply the ops for `table` (others are ignored) to its bytes, in order. Returns false if the table
// couldn't be read; ops that don't fit are skipped with a warning.
bool apply(std::vector<uint8_t>& tableBytes, const std::string& table, const std::vector<Op>& ops,
           std::vector<std::string>& warnings);

// NAME.TBL: pairs of sections, the names' 16-bit offsets and the names (zero-terminated), each 16-byte aligned.
struct NameSection {
    std::vector<uint16_t> pointers;
    std::vector<std::vector<uint8_t>> names;
};
bool readNames(const std::vector<uint8_t>& bytes, std::vector<NameSection>& out);
std::vector<uint8_t> writeNames(const std::vector<NameSection>& sections);

}  // namespace mm::tbl
