#include <chrono>
#include <cmath>
#include <set>
#include <thread>

#include "helpers.hpp"
#include "music.hpp"
#include "test.hpp"

using namespace mm;
using music::Player;
using music::Track;

namespace {

void le16(std::string& s, uint16_t v) {
    s += char(v & 0xFF);
    s += char(v >> 8);
}
void le32(std::string& s, uint32_t v) {
    for (int i = 0; i < 4; ++i) s += char((v >> (8 * i)) & 0xFF);
}

// A stereo 16-bit WAV holding one constant level, so the output says which song is playing.
void writeWav(const fs::path& p, float level, float seconds, uint32_t rate = 48000) {
    uint32_t frames = uint32_t(seconds * rate);
    std::string d = "RIFF";
    le32(d, 36 + frames * 4);
    d += "WAVEfmt ";
    le32(d, 16);
    le16(d, 1);
    le16(d, 2);
    le32(d, rate);
    le32(d, rate * 4);
    le16(d, 4);
    le16(d, 16);
    d += "data";
    le32(d, frames * 4);
    auto v = uint16_t(int16_t(level * 32767));
    for (uint32_t i = 0; i < frames * 2; ++i) le16(d, v);
    th::write(p, d);
}

std::vector<Track> levels(const fs::path& dir, const std::vector<float>& lv, float seconds) {
    std::vector<Track> out;
    for (size_t i = 0; i < lv.size(); ++i) {
        auto p = dir / ("song" + std::to_string(i) + ".wav");
        writeWav(p, lv[i], seconds);
        out.push_back({p, "Song " + std::to_string(i), ""});
    }
    return out;
}

Player::Options quick() {
    Player::Options o;
    o.thread = false;
    o.crossfade = 0.25f;
    o.fadeIn = 0.05f;
    o.fadeOut = 0.05f;
    o.skipOut = 0.05f;
    o.skipIn = 0.05f;
    o.ahead = 0.2f;
    return o;
}

// Average level of the next `seconds` of output.
float listen(Player& p, float seconds) {
    std::vector<float> buf(480 * 2);
    double sum = 0;
    size_t n = 0;
    for (float t = 0; t < seconds; t += 0.01f) {
        p.render(buf.data(), 480);
        for (float x : buf) sum += x;
        n += buf.size();
    }
    return float(sum / double(n));
}

}  // namespace

TEST("music: a shuffled order is a new one for each seed, and can avoid a first song") {
    std::set<std::vector<size_t>> seen;
    for (uint64_t seed = 1; seed <= 30; ++seed) {
        auto o = music::shuffled(8, seed);
        auto sorted = o;
        std::sort(sorted.begin(), sorted.end());
        for (size_t i = 0; i < 8; ++i) CHECK(sorted[i] == i);
        seen.insert(o);
        for (size_t avoid = 0; avoid < 8; ++avoid) CHECK(music::shuffled(8, seed, avoid)[0] != avoid);
    }
    CHECK(seen.size() > 25);
    CHECK(music::shuffled(1, 5, 0) == std::vector<size_t>{0});
    CHECK(music::shuffled(0, 5).empty());
}

TEST("music: names from file names and artists from tags") {
    auto t = music::trackFromFileName("/sd/Lyn_-_Life_Will_Change.mp3");
    CHECK(t.title == "Life Will Change");
    CHECK(t.artist == "Lyn");
    t = music::trackFromFileName("ATLUS_GAME_MUSIC_-_Beneath_the_Mask_-instrumental_version-.mp3");
    CHECK(t.artist == "ATLUS GAME MUSIC");
    CHECK(t.title == "Beneath the Mask -instrumental version-");
    t = music::trackFromFileName("03 - Phantom.ogg");
    CHECK(t.title == "Phantom");
    CHECK(t.artist.empty());
    t = music::trackFromFileName("1. Mementos.flac");
    CHECK(t.title == "Mementos");
    t = music::trackFromFileName("1-UP.mp3");  // not a track number
    CHECK(t.title == "1-UP");
    CHECK(music::displayArtist("アトラスサウンドチーム; ATLUS GAME MUSIC") == "ATLUS GAME MUSIC");
    CHECK(music::displayArtist("Lyn") == "Lyn");
    CHECK(music::displayArtist("アトラス") == "アトラス");
    CHECK(music::isSongFile("a.MP3") && music::isSongFile("b.flac") && !music::isSongFile("._a.mp3") &&
          !music::isSongFile("cover.jpg"));
}

