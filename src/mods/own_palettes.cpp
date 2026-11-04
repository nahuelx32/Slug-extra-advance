// Palettes of their own for things that share one with others in the game, so that they can have other colors. The ROM has the same colors under other ids that no code asks for,
// so they get those, and palettes.txt can change them alone. Until then they look the same. An actor asks for a palette with 0x08003DBC(actor, id, flags), which finds it or loads
// it in a slot. See "Who has which palette" in CLAUDE.md.
#include "mods.h"

namespace {

constexpr std::uint32_t kAskForPalette = 0x08003DBCu;

// Where a request returns to says who asks.
struct Own {
    std::uint32_t returns_to, palette;
};
constexpr Own kOwn[] = {
    {0x0804C629u, 0x017u},  // Every kind of tank, which asks for the soldiers' 006 here. Their lists in the ROM say 017.
    {0x0802CEFFu, 0x04Du},  // The mine, which asks for 04A here, as bullets and other small things do.
};

void palette_asked(std::uint32_t) {
    for (const Own& own : kOwn) {
        if (g_cpu.R[14] == own.returns_to) g_cpu.R[1] = own.palette;
    }
}

void install() {
    msa::before(kAskForPalette, palette_asked);
}

}  // namespace

MSA_FEATURE(own_palettes, "own_palettes", nullptr, install, nullptr);
