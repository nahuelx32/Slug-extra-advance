// For testing: MSA_WARP=mission:part goes straight there the first time the game loads a level, whatever
// was chosen in its menus. Both count from 0, as the game's tables do: see the list in CLAUDE.md.
#include "mods.h"

#include <cstdio>
#include <cstdlib>

namespace {

// 0x08009090 reads the mission from 0x0300228A and the part from 0x0300228B: the top bytes of this word.
constexpr std::uint32_t kMissionWord = 0x03002288u;

int g_mission = -1;
int g_part = 0;

void load_level(std::uint32_t) {
    if (g_mission < 0) return;
    const std::uint32_t kept = msa::read32(kMissionWord) & 0xFFFFu;
    msa::write32(kMissionWord, kept | static_cast<std::uint32_t>(g_mission) << 16 | static_cast<std::uint32_t>(g_part) << 24);
    g_mission = -1;
}

void install() {
    const char* warp = std::getenv("MSA_WARP");
    if (warp && std::sscanf(warp, "%d:%d", &g_mission, &g_part) == 2) msa::before(0x08009090u, load_level);
}

}  // namespace

MSA_FEATURE(warp, "warp", nullptr, install, nullptr);
