# Changelog

All notable changes to Compendium. Versions 0.0.x are test versions: 0.1.0 will be the first one that works
without problems on a Switch.

## [0.0.6]

This version came out in three builds under the same number, each replacing the one before. The second added everything
about your language's text, mods put together, the two menu designs and the fixes from testing real mods; the third has
the New Design made again from the ground up. If the app doesn't open on a red main menu with big words (and you didn't
pick the Classic Design in Settings > Menu design), you have an earlier build: download 0.0.6 again.

**Mods made for another language, version or tool now work, and the music can come from MEGA.** Most of the mods that
didn't show in the game weren't broken: they were made for the game in English, for Aemulus' merging on a PC, or for
an emulator. The app now adapts them while it builds `PATCH1.CPK`, and says in each mod's details what it did.

**English mods keep your language, and mods that change the same text work together.** With the game in Spanish,
French, Italian or German, a mod made for the English game brought all of its text in English, even the lines it
never touched, and when two mods changed the same text file only the top one counted. Both are fixed while the app
builds `PATCH1.CPK`, and each mod's details say what was done.

### Added
- **Mods in any of the game's languages.** Persona 5 Royal reads a file from its language's folder (`ES/`, `FR/`,
  `IT/`, `DE/`) before `BASE/`, and most mods only bring `EN/`. A mod's English files are also put in the folder of
  the language the game runs in, so they work there too (what the mod didn't change shows in your language: below). This is why the mod that
  brings back Persona 5's opening didn't show with the game in Spanish: its movie was only in `EN/MOVIE/`. The
  language is the console's (the game follows it), or chosen in **Settings → Game language**; **Use mods made for
  other languages** turns the copies off for those who'd rather keep their language's text.
- **Aemulus' table patches** (`tblpatches/*.tbp`, `*.tblpatch`): kept when a mod is installed and applied onto the
  game's own tables (`SKILL.TBL`, `UNIT.TBL`, `NAME.TBL`…), or onto the table another mod brings, when the app builds
  your mods, as Aemulus does on a PC. Several mods can change the same table. Ported from Aemulus' rules: sections
  that grow, names that move the ones after them, new names after `RESERVE`.
- **Aemulus' binary patches** (`binarypatches/*.bp`): bytes written into a game file at an offset.
- **Files that go inside the game's containers.** A mod's `EN/INIT/DATMSG/datItemHelp.bmd` goes into the game's
  `EN/INIT/DATMSG.PAK` (also `.BIN`, `.PAC`, `.ARC`, and containers inside containers), as Aemulus and the PC
  version's FEmulator do. When two or more mods bring the same container whole, the files each one changed are put
  together, so all of them work instead of only the top one. A container made for another language only brings the
  files it changed into yours, so the rest stays in your language.
- **PC mods: FEmulator PAK files** (`FEmulator/PAK/<container>/<file>`) are converted: they go into the game's
  container when the app builds your mods. The container is found in the game's file list by its name.
- **Emulator patches for the game's program** (`.pchtxt`, for Yuzu and Ryujinx) are turned into `.ips` files for
  Atmosphère, and the game version they're for is shown. Program patches made for another version than yours are
  pointed out (Atmosphère only applies them to the version they were made for).
- **The game's own files a mod needs are read and kept.** While the app runs from the game (hold **R** while starting
  Persona 5 Royal), it reads the tables and containers mods change in parts, and keeps them for later (and its 16
  battle tables, for mods you install afterwards). Mods that need one the app doesn't have yet wait, say so in their
  details and in Settings, and are finished the next time the app opens from the game. Read again after a game update.
- **Each mod's details say what the last build did with it:** copies for your language, patches applied, files put
  in containers, and anything that's waiting or couldn't be done.
- **Songs from MEGA for the background music.** Connect a folder link of yours (**Settings → MEGA folder**: type it,
  or send it from your phone with the Add mods page's QR code), pick one of its folders for each section (Compendium
  NX for all of them, Persona 5 Royal, and the Persona games the app will support later), and its songs download to
  the SD card and play with the section's own. The app only reads the folder: no sign-in, no password, nothing
  uploaded, changed, moved or deleted. Every song is checked with MEGA's own integrity check before it's kept. The
  link is kept encrypted with a key tied to the console and never written to the log; **Disconnect** deletes it (and,
  if you choose, the songs); the folders you picked are kept for a new link. The way it reads MEGA follows Steven
  ND's Need for Speed: Most Wanted port.
