<div align="center">

[![English](https://img.shields.io/badge/lang-English-dc1e2e?style=for-the-badge)](README.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-1c2233?style=for-the-badge)](README.es.md)

<img src="docs/images/banner.jpg" alt="Compendium, a Persona mod manager for Nintendo Switch: unofficial homebrew that builds the game's CPK on the console" width="100%">

# Compendium: Persona mod manager for Nintendo Switch

**An unofficial homebrew app that installs and manages mods for the Persona games, right on the Switch.**<br>
Browse GameBanana, pick a mod, and Compendium builds the `.CPK` archive Persona 5 Royal reads, on the console
itself. No PC, no CriPakTools, no copying folders by hand.

[![Latest release](https://img.shields.io/github/v/release/SantiBros/Compendium-NX?include_prereleases&style=for-the-badge&label=download&color=dc1e2e&logo=github&logoColor=white)](../../releases)
[![Downloads](https://img.shields.io/github/downloads/SantiBros/Compendium-NX/total?style=for-the-badge&label=downloads&color=1c2233)](../../releases)
![Status: testing](https://img.shields.io/badge/status-testing-d29922?style=for-the-badge)
![Nintendo Switch homebrew](https://img.shields.io/badge/Nintendo%20Switch-homebrew-1c2233?style=for-the-badge)
![Persona 5 Royal](https://img.shields.io/badge/game-Persona%205%20Royal-1c2233?style=for-the-badge)
![Atmosphère](https://img.shields.io/badge/CFW-Atmosph%C3%A8re-1c2233?style=for-the-badge)
[![License: GPL v3](https://img.shields.io/badge/license-GPL%20v3-1c2233?style=for-the-badge)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20the%20project-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/S4I32A0WMU)

[Install](#how-to-install) · [Using it](#using-it) · [Which mods work](#which-mods-work) · [Status](#status) · [FAQ](#faq) · [Troubleshooting](docs/INSTALL.md#troubleshooting) · [Changelog](CHANGELOG.md) · [How it works](docs/TECHNICAL.md)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/S4I32A0WMU)

</div>

> [!IMPORTANT]
> **No game files are included, not in this repository and not in the releases.** You need your own copy of
> *Persona 5 Royal* for Nintendo Switch. Mods belong to their authors: Compendium downloads them from where
> they're published (GameBanana, GitHub) and doesn't host any. Please don't ask for game files in issues.
>
> Compendium runs on the **Switch** and installs mods into the **Switch version** of the game. It can adapt
> many mods made for the PC version ([which ones](#which-mods-work)), but it doesn't mod the PC game.

> [!NOTE]
> **Tested on a Switch.** Compendium browses GameBanana and installs mods on a Switch Lite. Testing there found two
> bugs, now fixed: installs failed in 0.0.1, and mods packed to be built with CriWare's tool on a PC, like the one
> that brings back Persona 5's opening, didn't show in 0.0.2. It's still a test version: back up your saves, use
> emuMMC, and [tell us](#help-wanted-testers) how your mods work in the game.

> [!TIP]
> **New in 0.0.6: English mods keep your language, and mods that change the same text work together.** With the
> game in Spanish, French, Italian or German, a mod made for the English game used to bring all of its text in
> English, even the lines it never touched. Now everything a mod didn't change is the game's own text in your
> language: dialogs (`.bmd`, and the text inside `.bf` scripts), names of skills, items and Personas (`NAME.TBL`),
> tables (`.ftd`, `.ctd`), and the parts of sprite sheets (`.spd`) it left alone. Only what the mod itself wrote
> stays in English. Two mods that change the same text file or sprite sheet are put together dialog by dialog and
> texture by texture, as Aemulus does on a PC, so both work instead of only the top one; loose textures and sprites
> for a sprite sheet (Aemulus' and the PC version's SPD emulator's) go into the game's. And a font made for English
> is no longer used where it would show the wrong letters (á, é, ñ…). Scripts (`.bf`) several mods change work
> together too when only one changed the code. There's a new menu, red and black with big tilted words, and this version was
> tested with 29 real mods from GameBanana, Switch and PC, which found and fixed several problems
> ([changelog](CHANGELOG.md)). **Settings → Menu design** picks between it (New Design) and the one from before
> (Classic Design). If your 0.0.6 doesn't open on that main menu, it's an earlier build: download it again.
>
> **Also in 0.0.6: mods made for another language, version or tool work, and the music can come from MEGA.** A mod's English
> files are also used with the game in other languages (this is why Persona 5's opening didn't show with the game in
> Spanish), Aemulus' table and binary patches are applied, files that belong inside the game's `.PAK` containers go
> into them, PC mods' FEmulator PAK files are converted, and emulator patches (`.pchtxt`) become `.ips` files. And
> the background music can come from a folder of yours on MEGA ([how](docs/MEGA.md)).
>
> **0.0.5: a new look, background music, game versions, and updates from the app.** The interface is new,
> made from scratch with Persona 5's style in mind: each page's name slides in over a city at night next to today's
> date, like the game's calendar, and installing a mod is a chat on a red phone. Your own songs play in the
> background while you browse, install and manage mods, in a new random order every time you open the app (put them
> in `switch/Compendium/music/p5r`; no music comes with the app). Mods written for game version "1.01" or "1.02"
> are recognized, and the right part of a mod is picked for your version. Compendium can update itself from
> Settings, no PC needed. And the `PATCH1.CPK` it builds is now laid out exactly like the one CriWare's own tool
> makes.
>
> **0.0.4: more mods end up where the game looks for them.** Every Persona 5 Royal mod for Switch on
> GameBanana went through the app's rules, and the ones that would go to the wrong place are fixed: folders named
> after the PC version's CPKs (`BASE.CPK`), English voices in `SOUND_E`, and the game's `BUSTUP` and `CUTIN` folders.
> Exefs patches (`.ips`) install in Atmosphère's folder, files that come without any folder go where the game has
> one with the same name, and save files and emulator-only mods get a clear message instead of being installed.
>
> **0.0.3: mods made to be packed on a PC work**, like the one that brings back Persona 5's opening (a `PATCH1`
> folder with CriWare's `cpkmakec`), and the game's own copy of a file no longer hides the mod's.
>
> **0.0.2: mods install on the Switch.** The error that stopped every install in 0.0.1 is fixed, and mods
> 0.0.1 already downloaded install without downloading again. The release is now a zip with the `switch` folder
> ready to copy onto the SD card, with a short guide in English and Spanish. And a new icon.
>
> **0.0.1, the first version:** GameBanana's Persona 5 Royal mods (Switch and PC) on the console, the game's
> `PATCH1.CPK` built on the Switch, Aemulus packages and other mod formats, load order and conflicts, p5rcbt.
>
> All the details are in the [changelog](CHANGELOG.md).

## Screenshots

<p align="center"><sub>Shown with sample listings in place of GameBanana's: on the console, every mod shows its own
pictures and description.</sub></p>

<table>
  <tr>
    <td colspan="2"><img src="docs/images/screenshots/home.jpg" alt="The main menu: Browse, Search, Add mods, My mods and Settings as big tilted words on red, and on black the date, what the selected page is for and how many mods are on"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>New in 0.0.6: the main menu of the New Design</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/browse.jpg" alt="The Browse page: GameBanana's Persona 5 Royal mods, with the selected mod's picture and details"></td>
    <td width="50%"><img src="docs/images/screenshots/choose-file.jpg" alt="Installing a mod: a chat on a black card where the mod offers its files"></td>
  </tr>
  <tr>
    <td align="center"><sub>Browse GameBanana's Persona 5 Royal mods, with pictures and details</sub></td>
    <td align="center"><sub>Installing is a chat: the mod offers its files, you pick one</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/pc-mods.jpg" alt="The PC mods tab of the Browse page"></td>
    <td><img src="docs/images/screenshots/installed.jpg" alt="The chat after an install: the mod says it's installed and turned on"></td>
  </tr>
  <tr>
    <td align="center"><sub>Mods made for the PC version, adapted for the Switch when you install them</sub></td>
    <td align="center"><sub>Done: what was installed, and where the game's mods were packed</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/conflict.jpg" alt="A dialog before installing: the mod changes files that two installed mods also change"></td>
    <td><img src="docs/images/screenshots/my-mods.jpg" alt="My mods: the load order with conflict warnings and on/off switches"></td>
  </tr>
  <tr>
    <td align="center"><sub>Before installing, it tells you which of your mods change the same files (and which are put together)</sub></td>
    <td align="center"><sub>My mods: load order, conflicts, and on/off without deleting anything</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/add-mods.jpg" alt="Add mods: archives on the SD card, SimpleModManager's mods, a mod number, a link from your phone"></td>
    <td><img src="docs/images/screenshots/options.jpg" alt="Choosing which versions of a mod to install"></td>
  </tr>
  <tr>
    <td align="center"><sub>Add mods from the SD card, SimpleModManager, a mod number or your phone</sub></td>
    <td align="center"><sub>Mods that come in several versions: pick the ones you want</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/phone-link.jpg" alt="A QR code to send a download link from a phone"></td>
    <td><img src="docs/images/screenshots/settings.jpg" alt="Settings: the background music section, with the song that just started on a slip at the bottom left"></td>
  </tr>
  <tr>
    <td align="center"><sub>Found a mod on your phone? Scan the code and send the link to the Switch</sub></td>
    <td align="center"><sub>Your own songs in the background, in a new order every time; Settings has the rest</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/adapted.jpg" alt="My mods: a mod's details saying its files were also used with the game in Spanish and put inside the game's DATMSG.PAK"></td>
    <td><img src="docs/images/screenshots/mega.jpg" alt="Settings: picking which folder of a MEGA folder plays in Persona 5 Royal's section"></td>
  </tr>
  <tr>
    <td align="center"><sub>0.0.6: each mod says what was adapted (your language, patches, containers)</sub></td>
    <td align="center"><sub>0.0.6: songs from a folder of yours on MEGA, picked for each section</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/your-language.jpg" alt="My mods: an English mod's details saying its dialogs, names and sprites are the game's own in Spanish where it didn't change them, and that it shares files with another mod that are put together"></td>
    <td><img src="docs/images/screenshots/merged.jpg" alt="My mods: two mods that change the same text file, put together instead of one replacing the other"></td>
  </tr>
  <tr>
    <td align="center"><sub>New in 0.0.6: what an English mod didn't change stays in your language</sub></td>
    <td align="center"><sub>New in 0.0.6: two mods that change the same text work together</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/search.jpg" alt="The Search page: how to search, and the last searches to make again"></td>
    <td><img src="docs/images/screenshots/notes.jpg" alt="My mods: a mod's notes on dark cards, with its place in the load order, kind and files on slips"></td>
  </tr>
  <tr>
    <td align="center"><sub>New in 0.0.6: Search shows how to search, and your last searches</sub></td>
    <td align="center"><sub>New in 0.0.6: each mod's notes are easier to read</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/designs.jpg" alt="Settings asking which design the menu should have: New Design, Classic Design"></td>
    <td><img src="docs/images/screenshots/classic.jpg" alt="Browse in the Classic Design"></td>
  </tr>
  <tr>
    <td align="center"><sub>New in 0.0.6: pick the menu's design in Settings, whenever you want</sub></td>
    <td align="center"><sub>The Classic Design: the menu as it was before the redesign</sub></td>
  </tr>
</table>

## Features

- **Builds the CPK on the console.** Persona 5 Royal reads its files from `.CPK` archives, so its mods have to
  be packed into one. Compendium does that on the Switch: your mods go into the game's `PATCH1.CPK`, together
  with the game's own PATCH1 files, every time you add, remove or turn one off.
- **GameBanana built in.** Browse and search Persona 5 Royal's mods with their pictures, descriptions and
  files, and install one with **A**. The file that fits your game version is highlighted.
- **PC mods adapted.** Mods made for the PC version with Reloaded-II (P5R Essentials) are turned into Switch
  mods when you install them: their game files go into the CPK, their FEmulator PAK files go inside the game's
  containers, and their FEmulator SPD textures and sprites into the game's sprite sheets.
- **Mods in your language.** Most mods only bring English files, which the game doesn't read in another language.
  Compendium also puts them where the game looks in yours (Spanish, French, Italian or German; the console's, or
  chosen in Settings), so they work there too, and everything they didn't change (dialogs, names, tables, sprites)
  is the game's own in your language: only what a mod wrote shows in English.
- **What Aemulus merges on a PC, merged on the Switch:** table patches (`.tbp`, `.tblpatch`) and binary patches
  (`.bp`) are applied to the game's own tables and files, files that go inside the game's `.PAK`/`.BIN` containers
  are put in them, and when two mods change the same text (`.bmd`), script (`.bf`, when only one of them changed its
  code), sprite sheet (`.spd`) or container, their changes are put together so both work.
- **Emulator patches work on a Switch.** A mod's `.pchtxt` (for Yuzu, Ryujinx) becomes an `.ips` for Atmosphère, and
  program patches made for another game version are pointed out.
- **Many mod formats:** Aemulus packages (the usual format for Switch mods), ready-made `PATCH1.CPK` files,
  Atmosphère and SimpleModManager folders, p5rcbt folders and loose game files ([details](#which-mods-work)).
- **Several mods at once, with a load order.** When two mods change the same file, the one higher in My mods
  wins (unless their changes can be put together), and the app tells you which files clash, and which are put
  together, before you install.
- **On and off without deleting.** A copy of every mod is kept, so turning one off just builds the CPK again
  without it. Hold **L** while starting the game to play once without any mods.
- **Mods from anywhere:** GameBanana, a mod's number, GitHub projects (their latest release), a link sent
  from your phone with a QR code, or archives you copy to `switch/Compendium/inbox`.
- **Brings in what you already have:** mods kept for **SimpleModManager** (`sd:/mods/…`) and a `PATCH1.CPK`
  you copied by hand.
- **p5rcbt support.** Install the p5rcbt Skyline plugin from Settings and change its options (60 FPS, the PC
  version's settings menu).
- **Careful with your SD card.** Files already where the app writes are set aside and put back when your mods
  are off, and the app explains Atmosphère's mod-loading crash (Program ID 010041544D530000) if it happens.
- **Knows the game's versions.** Mods written for "1.01", "1.02" or "v1.0.2" are recognized, the part of a mod
  made for your version is picked, and the game's own files read before an update aren't mixed with the new ones.
- **Updates itself.** Settings → Update Compendium downloads the new version from GitHub, checks it, and starts it.
- **A look of its own**, inspired by Persona 5: a main menu of big tilted words over red and black, cut-out letters,
  lists that lean, the selected row as a torn slip that jumps out, today's date like the game's calendar, and shapes
  that sweep across when you change pages. Installs and questions are a chat. Search remembers your last searches.
- **Two menu designs.** **Settings → Menu design** changes between New Design and Classic Design (the menu as it was
  before: a city at night, tabs and a red phone) at once, with the same pages and features in both. The app remembers it for each game.
- **Background music: your songs.** Put MP3, OGG, FLAC or WAV files in `switch/Compendium/music/p5r` and they play
  while you use the app, in a new random order every time you open it, one fading into the next. Change the volume,
  skip a song or turn it off in Settings. No music comes with the app.
- **Songs from MEGA.** Connect a MEGA folder link and pick one of its folders for each section (Compendium NX, Persona
  5 Royal, and the Persona games to come): its songs download to the SD card and play too. Read-only, no sign-in or
  password, the link kept encrypted on the console ([details](docs/MEGA.md)).
- **A log for bug reports** (`switch/Compendium/log.txt`): what was installed and built, where each mod's files
  went, and any errors.

## What you need

| | What |
|---|---|
| **Console** | A Nintendo Switch, Switch OLED or Switch Lite running [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere) with the Homebrew Menu. Use emuMMC and keep a backup of your SD card and saves. |
| **Game** | Your own *Persona 5 Royal* for Switch (title ID `01005CA01580E000`). Any version works with the default mode; the p5rcbt plugin needs version **1.0.2**. |
| **Internet** | Wi-Fi, to browse and download mods. Without it, copy mod archives to `switch/Compendium/inbox`. |
| **SD card** | Room for your mods twice: the app keeps a copy of each, and builds the CPK from them. |
| **PC** | Not needed. |

## How to install

> [!TIP]
> **New to Switch homebrew?** First set up your console with custom firmware (Atmosphère) and the Homebrew
> Menu: the community guide [switch.hacks.guide](https://switch.hacks.guide/) explains it step by step.
> Unsure what emuMMC, LayeredFS or a CPK are? See the [glossary](docs/INSTALL.md#glossary).

<img src="docs/images/install-steps.png" alt="Install in 4 steps: download the zip, copy its switch folder to the SD card, open Compendium with R + any game, press A on a mod and start Persona 5 Royal" width="100%">

1. **Download.** On the [Releases](../../releases) page, under **Assets**, download **`Compendium-<version>.zip`**
   (not "Source code", which is only for developers).
2. **Copy to the SD card.** Unzip it and copy its **`switch`** folder to the root of your SD card. It joins the
   `switch` folder already there, and the app ends up in `switch/Compendium/`. On a Mac, copy just the
   `Compendium` folder into your SD card's `switch` folder instead (Finder replaces folders rather than joining
   them).
3. **Open.** Hold **R** while you start any game to open the Homebrew Menu, then choose **Compendium**.
4. **Pick mods.** On **Browse**, press **A** on a mod, then **A** on its file. Press **+** to close the app and
   start Persona 5 Royal: your mods are in.

> [!WARNING]
> Open the Homebrew Menu with **R + a game** (title takeover) when you can. From the Album, homebrew gets much
> less memory: Compendium works there, but large mods can run out of it.

### One-time step: the game's own files (recommended)

`PATCH1.CPK` comes with the game's update and holds a few of its files. So the app can keep them when it builds
the one for your mods, let it read them once (and again after a game update):

1. Press **+** to close the app.
2. Hold **L and R** and start Persona 5 Royal. Keep holding until the Homebrew Menu opens.
   (R opens the Homebrew Menu in place of the game; L turns mods off for that launch.)
3. Open Compendium. It reads the files by itself and tells you when it's done.

It also reads the game's file list, which it uses to place the files of mods that leave out their CPK folder and to
find the containers mods' files go into, and keeps the game's own files that mods change in parts: tables (Aemulus'
table patches), containers (files that go inside a `.PAK`), and the text, names and sprite sheets an English mod
brings, in English and in your language, to keep your language wherever the mod didn't change them. Mods that need
one it doesn't have yet say so in their details, and are finished the next time you open the app this way.

<details>
<summary><b>What the SD card looks like</b></summary>

```
sd:/
├── switch/Compendium/
│   ├── Compendium.nro       the app
│   ├── README.txt           a short guide, in English and Spanish
│   ├── LICENSES.txt         Compendium's license and the open-source components it uses
│   ├── library/             a copy of every installed mod
│   ├── inbox/               put archives here to install them from Add mods
│   ├── music/p5r/           your songs for the background music (none come with the app)
│   ├── music/mega/          songs downloaded from your MEGA folder, if you connect one
│   ├── original/            the game's own PATCH1.CPK, file list, and the tables, containers and text mods need
│   ├── mega.json            your MEGA folder link (encrypted) and the folders picked; secret.bin: its key's salt
│   ├── backup/              your own files the app set aside (put back when mods are off)
│   ├── settings.json        the app's settings
│   ├── state.json           what's installed and built
│   └── log.txt              what the app did and any errors: attach it to bug reports
├── atmosphere/contents/01005CA01580E000/
│   └── romfs/CPK/PATCH1.CPK the CPK built from your mods (default mode)
└── p5r/bind/Compendium.cpk  the CPK built from your mods (p5rcbt mode)
```

</details>

The [full install guide](docs/INSTALL.md) covers updating, backups, getting mods without Wi-Fi and
[troubleshooting](docs/INSTALL.md#troubleshooting).

### Updating

From 0.0.5 on: **Settings → Update Compendium**. The app downloads the new version from GitHub, checks it against
the release, replaces itself and starts again (it also tells you when a new one is out). Or copy the new zip's
`switch` folder over the old one, as before. Your mods, load order and settings are kept either way.

## Using it

In the main menu, **up / down** and **A** open a page, and **B** goes back to it (the Classic Design has no main menu).
**ZL / ZR** move between the pages, shown at the top (you can also tap them).

| Page | What it does | Buttons |
|---|---|---|
| **Browse** | GameBanana's Persona 5 Royal mods | **L / R** Switch mods or PC mods · **Y** sort · **X** search · **A** install |
| **Search** | Search by name or author, or type a mod's number (the end of its GameBanana link) | **X** search · **A** open |
| **Add mods** | Archives in `switch/Compendium/inbox`, SimpleModManager's mods, a `PATCH1.CPK` copied by hand, a link from your phone, a mod number | **A** install · **X** delete the file |
| **My mods** | Your load order: the mod at the top wins | **A** on/off · **L / R** move up/down · **X** remove |
| **Settings** | Updates, music (and MEGA), how mods reach the game, the game's language, the game's own files, p5rcbt, background add-ons, storage | **A** change · **◀ ▶** volume |

**+** closes the app from any page, and **B** goes back.

## Which mods work

| What the mod comes as | What the app does |
|---|---|
| **Aemulus package** (a folder with `Package.xml`), the usual format for P5R Switch mods | Its files go into the CPK at the paths they have, as Aemulus does; its table and binary patches are applied (below) |
| **A ready-made `PATCH1.CPK`** or any mod `.cpk` | Its files are used as they are, merged with your other mods |
| **Atmosphère or SimpleModManager folders** (`atmosphere/contents/01005CA01580E000/…`) | The CPK inside is merged; cheats, exefs patches and plugins go to the SD card |
| **Loose game files** (`BASE/…`, `EN/…`, `PATCH1/…`, Aemulus' `romfs/CPK/PATCH1/…`, CriPakTools' `PATCH1.CPK_unpacked`) | Packed into the CPK |
| **p5rcbt folders** (`p5r/bind/…`) | Packed into the CPK |
| **PC mods for Reloaded-II** (`ModConfig.json`, `P5REssentials/CPK/…`, `FEmulator/PAK/…`, `FEmulator/SPD/…`) | Adapted: their game files are packed into the CPK, FEmulator PAK files go inside the game's containers, and FEmulator SPD textures and sprites into the game's sprite sheets. Most PC mods' files work on Switch too, but not all |
| **Emulator patches** (`.pchtxt`) and exefs patches (`<build id>.ips`) | Turned into / copied as `.ips` files for Atmosphère; they work only on the game version they were made for |

### Adapted while the CPK is built

Every time it builds your mods, Compendium adapts what needs it, without changing the mods' own files, and writes
in each mod's details (**My mods**) what it did:

- **The game's language.** The game reads a file from its language's folder (`ES/`, `FR/`, `IT/`, `DE/`) before
  `BASE/`, so a mod that only brings `EN/` didn't show with the game in another language. Its files are also put
  in your language's folder. Your language is the console's (the game follows it); change it in **Settings → Game
  language**, or turn the copies off with **Use mods made for other languages**.
- **Your language's text, wherever the mod didn't change it** (new in 0.0.6). In those copies, everything the mod
  left as the English game has it is taken from the game's own file in your language, piece by piece: dialogs and
  choices in `.bmd` files and in the text inside `.bf` scripts (speaker names too), names in `NAME.TBL`, records in
  `.ftd`/`.ctd`/`.ttd` tables, and textures in `.spd` sprite sheets (each with its sprites). The mod's own changes
  stay as it made them, in the order it put them, so its scripts still find every line. A text written for French,
  Italian, German or Spanish that ends up in the English game loses its accents, which the English font doesn't
  have. A font made for English is only used in your language if the game's own fonts for both are the same.
- **Files several mods bring, put together** (new in 0.0.6). Two or more mods that change the same `.bmd` are merged
  dialog by dialog onto the game's own, as Aemulus' BMD merging does, and the same `.spd` texture by texture and
  sprite by sprite; inside containers too. Only where two mods change the same dialog or texture does the higher one
  win.
- **Loose textures and sprites for a sprite sheet** (new in 0.0.6): Aemulus' `<name>[<id>].dds` and `<id>.spdspr` in a
  folder named after the `.spd`, and the PC SPD emulator's `tex_<id>.dds`, `spr_<ids>.dds` and `spr_<id>.spdspr`, are
  put into the game's sprite sheet.
- **Aemulus' table patches** (`tblpatches/*.tbp`, `*.tblpatch`): applied to the game's own tables (skills, Personas,
  items, names…), or to a table another mod brings. Several mods can change the same table.
- **Aemulus' binary patches** (`binarypatches/*.bp`): bytes written into a game file.
- **Files that go inside the game's containers** (`EN/INIT/DATMSG/datItemHelp.bmd` goes inside
  `EN/INIT/DATMSG.PAK`): put in them. When two or more mods bring the same container whole, the files each one
  changed are put together, so all of them work. A container made for English only brings the files it changed into
  your language's, so the rest stays in your language.

Patches, containers, your language's text and merged files need the game's own files, which the app reads in the
[one-time step](#one-time-step-the-games-own-files-recommended) (and keeps): until then those mods are used as
they are (in English), wait for the rest, and say so.

**What can't be adapted** (the app says so when you install, and the rest of the mod is still installed):

- **What a mod wrote isn't translated**: the lines, names and pictures it changed stay in its language (translating
  them would need a translator, not a mod manager). Words drawn in pictures (`.dds` textures) stay as the mod drew
  them.
- Aemulus' `.flow` scripts (and the `.msg` text they bring in): compiling them needs Atlus Script Tools' whole
  FlowScript compiler and decompiler (about 28,000 lines of C#) and the game's function library, a PC program. No
  Persona 5 Royal mod for Switch on GameBanana uses them. Reloaded-II's FEmulator BF and BMD (`.flow`, `.msg`) are
  left out for the same reason.
- Aemulus' sprite patches (`spdpatches/*.spdp`): Aemulus hands them to a separate, closed PC program (SPD Patcher)
  whose rules aren't published. Sprite sheets themselves, and loose textures and sprites, are handled (above).
- Aemulus' sound merging (loose `.adx`/`.hca` in a folder named after a `.acb`/`.awb`): it rewrites CRI's sound
  tables with PC tools; whole `.acb`/`.awb` files are used as they are. FEmulator AWB (the PC version's sounds) is
  encrypted differently from the Switch's.
- PC code mods (`.dll`), which can't run on the Switch.
- Program patches (`.ips`, `.pchtxt`) for another game version than yours: the code they change moved with the
  update, so Atmosphère only applies them to the version they were made for. My mods warns when that's the case.

### How mods reach the game

Choose in **Settings → Load mods with**:

- **PATCH1.CPK (no plugin)**, the default. The app builds `atmosphere/contents/01005CA01580E000/romfs/CPK/PATCH1.CPK`
  with your mods and the game's own PATCH1 files, and Atmosphère's LayeredFS loads it. Works with any game version.
- **p5rcbt (Skyline plugin).** The app builds `p5r/bind/Compendium.cpk`, which [p5rcbt](https://github.com/Raytwo/p5rcbt)
  adds to the game's files. The game's PATCH1.CPK stays untouched. p5rcbt only works with game version **1.0.2**;
  install it from Settings.

## Status

> [!NOTE]
> **Testing.** The app browses GameBanana and installs mods on a Switch; the next reports will say how mods work in
> the game. The app's core (the CPK builder, the mod formats, the
> load order) is checked by automated tests on every change. Back up your saves and use emuMMC.

| Part | State |
|---|---|
| Opening the app, browsing and searching GameBanana | ✅ Works on a Switch |
| Downloading and installing mods | ✅ Works on a Switch since 0.0.2 |
| Building PATCH1.CPK (default mode) | 🧪 Checked by tests; waiting for reports of mods showing in the game |
| Aemulus packages, CPKs, Atmosphère / SimpleModManager / p5rcbt folders, loose files | 🧪 Checked by tests; waiting for reports |
| PC mods (Reloaded-II) | 🧪 Game files adapted; ❌ `.dll` code mods can't run on the Switch |
| p5rcbt mode and its settings | 🧪 Game version 1.0.2 only |
| Mods made for English, with the game in Spanish, French, Italian or German | 🧪 Since 0.0.6: checked by tests and on a computer; waiting for reports |
| Your language's text, names, tables and sprites wherever an English mod didn't change them | 🧪 New in 0.0.6: checked by tests and on a computer with files laid out like the game's; waiting for reports |
| Text (`.bmd`) and sprite sheets (`.spd`) several mods change, put together; loose textures and sprites (Aemulus, FEmulator SPD) | 🧪 New in 0.0.6: checked by tests and on a computer; waiting for reports |
| Aemulus table and binary patches, files that go inside the game's `.PAK`/`.BIN`, containers several mods bring | 🧪 Since 0.0.6: checked by tests and on a computer; waiting for reports |
| PC mods' FEmulator PAK files, emulator patches (`.pchtxt`) | 🧪 Since 0.0.6 |
| Aemulus `.flow` and sprite patches (`.spdp`); FEmulator BF, BMD, AWB | ❌ Not possible on the console (above): the rest of those mods installs |
| Songs from MEGA | 🧪 New in 0.0.6: checked against MEGA's encryption by tests and on a computer; waiting for reports |
| The new interface | ✅ Since 0.0.5 |
| Game versions 1.0.0, 1.0.1, 1.0.2 (mods that name them, the game's own files per version) | ✅ Since 0.0.5 (p5rcbt: 1.0.2 only) |
| Updating the app from Settings | ✅ Since 0.0.5 (for versions after 0.0.5) |
| Background music (your own songs, shuffled on every visit) | 🧪 New in 0.0.5: checked on a computer, waiting for reports from a Switch |
| Persona 4 Golden, Persona 3 Portable, Persona 4 Arena Ultimax, Persona 3 Reload (Switch 2), Persona 5 Strikers, Persona 5 Tactica | 🔜 Planned for later versions |

**Known issues**
- **Persona 5's opening mod** didn't show with the game in Spanish (or any language but English) up to 0.0.5: its
  movie is only in `EN/MOVIE/`, and the game reads `ES/MOVIE/`. 0.0.6 puts it in your language's folder too. If it
  still doesn't show for you, please send `switch/Compendium/log.txt`, your game version and the console's language.
- 0.0.1 can't install mods on a Switch, 0.0.2 doesn't apply mods made to be packed with `cpkmakec`, and 0.0.3
  puts some packages' files in the wrong folder: use the newest version.
- Mods with table patches installed with 0.0.5 or earlier didn't keep them: their details say so; install them again.
- Text changes that need Atlus' script compiler (`.flow`, `.msg`) still don't show.
- An English mod's text in your language needs the game's own files: until the app has read them (the one-time
  step), those mods show their English text, as before.

See the [changelog](CHANGELOG.md) for what changed in each version.

## Help wanted: testers

Reports from real consoles help the most right now, in English or Spanish, with `log.txt` from
`switch/Compendium/`:

| What | How to help |
|---|---|
| 🎮 **Does a mod show up in the game?** | Install one small mod (a UI or texture mod is easiest to see), start Persona 5 Royal and check. Did it show? |
| 📦 **The game's own files** | Do the [one-time step](#one-time-step-the-games-own-files-recommended) (L + R while starting the game). Did the app say it read PATCH1.CPK? |
| 🖥️ **PC mods** | Install a mod from the **PC mods** tab. Does it work in the game? Which one was it? |
| 🧩 **Mod formats** | A mod the app couldn't read, or that installed but didn't work: send the link to its page. |
| 🔌 **p5rcbt** (game version 1.0.2) | Install p5rcbt from Settings and switch **Load mods with** to p5rcbt. Do your mods and the 60 FPS option work? |
| 📱 **Phone link** | Send a mod link from your phone with the QR code. Did it arrive? |
| 🌍 **Your language** | With the console in Spanish, French, Italian or German: does a text mod made for English show your language where it didn't change anything, and its own lines where it did? |
| 📊 **Table patches** | A mod with `tblpatches` (EXP multipliers, new skill or Persona names): does the change show? |
| ☁️ **MEGA** | Connect a MEGA folder for the music: did the songs download and play? |

Open an [issue](../../issues/new/choose): the form asks for everything needed.

## FAQ

<details>
<summary><b>Do I need a PC?</b></summary>

No. Compendium finds, downloads, unpacks and installs mods on the Switch, and builds the game's CPK there too.
A PC (or a phone) is only handy for finding mods on a bigger screen: send the link to the Switch with the QR
code on the **Add mods** page.
</details>

<details>
<summary><b>Does it come with Persona 5's music?</b></summary>

No. The music belongs to ATLUS, so it can't be shared with the app, the same as the game's files. Compendium plays
songs you put in `switch/Compendium/music/p5r` on the SD card (MP3, OGG, FLAC or WAV), or in a folder of yours on
MEGA ([how](docs/MEGA.md)), in a new random order every time you open it. Songs with tags show their title and artist
when they start; others show their file name.
</details>

<details>
<summary><b>Is it safe to connect my MEGA?</b></summary>

Compendium never asks for your MEGA email or password and never signs in: it uses a folder link, which only opens
that folder, read-only. It never uploads, changes or deletes anything there. The link is kept on the console,
encrypted with a key tied to it, never written to the log, and deleted when you disconnect. Anyone who has the link
can read the folder, so don't share it. [More on privacy](docs/MEGA.md#privacy-and-security).
</details>

<details>
<summary><b>A mod works in English but not with the game in Spanish (or French…). Why?</b></summary>

Persona 5 Royal reads a file from its language's folder first (`ES/…`), and most mods only bring the English one
(`EN/…`). Since 0.0.6, Compendium also puts the mod's files in your language's folder, so the mod works, and
everything the mod didn't change in them (dialogs, names, tables, sprites) is the game's own in your language.
Only what the mod itself wrote shows in English. The language is the console's; **Settings → Game language**
changes it.
</details>

<details>
<summary><b>Why does it have to build a CPK? Can't I just copy the mod's folder?</b></summary>

Persona 5 Royal keeps its files inside big `.CPK` archives. Atmosphère's LayeredFS can replace whole files in
a game, but not single files inside an archive, so Switch mods for P5R come as a `PATCH1.CPK` with their files
in it. There's only one `PATCH1.CPK`, though, so two mods that each bring their own would overwrite each other.

Compendium solves both: it takes the files from every mod that's on, in your load order, adds the game's own
PATCH1 files, and writes one `PATCH1.CPK` with all of them. On a PC, that's what Aemulus or CriPakTools do.
</details>

<details>
<summary><b>Can I use several mods at the same time?</b></summary>

Yes. Every mod that's on goes into the same CPK. If two of them change the same text (`.bmd`), sprite sheet
(`.spd`) or container, their changes are put together, so both work. Other files can only come from one mod: the
one higher in **My mods**. The app warns you before installing, and My mods marks the mods that clash. Move a mod
up with **L** to let it win.
</details>

<details>
<summary><b>Is this Aemulus or Reloaded-II for Switch?</b></summary>

Not exactly. It does on the Switch what Aemulus does for P5R Switch mods on a PC: puts the mods' files into a
CPK, in a load order, applies their table and binary patches, puts files into the game's containers, merges text
(`.bmd`) and sprite sheets (`.spd`) several mods change, and puts loose textures and sprites into the game's sprite
sheets. Aemulus' scripts (`.flow`) need Atlus' script compiler, which runs on a PC, so they aren't there (no Switch
mod on GameBanana uses them). Reloaded-II mods for the PC version are adapted: their game files, FEmulator PAK files
and FEmulator SPD textures are used; code mods (`.dll`) can't run on the Switch.
</details>

<details>
<summary><b>I already have mods installed by hand or with SimpleModManager. What happens to them?</b></summary>

Nothing is lost. On **Add mods**, the app lists SimpleModManager's mods (`sd:/mods/…`) and a `PATCH1.CPK` you
copied by hand, and can add them to the list, so they're merged with your other mods. Files already where the
app writes are moved to `switch/Compendium/backup/` and put back when your mods are off.
</details>

<details>
<summary><b>Which game version do I need?</b></summary>

Any, with the default mode (PATCH1.CPK). The p5rcbt plugin only works with version 1.0.2. Some mods are made
for a specific version: on the Browse page, the file that fits yours is marked **Matches your game**.
</details>

<details>
<summary><b>A mod doesn't show up, or the game crashes. What now?</b></summary>

See [troubleshooting](docs/INSTALL.md#troubleshooting). In short: check that the mod is on and above mods that
change the same files, turn off the mods you added last one at a time, and hold **L** while starting the game to
check it works without mods. If the game shows an Atmosphère error with Program ID `010041544D530000`, turn off
background add-ons in Settings. Then please [open an issue](../../issues/new/choose) with `log.txt`.
</details>

<details>
<summary><b>What about the other Persona games?</b></summary>

They're planned. The app is built around a list of games, and Persona 5 Royal is the first; Persona 4 Golden,
Persona 3 Portable and the others on Switch come later, each one once its mod format is supported and tested.
</details>

<details>
<summary><b>Can it get my console banned?</b></summary>

Mods change the game's files only on your SD card, but going online with custom firmware can get a console
banned from Nintendo's services. Mod on an emuMMC and keep Nintendo's servers blocked (for example with
Atmosphère's DNS redirection or 90DNS). That decision is yours.
</details>

<details>
<summary><b>Why "Compendium"?</b></summary>

In the Persona games, the Compendium is where your Personas are kept, ready to be summoned again. Here it keeps
your mods: every one you install stays in the library, ready to turn back on.
</details>

## How it works

1. **Finds and downloads mods** through GameBanana's API, GitHub's releases, or a link from your phone.
2. **Looks inside each archive** and recognizes what the mod is (an Aemulus package, a CPK, an Atmosphère
   folder, a PC mod…), and which of its versions fit your game.
3. **Keeps a copy** of the mod in its library, with the CPK paths of its files and its patches.
4. **Adapts** what needs it: copies for the game's language (with the game's own text, names and sprites wherever
   the mod didn't change them), table and binary patches applied to the game's own files, files put inside the
   game's containers, and the same text or sprite sheet from several mods put together.
5. **Builds one CPK** with the files of every mod that's on (the one higher in the list wins) and the game's own
   PATCH1 files, with a CPK reader and writer written for the app from CRI's format (file names, 2 KB alignment,
   CRILAYLA decompression).
6. **Atmosphère's LayeredFS** gives the game that CPK in place of its own `PATCH1.CPK` (or p5rcbt loads it).

More in [docs/TECHNICAL.md](docs/TECHNICAL.md): the CPK format, how mod formats are recognized, the adapting, the
library, MEGA folders and the source layout.

## Building from source

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with `switch-dev` and `switch-portlibs`, and
CMake. Then:

```sh
git clone --recursive https://github.com/SantiBros/Compendium-NX
cd Compendium-NX
cmake -S . -B build-switch -DPLATFORM_SWITCH=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-switch --target Compendium.nro
```

The result is `build-switch/Compendium.nro`. [docs/BUILDING.md](docs/BUILDING.md) has the details, the tests,
the PC test build and how a release is made.

## More from SantiBros

Other free homebrew projects for Nintendo Switch by the same author:

- 🏎️ **[NFS Most Wanted 2012 (Android)](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch)**: racing in Fairhaven, with Game Settings, achievements and save states
- 🕷️ **[Spider-Man 2 (Xbox, 2004)](https://github.com/SantiBros/SpiderMan2-2004-NX)**: swinging through New York, in Original or Remaster mode, with photo mode and achievements
- 🎸 **[Pepperland NX: The Beatles: Rock Band (Xbox 360)](https://github.com/SantiBros/Pepperland-NX)**: guitar and bass on a controller, my first port at 1.0

All of them on [my GitHub profile](https://github.com/SantiBros).

## Support

If you enjoy this project, you can support my work on Ko-fi. It helps me keep updating my projects and make new ones!

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/S4I32A0WMU)

## Credits

Compendium is made by [**SantiBros**](https://github.com/SantiBros), standing on the shoulders of others:

- **ATLUS** and **SEGA**, who made the Persona games. Please support the originals.
- **The modders** who share their work on GameBanana and elsewhere: Compendium only installs what they make.
- [**Patchwork**](https://github.com/TheRomeoAlfa/patchwork-nx) by TheRomeoAlfa: Compendium is based on it
  (GameBanana client, downloads, archives, interface).
- [**SimpleModManager**](https://github.com/nadrino/SimpleModManager) by nadrino: its mod folders can be brought
  in, and its way of managing LayeredFS mods.
- [**p5rcbt**](https://github.com/Raytwo/p5rcbt) by Raytwo: the optional plugin.
- [**ShrineFox**](https://docs.shrinefox.com), [**Aemulus**](https://github.com/TekkaGB/AemulusModManager) by
  TekkaGB and [**PyCriCodecs**](https://github.com/Youjose/PyCriCodecs): documentation of P5R's mod formats and
  CRI's CPK format. Aemulus' table patches, binary patches and container merging are ported from its rules.
- [**AtlusFileSystemLibrary**](https://github.com/tge-was-taken/AtlusFileSystemLibrary) and
  [**Amicitia**](https://github.com/tge-was-taken/Amicitia) by TGE: Atlus' PAK container formats.
- [**File Emulation Framework**](https://github.com/Sewer56/FileEmulationFramework) by Sewer56: how PC mods lay out
  their FEmulator files.
- [**Steven ND**](https://github.com/StevensND)'s [**Need for Speed: Most Wanted port**](https://github.com/StevensND/nfsmw-nx):
  how to play songs from a MEGA folder on a Switch, which Compendium's MEGA music follows.
- [**mega.py**](https://github.com/odwyersoftware/mega.py): MEGA's encryption, used to test Compendium's.
- [**IPSwitch**](https://github.com/3096/ipswitch) by 3096: the `.pchtxt` patch format.
- [**CriFsV2Lib**](https://github.com/Sewer56/CriFsV2Lib) and
  [**CRI FileSystem V2 Hook**](https://github.com/Sewer56/CriFs.V2.Hook.ReloadedII) by Sewer56, and
  [**Sonic Audio Tools**](https://github.com/blueskythlikesclouds/SonicAudioTools) by blueskythlikesclouds: how CPK
  archives are read and laid out, and how PC mods for Reloaded-II are organized.
- SantiBros' earlier ports, [**NFS Most Wanted 2012 for Switch**](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch)
  and [**Spider-Man 2 (Xbox) for Switch**](https://github.com/SantiBros/SpiderMan2-2004-NX): Compendium's repository,
  documentation, releases and artwork follow them.
- [**Borealis**](https://github.com/xfangfang/borealis) (xfangfang's fork), [**libnx**](https://github.com/switchbrew/libnx),
  [**devkitPro**](https://devkitpro.org) and [**Atmosphère**](https://github.com/Atmosphere-NX/Atmosphere).
- **libcurl**, **libarchive**, **mbedTLS**, **zlib**, **nlohmann/json**, **miniaudio** and the other libraries in
  [THIRD_PARTY.md](THIRD_PARTY.md).
- **Barlow Condensed** by Jeremy Tribby (SIL Open Font License), used in the banner and the icon.

## License

Compendium is free software under the [GNU General Public License v3.0](LICENSE), like Patchwork and
SimpleModManager it builds on. The third-party code keeps its own licenses ([THIRD_PARTY.md](THIRD_PARTY.md)).
The games and the mods are not included and are not covered by this license in any way.

## Disclaimer

This is an unofficial fan project. It is not affiliated with, endorsed or sponsored by ATLUS, SEGA, Nintendo
or GameBanana. *Persona* is a trademark of ATLUS; Nintendo Switch is a trademark of Nintendo. No game code or
data is distributed here: you need your own copy of the game. Mods are their authors' work, downloaded from
where they publish them; follow their terms.

Running homebrew requires custom firmware, which is against Nintendo's terms of service and can get a console
banned from online services; that decision is yours. The software is provided as is, without warranty (see
[LICENSE](LICENSE)).

---

<div align="center">

A project by **SantiBros** · If you enjoy it, star the repo ⭐ and share it

</div>