TEST("music: titles from ID3 and FLAC tags") {
    t::TempDir tmp;
    // ID3v2.3: a UTF-16 title (with a BOM), an ISO-8859-1 artist, a picture before them.
    std::string frames;
    auto frame = [&](const std::string& id, const std::string& body) {
        frames += id;
        uint32_t n = uint32_t(body.size());
        frames += char(n >> 24);
        frames += char(n >> 16);
        frames += char(n >> 8);
        frames += char(n);
        frames += std::string(2, '\0');
        frames += body;
    };
    frame("APIC", std::string(300, 'x'));
    std::string title("\x01\xFF\xFE", 3);
    for (char c : std::string("Life Will Change")) title += std::string{c, '\0'};
    frame("TIT2", title);
    frame("TPE1", std::string("\x00Lyn", 4));
    uint32_t size = uint32_t(frames.size() + 64);  // and some padding
    std::string tag = "ID3";
    tag += char(3);
    tag += char(0);
    tag += char(0);
    tag += char((size >> 21) & 0x7F);
    tag += char((size >> 14) & 0x7F);
    tag += char((size >> 7) & 0x7F);
    tag += char(size & 0x7F);
    th::write(tmp.path / "a.mp3", tag + frames + std::string(64, '\0') + "\xFF\xFB audio");
    auto [t1, a1] = music::readTags(tmp.path / "a.mp3");
    CHECK(t1 == "Life Will Change");
    CHECK(a1 == "Lyn");

    // FLAC: a STREAMINFO block, then the comments.
    std::string flac = "fLaC";
    flac += std::string("\x00\x00\x00\x22", 4) + std::string(0x22, '\0');
    std::string vc;
    le32(vc, 6);
    vc += "vendor";
    le32(vc, 2);
    le32(vc, 13);
    vc += "title=Phantom";
    le32(vc, 23);
    vc += "ARTIST=ATLUS GAME MUSIC";
    flac += char(0x84);
    flac += char(0);
    flac += char(vc.size() >> 8);
    flac += char(vc.size() & 0xFF);
    flac += vc;
    th::write(tmp.path / "b.flac", flac);
    auto [t2, a2] = music::readTags(tmp.path / "b.flac");
    CHECK(t2 == "Phantom");
    CHECK(a2 == "ATLUS GAME MUSIC");

    // findTracks: tags win over the file name; other files are left out.
    th::write(tmp.path / "cover.jpg", "jpg");
    th::write(tmp.path / "._a.mp3", "mac");
    auto tracks = music::findTracks(tmp.path);
    CHECK(tracks.size() == 2);
    CHECK(tracks[0].title == "Life Will Change");
    CHECK(tracks[1].artist == "ATLUS GAME MUSIC");
    CHECK(music::findTracks(tmp.path / "missing").empty());
}

TEST("music: songs play in the shuffled order, one into the next, and around again") {
    t::TempDir tmp;
    auto tracks = levels(tmp.path, {0.1f, 0.3f, 0.5f}, 1.0f);
    Player p(quick());
    auto order = p.play(tracks, 42);
    CHECK(order.size() == 3);
    std::vector<std::string> heard;
    std::vector<float> buf(480 * 2);
    float minLevel = 1;
    for (int i = 0; i < 700; ++i) {  // 7 s: more than twice around
        p.render(buf.data(), 480);
        auto now = p.now();
        if (now.playing && (heard.empty() || heard.back() != now.track.title)) heard.push_back(now.track.title);
        if (i > 10) minLevel = std::min(minLevel, buf[0]);  // after the fade in
    }
    CHECK(heard.size() >= 6);
    for (size_t i = 0; i < 3 && i < heard.size(); ++i) CHECK(heard[i] == order[i].title);
    CHECK(minLevel > 0.05f);  // never a silent gap: the crossfade joins the songs
    // Each lap is a full set of the songs.
    std::set<std::string> lap(heard.begin() + 3, heard.begin() + 6);
    CHECK(lap.size() == 3);
}

TEST("music: the level heard follows the song and the volume") {
    t::TempDir tmp;
    auto tracks = levels(tmp.path, {0.5f}, 3.0f);
    Player p(quick());
    p.play(tracks, 1);
    listen(p, 0.3f);
    CHECK(std::abs(listen(p, 0.5f) - 0.5f) < 0.02f);
    p.setVolume(0.5f);  // heard as a quarter of the level (the curve is squared)
    listen(p, 0.3f);
    CHECK(std::abs(listen(p, 0.3f) - 0.125f) < 0.02f);
}

TEST("music: stop fades out to silence, next goes on with the following song") {
    t::TempDir tmp;
    auto tracks = levels(tmp.path, {0.2f, 0.4f, 0.6f}, 5.0f);
    Player p(quick());
    auto order = p.play(tracks, 7);
    listen(p, 0.3f);
    CHECK(p.now().track.title == order[0].title);
    p.next();
    listen(p, 0.4f);
    CHECK(p.now().track.title == order[1].title);
    uint64_t serial = p.now().serial;
    CHECK(serial == 2);
    p.stop();
    listen(p, 0.3f);
    CHECK(std::abs(listen(p, 0.3f)) < 1e-6f);
    CHECK(!p.active());
    CHECK(!p.now().playing);
    // Coming back is a fresh start.
    auto again = p.play(tracks, 8, order[0].path.filename().string());
    CHECK(again[0].title != order[0].title);
    listen(p, 0.3f);
    CHECK(p.now().playing);
    CHECK(p.now().track.title == again[0].title);
}

TEST("music: a file that isn't a song is passed over; nothing to play is silence") {
    t::TempDir tmp;
    auto tracks = levels(tmp.path, {0.3f}, 2.0f);
    th::write(tmp.path / "broken.mp3", "not really an mp3");
    tracks.push_back({tmp.path / "broken.mp3", "Broken", ""});
    Player p(quick());
    p.play(tracks, 3, "song0.wav");  // the broken one comes first
    listen(p, 0.3f);
    CHECK(std::abs(listen(p, 0.2f) - 0.3f) < 0.03f);

    Player empty(quick());
    empty.play({}, 1);
    CHECK(!empty.active());
    CHECK(std::abs(listen(empty, 0.2f)) < 1e-6f);
}

TEST("music: decoding on its own thread keeps up") {
    t::TempDir tmp;
    auto tracks = levels(tmp.path, {0.4f}, 2.0f);
    auto o = quick();
    o.thread = true;
    Player p(o);
    p.play(tracks, 9);
    std::vector<int16_t> buf(480 * 2);
    int loud = 0;
    for (int i = 0; i < 60; ++i) {
        p.render(buf.data(), 480);
        if (buf[0] > 10000) ++loud;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    CHECK(loud > 20);
}
