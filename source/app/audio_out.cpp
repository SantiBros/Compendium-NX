#include "audio_out.hpp"

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>

#include "log.hpp"

#ifdef __SWITCH__
#include <malloc.h>
#include <switch.h>
#else
#include "miniaudio/miniaudio.h"
#endif

namespace app::audio {

namespace {
Render g_render;
}

#ifdef __SWITCH__

namespace {

constexpr size_t kBuffers = 4;
constexpr size_t kFrames = 2048;              // ~43 ms each: ~170 ms queued
constexpr size_t kBytes = kFrames * 2 * 2;    // stereo, 16-bit: 8 KiB, the page-aligned size audout wants
static_assert(kBytes % 0x1000 == 0);

std::thread g_thread;
std::atomic<bool> g_run{false};

void outLoop() {
    // Above the app's other threads (0x2C), so mod installs never make the music stutter.
    svcSetThreadPriority(CUR_THREAD_HANDLE, 0x2B);
    Result rc = audoutInitialize();
    if (R_FAILED(rc)) {
        mm::log::warn("Music: the console's audio output couldn't start (" + std::to_string(rc) + ")");
        return;
    }
    rc = audoutStartAudioOut();
    if (R_FAILED(rc)) {
        mm::log::warn("Music: the console's audio output couldn't start (" + std::to_string(rc) + ")");
        audoutExit();
        return;
    }
    AudioOutBuffer buffers[kBuffers];
    void* memory[kBuffers];
    for (size_t i = 0; i < kBuffers; ++i) {
        memory[i] = memalign(0x1000, kBytes);
        std::memset(memory[i], 0, kBytes);
        buffers[i] = AudioOutBuffer{};
        buffers[i].buffer = memory[i];
        buffers[i].buffer_size = kBytes;
        buffers[i].data_size = kBytes;
        buffers[i].data_offset = 0;
        audoutAppendAudioOutBuffer(&buffers[i]);
    }
    while (g_run) {
        AudioOutBuffer* released = nullptr;
        u32 count = 0;
        rc = audoutWaitPlayFinish(&released, &count, 100'000'000ULL);  // 100 ms, to notice stop()
        // More than one may have finished: take them all back.
        while (R_SUCCEEDED(rc) && released && count > 0) {
            g_render(static_cast<int16_t*>(released->buffer), kFrames);
            released->data_size = kBytes;
            audoutAppendAudioOutBuffer(released);
            released = nullptr;
            count = 0;
            rc = audoutGetReleasedAudioOutBuffer(&released, &count);
        }
    }
    audoutStopAudioOut();
    audoutExit();
    for (auto* m : memory) std::free(m);
}

}  // namespace

bool start(Render render) {
    if (g_run) return true;
    g_render = std::move(render);
    g_run = true;
    g_thread = std::thread(outLoop);
    return true;
}

void stop() {
    if (!g_run) return;
    g_run = false;
    if (g_thread.joinable()) g_thread.join();
}

#else  // desktop

namespace {

ma_device g_device;
bool g_open = false;

void callback(ma_device*, void* out, const void*, ma_uint32 frames) { g_render(static_cast<int16_t*>(out), frames); }

}  // namespace

bool start(Render render) {
    if (g_open) return true;
    g_render = std::move(render);
    auto config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_s16;
    config.playback.channels = 2;
    config.sampleRate = 48000;
    config.dataCallback = callback;
    ma_result r;
    if (std::getenv("MM_NO_SOUND")) {
        // A silent device: the music still plays along (for screenshots and tests).
        ma_backend null[] = {ma_backend_null};
        static ma_context context;
        r = ma_context_init(null, 1, nullptr, &context);
        if (r == MA_SUCCESS) r = ma_device_init(&context, &config, &g_device);
    } else {
        r = ma_device_init(nullptr, &config, &g_device);
    }
    if (r != MA_SUCCESS) {
        mm::log::warn(std::string("Music: no sound output (") + ma_result_description(r) + ")");
        return false;
    }
    if (ma_device_start(&g_device) != MA_SUCCESS) {
        ma_device_uninit(&g_device);
        return false;
    }
    g_open = true;
    mm::log::info(std::string("Music: playing through ") + ma_get_backend_name(g_device.pContext->backend));
    return true;
}

void stop() {
    if (!g_open) return;
    ma_device_uninit(&g_device);
    g_open = false;
}

#endif

}  // namespace app::audio
