// Two players: a second soldier on another control, who joins with Start, as in the arcade. It is a copy of the first player in an actor of the pool, with its own data, its own
// tiles, its own buttons and its own vehicle. The game's code goes by "the player" as an address in 79 places, and its vehicle in 30, read as literals from the ROM, so while the
// second one's actor or its vehicle runs those reads say its own, and the game's own code for a player does the rest. While an enemy, an item or a way out runs they say whichever
// is nearer. Its HUD is on the right, drawn from the same tiles. Who runs out of lives stays out while the other plays, with a countdown in its place of the HUD, and leaves a gun
// to come back on with its Start. See CLAUDE.md, "Two players".
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gba_bus.h"
#include "gba_io.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

extern "C" {
extern int g_host_two_players;
extern unsigned g_host_keyinput2;
}

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u;
constexpr std::uint32_t kActorSize = 0xD0u, kDataSize = 0x80u;
constexpr std::uint32_t kPrevious = 0xCu, kNext = 0x10u, kParent = 0x14u, kState = 8u, kDepth = 0x1Cu, kFlip = 0x27u, kPaletteCount = 0x2Eu, kTile = 0x44u, kAnimation = 0x78u, kBody = 0xA4u, kLife = 0xA8u, kDead = 0xBCu, kInherited = 0xC4u, kDataBytes = 0xC8u, kData = 0xCCu;
constexpr std::uint32_t kAnimationFrame = 4u;
constexpr std::uint32_t kBodyLocalX = 0u, kBodyX = 0x14u, kBodyY = 0x18u, kBodyLastX = 0x1Cu;
constexpr std::uint32_t kDataCharacter = 0u, kDataIndex = 1u, kDataOver = 0xBu, kDataBlink = 0x18u, kDataBlinkOn = 0x4Au, kDataWeapons = 0x5Cu;
constexpr std::uint32_t kOnGround = 0x80u, kIsDead = 0x80u, kIsSafe = 0x40u, kBlinking = 0x04u, kDataStates = 0x4Bu, kNotPlaying = 0x10u;
constexpr std::uint32_t kBlinkSteps = 90u, kBlinkAfterStart = 45u;

constexpr std::uint32_t kCurrentActor = 0x02000630u, kFreeList = 0x02004890u, kFreeCount = 0x020002A0u;
constexpr std::uint32_t kPool = 0x02004AE0u, kPoolSize = 128u;
// The player's own weapons and effects run here, and they go on looking at the first one. Vehicles look at who rides them, or else whoever is nearer, as enemies do.
constexpr std::uint32_t kPlayerCodeFirst = 0x08012000u, kVehicleCodeFirst = 0x0801BC00u, kVehicleCodeEnd = 0x08024000u;
constexpr std::uint32_t kActorLoop = 0x080043BAu, kUpdateButtons = 0x0800315Cu, kActorReset = 0x080040C0u, kRemoveActor = 0x080042BCu, kAskPalette = 0x08003DBCu, kDamage = 0x0805DB08u;
constexpr std::uint32_t kPlayerAnew = 0x080125B8u, kSetForm = 0x08012B84u, kSetGun = 0x08012B60u, kSetGunPicture = 0x080136DCu, kLoadGun = 0x08012B2Cu, kStanding = 0x080142B0u;
// What the level manager does to the player when it takes the controls away, as at a way out and the mission's end, and when it gives them back.
constexpr std::uint32_t kControlsOff = 0x08012D4Cu, kControlsOn = 0x08012D84u;
constexpr std::uint32_t kCameraPoint = 0x08008624u, kCameraUpAndDown = 0x0800879Cu, kCameraLeastY = 0x0300222Cu, kCameraMostY = 0x03002230u;
constexpr std::uint32_t kZones = 0x08008BC0u, kAfterZones = 0x08008BECu, kCameraZone = 0x03002274u, kZoneList = 0x03004434u, kZoneSize = 0x10u, kZoneBox = 8u;
constexpr std::uint32_t kLevelFlags = 0x03002286u, kVehicleParts = 0x48u;
constexpr std::uint32_t kSoldierTables = 0x083CE0E4u, kFrameTable = 0x3Cu, kGroupTable = 0x38u, kOtherTable = 0x40u;
constexpr std::uint32_t kPlayerVehicle = 0x03004730u, kVehicleSize = 0x40u;
// Who touches an item: see item_looked.
constexpr std::uint32_t kItemLooks = 0x080593A4u, kAfterItemLooks = 0x08059474u, kFirstBox = 0x03004870u, kSecondBox = 0x03004878u, kWhatTouches = 0x080128A8u;
constexpr std::uint32_t kBodyWholeX = 0x16u, kBodyWholeY = 0x1Au, kNoBox = 0x8000u;
constexpr std::uint32_t kItemsAskForTheFirst = 0x08059538u;

constexpr std::uint32_t kPlayerButtons = 0x030019B0u, kWalkScript = 0x030019B8u, kActionMasks = 0x083CD040u, kAutoFire = 0x030019A8u;
constexpr std::uint32_t kButtonNew = 0u, kButtonHeld = 2u, kButtonMask = 4u;
constexpr std::uint32_t kRight = 0x10u, kLeft = 0x20u, kUp = 0x40u, kDown = 0x80u, kStart = 8u, kFireAction = 0x10u;

// Measured: no sprite in 83 recorded states used tiles 0x1F0 to 0x25F, and the first player's frames take less than 0x30 from 0.
constexpr std::uint32_t kSecondTile = 0x200u;
constexpr std::uint32_t kWalterPalette = 0x000u, kTyraPalette = 0x003u;
constexpr int kBesideFirst = 20;

// In memory the game does not use, so that a saved state brings it too.
constexpr std::uint32_t kKept = 0x0203E000u;
constexpr std::uint32_t kKeptSecond = kKept, kKeptWanted = kKept + 4u, kKeptKeys = kKept + 8u, kKeptButtons = kKept + 0xCu, kKeptTestKeys = kKept + 0x14u;
constexpr std::uint32_t kKeptLives = kKept + 0x18u, kKeptHasWeapons = kKept + 0x1Cu, kKeptWeapons = kKept + 0x20u, kKeptOut = kKept + 0x28u, kKeptVehicle = kKept + 0x40u;
// It ran out of lives, so that its Start is a continue, the steps left of its countdown, the gun it left, and how it comes in next. arcade.cpp keeps the first one's from +0x90.
constexpr std::uint32_t kKeptWasIn = kKept + 0x80u, kKeptCount = kKept + 0x84u, kKeptGun = kKept + 0x88u, kKeptComes = kKept + 0x8Cu, kKeptLanding = kKept + 0xA0u;
// Who the view has left out (see apart_step), for how many steps with no getting closer, and how close it has been.
constexpr std::uint32_t kKeptLeftOut = kKept + 0xA4u, kKeptApartSteps = kKept + 0xA8u, kKeptApartBest = kKept + 0xACu;
// The height of the ground each one last stood on, the step that changed, which of those are known, and the camera's box for both.
constexpr std::uint32_t kKeptGroundY = kKept + 0xB0u, kKeptGroundChanged = kKept + 0xB8u, kKeptGroundKnown = kKept + 0xC0u, kKeptZone = kKept + 0xC4u;
// The one left out is on its way down just now.
constexpr std::uint32_t kKeptLeftFalling = kKept + 0xCCu;
// How far apart they can be for the view to have both: on the canvas, with what they need of it, and sideways as far as the walls let them. A little closer to count as together again.
constexpr int kFitRows = msa::kRowsInOneView, kFitColumns = 288, kFitAgain = 16;
constexpr int kStepsOfASecond = 30;
constexpr std::uint32_t kComesBesideFirst = 0u, kComesWhereItWas = 1u, kComesFirstTime = 2u, kComesByStart = 3u;
constexpr int kStepsOfCountdown = 300, kStepsOfANumber = 30;  // Ten numbers. As arcade.cpp's.
constexpr std::uint32_t kDataCameraX = 8u, kDataCameraY = 9u;  // If a player counts for the camera that way (0x0800FA88), which 0x08012640 clears.
constexpr std::uint32_t kDoesNothing = 0x08013A11u;

