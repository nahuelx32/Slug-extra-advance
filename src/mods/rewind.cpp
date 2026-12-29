// The rewind, as one more thing of the game and not a tool of tests (the player's wish of 2026-12-29). Held, its button goes back through what was seen, picture by picture and quicker the
// longer it is held, with the music going on under it, and the game goes on from where it is let go. The runtime does it (patches/0032-a-smooth-rewind.patch), up to [debug]
// rewind_seconds. Here is when it can: with a level playing, as far back as the start of that mission, and not from the pause or a menu. interface.cpp draws what goes over it.
#include "mods.h"

extern "C" int host_pad_input_held(const char* name);
extern "C" int host_key_held(const char* name);

namespace {

constexpr std::uint32_t kManagerState = 0x02000108u, kManagerFree = 0x080040A9u, kPartComesIn = 0x08009281u, kPaused = 0x0300220Eu;

bool g_on = true, g_in_level = false;
std::string g_key = "1", g_pad = "lt";

bool held() {
    return (!g_key.empty() && host_key_held(g_key.c_str())) || (!g_pad.empty() && host_pad_input_held(g_pad.c_str()));
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    const std::uint32_t manager = msa::read32(kManagerState);
    if (manager == kManagerFree) g_in_level = false;
    else if (!g_in_level && manager >= kPartComesIn) {
        g_in_level = true;
        gbarecomp::g_runtime_rewind.starts_here = true;
    }
    gbarecomp::g_runtime_rewind.on = g_on && g_in_level && msa::read16(kPaused) == 0u;
}

void changed(bool on) {
    g_on = on;
    if (!on) gbarecomp::g_runtime_rewind.on = false;
}

void install() {
    const std::string key = msa::setting("game.rewind_key"), pad = msa::setting("game.rewind_pad");
    if (!key.empty()) g_key = key == "none" ? "" : key;
    if (!pad.empty()) g_pad = pad == "none" ? "" : pad;
    gbarecomp::g_runtime_rewind.on = false;
    gbarecomp::g_runtime_rewind.held = held;
    gbarecomp::g_runtime_rewind.draw = msa::draw_rewind;
    gbarecomp::g_runtime_rewind.steps_shown = msa::steps_shown;
}

}  // namespace

std::string msa::rewind_button(bool pad) { return pad ? g_pad : g_key; }

void msa::set_rewind_button(bool pad, const std::string& name) {
    std::string& kept = pad ? g_pad : g_key;
    if (kept == name) return;
    kept = name;
    save_setting(pad ? "game.rewind_pad" : "game.rewind_key", name.empty() ? "none" : name);
}

MSA_LIVE_FEATURE(rewind, "rewind", nullptr, install, frame, changed);
