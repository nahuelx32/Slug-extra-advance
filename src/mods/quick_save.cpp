// Saving takes no time. The game's 0x080085C0, asked by Base Camp's SAVE and on the way out, and the two that delete and copy a file, first fade the music out and
// wait for it, 48 vertical blanks (0x08002E68), then write the 12 blocks of a file, each with the wait of the cartridge's chip, 137 lines whether it is ready or
// not (0x0807357C, with 1 in its third argument), and then fade the music in again. Nothing moves on the screen in all that time, about a second. Here the music
// goes on, and each block is over as soon as the chip says so, which is at once.
#include "mods.h"

namespace {

constexpr std::uint32_t kFadesOutAndWaits = 0x08002E68u, kFadesIn = 0x08002E28u, kWritesBlock = 0x0807357Cu;
// Where the calls of the three that save return to.
constexpr std::uint32_t kSavesFirst = 0x08008548u, kSavesEnd = 0x080085F0u;

bool music_goes_on(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[14] < kSavesFirst || cpu->R[14] >= kSavesEnd) return false;
    msa::guest_return(cpu);
    return true;
}

void install() {
    msa::replace("quick_save_out", kFadesOutAndWaits, music_goes_on);
    msa::replace("quick_save_in", kFadesIn, music_goes_on);
    msa::before(kWritesBlock, [](std::uint32_t) { g_cpu.R[2] = 0u; });
}

}  // namespace

MSA_FEATURE(quick_save, "quick_save", nullptr, install, nullptr);