constexpr std::uint32_t kReturnsHere = 0xF0000001u;  // As arcade.cpp: nowhere.

bool g_on = false, g_second_runs = false, g_item_looks_at_second = false;
std::uint32_t g_second_now = 0u;

void write8(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

// From a block's start, between the game's own calls, leaving the registers as they were. It gives what the call returned.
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

// While the second one runs, "the player" is the second one, and its buttons and its vehicle are its own.
int literal_read(std::uint32_t, std::uint32_t original, std::uint32_t* out) {
    if (g_item_looks_at_second && original == kFirstBox) {
        *out = kSecondBox;
        return 1;
    }
    if (!g_second_runs) return 0;
    if (original == kPlayer) {
        *out = g_second_now;
        return 1;
    }
    if (original == kPlayerButtons) {
        *out = kKeptButtons;
        return 1;
    }
    if (original == kPlayerVehicle) {
        *out = kKeptVehicle;
        return 1;
    }
    return 0;
}

int body_x(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + kBodyX)) >> 16;
}

bool is_dead(std::uint32_t actor) {
    return (msa::read8(actor + kDead) & kIsDead) != 0u;
}

// With the second one in, who an actor of the pool sees as the player.
bool sees_second(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    if (state >= kPlayerCodeFirst && state < kVehicleCodeFirst) return false;
    if (state >= kVehicleCodeFirst && state < kVehicleCodeEnd) {
        const std::uint32_t low = actor & 0xFFFFu;
        if (msa::read16(kPlayerVehicle) == low) return false;
        if (msa::read16(kKeptVehicle) == low) return true;
    }
    if (is_dead(g_second_now)) return false;
    // Nobody looks at who the view has left out.
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 2u) return false;
    if (is_dead(kPlayer) || msa::first_is_out() || left_out == 1u) return true;
    const int x = body_x(actor);
    return std::abs(x - body_x(g_second_now)) < std::abs(x - body_x(kPlayer));
}

void actor_runs(std::uint32_t) {
    g_second_runs = false;
    if (!g_on) return;
    g_second_now = msa::read32(kKeptSecond);
    if (g_second_now == 0u) return;
    const std::uint32_t actor = msa::read32(kCurrentActor);
    if (actor == g_second_now) {
        g_second_runs = true;
        return;
    }
    if (actor >= kPool && actor < kPool + kPoolSize * kActorSize) g_second_runs = sees_second(actor);
}

std::uint32_t moved(std::uint32_t value, std::uint32_t from_actor, std::uint32_t to_actor, std::uint32_t from_data, std::uint32_t to_data) {
    if (value >= from_actor && value < from_actor + kActorSize) return value - from_actor + to_actor;
    if (value >= from_data && value < from_data + kDataSize) return value - from_data + to_data;
    return value;
}

// Ahead of where the first one looks, where the view has it and there is floor, or else behind it. Behind it may be the way out it has just come in by, and touching that would send them both back.
int beside_first(int x, int y) {
    const int ahead = (msa::read8(kPlayer + kFlip) & 1u) != 0u ? -kBesideFirst : kBesideFirst;
    for (const int beside : {x + ahead, x - ahead}) {
        if (msa::soldier_can_be_at(beside, y) && msa::map_flags_at(beside, y - 1) != 0u) return beside;
    }
    return x;
}

// A new actor of the pool, a child of the first player, as 0x080041E0 makes them, and with all of its as they are now, on foot beside it. So it goes when the first one starts again, at
// each part, and it runs right after it, and so after the vehicles: a rider must see what its vehicle says in the same step (0x0801BC88). With a place given, it drops from the sky there, as
// the first one comes back (arcade.cpp), whatever the first one is doing.
void join(bool placed, int place_x, int place_y, bool by_start) {
    const std::uint32_t actor = msa::read32(kFreeList), count = msa::read16(kFreeCount);
    if (actor == 0u || count < 8u) return;
    msa::write32(kFreeList, msa::read32(actor + kNext));
    write16(kFreeCount, count - 1u);
    const std::uint32_t next = msa::read32(kPlayer + kNext);
    const std::uint32_t data = msa::read32(actor + kData), first_data = msa::read32(kPlayer + kData);
    const std::uint32_t depth = msa::read16(kPlayer + kDepth) + 1u;
    for (std::uint32_t at = 0u; at < kActorSize; at += 4u) {
        // Not where its data is, or how much of it there is (+0xCA): the first one's is larger, and on leaving (0x080040C0) that much would be cleared, over the next actor's.
        if (at == kData || at == kDataBytes) continue;
        msa::write32(actor + at, moved(msa::read32(kPlayer + at), kPlayer, actor, first_data, data));
    }
    for (std::uint32_t at = 0u; at < kDataSize; at += 4u) msa::write32(data + at, moved(msa::read32(first_data + at), kPlayer, actor, first_data, data));
    msa::write32(actor + kParent, kPlayer);
    write16(actor + kDepth, depth);
    msa::write32(actor + kPrevious, kPlayer);
    msa::write32(actor + kNext, next);
    msa::write32(next + kPrevious, actor);
    msa::write32(kPlayer + kNext, actor);
    write8(actor + kInherited, msa::read8(kPlayer + kInherited));

    write8(data + kDataIndex, 1u);
    const std::uint32_t soldier = msa::setting("two_players.soldier") == "0" ? 0u : 1u;
    write8(data + kDataCharacter, soldier);
    // As 0x08013778.
    const std::uint32_t tables = msa::read32(kSoldierTables + soldier * 4u);
    msa::write32(actor + kFrameTable, msa::read32(tables));
    msa::write32(actor + kGroupTable, msa::read32(tables + 4u));
    msa::write32(actor + kOtherTable, msa::read32(tables + 8u));
    write16(actor + kTile, kSecondTile);
    msa::write32(msa::read32(actor + kAnimation) + kAnimationFrame, 0u);
    // Beside the first one if there is floor there, or on the same spot.
    const std::uint32_t body = msa::read32(actor + kBody);
    const int feet = static_cast<std::int32_t>(msa::read32(body + kBodyY)) >> 16;
    if (!placed) {
        const std::uint32_t moves = static_cast<std::uint32_t>(beside_first(body_x(kPlayer), feet) - body_x(kPlayer)) << 16;
        for (const std::uint32_t at : {kBodyLocalX, kBodyX, kBodyLastX}) msa::write32(body + at, msa::read32(body + at) + moves);
    }
    // A reference of its own on the palette, as the game counts them, or its leaving would free the first one's.
    write8(actor + kPaletteCount, 0u);
    guest_call(kAskPalette, actor, soldier == 0u ? kWalterPalette : kTyraPalette, 0u);
    write16(kKeptButtons + kButtonMask, 0xFFFFu);
    // Its own vehicle, none for now, with what else the first one's record has.
    for (std::uint32_t at = 0u; at < kVehicleSize; at += 4u) msa::write32(kKeptVehicle + at, msa::read32(kPlayerVehicle + at));
    write16(kKeptVehicle, 0u);
    msa::write32(kKeptSecond, actor);
    // A soldier of its own, as the game starts one and arcade.cpp brings one back: whatever the first one is doing, its life, a pistol and its grenades, and standing.
    g_second_now = actor;
    g_second_runs = true;
    guest_call(kPlayerAnew, actor);
    // What it had in the last part, as the first one keeps it: nothing clears the data of its actor between parts.
    if (msa::read32(kKeptHasWeapons) != 0u) {
        msa::write32(data + kDataWeapons, msa::read32(kKeptWeapons));
        msa::write32(data + kDataWeapons + 4u, msa::read32(kKeptWeapons + 4u));
    }
    guest_call(kSetForm, actor, 1u);
    guest_call(kSetGun, actor);
    guest_call(kSetGunPicture, actor);
    guest_call(kLoadGun, actor);
    // The first one may have just come in, and the game goes by this to say that a soldier is not playing yet.
    write8(data + kDataStates, msa::read8(data + kDataStates) & ~kNotPlaying);
    const bool drops = placed && msa::second_drops(actor, place_x, place_y, by_start);
    if (!drops) guest_call(kStanding, actor);
    g_second_runs = false;
    if (!drops) {
        // The game's blink after a hit, as arcade.cpp's.
        write16(data + kDataBlink, placed && by_start ? kBlinkAfterStart : kBlinkSteps);
        write8(data + kDataBlinkOn, kBlinking);
        write8(actor + kDead, (msa::read8(actor + kDead) & ~kIsDead) | kIsSafe);
    }
    std::fprintf(stderr, "[msa] two players: the second one joins at %08X, data %08X, %s\n", actor, data, drops ? "from the sky" : "beside the first");
}

