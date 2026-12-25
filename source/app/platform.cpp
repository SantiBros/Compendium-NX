#include "platform.hpp"

#include <sys/statvfs.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <memory>
#include <mutex>
#include <random>
#include <stdexcept>
#include <unordered_map>

#include "adapt.hpp"
#include "cpk.hpp"
#include "log.hpp"

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace app::platform {

namespace {
std::string g_argv0;
std::string g_relaunch;
}  // namespace

void init(const char* argv0) {
    if (argv0) g_argv0 = argv0;
#ifdef __SWITCH__
    nsInitialize();
#endif
}

void exit() {
#ifdef __SWITCH__
    nsExit();
    if (!g_relaunch.empty()) {
        // hbloader starts this next, with its path as argv[0], as the Homebrew Menu does.
        static std::string args;
        args = "\"" + g_relaunch + "\"";
        envSetNextLoad(g_relaunch.c_str(), args.c_str());
    }
#endif
}

mm::fs::path selfNro() {
#ifdef __SWITCH__
    // argv[0] is "sdmc:/switch/Compendium/Compendium.nro" when started from the Homebrew Menu.
    if (g_argv0.rfind("sdmc:/", 0) == 0 && g_argv0.size() > 4 &&
        mm::toLower(g_argv0.substr(g_argv0.size() - 4)) == ".nro")
        return g_argv0;
    return "sdmc:/switch/Compendium/Compendium.nro";
#else
    if (const char* env = std::getenv("MM_SELF_NRO")) return env;
    return {};
#endif
}

void relaunchAfterExit(const mm::fs::path& nro) {
#ifdef __SWITCH__
    g_relaunch = nro.string();
#else
    (void)nro;
#endif
}

mm::fs::path sdRoot() {
#ifdef __SWITCH__
    return "sdmc:/";
#else
    if (const char* env = std::getenv("MM_SD_ROOT")) return env;
    return mm::fs::current_path() / "sd";
#endif
}

std::string gameVersion(mm::Game game) {
#ifdef __SWITCH__
    auto data = std::make_unique<NsApplicationControlData>();
    u64 size = 0;
    u64 tid = std::stoull(std::string(mm::gameInfo(game).titleId), nullptr, 16);
    if (R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, tid, data.get(), sizeof(*data), &size)))
        return "";
    return data->nacp.display_version;
#else
    (void)game;
    const char* env = std::getenv("MM_P5R_VERSION");
    return env ? env : "";
#endif
}

uint64_t freeSpaceBytes() {
#ifndef __SWITCH__
    if (const char* env = std::getenv("MM_FREE_SPACE")) return std::strtoull(env, nullptr, 10);
#endif
    struct statvfs st {};
    auto root = sdRoot().string();
    if (statvfs(root.c_str(), &st) != 0) return 0;
    return static_cast<uint64_t>(st.f_bavail) * st.f_frsize;
}

std::string caBundle() {
#ifdef __SWITCH__
    return "romfs:/cacert.pem";
#else
    std::error_code ec;
    return mm::fs::exists("./resources/cacert.pem", ec) ? "./resources/cacert.pem" : "";
#endif
}

mm::fs::path resourcePath(const std::string& name) {
#ifdef __SWITCH__
    return mm::fs::path("romfs:/") / name;
#else
    return mm::fs::path("./resources") / name;
#endif
}

std::string userAgent() {
#ifdef __SWITCH__
    return "Mozilla/5.0 (Nintendo Switch; Compendium/" APP_VERSION ")";
#else
    return "Mozilla/5.0 (compatible; Compendium/" APP_VERSION ")";
#endif
}

bool runningAsGame(mm::Game game) {
#ifdef __SWITCH__
    u64 current = 0;
    u64 wanted = std::stoull(std::string(mm::gameInfo(game).titleId), nullptr, 16);
    return R_SUCCEEDED(svcGetInfo(&current, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0)) && current == wanted;
#else
    (void)game;
    return std::getenv("MM_GAME_ROMFS_P5R") != nullptr;
#endif
}

