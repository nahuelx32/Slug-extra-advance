// The M-15A Bradley, the arcade's missile launcher, which this game does not have: it backs off or comes closer, sets its launcher up or down, gets ready with
// fire at its back and lets go of six missiles, one from each tube in turn. With the launcher up they go over in a curve, and with it down low and fast;
// both land about 150 ahead of it. With the soldier near it fires low, and if not the other way than the last time. Once beaten it comes apart, lies as a
// wreck and blows up.
// Placed with the editor (tools/spawns.py). See CLAUDE.md, "The Bradley".
//
// It is made of what the ROM has and no level uses, as the Di-Cokka is: type 0x4B, whose table has the green tank's frames and whose first state, 0x080372A4,
// is this file's from its first step, which does what the green tank's start does (0x0804B1B4); it takes hits, blinks and dies as any tank. Its missiles are
// actors in the first state of type 0x4C. How long each frame lasts, where the fire goes and the missiles' whole way were measured in the player's clip of
// the arcade, 60 pictures a second, two for each step here. All it keeps is in the actors' data, so states bring it.
//
// Without its sheet, build/bradley.bin from tools/bradley.py, type 0x4B is whatever the ROM has for it. MSA_BRADLEY_LOG=1 prints what it goes on to do.
#include "enemy_sheets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kCameraX = 0x0300443Au, kReturnsHere = 0xF0000001u, kNoActor = 0x020004E0u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kType = 4u, kState = 8u, kParent = 0x14u, kFlip = 0x27u, kFlash = 0x29u, kDepth = 0x32u, kDepthNow = 0x34u, kTable = 0x38u, kFrames = 0x3Cu, kBody = 0xA4u, kLife = 0xA8u, kBox = 0xACu,
                        kDeadByte = 0xBCu, kSpeedAlong = 0xC0u, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kBodyGoesX = 8u, kBodyGoesUp = 0xCu;
constexpr std::uint32_t kLooksRight = 1u, kOnGround = 0x80u, kAgainstWall = 1u, kIsDead = 0x80u, kTougher = 0xB7u;
// Its states, the turret that the game makes for every tank, which this one has in its picture, and where a tank goes as it dies.
constexpr std::uint32_t kTank = 0x080372A4u, kMissile = 0x08037268u, kTurret = 0x0804BD54u, kTankDies = 0x0804B83Du, kBeaten = 0x0805BB61u;
constexpr std::uint32_t kTankType = 0x4Bu, kShellType = 0xBBu;
// The green tank's start, piece by piece: its tiles, its record's words, its place on the floor with its turret, and its life by the rank.
constexpr std::uint32_t kBlocks = 0x0805B8F0u, kReadsRecord = 0x0804C548u, kOnFloor = 0x0804C594u, kRank = 0x0802E090u, kLifeByRank = 0x083D046Eu, kTiles = 0x3Au, kDataMoves = 0x25u;
// The game's: a tank's step that moves it, which says if something is in its way, the one that keeps it on the ground, the end of all its steps, with its
// hits, and how its shell blows up.
constexpr std::uint32_t kDrives = 0x0804C884u, kStands = 0x0804C820u, kTankStepEnds = 0x0804B7D0u, kStopsDead = 0x080074F8u, kShellEnds = 0x0804C308u;
constexpr std::uint32_t kAnimates = 0x0801162Cu, kAnimation = 0x080115BCu, kMovesInAir = 0x0800FB98u, kAttacks = 0x0805E018u, kTakesHits = 0x0805E654u, kNew = 0x080041E0u, kPlaced = 0x0800750Cu,
                        kRemove = 0x08004334u, kLeavesGroup = 0x0802E620u, kPushes = 0x0805EA74u, kSong = 0x08071FA8u, kSongStops = 0x08072074u;
constexpr std::uint32_t kExplosion = 0x0802C679u, kBigExplosion = 0x0802C6D1u, kPastTheBox = 2u;
constexpr std::uint32_t kEngine = 0x4Eu, kLaunchSound = 0x4Au, kWreckSound = 0x7Fu, kNoPalette = 0x017u, kBlink = 0x039u;

// In each one's data, from +0x30 on, which a tank's code does not use.
constexpr std::uint32_t kDoes = 0x30u, kStep = 0x32u, kTimes = 0x34u, kShaken = 0x36u, kUp = 0x38u, kFired = 0x3Au, kHome = 0x3Cu, kMark = 0x3Eu, kWent = 0x40u, kLifeWas = 0x42u, kChecked = 0x44u;
constexpr std::uint32_t kMarked = 0xB7ADu;
enum Does : std::uint32_t { kIdles, kGoes, kSettles, kLauncher, kHolds, kCharges, kFires, kTurns, kWreck, kBlows };
enum Way : std::uint32_t { kNone, kAhead, kBack };
enum Fired : std::uint32_t { kNotYet, kFiredUp, kFiredDown };