int setting_number(const char* key, int otherwise) {
    const std::string text = msa::setting(key);
    return text.empty() ? otherwise : std::atoi(text.c_str());
}

constexpr std::uint32_t kStep = 0x03002B00u;

// ----- When they are too far apart for one view. Each one's height goes by the ground it last stood on, or lower in a fall, so that a jump does not count, as for the canvas.
int body_y(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + kBodyY)) >> 16;
}

int ground_of(int who, std::uint32_t soldier, bool riding, std::uint32_t step) {
    const std::uint32_t place = kKeptGroundY + static_cast<std::uint32_t>(who) * 4u, bit = 1u << who, known = msa::read32(kKeptGroundKnown);
    const int y = body_y(soldier), ground = static_cast<int>(msa::read32(place));
    const bool is_known = (known & bit) != 0u;
    if (is_known && !riding && (msa::read8(soldier + kFlip) & kOnGround) == 0u && y >= ground) return ground;
    if (!is_known || y != ground) msa::write32(kKeptGroundChanged + static_cast<std::uint32_t>(who) * 4u, step);
    msa::write32(place, static_cast<std::uint32_t>(y));
    msa::write32(kKeptGroundKnown, known | bit);
    return y;
}

// The one left out comes down beside the other one, as if from the sky, with no life lost and with all it has. Not while it rides: it has to get out.
void comes_down(std::uint32_t left_out, std::uint32_t second) {
    msa::write32(kKeptLeftOut, 0u);
    std::fprintf(stderr, "[msa] two players: %s comes down\n", left_out == 1u ? "the first one" : "the second one");
    if (left_out == 1u) {
        msa::first_comes_down();
        return;
    }
    int x = body_x(kPlayer), y = body_y(kPlayer);
    msa::place_to_come_back(1, &x, &y);
    const std::uint32_t data = msa::read32(second + kData);
    g_second_now = second;
    g_second_runs = true;
    const bool drops = msa::second_drops(second, x, y, true, true);
    if (!drops) guest_call(kStanding, second);
    g_second_runs = false;
    if (!drops) {
        write16(data + kDataBlink, kBlinkAfterStart);
        write8(data + kDataBlinkOn, kBlinking);
    }
}

// Each step with the second one in. While they fit, the camera goes by both. When they do not, it stays with the higher one, the player's choice: who climbs keeps it, and who falls does not take it. The other one is left out, which is not a wall for anyone: that one can get back on its own, as long as it gets closer, or its Start or the time brings it up or down to the other one.
void apart_step(std::uint32_t second, std::uint32_t fresh, bool playing) {
    const bool first_plays = !msa::first_is_out() && !is_dead(kPlayer) && !msa::first_entering();
    const bool second_plays = !is_dead(second) && !msa::second_entering();
    if (!playing || !first_plays || !second_plays) {
        msa::write32(kKeptLeftOut, 0u);
        msa::write32(kKeptGroundKnown, 0u);
        return;
    }
    const std::uint32_t step = msa::read16(kStep);
    const bool first_rides = msa::read16(kPlayerVehicle) != 0u, second_rides = msa::read16(kKeptVehicle) != 0u;
    const int first_ground = ground_of(0, kPlayer, first_rides, step);
    const int second_ground = ground_of(1, second, second_rides, step);
    const bool first_in_air = !first_rides && (msa::read8(kPlayer + kFlip) & kOnGround) == 0u;
    const bool second_in_air = !second_rides && (msa::read8(second + kFlip) & kOnGround) == 0u;
    const int rows = std::abs(first_ground - second_ground), columns = std::abs(body_x(kPlayer) - body_x(second));
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 0u) {
        if (rows <= kFitRows && columns <= kFitColumns) return;
        const std::uint32_t who = first_ground >= second_ground ? 2u : 1u;
        msa::write32(kKeptLeftOut, who);
        msa::write32(kKeptLeftFalling, 0u);
        msa::write32(kKeptApartSteps, 0u);
        msa::write32(kKeptApartBest, static_cast<std::uint32_t>(rows + columns));
        std::fprintf(stderr, "[msa] two players: apart by %d rows and %d columns, %s left out\n", rows, columns, who == 1u ? "the first one" : "the second one");
        return;
    }
    if (rows <= kFitRows - kFitAgain && columns <= kFitColumns - kFitAgain) {
        msa::write32(kKeptLeftOut, 0u);
        std::fprintf(stderr, "[msa] two players: together again\n");
        return;
    }
    // Its Start, or the time, is no way out of a pit.
    const bool falling = (left_out == 1u ? first_in_air : second_in_air) && msa::read32(kKeptGroundChanged + (left_out - 1u) * 4u) == step;
    msa::write32(kKeptLeftFalling, falling ? 1u : 0u);
    // Going through a way out, nobody stays behind, and the game could not go on if that one fell in a pit on the way.
    const bool rides = msa::read16(left_out == 1u ? kPlayerVehicle : kKeptVehicle) != 0u;
    if (msa::read32(kWalkScript) != 0u) {
        if (!rides) comes_down(left_out, second);
        return;
    }
    const std::uint32_t distance = static_cast<std::uint32_t>(rows + columns);
    std::uint32_t steps = msa::read32(kKeptApartSteps) + 1u;
    if (distance < msa::read32(kKeptApartBest)) {
        msa::write32(kKeptApartBest, distance);
        steps = 0u;
    }
    msa::write32(kKeptApartSteps, steps);
    if (rides || falling) return;
    const int wait = setting_number("two_players.come_down", 8) * kStepsOfASecond;
    const bool asked = left_out == 2u && (fresh & kStart) != 0u;
    if (asked || (wait > 0 && steps >= static_cast<std::uint32_t>(wait))) comes_down(left_out, second);
}

// Out of lives: what it leaves stays where it fell, for the time of its countdown, while the first one plays.
void second_goes_out(std::uint32_t second) {
    int x = 0, y = 0;
    const bool can = msa::any_continue();
    const bool on_foot = (msa::read16(kLevelFlags) & kVehicleParts) == 0u;
    msa::write32(kKeptWanted, 0u);
    msa::write32(kKeptWasIn, 1u);
    msa::write32(kKeptCount, can ? static_cast<std::uint32_t>(kStepsOfCountdown) : 0u);
    msa::write32(kKeptGun, can && on_foot && msa::place_of_death(second, &x, &y) ? msa::drop_gun(x, y) : 0u);
    msa::write32(kKeptLanding, 0u);
}

