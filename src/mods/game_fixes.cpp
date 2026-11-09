// Small fixes to things that come with the game, each where it was found. Off, the game as it is.
//
// The way out at the foot of the stairs of Mission 5 part 10, at x 284 y 13. Once touched, a way out (type 0x70, state 0x0805AF61) walks the player to its x and
// leaves when the feet are in a smaller box, data +4 to +0xA: x -4, y 0, width 8, height 100, from its place, with Y up. The stairs end at y 9, 4 rows under it,
// so the player never got in and it left by its timer, 60 steps after the touch, after going back and forth past x 284 (see the ways out in CLAUDE.md). Here
// that box starts 8 rows lower, in that part alone.
#include "mods.h"

namespace {

constexpr std::uint32_t kLevelManager = 0x02000100u, kActorData = 0xCCu, kLoadedMission = 6u, kLoadedPart = 7u;
constexpr std::uint32_t kStairsMission = 4u, kStairsPart = 10u;
// 0x0805AFA4, from the way out's state, tests its box for the first player and leaves if it is in.
constexpr std::uint32_t kWayOutTest = 0x0805AFA4u;
constexpr std::uint32_t kBoxPlace = 4u, kBoxSize = 8u;
constexpr std::uint32_t kGameBoxPlace = 0x0000FFFCu, kGameBoxSize = 0x00640008u;  // x -4, y 0; width 8, height 100.
constexpr std::uint32_t kLowerBoxPlace = 0xFFF8FFFCu, kLowerBoxSize = 0x006C0008u;  // x -4, y -8; width 8, height 108.

bool g_on = false;

void way_out_tested(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t manager = msa::read32(kLevelManager + kActorData);
    if (msa::read8(manager + kLoadedMission) != kStairsMission || msa::read8(manager + kLoadedPart) != kStairsPart) return;
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kActorData);
    if (msa::read32(data + kBoxPlace) != kGameBoxPlace || msa::read32(data + kBoxSize) != kGameBoxSize) return;
    msa::write32(data + kBoxPlace, kLowerBoxPlace);
    msa::write32(data + kBoxSize, kLowerBoxSize);
}

void install() {
    msa::before(kWayOutTest, way_out_tested);
}

void changed(bool on) {
    g_on = on;
}

}  // namespace

MSA_LIVE_FEATURE(game_fixes, "game_fixes", nullptr, install, nullptr, changed);