// Frames, by steps. Standing it is the first one, with the second now and then; hit hard it rocks, by the frames of stopping.
constexpr std::int8_t kIdleFrames[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 1, 1};
constexpr std::int8_t kSettleFrames[] = {0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, -1, -1, -1, -1};  // Of stopping. Minus one is the tank as it stands.
constexpr std::int8_t kShakenFrames[] = {2, 3, 3, 2, 0, 1, 1};
// A missile's 18 steps: the launch, standing, and the two dark ones before the next, which are others with the launcher down. Getting ready it goes round
// those three dark ones.
constexpr int kPeriod = 18, kMissiles = 6, kChargeSteps = 31, kLaunchFrames = 4, kDarkAt = 16, kStandsFrame = -1;
constexpr std::int8_t kDarkUp[] = {2, 0, 1}, kDarkDown[] = {0, 1, 2}, kBeforeUp[] = {2, 0}, kBeforeDown[] = {0, 1};
constexpr int kLauncherFrames = 9, kLauncherSteps = 29, kHoldSteps = 6, kTurnFrames = 11, kTurnSteps = 22;
constexpr int kWreckFrames = 20, kWreckLies = 32, kGoneAt = 3, kBlowSteps = 24, kBlastEvery = 4;

// Places, from its middle on the ground, with it looking to the left.
constexpr int kHalf = 36, kAwakeX = 190, kFarX = 300, kBehind = 10, kFloorStep = 14;
// How far the soldier is: nearer than this it fires low, and it comes closer from further than that, to this far, or for a stretch. It backs off a
// stretch too, not far from where it started.
constexpr int kNear = 126, kComesFrom = 115, kComesTo = 132, kTooNear = 96, kLeastAhead = 12, kMostAhead = 36, kBackSteps = 24, kBackMost = 48, kAheadMost = 140;
constexpr double kDriveSpeed = 1.9;
constexpr int kStrongHit = 30;
constexpr std::uint32_t kShotDepth = 0x8830u, kBehindDepth = 0x87F0u;

// A missile's way, measured: where its middle is from the tank's, step by step from the launch's flash, and which of its pictures it has. After that it goes
// on as it went. The pictures are at 45, 39, 34, 23, 11, 6 and 0 degrees up, then 6, 11, 22, 34, 39, 45, 51, 56, 67 and 79 down.
struct Place {
    std::int16_t x, up;
};
constexpr Place kUpWay[] = {{-17, 83}, {-20, 86}, {-23, 89}, {-26, 92}, {-29, 95}, {-32, 98}, {-34, 100}, {-37, 101}, {-40, 101}, {-42, 107}, {-45, 110}, {-48, 109}, {-51, 112},
                            {-55, 112}, {-58, 114}, {-61, 112}, {-64, 110}, {-68, 110}, {-71, 108}, {-74, 105}, {-77, 102}, {-79, 99}, {-82, 96}, {-85, 93}, {-87, 90}, {-90, 87},
                            {-93, 82}, {-96, 77}, {-99, 72}, {-102, 66}, {-105, 60}, {-108, 54}, {-111, 48}, {-115, 42}, {-118, 36}, {-121, 28}, {-124, 20}};
constexpr std::int8_t kUpPictures[] = {0, 0, 0, 0, 1, 2, 3, 3, 3, 5, 6, 6, 7, 8, 9, 9, 9, 10, 11, 11, 12, 12, 12, 12, 12, 13, 13, 13, 14, 14, 14, 14, 14, 15};
constexpr Place kDownWay[] = {{-34, 43}, {-40, 43}, {-45, 43}, {-51, 43}, {-56, 43}, {-62, 43}, {-67, 45}, {-73, 43}, {-79, 43}, {-85, 41}, {-90, 42},
                              {-96, 39}, {-101, 36}, {-107, 33}, {-112, 30}, {-119, 28}, {-124, 24}, {-130, 20}, {-135, 15}, {-141, 10}, {-146, 8}};
constexpr std::int8_t kDownPictures[] = {6, 6, 6, 6, 6, 6, 7, 7, 8, 8, 9, 9, 9, 9, 9, 10, 10, 11};
constexpr double kPictureAngles[] = {45, 39, 34, 23, 11, 6, 0, -6, -11, -22, -34, -39, -45, -51, -56, -67, -79};
// Its four tubes, in the order it fires them: how far each is from the first.
constexpr Place kUpTubes[] = {{0, 0}, {-7, -7}, {-9, 0}, {-15, -7}}, kDownTubes[] = {{0, 0}, {0, -11}, {-6, -1}, {-6, -11}};
constexpr int kTrailFrom = 3, kTrailEvery = 2, kTailBack = 24, kMissileLasts = 90, kInTheFire = 3, kNoseAhead = 9, kOverGround = 9;  // Its first steps it is in the launch's fire, and not seen.