// Its Start, to join or, if it ran out, as a continue while there is one. It only says so here: it comes in on the next step that can have it.
void second_starts() {
    const bool was_in = msa::read32(kKeptWasIn) != 0u;
    if (was_in && !msa::take_continue()) return;
    msa::write32(kKeptWanted, 1u);
    msa::write32(kKeptHasWeapons, 0u);
    msa::write32(kKeptLives, static_cast<std::uint32_t>(setting_number("arcade.lives", 3) - 1));
    msa::write32(kKeptComes, !msa::feature_on("arcade_life") ? kComesBesideFirst : was_in ? kComesByStart : kComesFirstTime);
    if (!was_in) msa::write32(kKeptCount, 0u);
    std::fprintf(stderr, "[msa] two players: the second one's Start, %s\n", was_in ? "a continue" : "to join");
}

// If it can come in now, and where. Its own continue lands it on the gun it left, if its countdown had not ended. If someone took it, it has none. If it went with the view, or it could leave
// none, a new one lands with it, as if it had stayed. The first time, beside the first one.
void come_in_if_it_can() {
    int x = 0, y = 0;
    const std::uint32_t comes = msa::read32(kKeptComes);
    bool placed = false;
    if (comes == kComesByStart) {
        msa::gun_step(kKeptGun);
        const std::uint32_t left = msa::read32(kKeptGun);
        const bool on_the_gun = msa::gun_lying(left, &x, &y);
        placed = on_the_gun || msa::place_to_come_back(1, &x, &y);
        if (placed && !on_the_gun && left != msa::kGunTaken && msa::read32(kKeptCount) != 0u) {
            msa::write32(kKeptLanding, msa::drop_gun(x, y));
            msa::write32(kKeptCount, 0u);  // Only one, if it cannot come in yet.
        }
    } else if (comes == kComesWhereItWas) {
        placed = msa::place_to_come_back(1, &x, &y);
    } else if (comes == kComesFirstTime) {
        placed = msa::place_to_come_back(0, &x, &y);
        if (placed) x = beside_first(x, y);
    }
    // At the start of a part it comes in beside the first one, when that one stands, or has gone out, as it goes as soon as it stands.
    const std::uint8_t first_flags = msa::read8(kPlayer + kDead);
    const bool first_stands = (msa::read8(kPlayer + kFlip) & kOnGround) != 0u && (first_flags & kIsDead) == 0u;
    const bool first_gone = msa::first_is_out() && msa::read32(kPlayer + kState) == kDoesNothing;
    if (!placed && !first_stands && !first_gone) return;
    join(placed, x, y, comes == kComesByStart);
    if (msa::read32(kKeptSecond) == 0u) return;
    msa::write32(kKeptComes, kComesBesideFirst);
    msa::write32(kKeptWasIn, 0u);
    msa::write32(kKeptCount, 0u);
}

// ----- What its HUD shows, asked each step as the first one's controller does, at 0x0801210C.
constexpr std::uint32_t kAskRiding = 0x08012948u, kAskLife = 0x08012900u, kAskAmmo = 0x080128D4u, kAskBombs = 0x080129A0u;
constexpr std::uint32_t kBombLabels = 0x0807EB9Cu;
int g_hud_ammo = -1, g_hud_bombs = 0, g_hud_bar = 0, g_hud_lives = 0;
std::uint32_t g_hud_label = 0u;
bool g_hud_riding = false;

void ask_hud(std::uint32_t second) {
    g_second_now = second;
    g_second_runs = true;
    g_hud_riding = guest_call(kAskRiding, 1u) != 0u;
    guest_call(kAskLife, 1u, kKeptOut, kKeptOut + 2u);
    const int life = static_cast<std::int16_t>(msa::read16(kKeptOut)), most = static_cast<std::int16_t>(msa::read16(kKeptOut + 2u));
    g_hud_ammo = static_cast<std::int16_t>(guest_call(kAskAmmo, 1u));
    guest_call(kAskBombs, 1u, kKeptOut + 4u, kKeptOut + 6u);
    g_second_runs = false;
    g_hud_bombs = msa::read16(kKeptOut + 6u);
    g_hud_label = msa::read8(kBombLabels + msa::read8(kKeptOut + 4u));
    g_hud_lives = static_cast<int>(msa::read32(kKeptLives));
    // As 0x08029678, and empty on foot with the arcade's rules, as arcade.cpp has it for the first one.
    g_hud_bar = most > 0 && life > 0 ? life * 40 / most : 0;
    if (!g_hud_riding && msa::feature_on("arcade_life")) g_hud_bar = 0;
    if (g_hud_bar > 40) g_hud_bar = 40;
}

// What items look at, as 0x08059524 keeps it for the first one, right after this each step: the box of what it rides, or its own.
void keep_box(std::uint32_t second) {
    write16(kSecondBox, kNoBox);
    if (is_dead(second) || msa::second_entering()) return;
    g_second_now = second;
    g_second_runs = true;
    guest_call(kWhatTouches, 1u, kKeptOut + 8u, kKeptOut + 12u);
    g_second_runs = false;
    const std::uint32_t box = msa::read32(kKeptOut + 12u);
    const std::uint32_t body = msa::read32(msa::read32(kKeptOut + 8u) + kBody);
    write16(kSecondBox, msa::read16(box) + msa::read16(body + kBodyWholeX));
    write16(kSecondBox + 2u, msa::read16(box + 2u) + msa::read16(body + kBodyWholeY));
    write16(kSecondBox + 4u, msa::read16(box + 4u));
    write16(kSecondBox + 6u, msa::read16(box + 6u));
}

