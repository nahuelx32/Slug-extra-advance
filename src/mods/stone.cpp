// The stone, a bomb of the arcade that the GBA has not: as much damage as a grenade, but it does not blow up. Feature stone. Its item is a rock with an S.
//
// The game has room for it: of the four kinds of bomb that a soldier throws, 0x0807ED0C, the fourth is empty, and so is what its kind of item 23 gives,
// which no level has. The fourth kind starts as a grenade, so it leaves the hand and flies as one: the clip of Metal Slug 3 has the same arc as the GBA's
// grenade. From the first floor it touches on it hurts nobody, blinks, and bounces three times, lower each time as it falls from lower, with some dust, as
// measured in the player's clips of 2026-12-23. What it does on hitting someone is not in them: here it bounces back off them. A fat soldier's is a big one,
// which goes the same way, with the pictures and the dust of fat_weapons.cpp.
#include <cstdint>

#include "enemy_sheets.h"

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kRomBase = 0x08000000u, kReturnsHere = 0xF0000001u, kState = 8u, kFlip = 0x27u, kPriority = 0x2Fu, kBody = 0xA4u, kData = 0xCCu;
constexpr std::uint32_t kSpeedX = 8u, kSpeedY = 0xCu, kBodyX = 0x16u, kBodyY = 0x1Au, kTouched = 0x80u;
constexpr std::uint32_t kSteps = 0x03002B00u;

// What each kind of bomb starts as, and what is said as it is taken, a u16 each, where the fourth has 0, which would be the title's music.
constexpr std::uint32_t kBombs = 0x0807ED0Cu, kGrenadeStarts = 0x08017B85u, kVoices = 0x0807EE8Cu, kStone = 3u, kGrenade = 1u;
// The kinds of item, 16 bytes each, and the function that gives a soldier a kind of bomb, 0x080591F4(player, kind), with that line in r4.
constexpr std::uint32_t kItems = 0x083E0B1Cu, kItemSize = 16u, kItemOfGrenades = 16u, kItemOfStones = 23u, kGivesBombs = 0x080591F4u, kItemKind = 0x14u;
constexpr std::uint32_t kItemFirst = 0x08058780u, kItemEnd = 0x0805A600u, kItemTaken = 0x0805A59Du;

// A grenade in the air, 0x08017C88(actor): its data has whose it is at +0, if it is off that one's count at +0x18 and its kind at +0x19. Past those, this
// file's: how far it has turned, its bounces, and whether it hurts no more.
constexpr std::uint32_t kFlies = 0x08017C88u, kOffTheCount = 0x18u, kKind = 0x19u, kTurn = 0x40u, kBounces = 0x41u, kSpent = 0x42u;
constexpr std::uint32_t kTestsHit = 0x0805E018u, kMoves = 0x0800FB98u, kWhatItTouched = 0x030045A1u, kAnimates = 0x0801162Cu, kFarAway = 0x0802A708u, kOneLess = 0x08017B04u, kGoes = 0x08004334u;
// The way of what it touched, 256 a turn: a floor's is up, 64, give or take a slope.
constexpr int kUp = 64, kSlope = 28;
constexpr std::int32_t kFastestFall = static_cast<std::int32_t>(0xFFF05398u);  // The grenade's: each step a 16th of the way to it, and a 16th less sideways.
// How many times it bounces, each as fast as it came down, and how fast it goes up off whoever it hits, in 256ths of a pixel.
constexpr std::uint32_t kMostBounces = 3u, kFirstPicture = 6u;
constexpr int kOffSomeone = 1410;

// Its hits are the grenade's and the one with its card, in a place of their own, where the ROM has nothing, for the rest to tell them apart.
constexpr std::uint32_t kGrenadeHits[] = {0x0807F360u, 0x0807F3A8u}, kOurHits = 0x087E9000u, kRecordSize = 0x18u, kCard = 0x1Bu;
constexpr std::uint32_t kDustDepth = 0xE000u;

bool g_loaded = false, g_written = false, g_says_its_name = false;
msa::Sheet g_sheet;

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
std::uint8_t* rom_at(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }

void copy_rom(std::uint32_t from, std::uint32_t to, std::uint32_t size) {
    for (std::uint32_t at = 0u; at < size; ++at) rom_at(to)[at] = rom_at(from)[at];
}

// In the runtime's copy of the ROM in memory, on the first frame. The fourth kind's voice is the grenade's.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_written) return;
    g_written = true;
    copy_rom(kBombs + kGrenade * 4u, kBombs + kStone * 4u, 4u);
    copy_rom(kVoices + kGrenade * 2u, kVoices + kStone * 2u, 2u);
    copy_rom(kItems + kItemOfGrenades * kItemSize, kItems + kItemOfStones * kItemSize, kItemSize);
    for (std::uint32_t with = 0u; with < 2u; ++with) copy_rom(kGrenadeHits[with], kOurHits + with * kRecordSize, kRecordSize);
}

// The item's line is the grenades', so that is what it gives, but for its place in the table. Riding, it is for the vehicle, which knows nothing of stones.
void gives_bombs(std::uint32_t) {
    if (g_cpu.R[4] != kItems + kItemOfStones * kItemSize || msa::is_under_water()) return;  // There all are the water's (abilities.cpp).
    if (msa::soldier_vehicle(msa::second_is_the_player() ? 1 : 0) != 0u) return;
    g_cpu.R[1] = kStone;
    g_says_its_name = true;
}

