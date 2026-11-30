#include "music.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <numeric>

#include "log.hpp"
#include "miniaudio/miniaudio.h"

namespace mm::music {

// ================================================================== reading songs' names

namespace {

std::string trim(std::string s) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

void appendUtf8(std::string& out, uint32_t cp) {
    if (cp < 0x80) {
        out += char(cp);
    } else if (cp < 0x800) {
        out += char(0xC0 | (cp >> 6));
        out += char(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += char(0xE0 | (cp >> 12));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    } else {
        out += char(0xF0 | (cp >> 18));
        out += char(0x80 | ((cp >> 12) & 0x3F));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    }
}

std::string utf16(const uint8_t* p, size_t n, bool bigEndian) {
    std::string out;
    for (size_t i = 0; i + 1 < n; i += 2) {
        uint32_t u = bigEndian ? (p[i] << 8 | p[i + 1]) : (p[i + 1] << 8 | p[i]);
        if (u == 0) break;
        if (u >= 0xD800 && u < 0xDC00 && i + 3 < n) {
            uint32_t lo = bigEndian ? (p[i + 2] << 8 | p[i + 3]) : (p[i + 3] << 8 | p[i + 2]);
            if (lo >= 0xDC00 && lo < 0xE000) {
                appendUtf8(out, 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00));
                i += 2;
                continue;
            }
        }
        appendUtf8(out, u);
    }
    return out;
}

// An ID3 text frame: an encoding byte, then the text (several values are separated by zeros;
// the first is kept).
std::string id3Text(const std::vector<uint8_t>& d) {
    if (d.empty()) return {};
    const uint8_t* p = d.data() + 1;
    size_t n = d.size() - 1;
    std::string out;
    switch (d[0]) {
        case 0:  // ISO-8859-1
            for (size_t i = 0; i < n && p[i]; ++i) appendUtf8(out, p[i]);
            break;
        case 1:  // UTF-16 with a byte order mark
            if (n >= 2 && p[0] == 0xFE && p[1] == 0xFF) out = utf16(p + 2, n - 2, true);
            else if (n >= 2 && p[0] == 0xFF && p[1] == 0xFE) out = utf16(p + 2, n - 2, false);
            else out = utf16(p, n, false);
            break;
        case 2:  // UTF-16BE
            out = utf16(p, n, true);
            break;
        default:  // UTF-8
            out.assign(reinterpret_cast<const char*>(p), strnlen(reinterpret_cast<const char*>(p), n));
    }
    return trim(out);
}

uint32_t be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
uint32_t le32(const uint8_t* p) { return uint32_t(p[3]) << 24 | p[2] << 16 | p[1] << 8 | p[0]; }
uint32_t syncsafe(const uint8_t* p) { return (p[0] & 0x7F) << 21 | (p[1] & 0x7F) << 14 | (p[2] & 0x7F) << 7 | (p[3] & 0x7F); }

std::pair<std::string, std::string> id3v2(std::ifstream& f) {
    uint8_t h[10];
    if (!f.read(reinterpret_cast<char*>(h), 10) || std::memcmp(h, "ID3", 3) != 0) return {};
    const int version = h[3];
    if (version < 2 || version > 4) return {};
    const uint64_t end = 10 + uint64_t(syncsafe(h + 6));
    uint64_t pos = 10;
    if (version >= 3 && (h[5] & 0x40)) {  // an extended header: skip it
        uint8_t e[4];
        if (!f.read(reinterpret_cast<char*>(e), 4)) return {};
        pos += version == 4 ? syncsafe(e) : 4 + be32(e);
    }
    std::string title, artist;
    const size_t headerSize = version == 2 ? 6 : 10;
    while (pos + headerSize <= end && (title.empty() || artist.empty())) {
        f.seekg(std::streamoff(pos));
        uint8_t fh[10];
        if (!f.read(reinterpret_cast<char*>(fh), std::streamsize(headerSize))) break;
        if (fh[0] == 0) break;  // padding
        std::string id;
        uint32_t size;
        if (version == 2) {
            id.assign(reinterpret_cast<char*>(fh), 3);
            size = uint32_t(fh[3]) << 16 | fh[4] << 8 | fh[5];
        } else {
            id.assign(reinterpret_cast<char*>(fh), 4);
            size = version == 4 ? syncsafe(fh + 4) : be32(fh + 4);
        }
        if (size == 0 || pos + headerSize + size > end) break;
        bool isTitle = id == "TIT2" || id == "TT2", isArtist = id == "TPE1" || id == "TP1";
        if ((isTitle && title.empty()) || (isArtist && artist.empty())) {
            std::vector<uint8_t> d(std::min<uint32_t>(size, 2048));
            if (!f.read(reinterpret_cast<char*>(d.data()), std::streamsize(d.size()))) break;
            (isTitle ? title : artist) = id3Text(d);
        }
        pos += headerSize + size;
    }
    return {title, artist};
}

// Vorbis comments ("TITLE=…", "ARTIST=…"), as OGG and FLAC files keep them.
std::pair<std::string, std::string> vorbisComments(const uint8_t* p, size_t n) {
    std::string title, artist;
    if (n < 8) return {};
    size_t at = 4 + size_t(le32(p));
    if (at + 4 > n) return {};
    uint32_t count = le32(p + at);
    at += 4;
    for (uint32_t i = 0; i < count && at + 4 <= n; ++i) {
        size_t len = le32(p + at);
        at += 4;
        if (len > n - at) break;
        std::string c(reinterpret_cast<const char*>(p + at), len);
        at += len;
        auto eq = c.find('=');
        if (eq == std::string::npos) continue;
        auto key = toUpper(c.substr(0, eq));
        if (key == "TITLE" && title.empty()) title = trim(c.substr(eq + 1));
        if (key == "ARTIST" && artist.empty()) artist = trim(c.substr(eq + 1));
    }
    return {title, artist};
}

std::pair<std::string, std::string> flacTags(std::ifstream& f) {
    uint8_t magic[4];
    if (!f.read(reinterpret_cast<char*>(magic), 4) || std::memcmp(magic, "fLaC", 4) != 0) return {};
    for (int blocks = 0; blocks < 64; ++blocks) {
        uint8_t h[4];
        if (!f.read(reinterpret_cast<char*>(h), 4)) break;
        uint32_t len = uint32_t(h[1]) << 16 | h[2] << 8 | h[3];
        if ((h[0] & 0x7F) == 4 && len < (1u << 20)) {
            std::vector<uint8_t> d(len);
            if (!f.read(reinterpret_cast<char*>(d.data()), len)) break;
            return vorbisComments(d.data(), d.size());
        }
        if (h[0] & 0x80) break;  // the last block
        f.seekg(len, std::ios::cur);
    }
    return {};
}

std::pair<std::string, std::string> oggTags(std::ifstream& f) {
    std::vector<uint8_t> d(128 * 1024);
    f.read(reinterpret_cast<char*>(d.data()), std::streamsize(d.size()));
    d.resize(size_t(f.gcount()));
    static const uint8_t kHeader[] = {3, 'v', 'o', 'r', 'b', 'i', 's'};
    auto it = std::search(d.begin(), d.end(), std::begin(kHeader), std::end(kHeader));
    if (it == d.end()) return {};
    size_t at = size_t(it - d.begin()) + sizeof kHeader;
    return vorbisComments(d.data() + at, d.size() - at);
}

bool isAscii(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char c) { return c >= 0x20 && c < 0x7F; });
}

}  // namespace