void buttons_update(std::uint32_t) {
    if (!g_on) {
        // Turned off from the options, or a saved state that had one.
        if (msa::read32(kKeptSecond) != 0u) guest_call(kRemoveActor, msa::read32(kKeptSecond));
        if (msa::read32(kKeptWanted) != 0u) msa::write32(kKeptWanted, 0u);
        return;
    }
    std::uint32_t held = (~g_host_keyinput2 & 0x3FFu) | msa::read32(kKeptTestKeys);
    // Left and right together is what brings the game down: see CLAUDE.md, the player's code.
    if ((held & (kRight | kLeft)) == (kRight | kLeft)) held &= ~(kRight | kLeft);
    if ((held & (kUp | kDown)) == (kUp | kDown)) held &= ~(kUp | kDown);
    const std::uint32_t fresh = held & ~msa::read32(kKeptKeys);
    msa::write32(kKeptKeys, held);

    const std::uint32_t second = msa::read32(kKeptSecond);
    const std::uint32_t script = msa::read32(kWalkScript);
    if (second != 0u && script != 0u) {
        // Walking to a way out, as the first one, by the same script: both hands off.
        g_second_now = second;
        g_second_runs = true;
        const std::uint32_t walks = guest_call(script, second) & 0xFFFFu;
        g_second_runs = false;
        write16(kKeptButtons + kButtonMask, 0xFFFFu);
        write16(kKeptButtons + kButtonHeld, walks);
        write16(kKeptButtons + kButtonNew, walks);
    } else {
        // As 0x080030C4 and 0x0800315C do for the first one.
        std::uint32_t actions_held = (held & 0xF0u) >> 4, actions_new = actions_held;
        for (std::uint32_t action = 4u; action < 8u; ++action) {
            const std::uint32_t mask = msa::read16(kActionMasks + (action - 4u) * 2u);
            if ((held & mask) != mask) continue;
            actions_held |= 1u << action;
            if ((fresh & mask) != 0u) actions_new |= 1u << action;
        }
        if (msa::read8(kAutoFire) != 0u && (actions_held & kFireAction) != 0u) actions_new |= kFireAction;
        const std::uint32_t mask = msa::read16(kKeptButtons + kButtonMask);
        write16(kKeptButtons + kButtonMask, 0xFFFFu);
        write16(kKeptButtons + kButtonHeld, actions_held & mask);
        write16(kKeptButtons + kButtonNew, actions_new & mask);
    }

    const std::uint32_t count = msa::read32(kKeptCount);
    if (count != 0u) msa::write32(kKeptCount, count - 1u);
    msa::gun_step(kKeptGun);
    msa::gun_step(kKeptLanding);

    const bool playing = msa::read32(kLevelManager + kState) == kManagerPlays;
    if (second != 0u) {
        const std::uint32_t data = msa::read32(second + kData);
        if (playing && msa::read8(data + kDataOver) != 0u) {
            // Its death does not end the mission. With the arcade's rules it costs a life, and it comes back where it was. With none left it goes, until its Start, and with the first one out too, nobody is left. Off, it comes back as it always did.
            const int lives = static_cast<int>(msa::read32(kKeptLives));
            const bool arcade = msa::feature_on("arcade_life");
            if (arcade && lives <= 0) {
                second_goes_out(second);
            } else if (arcade) {
                msa::write32(kKeptLives, static_cast<std::uint32_t>(lives - 1));
                msa::write32(kKeptComes, kComesWhereItWas);
            }
            std::fprintf(stderr, "[msa] two players: the second one is out, %d left\n", lives);
            guest_call(kRemoveActor, second);
            msa::write32(kKeptHasWeapons, 0u);
            if (arcade && lives <= 0 && msa::first_is_out()) msa::nobody_left();
            return;
        }
        // What it carries, for its next start. Each step while the level plays, as some ways of changing part clear the pool's data before it goes.
        if (playing && !is_dead(second)) {
            msa::write32(kKeptWeapons, msa::read32(data + kDataWeapons));
            msa::write32(kKeptWeapons + 4u, msa::read32(data + kDataWeapons + 4u));
            msa::write32(kKeptHasWeapons, 1u);
        }
        // The camera goes by this one too, as the game has it for the first one (0x0800FA88), which 0x08012640 and its deaths clear.
        const std::uint32_t follow = is_dead(second) ? 0u : 1u;
        write8(data + kDataCameraX, follow);
        write8(data + kDataCameraY, follow);
        ask_hud(second);
        keep_box(second);
        apart_step(second, fresh, playing);
        return;
    }
    msa::write32(kKeptLeftOut, 0u);
    if (playing && (fresh & kStart) != 0u && msa::read32(kKeptWanted) == 0u) second_starts();
    // Not in a part made for a vehicle, as under water or in the air (0x080138A8).
    if (playing && msa::read32(kKeptWanted) != 0u && (msa::read16(kLevelFlags) & kVehicleParts) == 0u) come_in_if_it_can();
}

// A new start of the first one, at a new mission and not at a change of part (0x080125B8): the second one starts anew too, as what it carries and its lives go for that one.
void first_starts_anew(std::uint32_t) {
    if (g_cpu.R[0] == kPlayer) msa::second_starts_anew();
}

// On leaving, as at a change of part. The level's vehicles go with the level.
void actor_reset(std::uint32_t) {
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || g_cpu.R[0] != second) return;
    write16(kKeptVehicle, 0u);
    msa::write32(kKeptSecond, 0u);
}

// One hit, as arcade.cpp's for the first one, which leaves this one alone.
void damage_coming(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || g_cpu.R[1] != second || !msa::feature_on("arcade_life")) return;
    if ((msa::read32(g_cpu.R[13] + 4u) & 0xFFFFu) == 0u || (msa::read8(second + kDead) & (kIsDead | kIsSafe)) != 0u) return;
    write16(second + kLife, 1u);
}

// What the level manager does to "the player" when the controls go and come back goes for both.
void for_both(std::uint32_t pc) {
    if (!g_on || g_second_runs) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return;
    g_second_now = second;
    g_second_runs = true;
    guest_call(pc, 0u);
    g_second_runs = false;
}

// The game's own helpers for two players, which only ever answer for one. 0x08006FB4(index, &actor) says if that player is there, for enemies and prisoners, which ask for both, in 29 places.
bool player_by_index(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    if ((cpu->R[0] & 0xFFu) == 0u) {
        // Out, the first one is not there, for them and for what items look at (0x08059524). Left out of the view it is not there for them, and it can still take what it walks on.
        const bool left_out = msa::read32(kKeptLeftOut) == 1u && (cpu->R[14] & ~1u) != kItemsAskForTheFirst;
        if (!msa::first_is_out() && !left_out) return false;
        msa::write32(cpu->R[1], kPlayer);
        cpu->R[0] = 0u;
        msa::guest_return(cpu);
        return true;
    }
    if ((cpu->R[0] & 0xFFu) != 1u) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || msa::read32(kKeptLeftOut) == 2u) return false;
    msa::write32(cpu->R[1], second);
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

// 0x08006FEC(actor, &index) says if an actor is a player, by that address, whoever asks.
bool is_a_player(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return false;
    const std::uint32_t actor = cpu->R[0];
    if (actor != second && actor != kPlayer) return false;
    write16(cpu->R[1], actor == second ? 1u : 0u);
    cpu->R[0] = 1u;
    msa::guest_return(cpu);
    return true;
}

// Each item's step (0x08059400) has 0x080593A4(item, flags) say if the player touches it, which only looks at the first one's box, at 0x03004870, and then gives what it has to "the player".
// The second one's box goes where 0x0805905C, which nothing calls, has one for a second player. Whoever touches it is the player for the rest of this actor's step, or the nearer one might get it.
void item_looked(std::uint32_t) {
    if (!g_on || g_item_looks_at_second) return;
    // The gun that lands with a soldier coming back, where it left none to land on, is for that one. It comes beside the other one, who would take it first, while that one is still in the air, and lose what it carries. All the rest is for whoever touches it.
    const std::uint32_t item = g_cpu.R[4];
    if (item == msa::read32(kKeptLanding)) g_cpu.R[0] &= ~1u;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) return;
    if ((g_cpu.R[0] & 1u) != 0u) {
        g_second_runs = false;
        return;
    }
    if (item == msa::first_landing_gun()) return;
    g_item_looks_at_second = true;
    const std::uint32_t flags = guest_call(kItemLooks, item, 0u);
    g_item_looks_at_second = false;
    if ((flags & 1u) == 0u) return;
    g_cpu.R[0] = flags;
    g_second_now = second;
    g_second_runs = true;
}

// The picture of a soldier getting in a vehicle is an actor of its own, a child of the vehicle (0x0801EE4C, and 0x08023FF0 for another kind), which always loads its frames at tile 0, the first one's. With
// the second one getting in they went over the first one's, which then showed them until its frame changed, and each one's frames over the other's. At the second one's tiles, as it does not draw while it rides.
void getting_in_picture(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t actor = g_cpu.R[4];
    if ((msa::read32(actor + kParent) & 0xFFFFu) == msa::read16(kKeptVehicle)) write16(actor + kTile, kSecondTile);
}

// The game's camera goes to the middle of the points it follows, which 0x08008624(x, y, flags) keeps as a box, from each soldier's moves or what it rides. Who the view has left out adds nothing.
void camera_point(std::uint32_t) {
    const std::uint32_t actor = msa::read32(kCurrentActor);
    if (msa::left_out_moves(actor)) g_cpu.R[2] = 0u;
    // Nor does the first one lying dead, with the other one playing, as the second one has its flags off then.
    if (g_on && actor == kPlayer && is_dead(kPlayer) && msa::soldier_playing(1) != 0u) g_cpu.R[2] = 0u;
}

