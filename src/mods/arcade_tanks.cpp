// The tanks that came only with a card, in the levels themselves, for the arcade's modes, as the player placed them on 2026-12-15: the normal one in Mission 1, the red one in 2, the
// walker in 3, the black one in 4 and the black or the red one, by chance, in 5. Each where the game has its one tank of that mission. With two players there are two of them, the
// second in other colors, and the game's limit of one a mission is gone. See CLAUDE.md, "The tanks of the arcade's modes".
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kType = 4u, kParent = 0x14u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kGroup = 0xC5u, kInherited = 0xC4u, kData = 0xCCu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerData = 0x020001CCu, kManagerPlays = 0x08009319u, kStepCounter = 0x03002B00u, kCameraX = 0x0300443Au;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu, kNewMission = 0x080125B8u, kLevelLoads = 0x08009090u;
// 0x08009A10 says if a free tank can start, one a mission by the word at 0x03002294, and 0x0801CEBC is that start, type 0 of the levels' scripts.
constexpr std::uint32_t kOneMore = 0x08009A10u, kTankStarts = 0x0801CEBCu;
// 0x0801CB24 has just said what a tank is: its data +0x48 is the way its gun first points, 6 for the red one, with which 0x0801CCFC also has the gun turn the other way. With 0 it
// is as the normal one's.
constexpr std::uint32_t kTankIsChosen = 0x0801CD22u, kGunWay = 0x48u;
constexpr std::uint32_t kNewActor = 0x080041E0u, kNoActor = 0x020004E0u, kObjectsParent = 0x020001D0u, kInTheAir = 0x03004460u, kSetType = 0x0805BBC4u, kPlaceBody = 0x08009F20u;
constexpr std::uint32_t kVehicleCodeFirst = 0x0801BC00u, kVehicleCodeEnd = 0x08024000u;

constexpr std::uint32_t kRedCard = 4u, kBlackCard = 5u, kWalkerCard = 6u;
enum class Tank { Normal, Red, Black, Walker };

// Kept in memory that a saved state brings: what Mission 5 has this time, 0 until it is asked, 1 red and 2 black; the second tank; whose it is, 0, 1 or 2, for the next part, where
// what one rides is made again; and where the first one of this part started, until the second one is made.
constexpr std::uint32_t kKept = 0x0200FB90u, kChance = kKept, kSecondTank = kKept + 4u, kSecondTankIs = kKept + 8u, kStartX = kKept + 0xCu, kStartY = kKept + 0x10u, kWaits = kKept + 0x14u;
constexpr int kApart = 56, kNearView = 420;

// How the red tank moves, which the player's palettes.txt has in the arcade's yellow: its record at 0x0807FFBC, all in 16.16, how fast it goes ahead and back, how fast it would
// end up falling, to which its speed goes a 64th of the way each step, and how fast it leaves the ground. The game's is only a bit quicker than the normal one and jumps no higher.
// The arcade's, measured in the player's clip of 2026-12-22: 4 pixels a step, and 67 up, there and back in 20 steps, where the game's goes 37 in the same. The normal one's is the
// arcade's already. In the ROM's copy in memory, and not a record of its own, as the tank's code goes by this place to know the red one (0x0801E034, 0x0801E086).
constexpr std::uint32_t kRomBase = 0x08000000u, kRedMoves = 0x0807FFBCu;
constexpr std::uint32_t kGameMoves[] = {0x00030000u, 0x00030000u, 0xFFCCCD00u, 0x00089FF8u};
constexpr std::uint32_t kArcadeMoves[] = {0x00040000u, 0x00040000u, 0xFFA33334u, 0x000F999Au};
bool g_moves_changed = true;

// The Slug Gunner's second jump, by the flame at its back, which the GBA has written whole and asks for nowhere (read from the ROM, and the same as the arcade's, pixel for pixel,
// in the player's clip of 2026-12-27): 0x080221C4 takes one off the count of them it has, data +0x3C, which its feet on the ground put at 1, plays its sound, 148, and sets
// data +0x47 to 10, by which each step (0x08022394), while jump is held, its weight is nothing and its speed goes half of the way to 6 pixels up. The arcade does it by itself, with
// the button still held, on the last step that it would rise. Its state from then on, 0x08022210, does what that of rising does, so that one's own step goes on after this.
// Firing the cannon in the air, 0x0802206C, goes by the same count, and there its state stays. slugs.cpp draws the flame.
constexpr std::uint32_t kWalkerRises = 0x08021FD8u, kWalkerFires = 0x0802206Cu, kPushed = 0x08022211u, kSecondJumps = 0x3Cu, kPushes = 0x47u, kNewPresses = 0x3Eu, kPressMask = 0x40u, kRidesIt = 0xCu;
constexpr std::uint32_t kButtonsOf = 0x080031F8u, kRisesAt = 0xCu, kPlaySong = 0x08002F4Cu, kPushSong = 148u, kJumpHeld = 0x20u, kPushSteps = 10u;
constexpr std::int32_t kNearTheTop = 0x10000;