// Where the ROM has nothing, past what dicokka.cpp writes: the boxes it is hit in, launcher up and down, and what a missile hits.
constexpr std::uint32_t kOurs = 0x087D8100u, kRomBase = 0x08000000u, kBoxUp = kOurs, kBoxDown = kOurs + 0x20u, kMissileHits = kOurs + 0x40u, kBlastHits = kOurs + 0x58u,
                        kMissileBox = kOurs + 0x70u;
constexpr std::int16_t kWritten[] = {2, 2, 0, 0, 0, 0, -34, 0, 66, 58, -32768, -32768, -32768, -32768, 0, 0,  // The first word is what it is made of: 2 metal, as all the tanks'.
                                     2, 2, 0, 0, 0, 0, -36, 0, 72, 44, -32768, -32768, -32768, -32768, 0, 0,
                                     -9, -9, 18, 18, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768,  // Of the class and kind of a tank's shell.
                                     -18, -12, 36, 38, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768,  // And where it lands: whoever is next to it.
                                     4, 2, 0, 0, 0, 0, -11, -11, 22, 22, -32768, -32768, -32768, -32768, 0, 0};  // What a missile is hit in: 4, a shell.

constexpr char kChargeSound[] = "bradley charges";  // Of sounds.ini.

msa::Sheet g_sheet;  // As it was read. What is drawn is a copy: the first use of one puts its colors in for good, and the blink's copy is made of this.
bool g_loaded = false, g_log = false;

msa::Sheet& sheet() { return msa::sheet_worn(g_sheet, kNoPalette); }

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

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

std::uint32_t data_of(std::uint32_t actor) { return msa::read32(actor + kData); }
std::uint32_t get(std::uint32_t actor, std::uint32_t what) { return msa::read16(data_of(actor) + what); }
void set(std::uint32_t actor, std::uint32_t what, std::uint32_t value) { write16(data_of(actor) + what, value); }
int x_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyX); }
int y_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyY); }
bool to_the_right(std::uint32_t actor) { return (msa::read8(actor + kFlip) & kLooksRight) != 0u; }
int way_of(std::uint32_t actor) { return to_the_right(actor) ? 1 : -1; }
bool ours(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && get(actor, kMark) == kMarked; }
bool a_tank(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && msa::read16(actor + kType) == kTankType; }
bool is_up(std::uint32_t tank) { return get(tank, kUp) != 0u; }
std::uint32_t fixed(double value) { return static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(value * 65536.0))); }
int from_the_middle(std::uint32_t actor) { return x_of(actor) - s16(kCameraX) - 120; }

void does(std::uint32_t actor, std::uint32_t what) {
    set(actor, kDoes, what);
    set(actor, kStep, 0u);
    if (g_log) std::fprintf(stderr, "[bradley] step %u: %08X goes on to %u at %d,%d, launcher %s, life %d\n", msa::read16(kSteps), actor, what, x_of(actor), y_of(actor), is_up(actor) ? "up" : "down", s16(actor + kLife));
}

void begin(std::uint32_t actor) {
    for (std::uint32_t at = kDoes; at <= kChecked; at += 2u) set(actor, at, 0u);
    set(actor, kMark, kMarked);
}

void explosion(std::uint32_t from, std::uint32_t kind, int x, int up) {
    const std::uint32_t made = guest_call(kNew, from, kind, 0x30u);
    if (made != kNoActor) guest_call(kPlaced, from, made, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(up));
}

// A set of the sheet played at a place from it, for one that looks to the left.
void effect(std::uint32_t from, const char* set, int x, int up, int steps_a_frame, bool over = true) {
    const bool right = to_the_right(from);
    msa::sheet_effect(sheet(), set, x_of(from) + (right ? -x : x), y_of(from) + up, 1, over ? kShotDepth : kBehindDepth, steps_a_frame, over, right);
}

// The soldier it goes for: the nearer one in the game. 0 with none.
std::uint32_t target_of(std::uint32_t actor) {
    std::uint32_t best = 0u;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = msa::soldier_playing(who);
        if (soldier != 0u && (best == 0u || std::abs(x_of(soldier) - x_of(actor)) < std::abs(x_of(best) - x_of(actor)))) best = soldier;
    }
    return best;
}

// How far ahead of it the soldier is, or far off with none.
int ahead_of(std::uint32_t tank) {
    const std::uint32_t soldier = target_of(tank);
    return soldier != 0u ? (x_of(soldier) - x_of(tank)) * way_of(tank) : kFarX;
}

// A floor to go on to, about as high as this one, ahead of it or behind.
bool floor_to(std::uint32_t tank, int side) {
    const int x = x_of(tank) + side * (kHalf + 4), y = y_of(tank);
    for (int up = -kFloorStep; up <= kFloorStep; ++up)
        if (msa::map_solid(x, y + up - 1) && !msa::map_solid(x, y + up)) return true;
    return false;
}