// While both count it goes by the middle of the two, up and down. Left as it is it wants the lowest point and the highest each in a band (0x0800879C), and with them over 80 rows apart it would not move at all.
void camera_up_and_down(std::uint32_t) {
    if (!g_on) return;
    std::uint32_t one = 0u, also = 0u;
    msa::followed_soldiers(&one, &also);
    if (also == 0u) return;
    const int least = static_cast<std::int16_t>(msa::read16(kCameraLeastY)), most = static_cast<std::int16_t>(msa::read16(kCameraMostY));
    if (least > most) return;  // Nobody added a point.
    const std::uint32_t middle = static_cast<std::uint32_t>((least + most) / 2);
    write16(kCameraLeastY, middle);
    write16(kCameraMostY, middle);
}

// The camera's zone goes by where "the player" is, and not while it is out of the game (0x08008BC0): by the one the view goes with, for this part of the level manager's step.
void zones_looked(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u || (!msa::first_is_out() && msa::read32(kKeptLeftOut) != 1u)) return;
    g_second_now = second;
    g_second_runs = true;
}

// The zone a place is in, as 0x08000E4C says: its box, or 0.
std::uint32_t zone_at(int x, int y) {
    const auto s16 = [](std::uint32_t addr) { return static_cast<int>(static_cast<std::int16_t>(msa::read16(addr))); };
    for (std::uint32_t zone = msa::read32(kZoneList); s16(zone + 4u) != -1 && s16(zone + 6u) != -1; zone += kZoneSize) {
        const int left = s16(zone), top = s16(zone + 2u);
        if (left <= x && x <= left + s16(zone + 4u) && y <= top && y >= top - s16(zone + 6u)) return zone + kZoneBox;
    }
    return 0u;
}

// With both in the view, the camera can go where the zone of either one lets it, in a box of its own: with only the first one's it could not reach the second one.
void zones_seen(std::uint32_t) {
    g_second_runs = false;
    if (!g_on) return;
    std::uint32_t one = 0u, also = 0u;
    msa::followed_soldiers(&one, &also);
    if (also == 0u) return;
    const auto s16 = [](std::uint32_t addr) { return static_cast<int>(static_cast<std::int16_t>(msa::read16(addr))); };
    const std::uint32_t kept = msa::read32(kCameraZone);
    std::uint32_t a = zone_at(body_x(one), body_y(one)), b = zone_at(body_x(also), body_y(also));
    if (a == 0u) a = kept;
    if (b == 0u) b = kept;
    if (a == 0u || b == 0u || a == b) {
        if (a != 0u || b != 0u) msa::write32(kCameraZone, a != 0u ? a : b);
        return;
    }
    const int left = std::min(s16(a), s16(b)), right = std::max(s16(a) + s16(a + 4u), s16(b) + s16(b + 4u));
    const int top = std::max(s16(a + 2u), s16(b + 2u)), bottom = std::min(s16(a + 2u) - s16(a + 6u), s16(b + 2u) - s16(b + 6u));
    write16(kKeptZone, static_cast<std::uint32_t>(left));
    write16(kKeptZone + 2u, static_cast<std::uint32_t>(top));
    write16(kKeptZone + 4u, static_cast<std::uint32_t>(right - left));
    write16(kKeptZone + 6u, static_cast<std::uint32_t>(top - bottom));
    msa::write32(kCameraZone, kKeptZone);
}

// ----- Its HUD, the first one's as it is, as far from the right edge as that one is from the left. See CLAUDE.md, "Two players".
constexpr int kCell = 8, kHudColumns = 18, kHudRows = 3, kHudWidth = kHudColumns * kCell, kHudHeight = kHudRows * kCell, kPanelColumn = 3;
constexpr int kCanvasWidth = 320;
constexpr int kEmptyLastColumn = 1;  // The panel's right border leaves its tile's last column empty: as far from the edge counts the pixels drawn, measured against the first one's at the left.
constexpr std::uint32_t kHudTiles = 0x0600C000u, kBackgroundPalettes = 0x03001EA8u, kTileBytes = 32u, kColors = 32u;
constexpr std::uint32_t kPanelPalette = 14u, kBarPaletteOnFoot = 12u, kTextPalette = 15u;
constexpr std::uint32_t kPanelCorner = 0x0200B3B6u, kPanelCornerTile = 0x064u;
constexpr std::uint32_t kPictures[] = {0x0808B870u, 0x0808BA70u}, kPictureColors[] = {0x08085A70u, 0x08085A90u};
constexpr std::uint32_t kDigits = 0x30u, kHudDigits = 0x0808B070u, kInfinity = 0x49u, kBlank = 0x80u;
constexpr std::uint32_t kBarTiles = 0x083CF930u, kBarStart = 0x50u, kBarEnd = 0x5Au;
constexpr std::uint32_t kCornerTop = 0x64u, kBorderLeft = 0x62u, kCornerBottomLeft = 0x66u, kBorderRight = 0x63u, kCornerBottomRight = 0x67u, kBottom = 0x61u, kPanelEmpty = 0x60u;
constexpr std::uint32_t kArms = 0x6Cu, kLabelFont = 0x08085C70u + 0x5800u, kLifeWord = 0x68u, kLivesTiles = 0x3Au;
constexpr std::uint32_t kLetters = 0x08086070u;

std::uint16_t g_hud[kHudHeight][kHudWidth];
std::uint16_t g_hud_row[kHudWidth];
bool g_hud_on = false, g_hud_second_in = false;
int g_hud_left = 7, g_hud_down = 7, g_hud_panel_down = 4;
unsigned g_hud_seen = ~0u;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int g_frames = 0;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

void draw_words(int row, int column, const std::uint32_t words[8], std::uint32_t colors) {
    for (int y = 0; y < kCell; ++y) {
        for (int x = 0; x < kCell; ++x) {
            const std::uint32_t index = words[y] >> (x * 4) & 15u;
            g_hud[row * kCell + y][column * kCell + x] = index != 0u ? static_cast<std::uint16_t>(0x8000u | (msa::read16(colors + index * 2u) & 0x7FFFu)) : 0u;
        }
    }
}

void draw_from(int row, int column, std::uint32_t source, std::uint32_t colors) {
    std::uint32_t words[8];
    for (std::uint32_t y = 0u; y < 8u; ++y) words[y] = msa::read32(source + y * 4u);
    draw_words(row, column, words, colors);
}

std::uint32_t tile_at(std::uint32_t tile) {
    return kHudTiles + tile * kTileBytes;
}

std::uint32_t palette_at(std::uint32_t palette) {
    return kBackgroundPalettes + palette * kColors;
}

void panel_tile(int row, int column, std::uint32_t tile) {
    draw_from(row, column, tile_at(tile), palette_at(kPanelPalette));
}

// A number at the right of its cells, as 0x08028F34 writes them.
void number(int row, int first, int cells, int value) {
    for (int column = first + cells - 1; column >= first; --column) {
        const bool blank = value == 0 && column != first + cells - 1;
        panel_tile(row, column, blank ? kBlank : kDigits + static_cast<std::uint32_t>(value % 10));
        value /= 10;
    }
}

// As arcade.cpp's digits on the row of LIFE, with the panel's edge over them.
void digit_on_edge(int column, int digit) {
    std::uint32_t words[8];
    words[0] = msa::read32(tile_at(kLivesTiles));
    for (std::uint32_t y = 1u; y < 8u; ++y) words[y] = msa::read32(kHudDigits + static_cast<std::uint32_t>(digit) * kTileBytes + (y - 1u) * 4u);
    draw_words(0, column, words, palette_at(kPanelPalette));
}

void clear_hud() {
    for (auto& row : g_hud) {
        for (auto& pixel : row) pixel = 0u;
    }
}

