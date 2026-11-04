// Cleaner sound from the same music. The GBA mixes the game's samples into 8 bits, and the framework has a mixer that renders
// the same sound engine (m4a, or MP2K) again without that limit, checking itself against the real mix and going back to it if
// they differ. It only runs at 65536 Hz, which the game never asks for: it leaves SOUNDBIAS at its default, 32768 Hz. The
// square and noise channels are the same either way.
#include "mods.h"

#include "gba_audio.h"
#include "gba_bus.h"
#include "gba_io.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kSoundBias = 0x088u;
constexpr std::uint16_t kResolution = 0xC000u, kResolution65536 = 0x4000u;

// Every frame, as a saved state brings its own back.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    gba::GbaBus* bus = gbarecomp::active_bus();
    bus->audio().set_shadow_enabled(true);
    const std::uint16_t bias = bus->audio().debug_soundbias();
    if ((bias & kResolution) != kResolution65536) bus->io().write16(kSoundBias, static_cast<std::uint16_t>((bias & ~kResolution) | kResolution65536));
}

// The game's own mix, at the rate it leaves.
void changed(bool on) {
    gba::GbaBus* bus = gbarecomp::active_bus();
    if (on || !bus) return;
    bus->audio().set_shadow_enabled(false);
    bus->io().write16(kSoundBias, static_cast<std::uint16_t>(bus->audio().debug_soundbias() & ~kResolution));
}

}  // namespace

MSA_LIVE_FEATURE(sound, "better_sound", nullptr, nullptr, frame, changed);