namespace {

// The game's romfs, mounted while this object lives.
struct GameFs {
    mm::fs::path root;
    explicit GameFs(mm::Game game) {
        if (!runningAsGame(game))
            throw std::runtime_error("Open the app by holding L and R while starting " +
                                     std::string(mm::gameInfo(game).displayName) + ", so it can read the game's files.");
#ifdef __SWITCH__
        Result rc = romfsMountFromCurrentProcess("gamefs");
        if (R_FAILED(rc))
            throw std::runtime_error("Couldn't open the game's files (error " + std::to_string(2000 + R_MODULE(rc)) + "-" +
                                     std::to_string(R_DESCRIPTION(rc)) + ").");
        root = "gamefs:/";
#else
        root = std::getenv("MM_GAME_ROMFS_P5R");
#endif
    }
    ~GameFs() {
#ifdef __SWITCH__
        romfsUnmount("gamefs");
#endif
    }
    GameFs(const GameFs&) = delete;
    GameFs& operator=(const GameFs&) = delete;
};

}  // namespace

void copyGameFile(mm::Game game, const std::string& romfsPath, const mm::fs::path& dest,
                  const std::function<void(uint64_t, uint64_t)>& progress) {
    GameFs gfs(game);
    // As text: "gamefs:/" isn't a root std::filesystem knows.
    auto from = gfs.root.string() + romfsPath;
    std::unique_ptr<FILE, int (*)(FILE*)> in(std::fopen(from.c_str(), "rb"), &std::fclose);
    if (!in) throw std::runtime_error("The game has no " + romfsPath + ".");
    std::fseek(in.get(), 0, SEEK_END);
    long size = std::ftell(in.get());
    std::fseek(in.get(), 0, SEEK_SET);
    mm::fs::create_directories(dest.parent_path());
    auto tmp = dest;
    tmp += ".tmp";
    {
        std::unique_ptr<FILE, int (*)(FILE*)> out(std::fopen(tmp.c_str(), "wb"), &std::fclose);
        if (!out) throw std::runtime_error("Couldn't write to the SD card.");
        std::vector<char> buf(1 << 20);
        uint64_t done = 0;
        for (size_t n; (n = std::fread(buf.data(), 1, buf.size(), in.get())) > 0;) {
            if (std::fwrite(buf.data(), 1, n, out.get()) != n) throw std::runtime_error("Couldn't write to the SD card (is it full?).");
            done += n;
            if (progress) progress(done, size > 0 ? uint64_t(size) : 0);
        }
        if (std::ferror(in.get())) throw std::runtime_error("Couldn't read " + romfsPath + ".");
    }
    std::error_code ec;
    mm::fs::remove(dest, ec);
    mm::fs::rename(tmp, dest, ec);
    if (ec) throw std::runtime_error("Couldn't keep the copy of " + romfsPath + ".");
}

std::vector<std::string> gameCpkFileList(mm::Game game, const std::string& skipCpk) {
    GameFs gfs(game);
    std::vector<std::string> out;
    std::error_code ec;
    for (const auto& e : mm::fs::directory_iterator(gfs.root / "CPK", ec)) {
        auto name = e.path().filename().string();
        if (!mm::endsWithI(name, ".cpk") || (!skipCpk.empty() && mm::iequals(name, skipCpk))) continue;
        for (const auto& entry : mm::cpk::read(e.path()).entries) out.push_back(entry.path());
    }
    if (out.empty()) throw std::runtime_error("Couldn't find the game's CPK files.");
    return out;
}

namespace {

// The game's CPKs, open while the app runs (as the game): every file's place, by path.
struct GameCpks {
    std::mutex mutex;
    bool mounted = false, indexed = false;
    std::string root;
    struct Where {
        std::string cpk;
        mm::cpk::Entry entry;
    };
    std::unordered_map<std::string, Where> byPath;
};
GameCpks& gameCpks() {
    static GameCpks g;
    return g;
}

}  // namespace