// Cell by cell as 0x080297A8 writes the first one's, from the maps at 0x080856CD and 0x0808569D, with what is this one's in its own place.
void build_hud(std::uint32_t second) {
    clear_hud();
    const std::uint32_t data = msa::read32(second + kData);
    const std::uint32_t soldier = msa::read8(data + kDataCharacter) != 0u ? 1u : 0u;
    for (int row = 0; row < kHudRows; ++row) {
        for (int column = 0; column < kPanelColumn; ++column) draw_from(row, column, kPictures[soldier] + static_cast<std::uint32_t>(row * kPanelColumn + column) * kTileBytes, kPictureColors[soldier]);
    }
    // The first row: its lives or LIFE, ARMS and its bomb's word.
    panel_tile(0, 3, kCornerTop);
    panel_tile(0, 4, kPanelEmpty);
    if (msa::feature_on("arcade_life")) {
        digit_on_edge(5, 2);
        for (std::uint32_t i = 1u; i < 4u; ++i) panel_tile(0, 5 + static_cast<int>(i), kLivesTiles + i);
        digit_on_edge(9, g_hud_lives < 0 ? 0 : g_hud_lives > 9 ? 9 : g_hud_lives);
    } else {
        for (std::uint32_t i = 0u; i < 3u; ++i) panel_tile(0, 5 + static_cast<int>(i), kLifeWord + i);
        panel_tile(0, 8, kPanelEmpty);
        panel_tile(0, 9, kPanelEmpty);
    }
    panel_tile(0, 10, kPanelEmpty);
    for (std::uint32_t i = 0u; i < 3u; ++i) panel_tile(0, 11 + static_cast<int>(i), kArms + i);
    for (std::uint32_t i = 0u; i < 4u; ++i) draw_from(0, 14 + static_cast<int>(i), kLabelFont + g_hud_label * 0x80u + i * kTileBytes, palette_at(kPanelPalette));
    // The second: its bar, its ammo and its bombs.
    panel_tile(1, 3, kBorderLeft);
    panel_tile(1, 4, kBarStart);
    const std::uint32_t bar_colors = palette_at(g_hud_riding ? kPanelPalette : kBarPaletteOnFoot);
    int left = g_hud_bar;
    for (int column = 5; column <= 9; ++column) {
        const int part = left > 8 ? 8 : left;
        left -= part;
        draw_from(1, column, tile_at(msa::read32(kBarTiles + static_cast<std::uint32_t>(part) * 4u) & 0x3FFu), bar_colors);
    }
    panel_tile(1, 10, kBarEnd);
    if (g_hud_ammo < 0) {
        for (std::uint32_t i = 0u; i < 3u; ++i) panel_tile(1, 11 + static_cast<int>(i), kInfinity + i);
    } else {
        number(1, 11, 3, g_hud_ammo > 999 ? 999 : g_hud_ammo);
    }
    panel_tile(1, 14, kBlank);
    number(1, 15, 2, g_hud_bombs > 99 ? 99 : g_hud_bombs);
    panel_tile(1, 17, kBorderRight);
    // The third: the frame.
    panel_tile(2, 3, kCornerBottomLeft);
    for (int column = 4; column < 17; ++column) panel_tile(2, column, kBottom);
    panel_tile(2, 17, kCornerBottomRight);
}

// ----- Who is not in the game has its sign in its place, on the left for the first one and on the right for the second one, as the arcade has it: it stays out of the way.
constexpr int kSignLetters = 11, kLetterWidth = 8, kSignWidth = kSignLetters * kLetterWidth, kSignHeight = 16;
constexpr int kFirstSign = 0, kSecondSign = 1;
std::uint16_t g_sign[2][kSignHeight][kSignWidth];
bool g_sign_on[2] = {false, false};

// In the tall letters of the player's sheet, or in the HUD's own with no sheet. The second one's is against the right edge.
void write_sign(int who, const char* text) {
    g_sign_on[who] = true;
    const int length = static_cast<int>(std::strlen(text));
    const int left = who == kSecondSign ? (kSignLetters - length) * kLetterWidth : 0;
    for (int i = 0; i < length; ++i) {
        if (text[i] == ' ') continue;
        const std::uint16_t* tall = msa::tall_letter(text[i]);
        for (int y = 0; y < kSignHeight; ++y) {
            for (int x = 0; x < kLetterWidth; ++x) {
                std::uint16_t pixel = tall != nullptr ? tall[y * kLetterWidth + x] : static_cast<std::uint16_t>(0u);
                if (tall == nullptr && y >= 4 && y < 12) {
                    const std::uint32_t index = msa::read32(kLetters + static_cast<std::uint32_t>(text[i] - 0x20) * kTileBytes + static_cast<std::uint32_t>(y - 4) * 4u) >> (x * 4) & 15u;
                    if (index != 0u) pixel = static_cast<std::uint16_t>(0x8000u | (msa::read16(palette_at(kTextPalette) + index * 2u) & 0x7FFFu));
                }
                g_sign[who][y][left + i * kLetterWidth + x] = pixel;
            }
        }
    }
}

