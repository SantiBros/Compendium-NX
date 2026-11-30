/* miniaudio's code, compiled once (see CMakeLists.txt for the parts that are left out).
   It reads MP3, FLAC and WAV by itself, and OGG Vorbis through stb_vorbis, which is included
   around it the way miniaudio's documentation asks. On the Switch it only decodes: the app
   sends the sound to the console itself. */
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#undef STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