bool isSongFile(const fs::path& file) {
    auto name = file.filename().string();
    if (name.empty() || name[0] == '.') return false;  // hidden, and macOS' "._" copies
    for (const char* ext : {".mp3", ".ogg", ".flac", ".wav"})
        if (endsWithI(name, ext)) return true;
    return false;
}

std::pair<std::string, std::string> readTags(const fs::path& file) {
    std::ifstream f(file, std::ios::binary);
    if (!f) return {};
    if (endsWithI(file.string(), ".mp3")) return id3v2(f);
    if (endsWithI(file.string(), ".flac")) return flacTags(f);
    if (endsWithI(file.string(), ".ogg")) return oggTags(f);
    return {};
}

Track trackFromFileName(const fs::path& file) {
    std::string s = file.stem().string();
    std::replace(s.begin(), s.end(), '_', ' ');
    // runs of spaces -> one
    s.erase(std::unique(s.begin(), s.end(), [](char a, char b) { return a == ' ' && b == ' '; }), s.end());
    s = trim(s);
    // a track number at the start ("01 ", "1. ", "03 - ")
    size_t digits = 0;
    while (digits < s.size() && digits < 3 && std::isdigit(static_cast<unsigned char>(s[digits]))) ++digits;
    if (digits > 0 && digits < s.size()) {
        size_t after = digits;
        while (after < s.size() && (s[after] == '.' || s[after] == '-' || s[after] == ' ')) ++after;
        if (after > digits && (s[digits] == ' ' || s[digits] == '.') && after < s.size()) s = s.substr(after);
    }
    Track t;
    t.path = file;
    auto dash = s.find(" - ");
    if (dash != std::string::npos && dash > 0 && dash + 3 < s.size()) {
        t.artist = trim(s.substr(0, dash));
        t.title = trim(s.substr(dash + 3));
    } else {
        t.title = s;
    }
    return t;
}

