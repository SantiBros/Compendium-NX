#pragma once

#include <cstdint>
#include <ctime>
#include <functional>
#include <string>
#include <vector>

#include "games.hpp"
#include "util.hpp"

namespace app {

// Things that differ between the Switch and a desktop dev build.
namespace platform {

// `argv0`: main()'s argv[0] (on the Switch, where the app's .nro is on the SD card).
void init(const char* argv0 = nullptr);
void exit();

// The app's own .nro on the SD card, for updating it ("sdmc:/switch/Compendium/Compendium.nro").
// On desktop: $MM_SELF_NRO, or "" (no self-update).
mm::fs::path selfNro();
// After exit(): start `nro` instead of returning to the Homebrew Menu. Switch only.
void relaunchAfterExit(const mm::fs::path& nro);

// Root of the SD card. On desktop: $MM_SD_ROOT, or ./sd next to the working directory.
mm::fs::path sdRoot();

// Installed version of a game ("1.0.2"), or "" when unknown / not installed.
// On desktop: $MM_P5R_VERSION.
std::string gameVersion(mm::Game game);

uint64_t freeSpaceBytes();
std::string userAgent();
// Certificate bundle shipped with the app ("" = system store).
std::string caBundle();
// A data file shipped with the app (romfs on Switch, ./resources on desktop).
mm::fs::path resourcePath(const std::string& name);

// Whether the app runs in place of the game (opened by holding R while starting it), so it
// can read the game's own files. On desktop: when $MM_GAME_ROMFS_P5R is set.
bool runningAsGame(mm::Game game);

// Copy one of the game's own files (a path in its romfs, "CPK/PATCH1.CPK") to `dest`.
// Only while running in place of the game. With L held too at launch, Atmosphère's
// LayeredFS is off, so these are the game's files and not the SD card's. Throws with a
// reason. On desktop: from $MM_GAME_ROMFS_P5R.
void copyGameFile(mm::Game game, const std::string& romfsPath, const mm::fs::path& dest,
                  const std::function<void(uint64_t done, uint64_t total)>& progress = {});

// The paths in the game's own CPKs (romfs CPK/*.CPK), read from their file tables only.
// Same conditions as copyGameFile. `skipCpk` names an archive to leave out.
std::vector<std::string> gameCpkFileList(mm::Game game, const std::string& skipCpk = "");

// One file of the game's own CPKs (except PATCH1.CPK), by its path in them ("BASE/BATTLE/TABLE/SKILL.TBL"),
// extracted to `dest`. Same conditions as copyGameFile; false if the game has no such file. Keeps the game's files
// open and their file tables in memory until the app closes (it's running as the game then, with all its memory).
bool readGameCpkFile(mm::Game game, const std::string& cpkPath, const mm::fs::path& dest);

// The console's serial number ("XAW1…"), to make keys that only work on this console; "" if it can't be read (and
// on desktop).
std::string consoleSerial();

// The folder of the game's language for the console's language: "ES" for Spanish (Spain or Latin America),
// "FR", "IT", "DE", and "EN" for English and the languages the game doesn't have. On desktop: $MM_LANGUAGE.
std::string consoleGameLanguage();

// Whether the app has the console's full memory: opened by holding R while starting a game,
// rather than from the Album. On desktop: unless $MM_APPLET is set.
bool fullMemory();

// A random number to seed shuffles with (the console's random generator on the Switch).
uint64_t randomSeed();

// Calendar time in the console's time zone (newlib's localtime() gives UTC on the Switch).
std::tm localTime(int64_t unixSeconds);

}  // namespace platform
}  // namespace app
