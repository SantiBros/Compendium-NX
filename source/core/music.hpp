#pragma once
// Background music: the songs in a folder, played in a shuffled order that's new every time,
// with a short crossfade from one song to the next.
//
// The player decodes ahead on its own thread (so reading the SD card while mods are being
// written doesn't make it stutter) and the console's audio output pulls 48 kHz stereo samples
// from render(). Leaving, skipping and coming back fade instead of cutting.

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "util.hpp"

namespace mm::music {

struct Track {
    fs::path path;
    std::string title;   // from the file's tags, or its name
    std::string artist;  // "" when unknown
};

// The file types the player reads.
bool isSongFile(const fs::path& file);
// The songs in `dir` (not in its subfolders), sorted by file name. Empty if there's no folder.
std::vector<Track> findTracks(const fs::path& dir);
// Title and artist from a file's tags: ID3 (MP3), Vorbis comments (OGG, FLAC). Empty when the
// file has none.
std::pair<std::string, std::string> readTags(const fs::path& file);
// From the file's name: "01 - Lyn - Life_Will_Change.mp3" -> {"Life Will Change", "Lyn"}.
Track trackFromFileName(const fs::path& file);
// A tag with several artists ("アトラスサウンドチーム; ATLUS GAME MUSIC") -> the one the app's
// letters can show best, preferring one written in Latin letters.
std::string displayArtist(const std::string& artist);

// 0..n-1 in a random order from `seed`. When `avoidFirst` < n and there's more than one song,
// the order doesn't start with it (so two visits in a row don't open with the same song).
std::vector<size_t> shuffled(size_t n, uint64_t seed, size_t avoidFirst = SIZE_MAX);

class Player {
public:
    static constexpr uint32_t kRate = 48000;  // the Switch's output rate
    static constexpr uint32_t kChannels = 2;

    struct Options {
        float crossfade = 3.0f;  // seconds two songs overlap
        float fadeIn = 1.6f;     // when the music starts
        float fadeOut = 0.9f;    // when it stops
        float skipOut = 0.35f;   // going on to the next song by hand
        float skipIn = 0.25f;
        float ahead = 2.0f;      // seconds decoded before they're heard
        bool thread = true;      // decode on a thread of its own (false: inside render(), for tests)
        std::function<void()> onThreadStart;  // runs first on that thread (to raise its priority)
    };

    Player();
    explicit Player(Options options);
    ~Player();
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    // Start `tracks` in a new shuffled order from `seed`, fading in (and whatever played before
    // fading out). The order doesn't start with the song whose file name is `avoidFirst`.
    // Returns the order.
    std::vector<Track> play(std::vector<Track> tracks, uint64_t seed, const std::string& avoidFirst = {});
    // Fade out and stop (over `seconds`, or the usual fade when negative).
    void stop(float seconds = -1);
    // Fade the song out and go on with the next one.
    void next();
    // 0..1, changed smoothly.
    void setVolume(float volume);
    // Playing, or about to: play() was called and stop() wasn't, and there's something to play.
    bool active() const;

    struct Now {
        Track track;
        uint64_t serial = 0;   // one more every time a new song starts being heard
        bool playing = false;  // false once stopped
    };
    Now now() const;

    // `frames` frames of interleaved 16-bit stereo for the audio output. Never waits for the
    // decoder: if it's behind, the rest is silence.
    void render(int16_t* out, size_t frames);
    void render(float* out, size_t frames);

private:
    struct Source;
    struct SourceDeleter {
        void operator()(Source* s) const;
    };
    using SourcePtr = std::unique_ptr<Source, SourceDeleter>;
    enum class Command { None, Restart, Next, Halt };

    // The decoder's side: one step of work (apply a command or decode a chunk). False when
    // there's nothing to do right now.
    bool work();
    void decodeLoop();
    size_t produce(float* out, size_t frames, std::vector<std::pair<size_t, Track>>& starts);
    SourcePtr openNext(size_t& attempts);
    void reshuffle();

    Options opt_;

    // Shared, under mutex_.
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool quit_ = false;
    std::vector<float> ring_;  // decoded frames waiting to be heard
    size_t ringRead_ = 0, ringSize_ = 0;
    uint64_t written_ = 0, heard_ = 0;              // frames, since the start
    std::deque<std::pair<uint64_t, Track>> starts_;  // where each song begins (in written_ frames)
    Now now_;
    bool active_ = false;
    float target_ = 0, rate_ = 0, volume_ = 1;
    Command pending_ = Command::None;
    bool silent_ = false;  // the output faded out for the pending command, which can now run
    std::vector<Track> pendingTracks_;
    std::vector<size_t> pendingOrder_;
    uint64_t pendingSeed_ = 0;

    // The decoder's own (its thread, or render() without one).
    std::vector<Track> tracks_;
    std::vector<size_t> order_;
    size_t next_ = 0;
    std::mt19937_64 rng_;
    SourcePtr cur_, incoming_;
    std::vector<float> chunk_, a_, b_;

    // The output's own (render()).
    float gain_ = 0, vol_ = 1;
    std::vector<float> scratch_;

    std::thread thread_;
};

}  // namespace mm::music
