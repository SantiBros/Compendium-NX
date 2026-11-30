# Changelog

All notable changes to Compendium. Versions 0.0.x are test versions: 0.1.0 will be the first one that works
without problems on a Switch.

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