std::string displayArtist(const std::string& artist) {
    std::vector<std::string> parts;
    size_t start = 0;
    for (size_t i = 0; i <= artist.size(); ++i)
        if (i == artist.size() || artist[i] == ';' || (artist[i] == '/' && i > 0 && artist[i - 1] == ' ')) {
            auto p = trim(artist.substr(start, i - start));
            if (!p.empty()) parts.push_back(p);
            start = i + 1;
        }
    if (parts.empty()) return trim(artist);
    for (const auto& p : parts)
        if (isAscii(p)) return p;
    return parts.front();
}

std::vector<Track> findTracks(const fs::path& dir) {
    std::vector<Track> out;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || !isSongFile(it->path())) continue;
        Track t = trackFromFileName(it->path());
        auto [title, artist] = readTags(it->path());
        if (!title.empty()) t.title = title;
        if (!artist.empty()) t.artist = artist;
        t.artist = displayArtist(t.artist);
        out.push_back(std::move(t));
    }
    std::sort(out.begin(), out.end(), [](const Track& a, const Track& b) {
        return toLower(a.path.filename().string()) < toLower(b.path.filename().string());
    });
    return out;
}

std::vector<size_t> shuffled(size_t n, uint64_t seed, size_t avoidFirst) {
    std::vector<size_t> order(n);
    std::iota(order.begin(), order.end(), size_t(0));
    std::mt19937_64 rng(seed);
    // Fisher-Yates by hand: std::shuffle's results differ between standard libraries.
    for (size_t i = n; i > 1; --i) std::swap(order[i - 1], order[size_t(rng() % i)]);
    if (n > 1 && avoidFirst < n && order[0] == avoidFirst) std::swap(order[0], order[1 + size_t(rng() % (n - 1))]);
    return order;
}

// ================================================================== the player

struct Player::Source {
    ma_decoder decoder{};
    bool open = false;
    Track track;
    uint64_t length = 0;  // frames at 48 kHz; 0 when the file doesn't say (no crossfade then)
    uint64_t pos = 0;
    bool triedIncoming = false;
};

void Player::SourceDeleter::operator()(Source* s) const {
    if (!s) return;
    if (s->open) ma_decoder_uninit(&s->decoder);
    delete s;
}

namespace {
constexpr size_t kChunk = 1024;  // frames decoded at a time
}

