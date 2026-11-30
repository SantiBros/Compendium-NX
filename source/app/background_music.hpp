#pragma once
// The background music of a game's section: the songs a player puts in
// switch/Compendium/music/<game> (p5r for Persona 5 Royal) play while they use the app, in a new
// shuffled order every time they enter the section. No songs are shipped with the app.

#include <cstddef>
#include <functional>
#include <string>

#include "games.hpp"
#include "music.hpp"

namespace app::music {

// switch/Compendium/music/<game key>, where that game's songs go.
mm::fs::path folder(mm::Game game);
// "switch/Compendium/music/p5r", as players see it.
std::string folderName(mm::Game game);

// Start the sound output and the player, once (after AppState::init).
void init();
// Fade out and close the output (when the app closes).
void shutdown();

// Entering a game's section: its songs, in a new order. Also used to start over after the
// music is turned on, or to read the folder again. `done` gets the number of songs found
// (on the UI thread).
void enter(mm::Game game, std::function<void(size_t songs)> done = {});
// The music setting changed: on (starts over, new order) or off (fades out).
void setEnabled(bool on);
void setVolume(int percent);
// Go on with the next song.
void next();

// How many songs the game's folder had the last time it was read.
size_t songCount();
// What's being heard (Now::playing is false when nothing is).
mm::music::Player::Now now();

}  // namespace app::music