// ----- The tank.

void fires_low_or_high(std::uint32_t tank);

// After a volley it backs off a stretch, and after that it comes closer to the soldier, by turns, as in the clip.
void moves(std::uint32_t tank) {
    if (target_of(tank) == 0u || std::abs(from_the_middle(tank)) > kAwakeX) return set(tank, kStep, 0u);
    const int ahead = ahead_of(tank), way = way_of(tank), from_home = (x_of(tank) - s16(data_of(tank) + kHome)) * way;
    if (ahead < -kBehind) return fires_low_or_high(tank);
    const bool back = get(tank, kWent) != kBack && get(tank, kFired) != kNotYet;
    set(tank, kTimes, 0u);
    if (back && from_home > -kBackMost && floor_to(tank, -way)) {
        set(tank, kWent, kBack);
    } else if (!back && ahead > kComesFrom && from_home < kAheadMost && floor_to(tank, way)) {
        set(tank, kWent, kAhead);
    } else {
        set(tank, kWent, back ? kBack : kAhead);  // With nowhere to go its turn is spent all the same.
        return fires_low_or_high(tank);
    }
    guest_call(kSong, kEngine);
    does(tank, kGoes);
}

void drive(std::uint32_t tank, int step) {
    const bool back = get(tank, kWent) == kBack;
    const int way = way_of(tank) * (back ? -1 : 1), ahead = ahead_of(tank), from_home = (x_of(tank) - s16(data_of(tank) + kHome)) * way_of(tank);
    const bool can = floor_to(tank, way);
    msa::write32(tank + kSpeedAlong, fixed(can ? kDriveSpeed * way : 0.0));
    const bool blocked = guest_call(kDrives, tank) != 0u || !can;
    const bool enough = back ? step + 1 >= kBackSteps || from_home <= -kBackMost
                             : step + 1 >= kMostAhead || (step + 1 >= kLeastAhead && ahead <= kComesTo) || ahead <= kTooNear || from_home >= kAheadMost;
    if (!blocked && !enough) return;
    guest_call(kSongStops, kEngine);
    guest_call(kStopsDead, tank);
    does(tank, kSettles);
}

// It gets ready, with the fire at its back from the first step.
void charges(std::uint32_t tank) {
    effect(tank, is_up(tank) ? "rear" : "reard", 0, 0, 1, false);
    if (msa::feature_on("arcade_sounds")) msa::play_sound(kChargeSound, true);  // The arcade's: the GBA has nothing like it.
    does(tank, kCharges);
}

// Which way its launcher goes for the next volley, and around if the soldier got behind it, which it does with the launcher up.
void fires_low_or_high(std::uint32_t tank) {
    const int ahead = ahead_of(tank);
    const bool up = is_up(tank), behind = ahead < -kBehind;
    const bool wants_up = behind || (ahead >= kNear && get(tank, kFired) != kFiredUp);
    set(tank, kChecked, 0u);
    if (wants_up != up) return does(tank, kLauncher);
    if (behind) return does(tank, kTurns);
    charges(tank);
}

void launches(std::uint32_t tank, int which, bool up);
void flashes(std::uint32_t tank, int which, bool up);

void alive(std::uint32_t tank) {
    const std::uint32_t doing = get(tank, kDoes), shaken = get(tank, kShaken);
    const int step = static_cast<int>(get(tank, kStep));
    set(tank, kStep, static_cast<std::uint32_t>(step) + 1u);
    if (shaken != 0u) set(tank, kShaken, shaken - 1u);
    if (doing == kGoes) return drive(tank, step);
    guest_call(kStopsDead, tank);
    guest_call(kStands, tank);
    const bool up = is_up(tank);
    switch (doing) {
        case kIdles:
            if (step + 1 >= static_cast<int>(std::size(kIdleFrames))) moves(tank);
            break;
        case kSettles:
            if (step + 1 >= static_cast<int>(std::size(kSettleFrames))) fires_low_or_high(tank);
            break;
        case kLauncher:
            if (step + 1 < kLauncherSteps) break;
            set(tank, kUp, up ? 0u : 1u);
            does(tank, kHolds);
            break;
        case kHolds: {
            if (step + 1 < kHoldSteps) break;
            // Once more, as the soldier may have come near while it went up: only once, or it would never fire.
            const int ahead = ahead_of(tank);
            if (ahead < -kBehind && up) return does(tank, kTurns);
            if (up && ahead < kNear && ahead >= -kBehind && get(tank, kChecked) == 0u) {
                set(tank, kChecked, 1u);
                return does(tank, kLauncher);
            }
            charges(tank);
            break;
        }
        case kCharges:
            // The fire at its back goes round with its three dark frames, and on its last step there is only the first.
            if (step % 3 == 2 && step + 2 < kChargeSteps) effect(tank, up ? "rear" : "reard", 0, 0, 1, false);
            if (step + 2 == kChargeSteps) effect(tank, up ? "rear1" : "rear1d", 0, 0, 1, false);
            if (!up && step + 1 == kChargeSteps) flashes(tank, 0, up);
            if (step + 1 < kChargeSteps) break;
            set(tank, kTimes, 0u);
            does(tank, kFires);
            break;
        case kFires: {
            // With the launcher down the flash and the missile come a step sooner, as in the clip.
            const int which = step / kPeriod, at = step % kPeriod;
            if (up && at == 0) flashes(tank, which, up);
            if (!up && at == kPeriod - 1 && which + 1 < kMissiles) flashes(tank, which + 1, up);
            if (at == (up ? 1 : 0)) launches(tank, which, up);
            if (at == kDarkAt - 1 && which + 1 < kMissiles) effect(tank, up ? "rearb" : "rearbd", 0, 0, 1, false);
            if (which + 1 >= kMissiles && at + 1 >= kLaunchFrames) {
                set(tank, kFired, up ? kFiredUp : kFiredDown);
                does(tank, kIdles);
            }
            break;
        }
        case kTurns:
            if (step + 1 < kTurnSteps) break;
            write8(tank + kFlip, msa::read8(tank + kFlip) ^ kLooksRight);
            set(tank, kWent, kNone);
            does(tank, kHolds);
            break;
        default: break;
    }
}

