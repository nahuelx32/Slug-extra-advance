// The game's own sound in stereo. The game's songs pan their voices, the drums most of all, and its sound engine (m4a) mixes a right and a left
// from each voice's two volumes. But the game sends only the right mix, to both sides (SOUNDCNT_H 0x030E, and no DMA for the other FIFO), so on a
// GBA the pan only made a voice louder or quieter. The framework's cleaner mixer, better_sound, renders both mixes from the same voices, and with
// this each goes to its side of the host. Nothing of the game changes. Without better_sound, or until that mixer has checked itself, it is mono.
#include "mods.h"

#include "gba_audio.h"
#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

// Every frame: there is no machine yet when features install.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    gbarecomp::active_bus()->audio().set_shadow_stereo(true);
}

void changed(bool on) {
    gba::GbaBus* bus = gbarecomp::active_bus();
    if (!on && bus) bus->audio().set_shadow_stereo(false);
}

}  // namespace

MSA_LIVE_FEATURE(stereo, "stereo", nullptr, nullptr, frame, changed);
