#include "background_music.hpp"

#include <borealis.hpp>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include "app_state.hpp"
#include "audio_out.hpp"
#include "log.hpp"
#include "mega_music.hpp"
#include "platform.hpp"

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace app::music {

namespace {

std::unique_ptr<mm::music::Player> g_player;
std::atomic<size_t> g_songs{0};
std::atomic<int> g_visit{0};  // every enter(): an older folder read that finishes late is dropped
mm::Game g_game = mm::Game::P5R;

}  // namespace

mm::fs::path folder(mm::Game game) { return AppState::get().dataDir() / "music" / std::string(mm::gameInfo(game).key); }

std::string folderName(mm::Game game) { return "switch/Compendium/music/" + std::string(mm::gameInfo(game).key); }

void init() {
    if (g_player) return;
    mm::music::Player::Options options;
#ifdef __SWITCH__
    // Decoding ahead stays above the app's own work (0x2C) so installs don't starve it.
    options.onThreadStart = [] { svcSetThreadPriority(CUR_THREAD_HANDLE, 0x2B); };
#endif
    g_player = std::make_unique<mm::music::Player>(options);
    g_player->setVolume(AppState::get().settings().musicVolume / 100.0f);
    // The folder is there from the start, so players find where songs go.
    for (const auto& g : mm::kGames) {
        std::error_code ec;
        mm::fs::create_directories(folder(g.game), ec);
    }
    auto* player = g_player.get();
    if (!audio::start([player](int16_t* out, size_t frames) { player->render(out, frames); }))
        mm::log::warn("Music: no sound output, the music won't be heard");
}

void shutdown() {
    if (!g_player) return;
    if (g_player->active()) {
        g_player->stop(0.25f);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
    audio::stop();
    g_player.reset();
}

void enter(mm::Game game, std::function<void(size_t)> done) {
    if (!g_player) return;
    g_game = game;
    int visit = ++g_visit;
    const bool on = AppState::get().settings().music;
    if (!on) g_player->stop();
    // Reading the songs' tags touches the SD card: not on the UI thread.
    auto dir = folder(game);
    auto fromMega = megamusic::songsFolderFor(game);  // the songs of the MEGA folder picked for the section
    AppState::get().runNetwork([dir, fromMega, game, visit, on, done] {
        std::error_code ec;
        mm::fs::create_directories(dir, ec);
        auto tracks = mm::music::findTracks(dir);
        if (fromMega) {
            auto more = mm::music::findTracks(*fromMega);
            tracks.insert(tracks.end(), more.begin(), more.end());
        }
        brls::sync([tracks = std::move(tracks), game, visit, on, done]() mutable {
            if (!g_player || visit != g_visit) return;
            g_songs = tracks.size();
            if (done) done(tracks.size());
            auto& settings = AppState::get().settings();
            if (!on || !settings.music) return;
            if (tracks.empty()) {
                g_player->stop();
                mm::log::info("Music: no songs in " + folderName(game));
                return;
            }
            auto order = g_player->play(std::move(tracks), platform::randomSeed(), settings.musicLastFirst);
            settings.musicLastFirst = order.front().path.filename().string();
            AppState::get().saveSettings();
            std::string list;
            for (const auto& t : order) list += (list.empty() ? "" : ", ") + t.title;
            mm::log::info("Music: " + std::to_string(order.size()) + " songs, in this order: " + list);
        });
    });
}

void setEnabled(bool on) {
    if (!g_player) return;
    if (on) enter(g_game);
    else {
        ++g_visit;
        g_player->stop();
    }
}

void setVolume(int percent) {
    if (g_player) g_player->setVolume(percent / 100.0f);
}

void next() {
    if (g_player) g_player->next();
}

size_t songCount() { return g_songs; }

mm::music::Player::Now now() { return g_player ? g_player->now() : mm::music::Player::Now{}; }

}  // namespace app::music