void breaks(std::uint32_t tank) {
    msa::write32(tank + kState, kTank | 1u);
    write8(tank + kFlash, 0xFFu);
    guest_call(kSongStops, kEngine);
    guest_call(kPushes, tank, 0u);
    guest_call(kStopsDead, tank);
    msa::write32(tank + kBox, 0u);
    set(tank, kShaken, 0u);
    // Its launcher on its way up or down comes apart as the nearer of the two.
    if (get(tank, kDoes) == kLauncher && static_cast<int>(get(tank, kStep)) > kLauncherSteps / 2) set(tank, kUp, is_up(tank) ? 0u : 1u);
    if (get(tank, kDoes) == kCharges) msa::stop_sound(kChargeSound);
    guest_call(kSong, kWreckSound);
    explosion(tank, kBigExplosion, -4, 0);
    guest_call(kLeavesGroup, tank);
    does(tank, kWreck);
}

void wreck(std::uint32_t tank) {
    constexpr int kPlaces[][2] = {{-20, 10}, {16, 18}, {-2, 2}, {24, 6}, {-26, 4}, {6, 22}};
    const int step = static_cast<int>(get(tank, kStep));
    set(tank, kStep, static_cast<std::uint32_t>(step) + 1u);
    if (std::abs(from_the_middle(tank)) > kFarX) return msa::write32(tank + kState, kBeaten);
    if (get(tank, kDoes) == kWreck) {
        if (step == 2) explosion(tank, kBigExplosion, 8, is_up(tank) ? 34 : 18);
        if (step >= kWreckLies) does(tank, kBlows);
        return;
    }
    const std::size_t blast = static_cast<std::size_t>(step / kBlastEvery);
    if (step == 0) explosion(tank, kBigExplosion, 0, 0);
    if (step % kBlastEvery == 0 && blast < std::size(kPlaces)) explosion(tank, kExplosion, kPlaces[blast][0], kPlaces[blast][1]);
    if (step >= kBlowSteps) msa::write32(tank + kState, kBeaten);
}

// Its first step: what the green tank's start does, with this one's life.
bool starts(std::uint32_t tank) {
    if (guest_call(kBlocks, tank, 0u, kTiles) != 0u) {
        guest_call(kRemove, tank);
        return false;
    }
    guest_call(kReadsRecord, tank);
    guest_call(kOnFloor, tank);
    write16(tank + kLife, (guest_call(kRank, tank, kLifeByRank) & 0xFFFFu) * 2u);  // Twice the green one's.
    guest_call(kStopsDead, tank);
    write8(data_of(tank) + kDataMoves, 0u);
    guest_call(kAnimation, tank, msa::read32(msa::read32(tank + kTable) + 4u), 0x100u);
    begin(tank);
    set(tank, kUp, 1u);
    set(tank, kHome, static_cast<std::uint32_t>(x_of(tank)));
    set(tank, kLifeWas, msa::read16(tank + kLife));
    does(tank, kIdles);
    return true;
}