- Persona 3 Reload (Switch 2) joins the games planned for later.
- **Your language wherever an English mod didn't change anything.** The copies of a mod's English files made for the
  game's language take from the game's own file in your language every piece the mod left as the English
  game has it, and keep the mod's own changes as it made them:
  - dialogs and choices in message scripts (`.bmd`) and in the text inside flow scripts (`.bf`), with their speakers'
    names, in the mod's order so its scripts still find every line;
  - names of skills, items, Personas and enemies in `NAME.TBL` (Aemulus' NAME table patches then go on top);
  - records of the game's tables (`.ftd`, `.ctd`, `.ttd`), such as chat titles;
  - textures of sprite sheets (`.spd`), each with the sprites on it;
  - inside containers too: the text a mod changes in `EN/INIT/DATMSG.PAK`, whole or as loose files.
  Text written for French, Italian, German or Spanish that ends up in the English game is rewritten for its font
  (which has no accents: "¿Qué?" becomes "Que?").
- **Several mods' changes to one text file or sprite sheet, put together**, as Aemulus merges BMD files: dialog by
  dialog for `.bmd`, texture by texture and sprite by sprite for `.spd`, onto the game's own, in the game's language
  folder and `BASE/`, and inside containers. Only where two mods change the same dialog or texture does the higher
  one win. My mods shows these as shared files, not as one mod replacing the other.
- **Loose textures and sprites for a sprite sheet**: Aemulus' `<name>[<id>].dds` and `<id>.spdspr` in a folder named
  after the sheet, and the PC version's SPD emulator's `tex_<id>.dds`, `tex_<id>~<ids>.dds`, `spr_<ids>.dds` and
  `spr_<id>.spdspr`, are put into the game's `.spd` when the app builds your mods.
- **PC mods: FEmulator SPD** (`FEmulator/SPD/<sheet>.spd/…`) is converted: its textures and sprites go into the game's
  sprite sheet.
- **Flow scripts (`.bf`) several mods change are put together** when at most one of them changed the script's code
  (the rest only its text), as Aemulus does: that code is kept, with every mod's changes to the text. Two mods that
  changed the code itself still need Atlus' script compiler, and the higher one is used, as before.
- **Text a mod puts in `PATCH1/`** (which every language reads) is used for English and put in your language too, like
  its other files; a file a mod already wrote in your language is used as it is, wherever it put it.
- **Two menu designs to choose from**: Settings > Menu design changes between **New Design** (below; the one the app
  starts with) and **Classic Design** (the menu as it was before the redesign) at once, whenever you want. Both have the same
  pages and features, and the choice is kept for each game. More games and designs can be added to the list.
- **New Design: a new menu, laid out anew**: the app opens on a main menu with its pages as big tilted words over a red
  and black stage, with the date, what each page is for, and how many mods are on, installed and waiting; B goes back to
  it. Lists are on the right and lean along the stage's edge; the selected row is a torn white slip that jumps out; a
  mod's details are in black on a white sheet on the left. Page names are cut-out letters that drop in, pages are icons
  with counts, Settings' sections are in a column to jump to, buttons are on slips of their own, installs and questions
  come on a black card, and red, white and black shapes sweep across when the page changes. Also: mod names no longer
  scroll out of view, facts on slips, notes on dark cards, how to search and your last searches in Search, and one
  "Songs from MEGA" row for the games coming later.
- **Classic Design** is the menu from before, drawn as it was: the city at night, the tabs, the red phone.

### Fixed (tested with 29 real mods from GameBanana)
- `.tbp` table patches saved as UTF-16 by Windows editors (EXP Multiplier [Switch]), or with comments or trailing
  commas, were refused as "not valid JSON".
- Empty placeholder files that PC mods bring for Reloaded-II (Restored Outfit Dialogue) would have replaced the game's
  own scripts with nothing: they're left out, and the mod says so.
- Files in a PC mod's `P5REssentials/CPK/EN.CPK/` folder went to `BASE/` when the app hadn't read the game's files yet;
  they go to `EN/`.
- A PC mod whose files all go inside the game's own files said "No Persona 5 Royal files were found" before the app had
  read them; it now says to open the app from the game first.
- Entries compressed with a method of newer CRI tools (found in a p5rcbt CPK) could be taken for their contents when
  adapted; they're used as they are, and other mods' changes to the same files aren't lost silently.
- One note per mod for files that wait for the game's own, couldn't be adapted or put together, or went into containers,
  instead of one per file.
- The question before installing said a mod "changes files" another installed mod changes even when those files are
  put together: it now counts only the files one mod's copy covers, and says how many more are put together (and
  doesn't ask at all when every shared file is put together, just says so).
- With a MEGA folder connected but no folder picked yet, picking one said "Nothing found in the MEGA folder yet": the
  app now looks at the folder when it opens, and again when you pick.
- A mod's notes counted a file it brings unchanged as "1 dialog" (or name, or entry) of the game's own: they count its
  dialogs, names or entries.

### Changed
- Archives built by earlier versions are built again once (the new rules above).
- Install notes say exactly which parts of an Aemulus package or PC mod were left out, and why.
- **A font made for the English game is only used in another language if the game's own fonts for both are the
  same.** Persona 5 Royal writes English with one charset and French, Italian, German and Spanish with another, which
  keeps á, é, ñ… where the English font has other characters: an English font in the Spanish game would show the
  wrong letters. Until the app has read the game's fonts, it isn't used there, and the mod says so.
- Looking up the game's own files is checked once per build, so mods with thousands of text files build quickly.
- Notes about files waiting for the game's own are counted, not listed one by one.

### Known limits
- Still left out, with a note: Aemulus' `.flow` and `.msg` (scripts and text compiled on a PC) and sprite patches
  (`spdpatches`); Reloaded-II's FEmulator BF, BMD and AWB (audio for the PC version is encrypted differently);
  PC code mods (`.dll`). Program patches for another game version can't be moved to yours (the code they change
  moved with the update).
