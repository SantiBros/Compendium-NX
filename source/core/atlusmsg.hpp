#pragma once
// Atlus' message files: .bmd (a "message script": the text of a scene, a menu, item descriptions…) and the
// message script inside every .bf (a "flow script": a scene's code, which shows its messages by number).
//
// The app reads and writes them at the level of whole dialogs, without decoding the text: a dialog's bytes are
// kept as they are (text, function tokens, the game's character encoding). That's enough to:
//   - keep the game's language: a mod made for English brings its .bmd/.bf in English; every dialog it didn't
//     change is taken from the game's own file in the player's language, so only what the mod rewrote shows in
//     English (localize()).
//   - merge the same .bmd brought by several mods, dialog by dialog, as Aemulus' BmdMerger does (merge()).
//
// The format (as TGE's Atlus Script Tools reads and writes it, "MessageScriptBinary" version 1):
//   header (32 bytes): file type 7, format, user id (16), file size, "MSG1" (or "1GSM" big-endian, Persona 5),
//                      ext size, relocation table offset and size, dialog count, relocated flag, version (16)
//   dialog headers:    kind (0 message, 1 selection), offset — then the speaker table header: names' offset,
//                      count, two reserved ints
//   message dialog:    24-byte name, page count (16), speaker id (16: an index, 0x8000|n a variable, 0xFFFF none),
//                      the pages' addresses, text size, text
//   selection dialog:  24-byte name, ext, option count, pattern, reserved (16 each), options' addresses, text size, text
//   then the speaker names' addresses and the names (zero-terminated), and the relocation table listing every
//   address in the file. Addresses count from the end of the header.
// A .bf ("FLW0") has a list of sections (procedure labels, jump labels, code, message script, strings); the
// message script section is a whole .bmd.

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mm::msg {

// The characters text is written with. P5R's English text uses Persona 5's charset; French, Italian, German and
// Spanish use another ("EFIGS"), with á, é, ñ… where the English one has characters English never uses. English
// text reads the same in either, so English mods' text shows right in any language; text written for the others
// is rewritten for the English game (accents dropped: "¿Qué?" -> "Que?"), whose font doesn't have them.
enum class Charset { English, Efigs };
Charset charsetOf(const std::string& languageFolder);  // "EN" -> English; FR, IT, DE, ES -> Efigs
// Text bytes (a page, an option, a name) in `to`'s charset. Function tokens and anything unknown stay as they are.
std::vector<uint8_t> transcode(const std::vector<uint8_t>& text, Charset from, Charset to);

struct Dialog {
    bool selection = false;
    std::string name;
    uint16_t speakerId = 0xFFFF;              // messages
    int16_t ext = 0, pattern = 0, reserved = 0;  // selections
    std::vector<uint32_t> pages;              // where each page (or option) starts in `text`
    std::vector<uint8_t> text;
};

struct Bmd {
    bool bigEndian = true;
    int16_t userId = 0;
    uint8_t format = 0;
    int16_t version = 2;
    std::vector<Dialog> dialogs;
    std::vector<std::vector<uint8_t>> speakers;  // names, as bytes

    // The speaker name of a message, or nothing (a variable speaker or none).
    const std::vector<uint8_t>* speakerName(const Dialog& d) const;
};

// Nothing (and why) if it isn't a version 1 message script the app can rewrite.
std::optional<Bmd> read(const std::vector<uint8_t>& bytes, std::string* why = nullptr);
std::vector<uint8_t> write(const Bmd& bmd);

// Two dialogs say the same: kind, pages, text and speaker name.
bool sameDialog(const Bmd& a, const Dialog& da, const Bmd& b, const Dialog& db);

struct Stats {
    size_t fromGame = 0;  // dialogs taken from the game's file (the player's language)
    size_t fromMod = 0;   // dialogs the mod changed or added, kept as the mod has them
    size_t already = 0;   // files that were already in the player's language (used as they are)
};

// The mod's file with every dialog it didn't change (the same as in `modLanguage`, the game's file in the mod's
// language) taken from `gameLanguage` (the game's file in the player's language). The mod's dialogs keep their
// order, so code that shows them by number still finds them. Speaker names are translated the same way. What
// stays the mod's is rewritten from charset `from` to `to`.
Bmd localize(const Bmd& mod, const Bmd& modLanguage, const Bmd& gameLanguage, Stats& stats,
             Charset from = Charset::English, Charset to = Charset::English);

// Aemulus' merge: starting from `original`, each mod's dialogs that differ from the original replace it (or are
// added), lowest mod first, so several mods' changes to one file add up. Returns how many dialogs changed.
Bmd merge(const Bmd& original, const std::vector<const Bmd*>& mods, size_t& changes);

// ---- .bf files
bool isBf(const std::vector<uint8_t>& bytes);
// The message script inside a .bf (empty if it has none); nothing if it isn't a .bf the app can read.
std::optional<std::vector<uint8_t>> bfMessages(const std::vector<uint8_t>& bf);
// The .bf with its message script replaced (the sections after it move); nothing if it can't be done.
std::optional<std::vector<uint8_t>> bfWithMessages(const std::vector<uint8_t>& bf, const std::vector<uint8_t>& bmd);

// ---- whole files, as the build uses them
// A .bmd or .bf in the mod's language, localized with the game's files in both languages. Nothing if a file
// can't be read (the mod's file is then used as it is). For a .bf, only its message script changes. A file that
// has more of the player's language's dialogs than of its own (written for that language, wherever the mod put it)
// is used as it is (stats.already).
std::optional<std::vector<uint8_t>> localizeFile(const std::vector<uint8_t>& mod, const std::vector<uint8_t>& modLanguage,
                                                 const std::vector<uint8_t>& gameLanguage, Stats& stats,
                                                 std::string* why = nullptr, Charset from = Charset::English,
                                                 Charset to = Charset::English);
// Several mods' copies of one .bmd merged onto the original (lowest first). Nothing if one can't be read.
std::optional<std::vector<uint8_t>> mergeFiles(const std::vector<uint8_t>& original,
                                               const std::vector<std::vector<uint8_t>>& mods, size_t& changes,
                                               std::string* why = nullptr);
// Several mods' copies of one .bf merged onto the original: their text, dialog by dialog as for .bmd files, when
// at most one of them changed the script's code (all but its text; mods with the same changed code count as one).
// That code is used, so it must still find its messages where it shows them by number: the mod with it may only
// have added dialogs at the end, and the others none. Nothing (and why) otherwise: the app can't put two
// changed scripts together without Atlus' script compiler, as Aemulus does on a PC.
std::optional<std::vector<uint8_t>> mergeBfFiles(const std::vector<uint8_t>& original,
                                                 const std::vector<std::vector<uint8_t>>& mods, size_t& changes,
                                                 std::string* why = nullptr);

}  // namespace mm::msg