bool tank_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t tank = cpu->R[0];
    if (!g_loaded || !a_tank(tank)) return false;
    if (get(tank, kMark) != kMarked && !starts(tank)) {
        msa::guest_return(cpu);
        return true;
    }
    if (get(tank, kDoes) >= kWreck) {
        wreck(tank);
        guest_call(kAnimates, tank);
    } else {
        alive(tank);
        guest_call(kAnimates, tank);
        msa::write32(tank + kBox, is_up(tank) ? kBoxUp : kBoxDown);
        guest_call(kTankStepEnds, tank);  // Its hits. Far behind the view it goes away here.
        const std::uint32_t state = msa::read32(tank + kState);
        if (state == kTankDies) {
            breaks(tank);
        } else if (state != kFreeActor) {
            // A hit takes its life in the step of what hit it, so it is the life since its last step that says how hard it was.
            const int life = s16(tank + kLife);
            if (s16(data_of(tank) + kLifeWas) - life >= kStrongHit && get(tank, kShaken) == 0u) set(tank, kShaken, static_cast<std::uint32_t>(std::size(kShakenFrames)));
            set(tank, kLifeWas, static_cast<std::uint32_t>(life));
        }
    }
    msa::guest_return(cpu);
    return true;
}

// It has the turret in its picture.
bool turret_starts(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t turret = cpu->R[0];
    if (!g_loaded || !a_tank(msa::read32(turret + kParent))) return false;
    guest_call(kRemove, turret);
    msa::guest_return(cpu);
    return true;
}

// ----- Its missiles.

const Place* way_of_missile(bool up, std::size_t* length) {
    *length = up ? std::size(kUpWay) : std::size(kDownWay);
    return up ? kUpWay : kDownWay;
}

int picture_at(bool up, std::size_t step) {
    return up ? kUpPictures[std::min(step, std::size(kUpPictures) - 1u)] : kDownPictures[std::min(step, std::size(kDownPictures) - 1u)];
}

// The fire at the launcher's mouth, from the tube whose turn it is: a set shows from the step after it starts.
void flashes(std::uint32_t tank, int which, bool up) {
    const Place tube = (up ? kUpTubes : kDownTubes)[static_cast<std::size_t>(which) % std::size(kUpTubes)];
    effect(tank, up ? "flame" : "flamed", tube.x, tube.up, 1);
}

// And the missile in it.
void launches(std::uint32_t tank, int which, bool up) {
    const Place tube = (up ? kUpTubes : kDownTubes)[static_cast<std::size_t>(which) % std::size(kUpTubes)];
    guest_call(kSong, kLaunchSound);
    const Place first = (up ? kUpWay : kDownWay)[0];
    const std::uint32_t made = guest_call(kNew, tank, kMissile | 1u, 0x20u);
    if (made == kNoActor || msa::actor_number(made) < 0) return;
    guest_call(kPlaced, tank, made, static_cast<std::uint32_t>(first.x + tube.x), static_cast<std::uint32_t>(first.up + tube.up));
    write16(made + kType, kShellType);
    write16(made + kDepth, kShotDepth - 1u);
    write16(made + kDepthNow, kShotDepth - 1u);
    msa::write32(made + kBox, 0u);  // A new actor keeps what the last one in its place had.
    begin(made);
    set(made, kUp, up ? 1u : 0u);
    // Where its way is counted from: the tank's place as it left, and its tube.
    set(made, kHome, static_cast<std::uint32_t>(x_of(made) - (to_the_right(tank) ? -first.x : first.x)));
    set(made, kWent, static_cast<std::uint32_t>(y_of(made) - first.up));
    // An animation of the tank's, whose tables a new actor does not get: it is drawn at each step, and the picture goes in its place. It starts past the
    // command that would give it a box, and with it the tank's shadow.
    msa::write32(made + kTable, msa::read32(tank + kTable));
    msa::write32(made + kFrames, msa::read32(tank + kFrames));
    guest_call(kAnimation, made, msa::read32(msa::read32(made + kTable) + 4u) + kPastTheBox, 0x100u);
    set(tank, kTimes, get(tank, kTimes) + 1u);
}

bool hits_something(std::uint32_t shot, std::uint32_t record) {
    if ((msa::read8(shot + kFlip) & kOnGround) != 0u || (msa::read8(shot + kDeadByte) & kAgainstWall) != 0u) return true;
    return (guest_call(kAttacks, shot, record) & 0xFFFFu) != 0u;
}