bool is_stone(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    return (state == (kFlies | 1u) || state == kGrenadeStarts) && msa::read8(msa::read32(actor + kData) + kKind) == kStone;
}

void no_longer_counts(std::uint32_t actor, std::uint32_t data) { guest_call(kOneLess, actor, msa::read8(data), data + kOffTheCount); }

void raises_dust(std::uint32_t actor, std::uint32_t body) {
    if (msa::fat_stone_touches(actor)) return;
    if (g_loaded) msa::sheet_effect(g_sheet, "dust", s16(body + kBodyX), s16(body + kBodyY), msa::read8(actor + kPriority) & 3, kDustDepth, 1);
}

bool stone_flies(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    if (msa::read8(data + kKind) != kStone) return false;
    if (msa::read8(data + kSpent) == 0u && (guest_call(kTestsHit, actor, kOurHits + (msa::card_helps(kCard, true) ? kRecordSize : 0u)) & 0xFFFFu) != 0u) {
        write8(data + kSpent, 1u);
        write8(data + kBounces, 1u);
        no_longer_counts(actor, data);
        msa::play_sound("stone hits");
        msa::write32(body + kSpeedX, static_cast<std::uint32_t>(-static_cast<std::int32_t>(msa::read32(body + kSpeedX)) / 2));
        msa::write32(body + kSpeedY, static_cast<std::uint32_t>(kOffSomeone) << 8u);
    }
    std::int32_t across = static_cast<std::int32_t>(msa::read32(body + kSpeedX)), up = static_cast<std::int32_t>(msa::read32(body + kSpeedY));
    const bool left = across < 0;
    guest_call(kMoves, actor);
    bool over = false;
    if ((msa::read8(actor + kFlip) & kTouched) != 0u) {
        const int way = msa::read8(kWhatItTouched);
        if (way > kUp - kSlope && way < kUp + kSlope) {
            const std::uint32_t bounces = msa::read8(data + kBounces);
            if (msa::read8(data + kSpent) == 0u) msa::play_sound("stone hits");
            raises_dust(actor, body);
            write8(data + kSpent, 1u);
            no_longer_counts(actor, data);
            over = bounces >= kMostBounces;
            up = -up;
            write8(data + kBounces, bounces + 1u);
        } else if (way > 192 - kSlope && way < 192 + kSlope) {
            up = -up / 4;
        } else {
            across = -across / 2;
        }
    }
    up += (kFastestFall - up) >> 4;
    across -= across / 16;
    msa::write32(body + kSpeedX, static_cast<std::uint32_t>(across));
    msa::write32(body + kSpeedY, static_cast<std::uint32_t>(up));
    write8(data + kTurn, msa::read8(data + kTurn) + (left ? 7u : 1u));
    // It blinks once it is spent: a step yes and a step no.
    if (!over && (msa::read8(data + kSpent) == 0u || (msa::read16(kSteps) & 1u) != 0u)) guest_call(kAnimates, actor);
    if (over || guest_call(kFarAway, actor, 0x10u, 0x20u) != 0u) {
        no_longer_counts(actor, data);
        guest_call(kGoes, actor);
    }
    msa::guest_return(cpu);
    return true;
}

bool art(std::uint32_t actor, bool, msa::Picture* picture) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState), data = msa::read32(actor + kData);
    const msa::SheetCel* cel = nullptr;
    if (is_stone(actor)) {
        if (msa::fat_shot(actor)) return false;
        cel = msa::sheet_cel(g_sheet, "stone", (kFirstPicture + msa::read8(data + kTurn)) & 7u);
    } else if (state >= kItemFirst && state < kItemEnd && msa::read16(data + kItemKind) == kItemOfStones) {
        cel = msa::sheet_cel(g_sheet, "capsule", 0u);
        // Light blue as it is taken, as the others.
        static msa::SheetCel taken;
        if (cel != nullptr && state == kItemTaken) {
            if (taken.width == 0) {
                taken = *cel;
                for (auto& pixels : taken.pixels)
                    for (std::uint16_t& pixel : pixels)
                        if (pixel != 0u) pixel = static_cast<std::uint16_t>(0x8000u | msa::lit_color(pixel & 0x7FFFu));
            }
            cel = &taken;
        }
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, false);
    return true;
}

void install() {
    g_loaded = msa::load_sheet("stone.bin", 0x0000u, {"stone", "dust", "capsule"}, &g_sheet);
    msa::before(kGivesBombs, gives_bombs);
    msa::replace("stone_flies", kFlies, stone_flies);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

bool msa::is_stone(std::uint32_t actor) { return ::is_stone(actor); }

// Once: the voice comes right as it is taken.
bool msa::stone_says_its_name() {
    const bool says = g_says_its_name;
    g_says_its_name = false;
    return says;
}

bool msa::of_stone(std::uint32_t record) { return record == kOurHits || record == kOurHits + kRecordSize; }

MSA_FEATURE(stone, "stone", nullptr, install, frame);