// Its countdown, from 9 to 0, a second each, for as long as what it left stays there. Then PRESS START, or nothing to press it for.
void build_sign(int who, int count, bool ran_out) {
    g_sign_on[who] = false;
    for (auto& row : g_sign[who]) {
        for (auto& pixel : row) pixel = 0u;
    }
    if (msa::continue_on_screen()) return;  // The whole screen's says it all.
    if (ran_out && !msa::any_continue()) {
        write_sign(who, "GAME OVER");
    } else if (count > 0) {
        char text[kSignLetters + 2];
        std::snprintf(text, sizeof(text), "CONTINUE? %d", (count - 1) / kStepsOfANumber);
        write_sign(who, text);
    } else if (g_frames / 32 % 2 == 0) {
        write_sign(who, "PRESS START");
    }
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(0x030020B0u + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) {
            const int value = level + added;
            g_levels[channel][level] = static_cast<std::uint16_t>((value < 0 ? 0 : value > 31 ? 31 : value) << (channel * 5u));
        }
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (!g_hud_on) return g_next_painter ? g_next_painter(index, y, span) : 0;
    if (index > 1) return g_next_painter ? g_next_painter(index - 2, y, span) : 0;
    const int row = y + gba::g_ws_native_view_top;
    // The signs. The second one's HUD takes its place when it is in, and the first one's is the game's, which the view leaves out while it is out.
    const int who = index == 1 ? kFirstSign : kSecondSign;
    if (index == 1 || !g_hud_second_in) {
        const int from = row - g_hud_down;
        if (!g_sign_on[who] || from < 0 || from >= kSignHeight) return 1;
        span->pixels = g_sign[who][from];
        span->x = (who == kFirstSign ? g_hud_left : kCanvasWidth - g_hud_left - kSignWidth) - gba::g_ws_native_view_left;
        span->width = kSignWidth;
        span->key = 0;
        span->levels = g_faded ? g_levels : nullptr;
        return 1;
    }
    // The panel a little lower than the picture, as the first one's.
    for (int x = 0; x < kHudWidth; ++x) {
        const int from = row - g_hud_down - (x >= kPanelColumn * kCell ? g_hud_panel_down : 0);
        g_hud_row[x] = from >= 0 && from < kHudHeight ? g_hud[from][x] : static_cast<std::uint16_t>(0u);
    }
    span->pixels = g_hud_row;
    span->x = kCanvasWidth - g_hud_left - kHudWidth + kEmptyLastColumn - gba::g_ws_native_view_left;
    span->width = kHudWidth;
    span->key = 0;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

void install() {
    msa::before(kCameraPoint, camera_point);
    msa::before(kCameraUpAndDown, camera_up_and_down);
    msa::before(kZones, zones_looked);
    msa::before(kAfterZones, zones_seen);
    msa::before(kActorLoop, actor_runs);
    msa::before(kUpdateButtons, buttons_update);
    msa::before(kActorReset, actor_reset);
    msa::before(kDamage, damage_coming);
    msa::before(kControlsOff, for_both);
    msa::before(kControlsOn, for_both);
    msa::before(kAfterItemLooks, item_looked);
    msa::before(kPlayerAnew, first_starts_anew);
    msa::before(0x0801EE66u, getting_in_picture);
    msa::before(0x0802400Au, getting_in_picture);
    msa::replace("two_players_by_index", 0x08006FB4u, player_by_index);
    msa::replace("two_players_is_one", 0x08006FECu, is_a_player);
    msa::before(0x08003B64u, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    ++g_frames;
    const std::uint32_t second = msa::read32(kKeptSecond);
    // Once in, its Start also pauses, from when the one that made it join is let go.
    // Left out of the view, its Start brings it down, and does not pause.
    if (second == 0u || msa::read32(kKeptLeftOut) == 2u) g_host_two_players = 1;
    else if ((~g_host_keyinput2 & kStart) == 0u) g_host_two_players = 2;
    if (second != 0u) write16(second + kTile, kSecondTile);
    // The logic stands still under the whole screen's continue, so its Start is looked at from here.
    if (msa::continue_on_screen()) {
        const std::uint32_t held = (~g_host_keyinput2 & 0x3FFu) | msa::read32(kKeptTestKeys);
        const std::uint32_t fresh = held & ~msa::read32(kKeptKeys);
        msa::write32(kKeptKeys, held);
        if ((fresh & kStart) != 0u && msa::read32(kKeptWanted) == 0u && msa::second_takes_big_continue()) {
            // Already paid for, and the same as any Start from here on.
            msa::write32(kKeptWanted, 1u);
            msa::write32(kKeptHasWeapons, 0u);
            msa::write32(kKeptLives, static_cast<std::uint32_t>(setting_number("arcade.lives", 3) - 1));
            msa::write32(kKeptComes, kComesByStart);
        }
    }
    if (g_hud_seen != msa::settings_version()) {
        g_hud_seen = msa::settings_version();
        g_hud_left = setting_number("hud.left", 7);
        g_hud_down = setting_number("hud.down", 7);
        g_hud_panel_down = setting_number("hud.panel_down", 4);
    }
    g_hud_on = (msa::read16(kPanelCorner) & 0x3FFu) == kPanelCornerTile && (gbarecomp::active_bus()->io().read16(0u) & 0x100u) != 0u;
    if (!g_hud_on) return;
    g_hud_second_in = second != 0u;
    // Only while the level plays: not over the mission's end. And between lives, on its way back, there is nothing to press.
    const bool playing = msa::read32(kLevelManager + kState) == kManagerPlays;
    if (second != 0u) build_hud(second);
    else if (!playing || msa::read32(kKeptWanted) != 0u) g_sign_on[kSecondSign] = false;
    else build_sign(kSecondSign, static_cast<int>(msa::read32(kKeptCount)), msa::read32(kKeptWasIn) != 0u);
    if (playing && msa::first_is_out()) build_sign(kFirstSign, msa::first_countdown(), true);
    else g_sign_on[kFirstSign] = false;
}

void changed(bool on) {
    g_on = on;
    gba::g_rom_read32_override = on ? literal_read : nullptr;
    g_second_runs = false;
    if (!on) {
        g_host_two_players = 0;
        g_hud_on = false;
    }
}

}  // namespace

std::uint32_t msa::second_soldier() {
    return g_on ? msa::read32(kKeptSecond) : 0u;
}

std::uint32_t msa::second_vehicle() {
    return msa::read16(kKeptVehicle);
}

bool msa::second_plays() {
    if (!g_on || msa::read32(kKeptWanted) == 0u || (msa::read16(kLevelFlags) & kVehicleParts) != 0u) return false;
    const std::uint32_t second = msa::read32(kKeptSecond);
    return second == 0u || !is_dead(second) || static_cast<int>(msa::read32(kKeptLives)) > 0;
}

bool msa::second_holds_start() {
    return g_on && msa::read32(kKeptSecond) != 0u && (((~g_host_keyinput2 & 0x3FFu) | msa::read32(kKeptTestKeys)) & kStart) != 0u;
}

// At a new mission everyone is back: what it carries, its lives, and if it had run out, it comes in by itself.
void msa::second_starts_anew() {
    if (!g_on) return;
    msa::write32(kKeptHasWeapons, 0u);
    if (msa::read32(kKeptWasIn) != 0u) msa::write32(kKeptWanted, 1u);
    msa::write32(kKeptWasIn, 0u);
    msa::write32(kKeptCount, 0u);
    msa::write32(kKeptGun, 0u);
    msa::write32(kKeptLanding, 0u);
    msa::write32(kKeptComes, kComesBesideFirst);
    if (msa::read32(kKeptWanted) != 0u) msa::write32(kKeptLives, static_cast<std::uint32_t>(setting_number("arcade.lives", 3) - 1));
}

void msa::followed_soldiers(std::uint32_t* soldier, std::uint32_t* also) {
    *soldier = kPlayer;
    *also = 0u;
    if (!g_on) return;
    const std::uint32_t second = msa::read32(kKeptSecond);
    if (second == 0u) {
        if (msa::first_is_out()) *soldier = 0u;
        return;
    }
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 2u) return;
    const bool second_counts = !is_dead(second) && !msa::second_entering();
    if (msa::first_is_out() || left_out == 1u || is_dead(kPlayer) || msa::first_entering()) {
        if (second_counts) *soldier = second;
        return;
    }
    if (second_counts) *also = second;
}

int msa::left_out_soldier() {
    return g_on ? static_cast<int>(msa::read32(kKeptLeftOut)) : 0;
}

bool msa::left_out_moves(std::uint32_t actor) {
    if (!g_on) return false;
    const std::uint32_t left_out = msa::read32(kKeptLeftOut);
    if (left_out == 0u) return false;
    const std::uint32_t soldier = left_out == 1u ? kPlayer : msa::read32(kKeptSecond);
    const std::uint32_t ridden = msa::read16(left_out == 1u ? kPlayerVehicle : kKeptVehicle);
    return actor == soldier || (ridden != 0u && (actor & 0xFFFFu) == ridden);
}

int msa::soldier_ground(int who) {
    const std::uint32_t soldier = who == 0 ? kPlayer : msa::read32(kKeptSecond);
    if ((msa::read32(kKeptGroundKnown) & (1u << who)) != 0u) return static_cast<int>(msa::read32(kKeptGroundY + static_cast<std::uint32_t>(who) * 4u));
    return soldier != 0u ? body_y(soldier) : 0;
}

bool msa::first_asks_to_come_down() {
    if (!g_on || msa::read32(kKeptLeftOut) != 1u || msa::read32(kKeptLeftFalling) != 0u || msa::read16(kPlayerVehicle) != 0u) return false;
    comes_down(1u, msa::read32(kKeptSecond));
    return true;
}

std::uint32_t msa::soldier_playing(int who) {
    if (who == 0) return msa::first_is_out() || is_dead(kPlayer) || msa::first_entering() ? 0u : kPlayer;
    const std::uint32_t second = msa::second_soldier();
    return second == 0u || is_dead(second) || msa::second_entering() ? 0u : second;
}

std::uint32_t msa::soldier_vehicle(int who) {
    const std::uint32_t ridden = msa::read16(who == 0 ? kPlayerVehicle : kKeptVehicle);
    return ridden != 0u ? 0x02000000u | ridden : 0u;
}

MSA_LIVE_FEATURE(two_players, "two_players", nullptr, install, frame, changed);