bool missile_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t missile = cpu->R[0];
    if (!g_loaded || !ours(missile)) return false;
    const std::size_t step = get(missile, kStep);
    const bool up = is_up(missile);
    set(missile, kStep, static_cast<std::uint32_t>(step) + 1u);
    std::size_t length = 0u;
    const Place* const way = way_of_missile(up, &length);
    // It is put at each place of its way, from where it left, and past the last one it goes on as it went. Moved by a speed, the game's move in the
    // air took a fall of its own off it, and it came down early.
    const std::size_t last = length - 1u, at = std::min(step, last), more = step - at;
    const int along = way[at].x + static_cast<int>(more) * (way[last].x - way[last - 1u].x), over = way[at].up + static_cast<int>(more) * (way[last].up - way[last - 1u].up);
    const int goes_x = s16(data_of(missile) + kHome) + (to_the_right(missile) ? -along : along) - x_of(missile), goes_up = s16(data_of(missile) + kWent) + over - y_of(missile);
    const std::uint32_t body = msa::read32(missile + kBody);
    for (const std::uint32_t place : {0u, 0x14u}) msa::write32(body + place, msa::read32(body + place) + fixed(goes_x));
    for (const std::uint32_t place : {4u, 0x18u}) msa::write32(body + place, msa::read32(body + place) + fixed(goes_up));
    msa::write32(body + kBodyGoesX, 0u);
    msa::write32(body + kBodyGoesUp, 0u);
    if (static_cast<int>(step) >= kTrailFrom && (static_cast<int>(step) - kTrailFrom) % kTrailEvery == 0) {
        const double tilt = kPictureAngles[picture_at(up, step)] * 3.14159265358979 / 180.0;
        const int back = static_cast<int>(std::lround(kTailBack * std::cos(tilt))), down = static_cast<int>(std::lround(kTailBack * std::sin(tilt)));
        msa::sheet_effect(sheet(), "trail", x_of(missile) - back * way_of(missile), y_of(missile) - down, 1, kShotDepth - 2u, 1, false, to_the_right(missile));
    }
    guest_call(kMovesInAir, missile);
    // It stops what is fired at it, as a shield does, and nothing hurts it: in the arcade the soldier's bullets end on a missile, which goes on (the
    // player's clip of 2026-12-21). Its box is there between its steps and not as it draws, or it would cast a shadow of the tank's frame it plays; with
    // all of a hit taken off (+0xB7, in percent) it loses nothing, and score.cpp gives no points for such a hit. The game's safe bit does not last to the
    // next step's shots.
    msa::write32(missile + kBox, 0u);
    guest_call(kAnimates, missile);
    if (step > static_cast<std::size_t>(kInTheFire)) {
        msa::write32(missile + kBox, kMissileBox);
        write16(missile + kLife, 0x7FFFu);
        write8(missile + kTougher, 100u);
        write8(missile + kDeadByte, msa::read8(missile + kDeadByte) & ~kIsDead);
        guest_call(kTakesHits, missile);
    }
    // It blows up with its middle this close over the ground, as in the clip, both ways, or with its nose in a wall. And what blows up is its nose.
    const double points = kPictureAngles[picture_at(up, step)] * 3.14159265358979 / 180.0;
    const int ahead = static_cast<int>(std::lround(kNoseAhead * std::cos(points))) * way_of(missile), higher = static_cast<int>(std::lround(kNoseAhead * std::sin(points)));
    const bool lands = step > static_cast<std::size_t>(kInTheFire) && (msa::map_solid(x_of(missile), y_of(missile) - kOverGround) || msa::map_solid(x_of(missile) + ahead, y_of(missile) + higher));
    const bool hits = hits_something(missile, kMissileHits);
    if (lands || hits || step > static_cast<std::size_t>(kMissileLasts)) {
        if (lands && !hits) {
            for (const std::uint32_t at : {0u, 0x14u}) msa::write32(body + at, msa::read32(body + at) + fixed(ahead));
            for (const std::uint32_t at : {4u, 0x18u}) msa::write32(body + at, msa::read32(body + at) + fixed(higher));
            guest_call(kAttacks, missile, kBlastHits);
        }
        guest_call(kShellEnds, missile);
    } else if (std::abs(from_the_middle(missile)) > kFarX) {
        guest_call(kRemove, missile);
    }
    msa::guest_return(cpu);
    return true;
}

// ----- Pictures.