Player::Player() : Player(Options{}) {}

Player::Player(Options options) : opt_(std::move(options)) {
    ring_.resize((size_t(opt_.ahead * kRate) + kChunk * 2) * kChannels);
    if (opt_.thread) thread_ = std::thread([this] { decodeLoop(); });
}

Player::~Player() {
    {
        std::lock_guard lock(mutex_);
        quit_ = true;
    }
    cv_.notify_all();
    if (thread_.joinable()) thread_.join();
}

std::vector<Track> Player::play(std::vector<Track> tracks, uint64_t seed, const std::string& avoidFirst) {
    size_t avoid = SIZE_MAX;
    for (size_t i = 0; i < tracks.size(); ++i)
        if (!avoidFirst.empty() && tracks[i].path.filename().string() == avoidFirst) avoid = i;
    auto order = shuffled(tracks.size(), seed, avoid);
    std::vector<Track> ordered;
    for (size_t i : order) ordered.push_back(tracks[i]);
    {
        std::lock_guard lock(mutex_);
        pending_ = Command::Restart;
        silent_ = false;
        pendingTracks_ = std::move(tracks);
        pendingOrder_ = std::move(order);
        pendingSeed_ = seed;
        active_ = !pendingTracks_.empty();
        target_ = 0;
        rate_ = 1.0f / (opt_.fadeOut * kRate);
    }
    cv_.notify_all();
    return ordered;
}

void Player::stop(float seconds) {
    {
        std::lock_guard lock(mutex_);
        pending_ = Command::Halt;
        silent_ = false;
        active_ = false;
        target_ = 0;
        rate_ = 1.0f / (std::max(0.01f, seconds < 0 ? opt_.fadeOut : seconds) * kRate);
    }
    cv_.notify_all();
}

void Player::next() {
    {
        std::lock_guard lock(mutex_);
        if (!active_ || pending_ != Command::None) return;
        pending_ = Command::Next;
        silent_ = false;
        target_ = 0;
        rate_ = 1.0f / (opt_.skipOut * kRate);
    }
    cv_.notify_all();
}

void Player::setVolume(float volume) {
    std::lock_guard lock(mutex_);
    volume_ = std::clamp(volume, 0.0f, 1.0f);
}

bool Player::active() const {
    std::lock_guard lock(mutex_);
    return active_;
}

Player::Now Player::now() const {
    std::lock_guard lock(mutex_);
    return now_;
}

void Player::decodeLoop() {
    if (opt_.onThreadStart) opt_.onThreadStart();
    for (;;) {
        bool busy = work();
        std::unique_lock lock(mutex_);
        if (quit_) return;
        if (!busy) cv_.wait_for(lock, std::chrono::milliseconds(40));
    }
}

void Player::reshuffle() {
    size_t last = order_.empty() ? SIZE_MAX : order_.back();
    order_ = shuffled(tracks_.size(), rng_(), last);
    next_ = 0;
}

Player::SourcePtr Player::openNext(size_t& attempts) {
    while (!tracks_.empty() && attempts < tracks_.size() * 2) {
        if (next_ >= order_.size()) reshuffle();
        const Track& t = tracks_[order_[next_++]];
        ++attempts;
        SourcePtr s(new Source);
        s->track = t;
        auto config = ma_decoder_config_init(ma_format_f32, kChannels, kRate);
        if (ma_decoder_init_file(t.path.string().c_str(), &config, &s->decoder) != MA_SUCCESS) {
            log::warn("Music: couldn't play " + t.path.filename().string() + " (not a song file the app can read)");
            continue;
        }
        s->open = true;
        ma_uint64 length = 0;
        if (ma_decoder_get_length_in_pcm_frames(&s->decoder, &length) == MA_SUCCESS) s->length = length;
        return s;
    }
    return nullptr;
}