bool readGameCpkFile(mm::Game game, const std::string& cpkPath, const mm::fs::path& dest) {
    if (!runningAsGame(game)) return false;
    auto& g = gameCpks();
    std::lock_guard lock(g.mutex);
    if (!g.mounted) {
#ifdef __SWITCH__
        if (R_FAILED(romfsMountFromCurrentProcess("gamecpk"))) return false;
        g.root = "gamecpk:/";
#else
        g.root = std::string(std::getenv("MM_GAME_ROMFS_P5R")) + "/";
#endif
        g.mounted = true;
    }
    if (!g.indexed) {
        std::error_code ec;
        // The update's PATCH1.CPK is read separately (and, opened without L, it's the one the app built).
        for (const auto& e : mm::fs::directory_iterator(mm::fs::path(g.root + "CPK"), ec)) {
            auto name = e.path().filename().string();
            if (!mm::endsWithI(name, ".cpk") || mm::iequals(name, "PATCH1.CPK")) continue;
            auto file = g.root + "CPK/" + name;
            try {
                for (auto& entry : mm::cpk::read(file).entries) {
                    auto key = mm::cpk::pathKey(entry.path());
                    g.byPath.emplace(key, GameCpks::Where{file, std::move(entry)});
                }
            } catch (const std::exception& ex) {
                mm::log::warn("reading " + name + "'s file table: " + ex.what());
            }
        }
        g.indexed = true;
        mm::log::info("the game's CPKs: " + std::to_string(g.byPath.size()) + " files");
    }
    auto it = g.byPath.find(mm::cpk::pathKey(cpkPath));
    if (it == g.byPath.end()) return false;
    mm::fs::create_directories(dest.parent_path());
    mm::cpk::extract(it->second.cpk, it->second.entry, dest);
    return true;
}

std::string consoleSerial() {
#ifdef __SWITCH__
    std::string out;
    if (R_SUCCEEDED(setsysInitialize())) {
        SetSysSerialNumber sn{};
        if (R_SUCCEEDED(setsysGetSerialNumber(&sn))) out.assign(sn.number, strnlen(sn.number, sizeof sn.number));
        setsysExit();
    }
    return out;
#else
    return "";
#endif
}

std::string consoleGameLanguage() {
#ifdef __SWITCH__
    std::string out = "EN";
    if (R_SUCCEEDED(setInitialize())) {
        u64 code = 0;
        SetLanguage lang{};
        if (R_SUCCEEDED(setGetSystemLanguage(&code)) && R_SUCCEEDED(setMakeLanguage(code, &lang))) {
            switch (lang) {
                case SetLanguage_ES:
                case SetLanguage_ES419: out = "ES"; break;
                case SetLanguage_FR:
                case SetLanguage_FRCA: out = "FR"; break;
                case SetLanguage_DE: out = "DE"; break;
                case SetLanguage_IT: out = "IT"; break;
                default: out = "EN"; break;
            }
        }
        setExit();
    }
    return out;
#else
    const char* env = std::getenv("MM_LANGUAGE");
    return mm::adapt::languageFolder(env ? env : "EN");
#endif
}

bool fullMemory() {
#ifdef __SWITCH__
    AppletType at = appletGetAppletType();
    return at == AppletType_Application || at == AppletType_SystemApplication;
#else
    return std::getenv("MM_APPLET") == nullptr;
#endif
}

std::tm localTime(int64_t unixSeconds) {
    std::tm tm{};
    std::time_t t = static_cast<std::time_t>(unixSeconds);
#ifdef __SWITCH__
    TimeCalendarTime cal{};
    TimeCalendarAdditionalInfo info{};
    if (unixSeconds > 0 && R_SUCCEEDED(timeToCalendarTimeWithMyRule(static_cast<u64>(unixSeconds), &cal, &info))) {
        tm.tm_year = cal.year - 1900;
        tm.tm_mon = cal.month - 1;
        tm.tm_mday = cal.day;
        tm.tm_hour = cal.hour;
        tm.tm_min = cal.minute;
        tm.tm_sec = cal.second;
        tm.tm_wday = static_cast<int>(info.wday);
        return tm;
    }
    gmtime_r(&t, &tm);
#else
    localtime_r(&t, &tm);
#endif
    return tm;
}

uint64_t randomSeed() {
#ifdef __SWITCH__
    return randomGet64();
#else
    std::random_device rd;
    return (uint64_t(rd()) << 32 | rd()) ^ uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());
#endif
}

}  // namespace app::platform
