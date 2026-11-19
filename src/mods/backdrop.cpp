// A picture behind the game's, where the window has room around it, as full screen on a wide display, with a frame around the game's picture: the
// player's art/fondo.jpg, which tools/backdrop.py turns into build/backdrop.bmp for the host to read (patches/0016-backdrop.patch). Only the window
// changes: nothing of the game does. [window] backdrop_dim in settings.ini makes it darker, in percent, and backdrop_frame = 0 leaves the frame out.
#include "mods.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

extern "C" {
extern char g_host_backdrop_path[512];
extern int g_host_backdrop, g_host_backdrop_dim, g_host_backdrop_frame;
}

namespace {

unsigned g_settings_seen = ~0u;

void read_settings() {
    g_settings_seen = msa::settings_version();
    const std::string dim = msa::setting("window.backdrop_dim"), frame = msa::setting("window.backdrop_frame");
    g_host_backdrop_dim = dim.empty() ? 0 : std::clamp(std::atoi(dim.c_str()), 0, 100);
    g_host_backdrop_frame = frame.empty() || std::atoi(frame.c_str()) != 0 ? 1 : 0;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_settings_seen != msa::settings_version()) read_settings();
}

void install() {
    const std::string path = msa::next_to_exe("backdrop.bmp");
    if (path.size() < sizeof(g_host_backdrop_path)) std::memcpy(g_host_backdrop_path, path.c_str(), path.size() + 1u);
}

void changed(bool on) {
    g_host_backdrop = on ? 1 : 0;
}

}  // namespace

MSA_LIVE_FEATURE(backdrop, "backdrop", nullptr, install, frame, changed);
