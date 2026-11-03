// The game slows down where the GBA's CPU runs out of time, in scenes with many objects. This gives it more: its
// instructions take a quarter of the time against the screen, the sound and the timers, which keep their real
// rate, so the game's speed stays the same and only the slowdowns go. It does not change what the game does: its
// logic still waits for the screen. MSA_DISABLE=overclock runs at the GBA's speed.
#include "mods.h"

extern "C" std::uint32_t g_runtime_cpu_shift;

namespace {

void install() {
    g_runtime_cpu_shift = 2u;
}

}  // namespace

MSA_FEATURE(overclock, "overclock", nullptr, install, nullptr);
