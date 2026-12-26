# How Compendium works

[← Back to the README](../README.md)

Compendium is a Switch homebrew app (libnx, with a [Borealis](https://github.com/xfangfang/borealis) interface) built
on [Patchwork](https://github.com/TheRomeoAlfa/patchwork-nx)'s GameBanana client, downloader and archive handling.
What's new is the Persona side: recognizing what a Persona mod archive holds, keeping a library of mods with a load
order, and writing the CRI CPK archive the game reads, on the console.

## Why a CPK

Persona 5 Royal on Switch keeps its files inside CRI CPK archives in its romfs: `CPK/ALL_USEU.CPK`, `CPK/EN.CPK`,
and from the update `CPK/PATCH1.CPK`, which the game reads with the highest priority. Atmosphère's LayeredFS swaps
whole files of a game's romfs, so a mod can't just put `BASE/BATTLE/GUI/BTL_UI.PAK` on the SD card: the game never
looks for it there. It has to be inside a CPK the game opens, and the usual one is
`atmosphere/contents/01005CA01580E000/romfs/CPK/PATCH1.CPK`.

That leaves two problems the app solves:

- **Building the CPK.** On a PC, Aemulus or CriPakTools pack the mod's files into one. Compendium has its own CPK
  writer, so it happens on the Switch.
- **Several mods.** There's only one `PATCH1.CPK`, so mods that each ship their own would replace each other, and a
  `PATCH1.CPK` made only of mods drops the game's own PATCH1 files. The app builds one archive from every mod that's
  on, in the load order, plus the game's own PATCH1 files.

The other route is [p5rcbt](https://github.com/Raytwo/p5rcbt), a Skyline plugin that makes the game also read CPKs
and folders from `sd:/p5r/bind/`. There the app builds `p5r/bind/Compendium.cpk` and leaves PATCH1.CPK alone. p5rcbt
patches the game's code, so it only works with version 1.0.2.

## Pipeline

```
 GameBanana · GitHub · a link · inbox/ · SimpleModManager
        │  download (libcurl, Mbed TLS)
        ▼
 archive ──unpack (libarchive: zip, 7z, rar; archives inside archives too)──▶ work folder
        │
        ▼  detectPersonaLayout()                       source/core/persona_layout.cpp
 options (variants), each with: CPK files · CPKs · SD card files · patches · notes
        │  the player picks options; mergeVariants()   source/core/installer.cpp
        ▼
 Library::add()  copy into library/p5r/<id>/            source/core/library.cpp
        │
        ▼  Library::apply()
 every enabled mod, lowest priority first
        │  adapt::plan() / adapt::run(): language copies (in the game's language where the
        │  mod didn't change them), table and binary patches, text and sprite sheets several
        │  mods change put together, files put into the game's containers   source/core/adapt.cpp
        ▼  (the game's own files they need: original/p5r/files/)
 cpk::build()                                           source/core/cpk.cpp
        ▼
 atmosphere/contents/01005CA01580E000/romfs/CPK/PATCH1.CPK   (or p5r/bind/Compendium.cpk)
```

## The CPK reader and writer

`source/core/cpk.cpp` reads and writes CRI's format. It was written for the app from the format's public
descriptions (ShrineFox's documentation and PyCriCodecs), and checked by reading back what it writes.

A CPK starts with a `"CPK "` chunk holding the `CpkHeader` table, then a `"TOC "` chunk holding `CpkTocInfo`, one row
per file, then the files' data. The chunks have little-endian headers; the tables inside them are `@UTF` tables,
big-endian, with a column list (name, type, and whether the value is stored once for the whole table or per row),
the rows, a string pool and a data pool. Some files are compressed with CRILAYLA, a backwards LZ scheme with a
256-byte uncompressed prefix.

**Reading** gets the header's `TocOffset`, `ContentOffset`, `Align`, `CpkMode` and `Tvers` (the tool that built it),
then each TOC row's `DirName`, `FileName`, `FileSize` (stored), `ExtractSize` and `FileOffset` (relative to the
TOC or to the content, whichever comes first in the file). Entries whose stored and extracted sizes differ are CRILAYLA and are decompressed when extracted. Damaged
tables are refused with a message rather than read past their end.

**Writing** makes what CRI's `cpkmakec -mode=FILENAME` makes, which is what Aemulus runs for P5R on Switch and what
mods packed on a PC (like Persona 5's opening) come with. Since 0.0.5 the layout is the same as cpkmakec's, compared
table by table with an archive cpkmakec built: the same header columns, in the same order, with the same ones left
without a value, the files first, then the TOC and the ETOC:

```
0x000   "CPK " chunk: CpkHeader (CpkMode 1, Align 0x800, Sorted 1, Version 7, Revision 14), "(c)CRI" at its end
0x800   the files, each starting at a multiple of 0x800 (FileOffset counts from here)
...     "TOC " chunk: CpkTocInfo, one row per file, sorted by path
...     "ETOC" chunk: CpkEtocInfo, each file's date and folder, plus one last row
```

Files come either from disk (a mod's loose files, stored uncompressed) or from another CPK (the game's PATCH1.CPK, a
mod's own CPK), copied byte for byte, compressed or not, with their sizes. When several sources have the same path
(compared case-insensitively), the last one wins: the app passes the game's files first and the mods from the
lowest priority to the highest. The data is streamed, so only the tables are in memory, whatever the archive's
size. The size is worked out before writing (`predictSize`) to check the free space first, and the archive is
written to `PATCH1.CPK.tmp` and renamed into place, so a failed build never leaves half a CPK where the game reads.

## Recognizing mods

Mod authors pack their work in many shapes. `detectPersonaLayout()` walks the unpacked archive and decides, for each
folder that looks like a mod, what goes where:

| It finds | It reads it as |
|---|---|
| `Package.xml` or `Mod.xml` | An **Aemulus package**: the files under it are at their CPK paths (`BASE/…`, `EN/…`, `PATCH1/…`). Each package in an archive is an option the player can pick. |
| A `.cpk` | A **ready-made CPK**: its entries are used as they are (and merged with other mods). |
| `atmosphere/contents/01005CA01580E000/…` | An **Atmosphère / SimpleModManager folder**: `romfs/CPK/*.CPK` and `romfs/CPK/PATCH1/…` go into the CPK; cheats, `exefs` patches and Skyline plugins are copied to the SD card. |
| A `<build id>.ips` file on its own | An **exefs patch**: copied to `atmosphere/exefs_patches/<its folder>/`; the game version of known build ids is noted. |
| A `.pchtxt` (an emulator's patch, often `<mod>/exefs/FPS.pchtxt`) | **Turned into an `.ips`** for Atmosphère (`exefs.cpp`, below) and copied to `atmosphere/exefs_patches/<mod>/<build id>.ips`. |
| `tblpatches/*.tbp`, `*.tblpatch` and `binarypatches/*.bp` in an Aemulus package | **Patches**, kept under `library/p5r/<id>/patches/` and applied when the archive is built (below). |
| `ModConfig.json` with `P5REssentials/CPK/<name>.CPK/…` | A **Reloaded-II PC mod**: the files under the CPK folders are used. `FEmulator/PAK/[folders/]<container>/<file>` is converted: the container is looked up in the game's file list by its name (and the folders before it) and the file is filed as `<container without its extension>/<file>`, which the build puts inside it (below). `.dll` code and FEmulator's BF, BMD, SPD and AWB folders are left out with a note saying which and why. |
| `p5r/bind/…` | A **p5rcbt folder**: packed into the CPK. |
| The CPK folders (`BASE`, `EN`, `FR`…, `PATCH1`, `SOUND_E`), `romfs/CPK/PATCH1/`, `PATCH1.CPK_unpacked` | **Loose files**: packed at those paths. A folder named after one of the PC version's CPKs (`BASE.CPK`, `EN.CPK`) is the CPK folder of the same name. |
| The game's folders without their CPK folder (`BATTLE`, `BUSTUP`, `MODEL`, `SOUND`…) | **Loose files**: put where the game has them (see below). |
| A `PATCH1` folder holding `BASE/`, `EN/`… (or `PATCH1/`), often with `cpkmakec.exe` and a `.bat` | **A PATCH1.CPK to pack**: the paths start below that folder (`PATCH1/EN/MOVIE/MOV000.USM` is `EN/MOVIE/MOV000.USM`); the PC tool is skipped. |

Paths without their CPK folder (`BATTLE/…`) are looked up in the game's file list, read during the one-time step:
if the game has that path, the mod's file goes to the same place (`PATCH1/` first, then `EN/`, `SOUND_E/`,
`BASE/`…); without the list it's placed under `BASE/` and the player is told. A file outside any known folder
(`BGM.ACB` on its own) goes where the game has a file with that name, if the game has it in one folder only;
otherwise it's left out with a warning.

Save data (`DATA01/DATA.DAT`…, `SYSTEM/SYSTEM.DAT`) isn't installed: the app says to copy it with a save manager.
Hidden folders (`.git/`) and source files for pictures and models (`.psd`…) are left out.

Parts that need a PC tool (Aemulus' `.flow` and `.msg`, compiled by Atlus' script compiler, and sprite patches) are
left out with a note naming them, so the rest of the mod still installs. An archive with no game files at all (a mod
for another game, a tool) is refused with what was found.

On GameBanana, each mod usually has several files. `source/core/compat.cpp` reads the file names and descriptions
for game versions ("1.0.2", "v1.0.0", "all versions"), languages and add-on wording, to mark the file that fits the
installed game (read from the system with `nsGetApplicationControlData`) and pick sensible defaults.

## The library

`mm::Library` keeps every installed mod under `switch/Compendium/library/p5r/<id>/`, whether it's on or off:

```
library/p5r/<id>/files/<CPK path>   the mod's loose files
library/p5r/<id>/cpk/<name>.cpk     CPKs it came with
library/p5r/<id>/sd/<SD path>       files that go straight to the SD card
library/p5r/<id>/patches/<path>     Aemulus' table and binary patches (tblpatches/…, binarypatches/…)
```

`state.json` holds each mod's record (name, author, source, GameBanana ids, the options installed, notes, on or off,
priority) and what was last built. Mods from GameBanana have the id `gb<mod>-<file>`, so installing the same file
again updates the mod in place, keeping its spot in the list.

`Library::apply()` makes the SD card match the list after every change:

1. **SD card files** (cheats, exefs, plugins) are copied for mods that are on and removed for mods that are off.
   A file that was already there and isn't the app's is moved to `backup/` first and put back when no mod needs
   that path any more.
2. **The CPK** is built from the game's own PATCH1 files (when they were read) and every mod that's on, after the
   adapting below. A hash of what went in (each file's mod, path and size, the patches, the game's language and the
   game's own files the adapting used) is stored with it, so nothing is rebuilt when nothing changed. With no mod on,
   the built CPK is deleted and whatever was there before is put back.

**Where the game looks.** Inside its CPKs, the game looks a file up in `PATCH1/` first, then in the language's
folder (`EN/`…), then in `BASE/`: `PATCH1/MOVIE/MOV000.USM` (Royal's opening, from the update) hides
`EN/MOVIE/MOV000.USM`. So when the mod that wins a path brings it in `EN/` or `BASE/` and nothing as high brings it
in `PATCH1/`, the `PATCH1/` copies below it (the game's, or lower mods') are left out of the archive, which is what
happens when such a mod is packed on its own on a PC. In p5rcbt mode, where the game's `PATCH1.CPK` stays, the
mod's file is also put in `PATCH1/`. When these rules change, a number stored with the build makes the app build
again once when it opens.

Conflicts are worked out from the same lists: every CPK path or SD path that more than one enabled mod brings, with
the mods in priority order. The interface shows them in My mods and before installing.

A `PATCH1.CPK` that's on the SD card but wasn't built by the app (mods copied by hand, another tool) is never
overwritten: it's moved to `backup/`, or the player imports it as a mod at the bottom of the list.

## Adapting mods while building

`adapt.cpp` runs between collecting the files of the mods that are on and writing the archive. It never changes a
file a mod brings: what it makes goes to `build/p5r/` (deleted once the archive is built), and what it did for each
mod is written in that mod's record (`buildNotes`, shown in its details). `adapt::plan()` works out the jobs cheaply
(the patch files and the first bytes of some files are read); the library makes sure it has the game's own files
the jobs need (below); `adapt::run()` does them. A job whose originals are missing waits: the mod's files go into
the archive as they are, as before, and the mod says so.

1. **The game's language.** The game reads `<language>/<path>` before `BASE/<path>`, and its language is the
   console's (Spanish for Spain and Latin America, French for France and Canada, German, Italian; English for the
   rest). For every mod that brings a file in `EN/` (or another language's folder) but not in the game's, a copy at
   the game's language's path is added, pointing at the same file. `Settings → Game language` can choose another
   language, and `Use mods made for other languages` turns the copies off.
2. **The game's language inside those copies** (`textloc.cpp`). A copy whose game file exists in both languages is
   compared with the game's file in the mod's language, piece by piece, and every piece the mod left as it was is
   taken from the game's file in the player's language (or `BASE/<path>`, if the game has none there):
   - `.bmd` message scripts and the message script inside `.bf` flow scripts (`atlusmsg.cpp`), dialog by dialog.
     Dialogs are paired by name (the k-th dialog of a name with the k-th), so duplicate names work; the mod's order
     stays, so the script's code still shows every dialog by its number. Speaker names are translated by pairing the
     same dialogs' speakers in both languages (the most common pairing wins). A `.bf` keeps the mod's code: only its
     message section is swapped and the sections after it move.
   - `NAME.TBL`, name by name (only when its names are laid out one after another, as the game's are).
   - `.ftd`, `.ctd`, `.ttd` tables, record by record (records are fixed-size; only when the three files have the same
     entries and record sizes).
   - `.spd` sprite sheets (`spd.cpp`), texture by texture: a texture the mod changed, or changed a sprite on, comes
     from the mod with every sprite on it; the rest, and their sprites, are the game's. Only when the game's sheets in
     both languages have the same textures and sprites, each sprite on the same texture.
   - Fonts (`.fnt`) can't be mixed: P5R's English text is written with Persona 5's charset and the other languages
     with an "EFIGS" one that keeps á, é, ñ… where the English font has other characters, so a font made for English
     is only copied if the game's two fonts are byte for byte the same (and not until the app has read them).
   Before that, a file that has more dialogs (or names) the same as the game's in the player's language than in its
   own folder's is taken as already written for the player's language and used as it is. Text, names, tables and
   sprites a mod put in `PATCH1/` (read before any language folder) are taken as the English game's when the game has
   them per language, moved to `EN/` (where the English game reads them all the same) and copied for the player's
   language like the rest; not when the game's own update has the file in `PATCH1/`.
   What stays the mod's and was written in an EFIGS language is rewritten for the English game's charset
   (`transcode`: the characters it lacks become plain letters, "¿Qué?" → "Que?"; the table comes from Atlus Script
   Tools' `P5.tsv` and `P5R_EFIGS.tsv`, `tools/charsets.py`). English text needs nothing: every character English uses
   sits in the same place in both. A file that can't be read is used as it is and noted.
3. **Aemulus' table patches** (`tbl::` in `tblpatch.cpp`, ported from Aemulus' `TblPatch.cs`). The tables are
   `BASE/BATTLE/TABLE/<NAME>.TBL` and `<language>/BATTLE/TABLE/NAME.TBL`: sections of a big-endian size and that many
   bytes, padded to 16. A `.tblpatch` is a 3-letter table code (`SKL`, `UNT`, `NME`…), a big-endian 64-bit offset into
   the file and the bytes (for `NAME`, a section byte, a 16-bit index and the name). A `.tbp` is JSON:
   `{"Version":1,"Patches":[{"tbl","section","offset","data"} or {"tbl":"NAME","section","index","name"}]}`, a name's
   `[0A 0B]` being raw bytes. Patches go onto the highest table a mod brings, or the game's own, lowest mod first and,
   in each mod, `.tblpatch` files before `.tbp` (Aemulus' order). A section patch past the end makes the section
   longer; a changed name moves the names after it; a name past the end is added after `RESERVE` names. Patches that
   don't fit are skipped and noted.
4. **Aemulus' binary patches** (`binarypatches/*.bp`, JSON `{"file","offset","data"}`): the bytes are written at
   the offset (zeros up to it if the file is shorter), onto the highest copy a mod brings or the game's own.
5. **Files several mods bring, put together** (Aemulus' `BmdMerger`). In the game's language folder and `BASE/`,
   two or more mods' copies of the same `.bmd` are merged onto the game's own: lowest mod first, each dialog that
   differs from the game's replaces it or is added, so a dialog only one mod changed keeps that change and the
   higher mod wins where both changed it (Aemulus compares each mod with the merged result; comparing with the game's
   own does the same without its corner cases). `.spd` sheets the same way, texture by texture and sprite by sprite.
   `.bf` flow scripts too (Aemulus' `BfMerger` decompiles and recompiles them; without the compiler on the console the
   app merges what it can at the binary level): a script's code is everything but its message section, compared with
   the game's after taking that section out. When at most one mod changed the code (mods with the same changed code
   count as one), that code is kept and the mods' message sections are merged as `.bmd` files; the code shows messages
   by number, so the code-changing mod may only have added dialogs at the end (merged last, so its new ones keep their
   numbers) and the others none, or nothing is merged. Two different changes to the code need the compiler: the
   highest mod's copy is used, and noted.
   Copies still in another language (their localizing waits for the game's files) aren't merged: the highest wins. A
   mod's copy that can't be read (a CPK entry compressed with a method of newer CRI tools) is left as it is: on top, it
   stays over the others'; below, the others' are used.
6. **Loose textures and sprites for a sprite sheet** (`spd::patch`). A file next to the game's `<folder>/X.SPD`, in
   `<folder>/X/` or `<folder>/X.SPD/`: Aemulus' `<description>[<texture id>].dds` replaces that texture's data and
   `<sprite id>.spdspr` that sprite's 160-byte entry; the PC SPD emulator's `tex_<id>.dds` replaces a texture (its
   width and height taken from the DDS header; `tex_<id>~<ids>.dds` adds it as a new texture for all of its sprites
   but those), `spr_<ids>.dds` adds a new texture for those sprites (`spr_3_5-7`: 3, 5, 6, 7), each with its
   `spr_<id>.spdspr` if there is one (a new sprite needs it). A sheet whose textures keep their sizes is written back
   in its own layout; otherwise it's laid out anew as PersonaSpriteTools builds them (header, texture entries, sprite
   entries, the textures one after another).
7. **Containers** (`pak.cpp`). Atlus' PAK format, as TGE's AtlusFileSystemLibrary reads it: version 1 (252-byte names,
   data aligned to 64, 256 zero bytes at the end), versions 2 and 3 (a count, then 32- or 24-byte names and sizes,
   either byte order; Persona 5's are big-endian). With the game's file list read, a mod's file the game doesn't have
   is looked for inside a container: the deepest of its folders that the game has as `<folder>.PAK`, `.BIN`, `.PAC`
   or `.ARC` (or a folder that already has the container's name, as FEmulator's). The member's name is the rest of
   the path, matched without case and with Persona 5's event PAKs' `../../../` prefixes; a path through a container
   inside the container goes into that one. The job starts from the game's own container and applies, lowest mod
   first, each mod's whole copy of it (only the members that differ from the game's, so two mods' containers add up)
   and then its loose members. A whole container copied for another language is compared with the game's container
   of its own language, so only what the mod changed goes over yours, and those changed members are put in your
   language as in step 2. A loose member copied for the game's language is put in your language the same way. When
   two mods change the same `.bmd` or `.spd` inside the container, they're merged as in step 5. A job is only made
   when there's something to merge: one mod's container alone goes in as it is.

The copies come first, then putting them in the game's language (so table patches go onto a `NAME.TBL` that's
already in your language), tables and binary patches next (so a patched table that lives inside a container would go
into it), then merges and loose sprites, then containers.

## The game's own files

To keep the game's PATCH1 files, the app needs the game's `PATCH1.CPK`, which is inside the game's romfs. Homebrew
can open a game's romfs when it runs as that game: holding **R** while starting P5R opens the Homebrew Menu in the
game's place, and holding **L** too keeps Atmosphère from layering mods over it. The app then sees it's running with
P5R's program ID, mounts the romfs (`romfsMountFromCurrentProcess`), copies `CPK/PATCH1.CPK` to
`original/p5r/PATCH1.CPK`, and saves the list of every file in the game's CPKs to `original/p5r/files.txt` for the
path lookup above.

The adapting above needs single files of the game too (a table, a container). While the app runs as the game, the
library reads them on demand (`platform::readGameCpkFile`: the game's CPKs other than `PATCH1.CPK` stay open with
their file tables in memory; CRILAYLA-compressed entries are decompressed) and keeps them in `original/p5r/files/`,
so they're there afterwards when the app opens from the Album or another game. A file the game's own `PATCH1.CPK`
has in `PATCH1/` is taken from there (it's what the game reads). A file inside a container is taken from the kept
container. When the app opens from the game, it also keeps the 16 battle tables Aemulus' patches change. Everything
in `original/p5r/files/` is dropped when the game's version changes (`version.txt`), and read again. A build can look
up thousands of them (one big text mod brings nearly 3,000 files, each needed in two languages), so what's known is
checked once per build: the game's `PATCH1.CPK` file table is read once, files found nowhere aren't looked for again
until something changes (the game's file list, running as the game, the update), and the last container read for
files inside it stays read.

## Program patches

Atmosphère applies `.ips` files in `atmosphere/exefs_patches/<name>/`, named after the build id of the program they
change, so a patch only works on the version it was made for. `exefs.cpp` turns emulators' `.pchtxt` (IPSwitch's
format: `@nsobid-<build id>`, `@flag offset_shift 0x100`, `@enabled`/`@disabled`, `@little-endian`, offset and hex
bytes or a quoted string, `@stop`) into IPS32 (`IPS32`, records of a 4-byte offset, a 2-byte size and the bytes,
`EEOF`), with the offset shift added (the NSO header). Known build ids (1.0.0 `708BCACA873EA32B`, 1.0.2
`D4B150B29A931CD3`, from players' cheat and patch files) let the app say which version a patch is for, and My mods
warns when it isn't the installed one. A patch can't be moved to another version: the code it changes moved.

## The Switch side

- **Memory.** Opened with R + a game, homebrew gets nearly all of a game's memory; from the Album, a small applet
  heap. The app checks which (`appletGetAppletType`), uses fewer download threads in the small one, and catches
  running out of memory with a message that explains what to do.
- **Background work.** Downloads run on their own threads, and file work (unpacking, copying, building the CPK) on
  one file thread, so the interface keeps drawing and shows progress. Closing the app waits for the file job that's
  running, so an archive is never left half written.
- **Phone link.** A small HTTP server (`source/app/link_server.cpp`) on the first free port from 8080 serves a page
  with a text box, behind a random path shown in the QR code. It only runs while that screen is open.
- **Mod loader crashes.** When Atmosphère can't load a game's mods for lack of memory, it writes a crash report for
  program `010041544D530000`. The app looks for new ones at start and explains the usual cause, background
  sysmodules, which Settings lists and can turn off (a known list says which ones are needed for some games).
- **Logging.** `switch/Compendium/log.txt` gets a line for every install, build and error, flushed at once so it
  survives a crash; at 512 KB it becomes `log.old.txt`.

## The interface

Borealis lays the views out and moves focus; the look is the app's own (`p5.hpp`, `p5_views.hpp`), drawn with NanoVG:

- `Root` draws the city (`resources/img/city.jpg`, made by `tools/art/make_ui_art.py`) behind everything.
- `Header` draws the page's name (sliding in when it changes), the date and part of the day, and the tabs; ZL / ZR
  and taps change the page. `HintBar` draws the buttons the focused view and its parents answer to, and runs one
  when it's tapped.
- `Card` is a list row (black, red when focused; grey text turns white on red). `Panel`, `Chip`, `Framed` and
  `Heading` are the panes, small tabs, framed pictures and section titles.
- `NowPlaying` slides the song that just started in at the bottom left, with a turning record.
- `Phone`, `Bubble` and `Reply` make the install chat: the mod's messages with its picture, your answers as focusable
  replies (with a tick box when there are options). `Dialog` puts a phone over a dimmed screen in its own activity
  (same use as `brls::Dialog`), and `Toasts` draws the notices (`p5::notify`).
- The type is Barlow Condensed (Black Italic, ExtraBold Italic, Bold; SIL OFL), loaded from romfs, with the
  Switch's own fonts as fallbacks for buttons, icons and other alphabets. Long text uses the Switch's font.

## Background music

The player's own songs, from `switch/Compendium/music/<game>` (`p5r`); none ship with the app.

- `music::findTracks()` lists the MP3, OGG, FLAC and WAV files (not `._` copies) and reads their title and artist
  from ID3v2.2–2.4 tags or Vorbis comments (OGG, FLAC), falling back to the file name ("Artist - Title"). Of several
  artists in one tag, the one written in Latin letters is shown.
- `music::Player` decodes with miniaudio (MP3, FLAC, WAV built in; OGG through stb_vorbis) to 48 kHz stereo float on
  a thread of its own, about two seconds ahead, into a ring buffer. The output pulls from `render()`, which never
  waits on the decoder. The last three seconds of a song are mixed with the next one's first (equal-power
  crossfade); songs whose length isn't known are joined end to start.
- Every `play()` makes a new shuffled order (Fisher–Yates with a seed from the console's random generator), not
  starting with the song the previous visit started with (`settings.json`, `musicLastFirst`). When every song has
  played, it's shuffled again, not starting with the one that just ended.
- Commands (start over, next, stop) fade the output to silence first, then the decoder drops what it had read ahead
  and runs the command. Volume and fades are applied at the output, per sample. `Now::serial` grows when the first
  frame of a new song is heard (not when it's decoded), which is when the "now playing" slip shows.
- Output: on the Switch, `audout` with four 2048-frame buffers on a thread above the app's own priority (0x2B, and
  the decoder too), so an install's work doesn't starve it; miniaudio is built without its device code there. On a
  desktop, miniaudio's default device (`MM_NO_SOUND=1`: a silent one).
- `app::music` (background_music.*) starts it all, enters a game's section (the app opening, the music turned back
  on, the folder read again) and keeps `songCount()` for Settings.

### Songs from MEGA

`mega.cpp` reads a MEGA folder link the way MEGA's own clients do (the protocol of MEGA's open-source SDK, as Steven
ND's Need for Speed: Most Wanted port uses it to play songs from a MEGA folder):

- The link `https://mega.nz/folder/<id>#<key>` (or the old `#F!<id>!<key>`) carries a 16-byte key in base64url,
  which never leaves the console.
- Listing: `POST https://g.api.mega.co.nz/cs?id=<n>&n=<id>` with `[{"a":"f","c":1,"ca":1,"r":1}]`. Each node's key
  (`"k"`: `<owner>:<key>`, several when the file was shared more than once) is AES-ECB with the folder key; the one
  that opens the attributes (`"a"`: AES-CBC with a zero IV, `MEGA{"n":"<name>"}`) is the node's. A file's key is
  32 bytes: AES key = `k[0..15] ^ k[16..31]`, nonce = `k[16..23]`, MAC = `k[24..31]`.
- Download: `[{"a":"g","g":1,"ssl":2,"n":<handle>}]` gives an https address (anything else is refused); the file is
  AES-128-CTR. Before it's kept, MEGA's integrity check is run on it: a CBC-MAC per chunk (128 KB, 256 KB, … up to
  1 MB, then 1 MB each, from an IV of the nonce twice), the chunks' MACs folded into one, compared with `k[24..31]`.
  A file that doesn't match is deleted. Errors (`-3` busy, tried again; `-9` gone; `-11` no access; `-16` taken down;
  `-17` over quota…) become messages; a link that stops working keeps the folders picked, for a new link.
- Only those two requests are ever made: nothing that changes the folder exists in the app.

The crypto is mbedtls' AES (software on the Switch). `tests/test_mega.cpp` checks it against a folder encrypted by
mega.py, an independent implementation (`tests/fixtures/mega/make_fixture.py`), including a file whose first key is
another share's, a damaged download and a wrong key. On a computer, `tools/mega_mock.py` serves a folder of real songs
the same way, for `MM_MEGA_API=http://127.0.0.1:8765/cs` (desktop builds only).

`app::megamusic` keeps the link in `mega.json`, sealed with AES-256-GCM (`secret.cpp`) under a key made from the
console's serial number (`setsysGetSerialNumber`) and a random value made once (`secret.bin`), so the file alone,
on another console or shared, doesn't open. The link is never logged or shown (the phone page's screen shows the
folder id, not the key). The folders picked are kept by their path (`"p5r": "Persona 5"`), so a new link to the
same folder keeps them. A worker thread lists the folder when the app opens and downloads, one at a time, the songs
of the folders picked that aren't on the SD card yet (`music/mega/<folder>/`), removing ones taken out of MEGA, and
checking first that the SD card has room. `music::enter()` plays a section's own folder and the songs of its MEGA
folder (or Compendium NX's). Sections are Compendium NX, every game in `kGames` and every one in `kPlannedGames`, so
adding a game adds its section.


## Game versions

P5R has had versions 1.0.0, 1.0.1 and 1.0.2 (`GameInfo::knownVersions`). Mod pages and file names write them as
"1.0.2", "1.02", "v1.02", "for 1.0.2" or ranges ("1.01 - 1.02"); `mentionedGameVersions()` reads all of these and
only accepts versions the game has had, so a mod's own "Version 2.06" isn't mistaken for one. The file picker and the
options of an archive (folders named after versions) pick the one for the installed version.

The game's own PATCH1.CPK is kept with the version it was read from (`original/p5r/version.txt`). When the installed
version differs (the game was updated), it's left out of the build and Settings asks to read it again: the new
update's files and the old ones aren't mixed.

## Updating the app

`selfupdate::check()` asks GitHub for the repository's releases and takes the newest one newer than the app that has
a `Compendium-<version>.zip`; the notes' "What's new" list and the `Compendium.nro` SHA-256 are read from its body.
`install()` downloads the zip, unpacks it, checks that the `.nro` inside is a Switch app (`NRO0`) and matches the
SHA-256, then puts it in place of the running one (keeping the old one as `.old` until the next start, and putting it
back if anything fails). The app then quits and asks hbloader to start the new `.nro` (`envSetNextLoad`).

## Test builds

The core (`source/core/`) has no Switch or interface code: `comptests` checks it on Linux on every push, and
`compcli` runs it from the command line on real mods. The desktop build runs the whole interface on a computer
against a folder standing in for the SD card, with a small script language for screenshots
([BUILDING.md](BUILDING.md#desktop-test-build)).

## Source layout

```
source/core/            no Switch or interface code
  cpk.*                 CPK reading, writing, CRILAYLA
  persona_layout.*      recognizing mod archives
  installer.*           unpacking an archive, merging the chosen options
  library.*             the mod library, load order, conflicts, building, backups, the game's own files kept
  adapt.*               adapting while building: language copies, patches, merges, containers
  textloc.*             a mod's file in the game's language; which files merge; whether a font fits
  atlusmsg.*            Atlus' message scripts (.bmd) and the ones inside flow scripts (.bf); charsets
  atlus_charsets.inc    where the English and EFIGS charsets differ (made by tools/charsets.py)
  spd.*                 Persona 5's sprite sheets (.spd): localize, merge, loose textures and sprites
  tblpatch.*, pak.*     Aemulus' table patches (and NAME.TBL), Atlus' PAK containers
  exefs.*               emulator patches (.pchtxt) to IPS32, program build ids
  mega.*, secret.*      MEGA folder links (read-only), sealing the link kept on the SD card
  games.*               the supported (and planned) games
  gamefiles.*           the game's file list (path lookup)
  compat.*              game versions ("1.0.2", "1.02"…), languages and add-ons in file names
  selfupdate.*, sha256.*  updating the app from its GitHub releases
  music.*               background music: the songs' list and tags, shuffling, the player
  p5rcbt.*              p5rcbt's settings file and release
  smm.*                 SimpleModManager's mods folder
  sysmodules.*          background add-ons in atmosphere/contents
  gamebanana.*          GameBanana's API (from Patchwork)
  http_curl.*, archive.*, md5.*, util.*   downloads, archives, files (from Patchwork)
  log.*                 the log file
source/app/             the Borealis interface
  p5.*, p5_views.*      the look: colors, type, shapes, the header, the phone, dialogs, notices
  main_activity.*       the window: header with the pages as tabs, the page, the button bar
  browse_page.*         Browse and Search
  install_flow.*        choosing a file and options, installing
  add_mods_page.*       Add mods (inbox, SimpleModManager, links, mod numbers)
  my_mods_page.*        My mods
  settings_page.*       Settings
  link_server.*         the phone link
  app_state.*           settings, the library, background work
  platform.*            the Switch-specific parts (and their desktop stand-ins)
  background_music.*, audio_out.*   the music of a game's section, and the sound output
  mega_music.*          songs from a MEGA folder for each section
  debug_script.*        scripted runs of the desktop build
source/third_party/     nlohmann/json, Nayuki's QR Code generator, miniaudio and stb_vorbis
library/borealis/       the interface library (submodule)
tests/                  comptests
tools/compcli.cpp       the core from the command line
tools/mega_mock.py      a stand-in for MEGA's folder links, for desktop tests
tools/art/make_art.py   the README's art, the icon and the pictures for announcing a version
tools/art/make_ui_art.py  the city behind the interface (resources/img/city.jpg)
tools/make_release.sh   packs a release's zip (switch/Compendium/…)
tools/publish_release.sh  creates and updates the GitHub releases (run by CI)
tools/package/          README.txt for the release zip
resources/              romfs: CA certificates, third-party notices, icon, the city, the fonts (Barlow Condensed)
```

## Menu designs

`source/core/designs.hpp` lists every game's menu designs (`kDesigns`); the first of a game is its default, and the
player's choice is kept per game in `settings.json` (`"designs": {"p5r": "classic"}`). A design is a `Look`: what it
draws its own way (a main menu, the red stage, the list on the right, the header's style, note cards…). Pages and views read `AppState::look()` and
never ask which design is in use, so both have the same features by construction.

- **Another design:** a `Look` and a line in `kDesigns`. For something no design draws yet, add a field to `Look`, off in
  the others, and draw it where it's read. Settings lists it by itself.
- **Another game:** its line in `kGames` and at least one design; the build fails if a game has none.
- What only the New Design draws is in `p5_stage.cpp` (the stage, the shapes that sweep across it, the white sheet, the
  torn slip, leaning lists, Settings' index, the black card) and `home_page.cpp` (the main menu); `p5_views.cpp` has the
  Classic Design's and calls those where a `Look` field says so. On something white, `drawInked` draws a view with its
  labels in dark colors without changing them.
- `setDesign` saves the choice and fires `designChanged`; the main screen makes the page shown again.
