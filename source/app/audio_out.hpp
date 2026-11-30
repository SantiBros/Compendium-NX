#pragma once
// The app's sound output: 48 kHz, 16-bit stereo, pulled from a render function on a thread of
// its own. On the Switch it's the console's audio out (audout); on a desktop, miniaudio's
// default device (or a silent one when there's no sound card, so the music still advances).

#include <cstddef>
#include <cstdint>
#include <functional>

namespace app::audio {

// Fills `frames` interleaved stereo frames. Called on the output's thread.
using Render = std::function<void(int16_t* out, size_t frames)>;

// Start the output (once). False if the console or computer has no output for the app.
bool start(Render render);
void stop();

}  // namespace app::audio