- Mods with table patches installed with 0.0.5 or earlier didn't keep them: their details say so; install them again.
- What a mod itself wrote or drew stays in its language: lines, names and pictures it changed, and words in its
  textures (`.dds`).
- Pictures in PC mods can be larger than the Switch version's (the Colorful Pack's PC sprite sheets are four times the
  size of its Switch Edition's): they work, but use more memory. If a mod has a Switch version, prefer it.
- Aemulus' `.flow` scripts (and the `.msg` text they bring in) still can't be compiled on the console: that needs
  Atlus Script Tools' whole FlowScript compiler and decompiler (about 28,000 lines of C#) and the game's function
  library. None of the 82 Persona 5 Royal mods for Switch on GameBanana uses them. The same goes for Reloaded-II's
  FEmulator BF and BMD.
- Aemulus' sprite patches (`spdpatches/*.spdp`) are applied on a PC by a separate, closed program whose rules aren't
  published; Aemulus' merging of loose sounds into `.acb`/`.awb` rewrites CRI's sound tables with PC tools. Whole
  sprite sheets and sound files are used as they are.

## [0.0.5]

**A new look, background music, game versions, and updates from the app.** The interface is new, made from scratch
with Persona 5's style in mind rather than Patchwork's. Your own songs play in the background. Mods written for
different versions of the game are recognized, and the app can update itself.

### Added
- **The new interface.** Each page's name slides in on a red slash over a city at night, next to today's date and
  the part of the day, like the game's calendar. The pages are tabs along the top (**ZL / ZR**, or tap them). Lists
  are slanted black cards that turn red when selected, and the buttons at the bottom are drawn in the same style.
  Everything is drawn by the app: no art from the game is used. The type is Barlow Condensed (SIL Open Font
  License), included with the app.
- **Installing is a chat on a red phone.** The mod, with its picture, offers its files and options; your answers
  are the choices; download and build progress show in its bubble; the result comes in one message per paragraph.
  The app's questions use the same phone, and its notices slide in at the top right like a phone's notifications.