const msa::SheetCel* tank_cel(std::uint32_t tank) {
    const std::uint32_t doing = get(tank, kDoes), shaken = get(tank, kShaken);
    const bool up = is_up(tank);
    const std::size_t step = static_cast<std::size_t>(std::max(0, static_cast<int>(get(tank, kStep)) - 1));
    const auto cel = [up](const char* name, const char* down, int frame) { return msa::sheet_cel(sheet(), up ? name : down, static_cast<std::size_t>(frame)); };
    const auto stands = [&]() {
        if (shaken != 0u) return cel("stop", "stopd", kShakenFrames[std::size(kShakenFrames) - std::min<std::size_t>(shaken, std::size(kShakenFrames))]);
        return cel("idle", "idled", 0);
    };
    switch (doing) {
        case kIdles: return shaken != 0u ? stands() : cel("idle", "idled", kIdleFrames[std::min(step, std::size(kIdleFrames) - 1u)]);
        case kGoes: {
            const int frame = static_cast<int>(step * 2u / 3u % 8u);
            return cel("walk", "walkd", get(tank, kWent) == kBack ? 7 - frame : frame);
        }
        case kSettles: {
            const int frame = kSettleFrames[std::min(step, std::size(kSettleFrames) - 1u)];
            return frame < 0 ? stands() : cel("stop", "stopd", frame);
        }
        case kLauncher: {
            // Four steps on its first and on its last, three on the others; down is the same from the end.
            const int frame = std::clamp((static_cast<int>(step) - 1) / 3, 0, kLauncherFrames - 1);
            return msa::sheet_cel(sheet(), "raise", static_cast<std::size_t>(up ? kLauncherFrames - 1 - frame : frame));
        }
        case kHolds: return stands();
        case kCharges: return cel("shoot", "shootd", (up ? kDarkUp : kDarkDown)[step % 3u]);
        case kFires: {
            const int at = static_cast<int>(step) % kPeriod;
            if (at < kLaunchFrames) return cel("shoot", "shootd", 3 + at);
            if (at >= kDarkAt && static_cast<int>(step) / kPeriod + 1 < kMissiles) return cel("shoot", "shootd", (up ? kBeforeUp : kBeforeDown)[at - kDarkAt]);
            return stands();
        }
        case kTurns: return msa::sheet_cel(sheet(), "turn", std::min<std::size_t>(step * kTurnFrames / kTurnSteps, kTurnFrames - 1));
        case kBlows: return step < static_cast<std::size_t>(kGoneAt) ? cel("wreck", "wreckd", kWreckFrames - 1) : nullptr;
        default: break;
    }
    // Coming apart, a frame a step, and then its last two by turns.
    if (step < static_cast<std::size_t>(kWreckFrames)) return cel("wreck", "wreckd", static_cast<int>(step));
    return cel("wreck", "wreckd", kWreckFrames - 2 + static_cast<int>(step / 4u % 2u));
}

// The same one all in the flat color of the game's blink, on the steps that it blinks one that was hit: the palette it would draw it with then.
const msa::SheetCel* lit(std::uint32_t tank, const msa::SheetCel* cel) {
    const int count = static_cast<std::int8_t>(msa::read8(tank + kFlash));
    if (cel == nullptr || count < 0 || (count & 1) == 0) return cel;
    const auto all_alike = [](msa::Sheet& sheet) {
        for (msa::SheetCel& one : sheet.cels)
            for (auto& pixels : one.pixels)
                for (std::uint16_t& pixel : pixels)
                    if (pixel != 0u) pixel = 0x4001u;
    };
    const std::size_t which = static_cast<std::size_t>(cel - sheet().cels.data());
    msa::Sheet& blinking = msa::sheet_worn(g_sheet, kBlink, all_alike);
    msa::sheet_cel(blinking, "idle", 0u);  // Asking for any of them gives all their colors.
    return &blinking.cels[which];
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_loaded || !ours(actor)) return false;
    const std::uint32_t state = msa::read32(actor + kState) & ~1u;
    static const msa::SheetCel kNothing{};
    const msa::SheetCel* cel = nullptr;
    if (a_tank(actor)) cel = state == (kBeaten & ~1u) ? nullptr : lit(actor, tank_cel(actor));
    else if (state == kMissile) cel = static_cast<int>(get(actor, kStep)) <= kInTheFire ? nullptr : msa::sheet_cel(sheet(), "missile", static_cast<std::size_t>(picture_at(is_up(actor), get(actor, kStep) - 1u)));
    else return false;
    *picture = msa::sheet_picture(cel != nullptr ? *cel : kNothing, flipped);
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static bool written = false;
    if (written || !g_loaded) return;
    written = true;
    const gba::GbaBus* const bus = gbarecomp::active_bus();
    if (bus == nullptr || kOurs - kRomBase + sizeof(kWritten) > bus->rom_size()) {
        g_loaded = false;
        return;
    }
    std::uint8_t* const rom = const_cast<std::uint8_t*>(bus->rom_ptr()) + (kOurs - kRomBase);
    for (std::size_t i = 0; i < std::size(kWritten); ++i) {
        rom[i * 2u] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(kWritten[i]) & 0xFFu);
        rom[i * 2u + 1u] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(kWritten[i]) >> 8);
    }
}

void install() {
    g_log = std::getenv("MSA_BRADLEY_LOG") != nullptr;
    g_loaded = msa::load_sheet("bradley.bin", kNoPalette,
                               {"idle", "walk", "stop", "idled", "walkd", "stopd", "raise", "shoot", "shootd", "wreck", "wreckd", "turn", "flame", "flamed", "missile", "rear", "rearb", "rear1", "reard",
                                "rearbd", "rear1d", "trail"},
                               &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::replace("bradley", kTank, tank_step);
    msa::replace("bradley_turret", kTurret, turret_starts);
    msa::replace("bradley_missile", kMissile, missile_step);
}

}  // namespace

MSA_FEATURE(bradley, "bradley", nullptr, install, frame);
