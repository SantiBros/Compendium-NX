# Third-party software

Compendium is built with the following software, with thanks to its authors. The full license texts are in
[`resources/THIRD_PARTY_NOTICES.txt`](resources/THIRD_PARTY_NOTICES.txt), which is also inside the `.nro`.

## Projects Compendium is based on

| Project | Used for | License |
|---|---|---|
| [Patchwork](https://github.com/TheRomeoAlfa/patchwork-nx) by TheRomeoAlfa | The GameBanana client, downloader, archive unpacking, app structure and interface code, adapted | GPL-3.0 |
| [SimpleModManager](https://github.com/nadrino/SimpleModManager) by nadrino | Its mod folder layout (`sd:/mods/<game>/<mod>/`), read by the app, and its way of keeping mods apart and copying the enabled ones into Atmosphère's folders | GPL-3.0 |

## In the `.nro`

| Component | Used for | License |
|---|---|---|
| [Borealis](https://github.com/xfangfang/borealis) (xfangfang's fork), a submodule in `library/borealis` | The interface | Apache-2.0 |
| [Yoga](https://github.com/facebook/yoga), [{fmt}](https://github.com/fmtlib/fmt), [Tweeny](https://github.com/mobius3/tweeny), [switch-libpulsar](https://github.com/p-sam/switch-libpulsar), [libromfs](https://github.com/WerWolv/libromfs), [libretro-common](https://github.com/libretro/libretro-common) (with Borealis) | Layout, text formatting, animations, system sounds, resources, file helpers | MIT |
| [NanoVG](https://github.com/memononen/nanovg), [TinyXML-2](https://github.com/leethomason/tinyxml2) (with Borealis) | Drawing, Borealis' layout files | zlib |
| [Material Icons](https://github.com/google/material-design-icons) (with Borealis) | Icons | Apache-2.0 |
| [GLFW](https://www.glfw.org) | Window and input | zlib |
| [libnx](https://github.com/switchbrew/libnx) | Nintendo Switch homebrew library | ISC |
| [JSON for Modern C++](https://github.com/nlohmann/json) (`source/third_party/nlohmann`) | Settings, the library's state, GameBanana's and GitHub's answers | MIT |
| [QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) by Project Nayuki (`source/third_party/qrcodegen`) | The phone link's QR code | MIT |
| [miniaudio](https://github.com/mackron/miniaudio) 0.11.26 by David Reid (`source/third_party/miniaudio`) | Background music: reading MP3, FLAC and WAV songs (and the sound output on a desktop) | Public domain (Unlicense) or MIT No Attribution |
| [stb_vorbis](https://github.com/nothings/stb) by Sean Barrett, as shipped with miniaudio (`source/third_party/miniaudio/stb_vorbis.c`) | Background music: reading OGG Vorbis songs | Public domain or MIT |
| [curl](https://curl.se) (libcurl) | Downloads | curl license (MIT-style) |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) | HTTPS | Apache-2.0 or GPL-2.0-or-later |
| [libarchive](https://libarchive.org) | Unpacking `.zip`, `.7z` and `.rar` | BSD-2-Clause (and others) |
| [Zstandard](https://github.com/facebook/zstd), [LZ4](https://github.com/lz4/lz4), [XZ Utils](https://tukaani.org/xz/), [bzip2](https://sourceware.org/bzip2/), [zlib](https://zlib.net) | Compression formats inside archives | BSD-3-Clause, BSD-2-Clause, 0BSD, bzip2 license, zlib |
| [Expat](https://libexpat.github.io) | XML, for libarchive | MIT |
| [libwebp](https://chromium.googlesource.com/webm/libwebp) | Mod pictures in WebP | BSD-3-Clause |
| [Mesa](https://mesa3d.org) (EGL, glapi) and libdrm_nouveau, devkitPro's Switch ports | OpenGL on the Switch's GPU | MIT |
| Mozilla's CA certificate bundle (`resources/cacert.pem`, from [curl](https://curl.se/docs/caextract.html)) | Checking HTTPS certificates | MPL-2.0 |

libnx, curl, Mbed TLS, libarchive and its compression libraries, libwebp, GLFW and Mesa come from
[devkitPro](https://devkitpro.org)'s packages and are not in this repository.

## SantiBros' own projects it follows

| Project | For |
|---|---|
| [NFS Most Wanted 2012 (Android) for Nintendo Switch](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch) | The repository's layout and documentation (English and Spanish READMEs, install guide, technical notes, changelog), the release packaging and the art's style |
| [Spider-Man 2 (Xbox) for Nintendo Switch](https://github.com/SantiBros/SpiderMan2-2004-NX) | The README's style, with its "New in" box and the changelog on the main page, and the art's style |

## Downloaded on request, not included

| Project | For |
|---|---|
| [p5rcbt](https://github.com/Raytwo/p5rcbt) by Raytwo | The optional Skyline plugin, downloaded from its GitHub releases only when the player installs it from Settings |

## Used as references, not included

| Project | For |
|---|---|
| [ShrineFox's documentation](https://docs.shrinefox.com) | Persona 5 Royal's files and mod formats |
| [Aemulus Mod Manager](https://github.com/TekkaGB/AemulusModManager) by TekkaGB | How Aemulus packages are laid out and built |
| [PyCriCodecs](https://github.com/Youjose/PyCriCodecs) | CRI's CPK and @UTF formats |
| [CriFsV2Lib](https://github.com/Sewer56/CriFsV2Lib) by Sewer56 | Reading CPK archives: their tables and CRILAYLA compression |
| [CRI FileSystem V2 Hook](https://github.com/Sewer56/CriFs.V2.Hook.ReloadedII) by Sewer56 | How PC mods for Reloaded-II lay out their CPK folders (`P5REssentials/CPK/…`) |
| [Sonic Audio Tools](https://github.com/blueskythlikesclouds/SonicAudioTools) by blueskythlikesclouds | How CRI's own tool lays out a CPK (header, files, TOC, ETOC) |

## Artwork in this repository

- The app's type is [Barlow Condensed](https://github.com/jpt/barlow) by Jeremy Tribby (The Barlow Project Authors),
  under the SIL Open Font License 1.1: three of its styles are included in `resources/fonts/`, with the license
  (`resources/fonts/OFL.txt`). The banner, the social preview, the install steps and the icon (`docs/images/`,
  `resources/img/icon.jpg`, drawn by [`tools/art/make_art.py`](tools/art/make_art.py)) use it too.
- The city behind the interface (`resources/img/city.jpg`) is drawn by
  [`tools/art/make_ui_art.py`](tools/art/make_ui_art.py). The interface's look is inspired by Persona 5's
  presentation, but every shape and picture in it is drawn by the app: none of the game's art, fonts or characters
  are used.
- The screenshots in `docs/images/screenshots/` show the app's PC test build with made-up sample mods (their names
  and pictures were made for the screenshots). Persona and its characters belong to ATLUS and SEGA; none of the
  games' art is in this repository.
- No music is included. The background music plays songs the player puts on their own SD card.