- **Background music: your own songs.** MP3, OGG, FLAC or WAV files in `switch/Compendium/music/p5r` play while the
  app is open: while you browse, install, uninstall and manage mods. They play in a new random order every time you
  enter the Persona 5 Royal section (opening the app, or turning the music back on), never starting with the song
  the last visit started with, and around again in a new order once they've all played. Songs fade into each other
  (3 seconds), and the music fades in and out instead of cutting. When a song starts, its title and artist (from
  its tags, or its file name) slide in at the bottom left with a turning record. Settings → Music turns it on or
  off, sets the volume (**◀ ▶**), skips a song and reads the folder again. The songs are read ahead on a thread of
  their own, above the app's other work, so installs don't make them stutter. **No music comes with the app** (it
  belongs to its owners): the release has the empty folder with a note on what goes there. Decoding by miniaudio
  and stb_vorbis (public domain).
- **Updating the app from Settings** (Update Compendium). It finds the newest release on GitHub, shows what's new,
  downloads it, checks the app inside against the SHA-256 the release lists, replaces itself and starts again. It
  can also say when a new version is out when the app opens (on by default; can be turned off).
- **Game versions written the way players write them.** "1.01", "1.02", "v1.02", "for 1.0.2", "works on 1.02",
  ranges like "1.01 - 1.02": all are read as game versions (only the ones the game has had: 1.0.0, 1.0.1, 1.0.2), so
  the file or option made for your version is picked, and a mismatch is pointed out.
- **The game's own files are kept per version.** The version they were read from is saved with them. After a game
  update, the old ones are left out of `PATCH1.CPK` (instead of mixing two versions' files) until they're read again,
  and Settings says so.
- Settings warns when p5rcbt mode is on but the game isn't version 1.0.2.
- The log says, after each build, which files of each mod went into the archive.

### Changed
- **`PATCH1.CPK` is laid out like CriWare's own tool makes it** (`cpkmakec`, which Aemulus runs and which mods like
  Persona 5's opening are packed with): the files first, then the table of contents and an ETOC, the header's
  columns in cpkmakec's order with the ones it leaves empty left empty. Compared table by table with an archive
  cpkmakec built. Archives built by earlier versions are built again once when 0.0.5 opens.
- The sidebar (Patchwork's layout) is gone: pages are tabs, and **B** no longer leaves a page.

### Known issues
- Persona 5's opening mod was reported not to show in the game with 0.0.4. The new layout is one possible cause
  that's fixed; if it still doesn't show, `log.txt` and the game version will tell what's left.

## [0.0.4]

**More mods end up where the game looks for them.** After 0.0.3, the file lists of every Persona 5 Royal (Switch)
mod on GameBanana (82 mods, 126 files) went through the app's rules, to find the ones that would go to the wrong
place, like the opening mod did. These are fixed.

### Fixed
- **Folders named after the PC version's CPKs** (`BASE.CPK/`, `EN.CPK/`), which some Aemulus packages have, ended
  up inside `BASE/` (`BASE/BASE.CPK/MODEL/…`), where the game never looks. They're the game's `BASE/` and `EN/`
  folders ("Persona 25th Anniversary Decals").
- **English voices in `SOUND_E/`** went to `BASE/SOUND_E/…`. `SOUND_E` is one of the game's own folders ("Gay
  Joker").
- **Files in the game's `BUSTUP/`, `CUTIN/`, `BUTTON/`, `SCHEDULER/`… folders without their CPK folder** weren't
  recognized and were left out ("Yoshizawa Hair Down"). `SOUND/` and `MOVIE/` without a CPK folder now go where the
  game has them (`BASE/SOUND/…`), not at the top of the archive.
- Mods installed with an earlier version whose files went to `BASE/BASE.CPK/` or `BASE/SOUND_E/` are fixed by
  themselves the first time 0.0.4 opens. Mods whose files were left out need to be installed again.

### Added
- **Exefs patches** that come as a `<build id>.ips` file without their folders ("Max Handheld Resolution") are
  installed in `atmosphere/exefs_patches/`.
- **Files that come without any folder** (`BGM.ACB` on its own) go where the game has a file with the same name, if
  it has it in one place only. This uses the game's own file list (the one-time L + R step).
- **Save files** (`DATA01/DATA.DAT`…) are recognized: instead of being installed as a mod, the app says to copy them
  with a save manager such as JKSV.
- **Emulator patches** (`.pchtxt`): the app says they only work on emulators, instead of "no game files".
- A note when an Aemulus package needs a PC script (`Prebuild.bat`) to prepare its files.

### Changed
- Hidden folders (`.git/`, a `.derp/` folder of PC tools) and source files for pictures and models (`.psd`…) are left
  out of the archive.
- When some files can't be placed, the warning says the app can place more once it has read the game's own files.

## [0.0.3]

**Mods made to be packed on a PC work.** Some mods come as a `PATCH1` folder plus CriWare's `cpkmakec` tool, for
building a `PATCH1.CPK` on a PC; the one that brings back Persona 5's opening is one of them. In 0.0.2 they
installed but never showed in the game.

### Fixed
- **Files of a `PATCH1` folder that holds `EN/`, `BASE/`… go where the game looks for them.** The app kept the
  `PATCH1` folder in their paths (`PATCH1/EN/MOVIE/MOV000.USM` instead of `EN/MOVIE/MOV000.USM`), so the game never
  found them. Mods installed with 0.0.2 are fixed by themselves the first time 0.0.3 opens.
- **A mod's file is no longer hidden by the game's own copy in `PATCH1/`.** The game looks a file up in `PATCH1/`
  first, then in the language's folder, then in `BASE/`. When a mod brings a file in `EN/` or `BASE/` (Persona 5's
  opening is `EN/MOVIE/MOV000.USM`) and the game's update has it in `PATCH1/` (Royal's opening), the game's copy is
  left out of the archive, as it is when such a mod is packed on a PC. With p5rcbt, the mod's file is also put in
  `PATCH1/`. A mod higher in the list that brings its own `PATCH1/` copy still wins.