bool g_on = false;

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

constexpr std::uint32_t kReturnsHere = 0xF0000001u;
std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[3] = r3;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

Tank tank_here() {
    // MSA_TANK=0 to 3, for tests: this one everywhere.
    static const char* const asked = std::getenv("MSA_TANK");
    if (asked != nullptr) return static_cast<Tank>(std::atoi(asked));
    switch (msa::read8(msa::read32(kManagerData) + 6u)) {
        case 1u: return Tank::Red;
        case 2u: return Tank::Walker;
        case 3u: return Tank::Black;
        case 4u:
            if (msa::read32(kChance) == 0u) msa::write32(kChance, 1u + ((msa::read32(kStepCounter) * 2654435761u) >> 31u));
            return msa::read32(kChance) == 1u ? Tank::Red : Tank::Black;
        default: return Tank::Normal;
    }
}

bool one_more(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

void tank_is_chosen(std::uint32_t) {
    if (g_on && msa::read8(g_cpu.R[5] + kGunWay) == 6u) write8(g_cpu.R[5] + kGunWay, 0u);
}

bool is_vehicle(std::uint32_t actor) {
    if (actor == 0u) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    return state >= kVehicleCodeFirst && state < kVehicleCodeEnd;
}

void tank_starts(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || msa::room_now() != 0 || actor == msa::read32(kSecondTank)) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::write32(kStartX, static_cast<std::uint32_t>(s16(body + kBodyX)));
    msa::write32(kStartY, static_cast<std::uint32_t>(s16(body + kBodyY)));
    msa::write32(kWaits, 1u);
}

// The top of the floor under a place, or a height nothing has.
int floor_under(int x, int y) {
    for (int down = -8; down < 120; ++down) {
        if (msa::map_flags_at(x, y - down) != 0u) return y - down;
    }
    return -10000;
}

// A place for the second one, on a floor as high as the first one's all the way there: ahead of it, or behind.
bool place_beside(int* x, int y) {
    const int floor = floor_under(*x, y);
    for (const int side : {-1, 1}) {
        bool same = floor != -10000;
        for (int along = 8; along <= kApart + 24 && same; along += 8) same = std::abs(floor_under(*x + side * along, y) - floor) <= 12;
        if (!same || *x + side * kApart < 40) continue;
        *x += side * kApart;
        return true;
    }
    *x += 24;
    return false;
}

void step(std::uint32_t) {
    if (!g_on || msa::read32(kLevelManager + kState) != kManagerPlays) return;
    const std::uint32_t second = msa::read32(kSecondTank);
    if (second != 0u && is_vehicle(second)) {
        // Whoever rides it has it in the next part.
        const std::uint32_t is = msa::soldier_vehicle(0) == second ? 1u : msa::soldier_vehicle(1) == second ? 2u : 0u;
        if (is != msa::read32(kSecondTankIs)) msa::write32(kSecondTankIs, is);
    } else {
        const std::uint32_t is = msa::read32(kSecondTankIs), rides = is != 0u ? msa::soldier_vehicle(static_cast<int>(is) - 1) : 0u;
        if (rides != 0u) msa::write32(kSecondTank, rides);
        else if (second != 0u) msa::write32(kSecondTank, 0u);
    }
    if (msa::read32(kWaits) == 0u || !msa::second_in_game() || msa::second_soldier() == 0u) return;
    int x = static_cast<std::int32_t>(msa::read32(kStartX));
    const int y = static_cast<std::int32_t>(msa::read32(kStartY));
    if (std::abs(x - s16(kCameraX) - 120) > kNearView) return;
    msa::write32(kWaits, 0u);
    place_beside(&x, y);
    const std::uint32_t actor = guest_call(kNewActor, kObjectsParent, kTankStarts | 1u, 0u);
    if (actor == kNoActor) return;
    write16(actor + kType, 0u);
    guest_call(kSetType, actor);
    write8(actor + kGroup, 0xFFu);
    write8(actor + kInherited, 0u);
    guest_call(kPlaceBody, msa::read32(actor + kBody), kInTheAir, static_cast<std::uint32_t>(x) << 16, static_cast<std::uint32_t>(y) << 16);
    write16(msa::read32(actor + kData), 0u);
    msa::write32(kSecondTank, actor);
    msa::write32(kSecondTankIs, 0u);
    std::fprintf(stderr, "[msa] arcade tanks: a second one at %d,%d, actor %08X\n", x, y, actor);
}

void level_loads(std::uint32_t) {
    msa::write32(kWaits, 0u);
    msa::write32(kSecondTank, 0u);
}

void mission_starts(std::uint32_t) {
    if (g_cpu.R[0] != kPlayer) return;
    for (std::uint32_t word = kKept; word <= kWaits; word += 4u) msa::write32(word, 0u);
}

// ----- The second one's colors: its own palettes as they are on the screen, a little bluer, in the last of the palettes past the hardware's (palette_slots.cpp keeps off those).