size_t Player::produce(float* out, size_t frames, std::vector<std::pair<size_t, Track>>& starts) {
    std::fill(out, out + frames * kChannels, 0.0f);
    const uint64_t fade = uint64_t(opt_.crossfade * kRate);
    size_t done = 0, attempts = 0;
    while (done < frames) {
        if (!cur_) {
            cur_ = openNext(attempts);
            if (!cur_) break;  // nothing that plays
            starts.push_back({done, cur_->track});
        }
        uint64_t want = frames - done;
        // The last seconds of a song: the next one comes in under it.
        const bool canFade = fade > 0 && cur_->length > fade * 3;
        if (canFade && !incoming_ && !cur_->triedIncoming) {
            const uint64_t fadeAt = cur_->length - fade;
            if (cur_->pos >= fadeAt) {
                cur_->triedIncoming = true;  // once: if nothing opens, this song just plays out
                incoming_ = openNext(attempts);
                if (incoming_) starts.push_back({done, incoming_->track});
            } else {
                want = std::min(want, fadeAt - cur_->pos);
            }
        }
        a_.resize(size_t(want) * kChannels);
        ma_uint64 got = 0;
        ma_decoder_read_pcm_frames(&cur_->decoder, a_.data(), want, &got);
        float* dst = out + done * kChannels;
        if (incoming_) {
            b_.assign(size_t(got) * kChannels, 0.0f);
            ma_uint64 gotIn = 0;
            if (got) ma_decoder_read_pcm_frames(&incoming_->decoder, b_.data(), got, &gotIn);
            incoming_->pos += gotIn;
            for (size_t j = 0; j < got; ++j) {
                uint64_t at = cur_->pos + j;
                float left = at < cur_->length ? float(cur_->length - at) : 0.0f;
                float x = std::clamp(1.0f - left / float(fade), 0.0f, 1.0f);
                float ga = std::cos(x * 1.5707963f), gb = std::sin(x * 1.5707963f);
                for (size_t c = 0; c < kChannels; ++c)
                    dst[j * kChannels + c] = a_[j * kChannels + c] * ga + b_[j * kChannels + c] * gb;
            }
        } else {
            std::copy(a_.begin(), a_.begin() + ptrdiff_t(got * kChannels), dst);
        }
        cur_->pos += got;
        done += size_t(got);
        bool ended = got < want || (cur_->length && cur_->pos >= cur_->length);
        if (ended) cur_ = std::move(incoming_);  // the next song goes on alone (or a new one opens)
    }
    return done;
}

bool Player::work() {
    Command command = Command::None;
    std::vector<Track> tracks;
    std::vector<size_t> order;
    uint64_t seed = 0;
    {
        std::lock_guard lock(mutex_);
        if (quit_) return false;
        if (pending_ != Command::None) {
            if (!silent_) return false;  // wait for the output to fade out
            command = pending_;
            pending_ = Command::None;
            silent_ = false;
            tracks = std::move(pendingTracks_);
            order = std::move(pendingOrder_);
            seed = pendingSeed_;
        } else if (!active_ || ringSize_ >= size_t(opt_.ahead * kRate)) {
            return false;
        }
    }

    if (command != Command::None) {
        if (command == Command::Next && incoming_ && next_ > 0) --next_;  // skipped mid-crossfade: the coming song starts over
        incoming_.reset();
        cur_.reset();
        std::lock_guard lock(mutex_);
        switch (command) {
            case Command::Restart:
                tracks_ = std::move(tracks);
                order_ = std::move(order);
                next_ = 0;
                rng_.seed(seed ^ 0x9E3779B97F4A7C15ull);
                now_.playing = false;
                target_ = 1;
                rate_ = 1.0f / (opt_.fadeIn * kRate);
                break;
            case Command::Next:
                target_ = 1;
                rate_ = 1.0f / (opt_.skipIn * kRate);
                break;
            default:  // Halt
                tracks_.clear();
                order_.clear();
                next_ = 0;
                now_.playing = false;
                target_ = 0;
                break;
        }
        return true;
    }

    chunk_.resize(kChunk * kChannels);
    std::vector<std::pair<size_t, Track>> starts;
    size_t got = produce(chunk_.data(), kChunk, starts);

    std::lock_guard lock(mutex_);
    if (pending_ != Command::None || quit_) return true;  // a command came in meanwhile: this chunk isn't wanted
    if (got == 0) {
        if (active_) log::warn("Music: none of the " + std::to_string(tracks_.size()) + " songs could be played");
        active_ = false;
        now_.playing = false;
        return false;
    }
    const size_t cap = ring_.size() / kChannels;
    size_t at = (ringRead_ + ringSize_) % cap;
    for (size_t i = 0; i < got; ++i) {
        ring_[at * kChannels] = chunk_[i * kChannels];
        ring_[at * kChannels + 1] = chunk_[i * kChannels + 1];
        at = (at + 1) % cap;
    }
    ringSize_ += got;
    for (auto& [offset, track] : starts) starts_.push_back({written_ + offset, std::move(track)});
    written_ += got;
    return true;
}