### Changed
- CriWare's packing tool that some mods ship (`cpkmakec.exe`, its DLLs and `.bat`) is recognized and skipped,
  instead of being reported as unknown files.

## [0.0.2]

**Mods install on the Switch.** In 0.0.1 the app opened and browsed GameBanana on a Switch, but every install, of a
simple mod or a big one, stopped with "filesystem error: cannot make canonical path: Invalid argument". 0.0.2 fixes
that. And the release is now a zip with the `switch` folder ready to copy onto the SD card.

### Fixed
- **Installing a mod no longer fails on the Switch.** After unpacking a mod, the app worked out each file's path
  inside the archive with a function that asks the file system for the full, "canonical" path, which the Switch's
  SD card driver doesn't support. It works the paths out from their text now, and a check in the automated build
  keeps those functions out of the code. Mods that were downloaded by 0.0.1 install without downloading again.

### Changed
- **The release is a zip** (`Compendium-0.0.2.zip`) holding `switch/Compendium/` with the app, a short guide in
  English and Spanish (`README.txt`), the licenses and the `inbox` folder: copy the `switch` folder to the root of
  the SD card.
- **New icon**, in the same style as the README's art.
- The warning before installing a mod that changes the same files as several of yours reads "A and B also change"
  instead of "A, B also change".

## [0.0.1]

**The first test version.** It opened and browsed GameBanana's mods on a Switch, but installing mods failed (fixed
in 0.0.2).

### Added
- Persona 5 Royal: browse and search GameBanana's Switch and PC mods, download and install them on the console.
- Builds the game's `PATCH1.CPK` on the Switch from the mods that are on (keeping the game's own PATCH1 files once
  they've been read), or a CPK in `p5r/bind/` for the p5rcbt plugin.
- Installs Aemulus packages, ready-made CPKs, Atmosphère and SimpleModManager folders, p5rcbt folders and loose game
  files, and adapts Reloaded-II mods made for the PC version.
- Load order, conflict warnings, turning mods on and off without deleting them.
- Add mods from the SD card inbox, SimpleModManager's mods folder, a `PATCH1.CPK` copied by hand, GitHub releases, a
  GameBanana mod number, or a link sent from a phone.
- Installs and configures p5rcbt (60 FPS, PC settings menu).
- Writes a log file (`switch/Compendium/log.txt`) with what was installed and built, and any errors.
