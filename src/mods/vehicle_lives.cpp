// The Sarubia takes as much as in the arcade: some 60 to 80 bullets of the pistol there, by the Namu wiki, and 40 on the GBA, in Normal and in Hard alike. So 60 in Normal and
// 80 in Hard, where a bullet is 10 of life. The other vehicles are already as there (ARCADE_NOTES.md, "How much the vehicles take"). One of the modes' rules, by
// msa::arcade_enemies, for each one as it is made: one that is there already keeps the life it has.
#include "mods.h"

#include <cstdint>

#include "runtime_bus_bridge.h"

namespace {

// As a Sarubia is made, 0x0802E090 gives its life by the rank, from the table at 0x083D1F98, and this is where it comes back with it in r0, to be written.
constexpr std::uint32_t kSarubiaLife = 0x0805847Eu, kRank = 0x030047C0u, kHard = 8u;

void sarubia_life(std::uint32_t) {
    if (!msa::arcade_enemies()) return;
    const std::uint32_t life = g_cpu.R[0] & 0xFFFFu;
    g_cpu.R[0] = msa::read8(kRank) >= kHard ? life * 2u : life * 3u / 2u;
}

void install() { msa::before(kSarubiaLife, sarubia_life); }

}  // namespace

MSA_FEATURE(vehicle_lives, "vehicle_lives", nullptr, install, nullptr);