void Player::render(float* out, size_t frames) {
    if (!opt_.thread) {
        for (;;) {
            {
                std::lock_guard lock(mutex_);
                if (ringSize_ >= frames) break;
            }
            if (!work()) break;
        }
    }
    float target, rate, volume;
    bool waiting;
    size_t got;
    {
        std::lock_guard lock(mutex_);
        const size_t cap = ring_.size() / kChannels;
        got = std::min(frames, ringSize_);
        for (size_t i = 0; i < got; ++i) {
            size_t at = (ringRead_ + i) % cap;
            out[i * kChannels] = ring_[at * kChannels];
            out[i * kChannels + 1] = ring_[at * kChannels + 1];
        }
        ringRead_ = (ringRead_ + got) % cap;
        ringSize_ -= got;
        heard_ += got;
        while (!starts_.empty() && starts_.front().first < heard_) {
            now_.track = std::move(starts_.front().second);
            now_.serial++;
            now_.playing = true;
            starts_.pop_front();
        }
        target = target_;
        rate = rate_;
        volume = volume_;
        waiting = pending_ != Command::None && !silent_;
    }
    std::fill(out + got * kChannels, out + frames * kChannels, 0.0f);

    const float volumeStep = 1.0f / (0.15f * kRate);
    for (size_t i = 0; i < frames; ++i) {
        if (gain_ < target) gain_ = std::min(target, gain_ + rate);
        else if (gain_ > target) gain_ = std::max(target, gain_ - rate);
        if (vol_ < volume) vol_ = std::min(volume, vol_ + volumeStep);
        else if (vol_ > volume) vol_ = std::max(volume, vol_ - volumeStep);
        const float g = gain_ * vol_ * vol_;  // volume heard about evenly across the slider
        out[i * kChannels] *= g;
        out[i * kChannels + 1] *= g;
    }

    if (waiting && gain_ <= 0.0f) {
        // Faded out: drop what was decoded ahead, and let the decoder run the command.
        std::lock_guard lock(mutex_);
        if (pending_ != Command::None && !silent_) {
            ringSize_ = 0;
            starts_.clear();
            written_ = heard_;
            silent_ = true;
        }
    }
    if (opt_.thread) cv_.notify_one();
}

void Player::render(int16_t* out, size_t frames) {
    scratch_.resize(frames * kChannels);
    render(scratch_.data(), frames);
    for (size_t i = 0; i < frames * kChannels; ++i) {
        float x = scratch_[i];
        // Two loud songs overlapping can pass full scale: round the peaks off instead of clipping.
        float m = std::abs(x);
        if (m > 0.9f) x = std::copysign(0.9f + 0.1f * std::tanh((m - 0.9f) / 0.1f), x);
        out[i] = int16_t(std::lrint(x * 32767.0f));
    }
}

}  // namespace mm::music
