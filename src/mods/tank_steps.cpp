// The tank's way up the steps of Mission 3 part 0, 24 pixels tall. The game's map has things for the tank there that do not work. Strips of tiles lie one row over the upper
// floors and go on over the low floors. They are solid only for what goes up or right, so a wheel that lands on one while moving right stays on top of it, and a wall above
// them stops the rear wheel at the top of a jump, so the tank stays there as long as right is held. A wheel that lands past a strip leaves the tank leaning on the step. So,
// for the tank alone, there is a ramp up to each upper floor, as the slopes of Mission 1 are written, with no strips or walls. People and enemies keep the map as it was.
// See "The tank on the steps" in CLAUDE.md.
#include "mods.h"

namespace {

constexpr std::uint32_t kLevelRegions = 0x08098640u;
constexpr std::uint32_t kFirstLayerRegions = 0x03002BC0u;
constexpr std::uint32_t kMovingActor = 0x030045B8u;
constexpr std::uint32_t kActorType = 4u;
constexpr std::uint32_t kTankType = 0x77u;
constexpr int kWorldHeight = 512;

// Where the upper floor ends, and to which side the ramp goes down from there. The two the player reported go up to the right. The one in the middle stops a tank coming back.
struct Step {
    int top, side;
};
constexpr Step kSteps[] = {{1368, -1}, {1472, 1}, {1640, -1}};

constexpr int kFirstColumn = 1320, kRampLength = 48, kHighWall = 40;
constexpr int kFirstRampRow = 24, kLastRampRow = 40, kStripRow = 48, kHighWallFirstRow = 56, kHighWallLastRow = 88;
// Together, 16 pixels wide and 8 tall. The lowest bit is the slope that goes down to the right.
constexpr std::uint32_t kSlopeLow = 0x00E8u, kSlopeHigh = 0x00ECu;

bool g_on = false;

// At the end of 0x08000EC4, which reads the map: r7 has the word, r12 the x and r5 the row from the top.
void map_word(std::uint32_t) {
    if (!g_on || msa::read32(kFirstLayerRegions) != kLevelRegions) return;
    const int x = static_cast<int>(g_cpu.R[12] & 0xFFFFu) & ~7;
    const int y = (kWorldHeight - 1 - static_cast<int>(g_cpu.R[5] & 0xFFFFu)) & ~7;
    if (x < kFirstColumn || y < kFirstRampRow || y > kHighWallLastRow) return;
    if (msa::read32(msa::read32(kMovingActor) + kActorType) != kTankType) return;
    if (y == kStripRow) {
        g_cpu.R[7] = 0u;
        return;
    }
    for (const Step& step : kSteps) {
        const int from_top = (x - step.top) * step.side;
        if (from_top < 0 || from_top > kRampLength) continue;
        if (y >= kHighWallFirstRow) {
            if (from_top == kHighWall) g_cpu.R[7] = 0u;
        } else {
            // A pair of tiles in each row, from the low floor's top, 24, to the upper floor's, 48, and then what the game has.
            const int high = 8 + (kLastRampRow - y) * 2;
            const std::uint32_t bit = step.side > 0 ? 1u : 0u;
            if (from_top == high) g_cpu.R[7] = kSlopeHigh | bit;
            else if (from_top == high + 8) g_cpu.R[7] = kSlopeLow | bit;
            else if (y < kLastRampRow || from_top > 0) g_cpu.R[7] = 0u;
        }
        return;
    }
}

void install() {
    msa::before(0x08000F64u, map_word);
}

void changed(bool on) {
    g_on = on;
}

}  // namespace

MSA_LIVE_FEATURE(tank_steps, "tank_steps", nullptr, install, nullptr, changed);