constexpr std::uint32_t kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kTankPalettes[] = {0x120u, 0x121u, 0x122u, 0x123u, 0x124u, 0x125u, 0x126u, 0x127u, 0x128u, 0x129u, 0x131u, 0x132u, 0x133u};
struct Tint {
    std::uint32_t id, source;
    unsigned used;
};
Tint g_tints[msa::kTintPalettes];
unsigned g_tint_steps = 0u;

void color_tint(std::uint32_t index) {
    const std::uint32_t from = msa::palette_colors(g_tints[index].source), to = msa::palette_colors(msa::kFirstTintPalette + index);
    for (std::uint32_t entry = 0u; entry < 16u; ++entry) {
        write16(to + entry * 2u, msa::second_tank_color(msa::read16(from + entry * 2u)));
    }
}

void palettes_sent(std::uint32_t) {
    ++g_tint_steps;
    for (std::uint32_t index = 0u; index < msa::kTintPalettes; ++index) {
        if (g_tints[index].id != 0u && g_tint_steps - g_tints[index].used < 120u) color_tint(index);
    }
}

// Each step of the walker as it rises.
void walker_rises(std::uint32_t pc) {
    const std::uint32_t walker = g_cpu.R[0], data = msa::read32(walker + kData);
    const auto rises = static_cast<std::int32_t>(msa::read32(msa::read32(walker + kBody) + kRisesAt));
    if (!g_on || rises < 0 || rises >= kNearTheTop || msa::read8(data + kSecondJumps) == 0u) return;
    const std::uint32_t buttons = guest_call(kButtonsOf, msa::read8(data + kRidesIt));  // New, and then held.
    if ((msa::read16(buttons + 2u) & kJumpHeld) == 0u) return;
    for (const std::uint32_t presses : {kNewPresses, kPressMask}) write16(data + presses, msa::read16(data + presses) & ~kJumpHeld);
    write8(data + kSecondJumps, msa::read8(data + kSecondJumps) - 1u);
    write8(data + kPushes, kPushSteps);
    guest_call(kPlaySong, kPushSong);
    if (pc == kWalkerRises) msa::write32(walker + kState, kPushed);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_moves_changed) return;
    g_moves_changed = false;
    std::uint8_t* const at = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (kRedMoves - kRomBase);
    for (std::uint32_t byte = 0u; byte < 16u; ++byte) at[byte] = static_cast<std::uint8_t>((g_on ? kArcadeMoves : kGameMoves)[byte / 4u] >> (byte % 4u * 8u));
}

void changed(bool on) {
    g_on = on;
    g_moves_changed = true;
}

void install() {
    msa::replace("one_more_tank", kOneMore, one_more);
    msa::before(kWalkerRises, walker_rises);
    msa::before(kWalkerFires, walker_rises);
    msa::before(kTankStarts, tank_starts);
    msa::before(kTankIsChosen, tank_is_chosen);
    msa::before(kUpdateButtons, step);
    msa::before(kLevelLoads, level_loads);
    msa::before(kNewMission, mission_starts);
    msa::before(kSendPalettes, palettes_sent);
}

}  // namespace

int msa::tank_card(std::uint32_t card) {
    if (!g_on || card < kRedCard || card > kWalkerCard || msa::room_now() != 0) return -1;
    const Tank tank = tank_here();
    return (card == kRedCard && tank == Tank::Red) || (card == kBlackCard && tank == Tank::Black) || (card == kWalkerCard && tank == Tank::Walker) ? 1 : 0;
}

std::uint32_t msa::second_tank_color(std::uint32_t color) {
    const int r = static_cast<int>(color & 31u), g = static_cast<int>(color >> 5u & 31u), b = static_cast<int>(color >> 10u & 31u), light = (r + g + b) / 3;
    const int red = r * 72 / 100, green = g * 92 / 100, blue = std::min(31, std::max(b, light) * 122 / 100);
    return static_cast<std::uint32_t>(red | green << 5 | blue << 10);
}

std::uint32_t msa::tinted_palette(std::uint32_t actor, std::uint32_t slot) {
    const std::uint32_t tank = g_on ? msa::read32(kSecondTank) : 0u;
    if (tank == 0u || actor == 0u || (actor != tank && msa::read32(actor + kParent) != tank)) return slot;
    const std::uint32_t id = msa::palette_id(slot);
    if (std::find(std::begin(kTankPalettes), std::end(kTankPalettes), id) == std::end(kTankPalettes)) return slot;
    std::uint32_t index = 0u;
    for (std::uint32_t i = 0u; i < msa::kTintPalettes; ++i) {
        if (g_tints[i].id == id) {
            index = i;
            break;
        }
        if (g_tints[i].used < g_tints[index].used) index = i;
    }
    const bool fresh = g_tints[index].id != id || g_tints[index].source != slot;
    g_tints[index] = {id, slot, g_tint_steps};
    if (fresh) color_tint(index);
    return msa::kFirstTintPalette + index;
}

MSA_LIVE_FEATURE(arcade_tanks, "arcade_tanks", nullptr, install, frame, changed);
