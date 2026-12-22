// The Di-Cokka, the arcade's tank, which this game does not have: it drives a little, stops, aims and fires two shells straight ahead, over whoever ducks,
// and again, running over whoever on foot is in its way, turns if the soldier gets behind it, and once beaten its hatch opens and a soldier comes out, with an RPG-2 or with
// nothing. Then the wreck blows up.
// Placed with the editor (tools/spawns.py). See CLAUDE.md, "The Di-Cokka".
//
// It is made of what the ROM has and no level uses: type 0x46, the green tank standing still (first state 0x0804B1B4, then 0x0804B220), which takes hits,
// blinks and dies as any tank, with this file's step in place of the second one. Its shells, its soldier, his rocket and the tube he throws away are
// actors in the first states of types 0x47 to 0x4A, which no level has either. How long each frame lasts and how far it goes were measured in the player's
// clips of the arcade, 60 pictures a second, two for each step here. All it keeps is in the actors' data, so states bring it.
//
// Without its sheets, build/dicokka.bin from tools/dicokka.py, type 0x46 is the green tank standing still. MSA_DICOKKA_LOG=1 prints what it goes on to do.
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
                        kHitSide = 0xB5u, kDeadByte = 0xBCu, kSpeedAlong = 0xC0u, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kBodyGoesX = 8u, kBodyGoesUp = 0xCu;
constexpr std::uint32_t kIsDead = 0x80u, kLooksRight = 1u, kOnGround = 0x80u, kAgainstWall = 1u;
// The states, the turret that the game makes for every tank, which this one has in its picture, and where a tank goes as it dies.
constexpr std::uint32_t kTank = 0x0804B220u, kShell = 0x0804B23Cu, kCrew = 0x0804B27Cu, kRocket = 0x0804B2B8u, kTube = 0x0804B2F4u, kTurret = 0x0804BD54u, kTankDies = 0x0804B83Du, kBeaten = 0x0805BB61u;
constexpr std::uint32_t kTankType = 0x46u, kCrewType = 0x0Bu, kShellType = 0xBBu, kSoldierType = 0x0Cu;
// The game's: a tank's step that moves it, which says if something is in its way, the one that keeps it on the ground, the end of all its steps, with its
// hits, and how its shell blows up.
constexpr std::uint32_t kDrives = 0x0804C884u, kStands = 0x0804C820u, kTankStepEnds = 0x0804B7D0u, kStopsDead = 0x080074F8u, kShellEnds = 0x0804C308u;
constexpr std::uint32_t kAnimates = 0x0801162Cu, kAnimation = 0x080115BCu, kMovesInAir = 0x0800FB98u, kTakesHits = 0x0805E654u, kAttacks = 0x0805E018u, kNew = 0x080041E0u, kPlaced = 0x0800750Cu,
                        kPalette = 0x08003DBCu, kRemove = 0x08004334u, kLeavesGroup = 0x0802E620u, kSameGroup = 0x0802E5ECu, kPushes = 0x0805EA74u, kSong = 0x08071FA8u, kSongStops = 0x08072074u;
constexpr std::uint32_t kExplosion = 0x0802C679u, kBigExplosion = 0x0802C6D1u, kPastTheBox = 2u;
constexpr std::uint32_t kEngine = 0x4Eu, kCannonSound = 0x4Bu, kRocketSound = 0x4Au, kWreckSound = 0x7Fu, kUniforms = 0x006u, kBlink = 0x039u;

// In each one's data, from +0x30 on, which a tank's code does not use.
constexpr std::uint32_t kDataCrew = 0x20u, kDataColor = 0x21u;  // Two of the words it is made with, as the game keeps them.
constexpr std::uint32_t kDoes = 0x30u, kStep = 0x32u, kTimes = 0x34u, kShaken = 0x36u, kCrewGone = 0x38u, kAngle = 0x3Au, kColor = 0x3Cu, kMark = 0x3Eu;
constexpr std::uint32_t kMarked = 0xD1C0u;
// And in the common soldier's he goes on as, at +0x70 as the other files: that he has yet to leap.
constexpr std::uint32_t kSoldierFalls = 0x08032B4Cu, kLeapMark = 0x70u, kLeaps = 0xA5CCu, kLeapsRight = 1u, kLeapsAway = 2u;
enum Crew : std::uint32_t { kAny, kWithNothing, kWithRocket, kNobody };
enum Does : std::uint32_t { kIdles, kStarts, kGoes, kStops, kAims, kFires, kTurns, kWreck, kBlows };
enum CrewDoes : std::uint32_t { kClimbsOut, kTakesAim, kHasFired, kEscapes, kIsOff };

// Frames, by steps, of the set of each name. Minus one is the tank as it stands, the first frame of driving.
constexpr int kAsItStands = -1, kOfAiming = 10;
constexpr std::int8_t kIdleFrames[] = {-1, -1, -1, 0, 0, -1, -1, -1, 1, 1, -1, -1, -1, 0, 0, -1};
constexpr std::int8_t kStartFrames[] = {1, 0, 3, 2, 5, 4, 5, 4, 3, 2, 3, 2, 1, 0, 1, 0, 0};
constexpr std::int8_t kStopFrames[] = {0, 0, 2, 2, 4, 4, 4, 4, 2, 2, 0, 0, -1, -1, -1, -1};
constexpr std::int8_t kAimFrames[] = {0, 1, 2, 2, 3, 3, 3, 3, 1, 1, 5, 6, 6, 5, 5, 6};  // And on the last one until it fires.
constexpr std::int8_t kFireFrames[] = {15, 1, 3, 3, 15, 1, 3, 3, 3, 3, 2, 2, 2, 1, 1, 11, 11, 16, 15, 15, 16, 16, 11, 11, 11, 11, 1, 1, 1, 1, 11, 11, 11, 16, 16, 16, 16, 15, 15, 15, 15, 15};  // From 10 on, of aiming.
constexpr std::int8_t kTurnFrames[] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 10};
constexpr std::int8_t kShakenFrames[] = {0, 0, 1, 1, 2, 2, 4, 4, 3, 3, -1, -1, 5, 5, 6, 6, 6, 5};
constexpr std::int8_t kDeathFrames[] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 4, 5};
constexpr std::int8_t kHatchFrames[] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 4, 4, 5};
constexpr int kAimSteps = 40, kFirstCharge = 16, kSecondCharge = 21, kSecondShot = 4, kSmokeAfter = 3, kDriveSteps = 14, kMostDrives = 3;
constexpr int kHatchOpens = 42, kCrewComes = 55, kHatchShutsAfter = 32, kHatchShuts = 12, kShutFrame = 11, kWreckAlone = 70, kBlowSteps = 48, kGoneAt = 30, kBlastEvery = 5;

// Places, from its middle on the ground, with it looking to the left.
constexpr int kMuzzleX = -27, kMuzzleY = 45, kHalf = 36, kHatchX = -1, kHatchY = 41;
constexpr int kAwakeX = 190, kFarX = 300, kFarOff = 150, kBehind = 10, kFloorStep = 14;
// Its shots go over one who ducks next to it, so it hits who is in front of it as it moves, as the tank of Mission 1 does in its dash. But only on foot: up
// against what the player rides it did 20 of damage for touching it (the player's mark of 2026-12-18). That is any actor with a state in the vehicles' code.
constexpr std::uint32_t kMakesHit = 0x0805D948u, kVehicles = 0x0801BC00u, kVehiclesEnd = 0x08024000u;
// The rocket at the speed of the bazooka soldiers' (state 0x08042D71: 4.5 pixels a step, measured).
// The cannon in a tree stump: its shell's state, the one it waits in, with the steps left at its data, and where its mouth is.
constexpr std::uint32_t kStump = 0xCBu, kStumpShell = 0x08062228u, kStumpWaits = 0x080620BCu, kStumpWait = 2u, kStumpFlown = 0x72u;
constexpr int kStumpX = -14, kStumpY = -4;
constexpr double kDriveSpeed = 1.05, kShellSpeed = 7.0, kRocketSpeed = 4.5;
constexpr int kStrongHit = 30, kRocketAngles = 13, kRocketFlat = 6, kRocketLasts = 130;
constexpr double kAngleStep = 6.0 * 3.14159265358979 / 180.0;
constexpr std::uint32_t kCrewDepth = 0x87FFu, kShotDepth = 0x8830u;  // Who comes out of the hatch is behind the tank, 0x8800, whose turret covers his legs.

// Where the ROM has nothing, past what shields.cpp writes: the boxes they are hit in, and what their shots hit.
constexpr std::uint32_t kOurs = 0x087D8000u, kRomBase = 0x08000000u, kTankBox = kOurs, kCrewBox = kOurs + 0x20u, kShellHits = kOurs + 0x40u, kRocketHits = kOurs + 0x58u,
                        kRamHits = kOurs + 0x70u;
constexpr std::int16_t kWritten[] = {2, 2, 0, 0, 0, 0, -30, 0, 60, 48, -32768, -32768, -32768, -32768, 0, 0,  // The tank's. The first word is what it is made of, by which
                                                                                                                         // a shot sounds on it: 2 metal, as all the tanks', and 6 a soldier.
                                     6, 2, 0, 0, 0, 0, -9, 0, 18, 26, -32768, -32768, -32768, -32768, 0, 0,   // The soldier's.
                                     -12, -20, 26, 27, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768,       // A shell: down to the head of one who stands.
                                     -7, -6, 14, 12, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768,
                                     // Its front as it drives, of the class and kind of the dash of Mission 1's tank (0x083CB7E8), which looks left as this.
                                     -46, 0, 40, 36, 9, 0x0109, 20, 0, -32768, -32768, -32768, -32768};

msa::Sheet g_sheet;  // As it was read. What is drawn is a copy for each uniform, as the first use of one puts its colors in for good.
bool g_loaded = false, g_log = false;

msa::Sheet& sheet_in(std::uint32_t color) { return msa::sheet_worn(g_sheet, kUniforms + color); }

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
std::uint32_t fixed(double value) { return static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(value * 65536.0))); }
int from_the_middle(std::uint32_t actor) { return x_of(actor) - s16(kCameraX) - 120; }

void does(std::uint32_t actor, std::uint32_t what) {
    set(actor, kDoes, what);
    set(actor, kStep, 0u);
    if (g_log) std::fprintf(stderr, "[dicokka] step %u: %08X goes on to %u at %d,%d, life %d\n", msa::read16(kSteps), actor, what, x_of(actor), y_of(actor), s16(actor + kLife));
}

void begin(std::uint32_t actor) {
    for (std::uint32_t at = kDoes; at < kMark; at += 2u) set(actor, at, 0u);
    set(actor, kMark, kMarked);
}

// Another actor of its own, at a place from it for one that looks to the left, looking the same way. The game turns the place around if it looks right.
std::uint32_t make(std::uint32_t from, std::uint32_t state, std::uint32_t type, int x, int up, std::uint32_t depth) {
    const std::uint32_t made = guest_call(kNew, from, state | 1u, 0x20u);
    if (made == kNoActor || msa::actor_number(made) < 0) return 0u;
    guest_call(kPlaced, from, made, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(up));
    write16(made + kType, type);
    write16(made + kDepth, depth);
    write16(made + kDepthNow, depth);
    msa::write32(made + kBox, 0u);  // A new actor keeps what the last one in its place had.
    begin(made);
    // An animation of the tank's, whose tables a new actor does not get: it is drawn at each step, and the picture goes in its place. Whatever has a box
    // to be hit at +0xAC casts a shadow of the frame it draws (shadows.cpp), here a frame of the tank: the shells, the rocket, the tube and the soldier
    // in the hatch had one, all of the tank's shape (measured, 61 by 30), as the animation starts with 10 01, which gives a box of the type's list
    // (0x08011A6E). So it starts past that, at the mark that its loop goes back to, and none of them has a box, as the game's tanks' shells have none.
    msa::write32(made + kTable, msa::read32(from + kTable));
    msa::write32(made + kFrames, msa::read32(from + kFrames));
    guest_call(kAnimation, made, msa::read32(msa::read32(made + kTable) + 4u) + kPastTheBox, 0x100u);
    return made;
}

// A step of that animation for the soldier, who can be hit: his box is there between his steps, and not as he draws.
void animates(std::uint32_t man, std::uint32_t box) {
    msa::write32(man + kBox, 0u);
    guest_call(kAnimates, man);
    msa::write32(man + kBox, box);
}

void explosion(std::uint32_t from, std::uint32_t kind, int x, int up) {
    const std::uint32_t made = guest_call(kNew, from, kind, 0x30u);
    if (made != kNoActor) guest_call(kPlaced, from, made, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(up));
}

void effect(std::uint32_t from, const char* set, int x, int up, int steps_a_frame) {
    const bool right = to_the_right(from);
    msa::sheet_effect(sheet_in(0u), set, x_of(from) + (right ? -x : x), y_of(from) + up, 1, kShotDepth, steps_a_frame, true, right);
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

// A floor to go on to, about as high as this one.
bool floor_ahead(std::uint32_t tank) {
    const int x = x_of(tank) + way_of(tank) * (kHalf + 4), y = y_of(tank);
    for (int up = -kFloorStep; up <= kFloorStep; ++up)
        if (msa::map_solid(x, y + up - 1) && !msa::map_solid(x, y + up)) return true;
    return false;
}

// ----- The tank.

// How fast it goes at a step of driving, in pixels.
double speed_at(std::uint32_t doing, int step) {
    if (doing == kStarts) return std::min(kDriveSpeed, .25 + .06 * step);
    if (doing == kGoes) return kDriveSpeed;
    return std::max(0.0, kDriveSpeed * (1.0 - step / 12.0));
}

// Before each time it fires it drives one stretch, however near the soldier is, and only with it far off goes on for more.
void choose(std::uint32_t tank) {
    const std::uint32_t soldier = target_of(tank);
    if (soldier == 0u || std::abs(from_the_middle(tank)) > kAwakeX) return set(tank, kStep, 0u);
    const int ahead = (x_of(soldier) - x_of(tank)) * way_of(tank);
    set(tank, kTimes, 0u);
    if (ahead < -kBehind) return does(tank, kTurns);
    if (ahead <= 0 || !floor_ahead(tank)) return does(tank, kAims);
    guest_call(kSong, kEngine);
    does(tank, kStarts);
}

void drive(std::uint32_t tank, std::uint32_t doing, int step) {
    const std::uint32_t soldier = target_of(tank);
    const int ahead = soldier != 0u ? (x_of(soldier) - x_of(tank)) * way_of(tank) : kFarOff;
    const double speed = floor_ahead(tank) ? speed_at(doing, step) : 0.0;
    msa::write32(tank + kSpeedAlong, fixed(speed * way_of(tank)));
    const bool blocked = guest_call(kDrives, tank) != 0u || speed == 0.0;
    if (speed > 0.0) guest_call(kAttacks, tank, kRamHits);  // Whoever it runs into.
    if (doing == kStarts && step + 1 >= static_cast<int>(std::size(kStartFrames))) return does(tank, blocked ? kStops : kGoes);
    if (doing == kGoes && blocked) return does(tank, kStops);
    if (doing == kGoes && step + 1 >= kDriveSteps) {
        const std::uint32_t times = get(tank, kTimes) + 1u;
        set(tank, kTimes, times);
        return does(tank, ahead > kFarOff && times < static_cast<std::uint32_t>(kMostDrives) ? kGoes : kStops);
    }
    if (doing == kStops && step + 1 >= static_cast<int>(std::size(kStopFrames))) {
        guest_call(kSongStops, kEngine);
        guest_call(kStopsDead, tank);
        does(tank, kAims);
    }
}

// A hit about to be made: its front on a vehicle makes none.
bool makes_hit(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[2] != kRamHits) return false;
    const std::uint32_t state = msa::read32(cpu->R[1] + kState);
    if (state < kVehicles || state >= kVehiclesEnd) return false;
    msa::guest_return(cpu);
    return true;
}

void fires(std::uint32_t tank) {
    make(tank, kShell, kShellType, kMuzzleX - 4, kMuzzleY, kShotDepth);
    effect(tank, "flash", kMuzzleX, kMuzzleY, 1);
    guest_call(kSong, kCannonSound);
}

void alive(std::uint32_t tank) {
    const std::uint32_t doing = get(tank, kDoes), shaken = get(tank, kShaken);
    const int step = static_cast<int>(get(tank, kStep));
    set(tank, kStep, static_cast<std::uint32_t>(step) + 1u);
    if (shaken != 0u) set(tank, kShaken, shaken - 1u);
    if (doing == kStarts || doing == kGoes || doing == kStops) return drive(tank, doing, step);
    guest_call(kStopsDead, tank);
    guest_call(kStands, tank);
    if (doing == kIdles) {
        if (step + 1 >= static_cast<int>(std::size(kIdleFrames))) choose(tank);
    } else if (doing == kTurns) {
        if (step + 1 < static_cast<int>(std::size(kTurnFrames))) return;
        write8(tank + kFlip, msa::read8(tank + kFlip) ^ kLooksRight);
        does(tank, kAims);
    } else if (doing == kAims) {
        if (step == kFirstCharge || step == kSecondCharge) effect(tank, "charge", kMuzzleX, kMuzzleY, 1);
        if (step + 1 >= kAimSteps) does(tank, kFires);
    } else {
        if (step == 0 || step == kSecondShot) fires(tank);
        if (step == kSmokeAfter || step == kSmokeAfter + kSecondShot) effect(tank, "smoke", kMuzzleX, kMuzzleY, 2);
        if (step + 1 >= static_cast<int>(std::size(kFireFrames))) does(tank, kIdles);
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
    set(tank, kCrewGone, 0u);
    if (msa::read8(data_of(tank) + kDataCrew) == kAny) write8(data_of(tank) + kDataCrew, (msa::sheet_chance(tank) & 1u) != 0u ? kWithRocket : kWithNothing);
    guest_call(kSong, kWreckSound);
    explosion(tank, kBigExplosion, -10, 0);
    if (msa::read8(data_of(tank) + kDataCrew) == kNobody) guest_call(kLeavesGroup, tank);  // Or else a fight waits for who comes out too: see leaps.
    does(tank, kWreck);
}

void blows(std::uint32_t tank, int step) {
    constexpr int kPlaces[][2] = {{-20, 14}, {16, 22}, {-4, 2}, {26, 8}, {-28, 4}, {4, 28}, {-14, 16}, {18, 4}};
    const std::size_t blast = static_cast<std::size_t>(step / kBlastEvery);
    if (step % kBlastEvery == 0 && blast < std::size(kPlaces)) explosion(tank, kExplosion, kPlaces[blast][0], kPlaces[blast][1]);
    if (step == kGoneAt - 3) explosion(tank, kBigExplosion, 0, 0);
    if (step >= kBlowSteps) msa::write32(tank + kState, kBeaten);
}

void wreck(std::uint32_t tank) {
    const std::uint32_t crew = msa::read8(data_of(tank) + kDataCrew);
    const int step = static_cast<int>(get(tank, kStep));
    set(tank, kStep, static_cast<std::uint32_t>(step) + 1u);
    if (std::abs(from_the_middle(tank)) > kFarX) return guest_call(kLeavesGroup, tank), msa::write32(tank + kState, kBeaten);
    if (get(tank, kCrewGone) != 0u) guest_call(kLeavesGroup, tank);
    if (get(tank, kDoes) == kBlows) return blows(tank, step);
    if (crew == kNobody) {
        if (step >= kWreckAlone) does(tank, kBlows);
        return;
    }
    if (step == kCrewComes) {
        const std::uint32_t man = make(tank, kCrew, kCrewType, kHatchX, kHatchY, kCrewDepth);
        if (man == 0u) return set(tank, kCrewGone, static_cast<std::uint32_t>(step));
        const std::uint32_t color = msa::read8(data_of(tank) + kDataColor) & 3u;
        set(man, kTimes, crew);
        set(man, kColor, color);
        guest_call(kPalette, man, kUniforms + color, 0u);
        write16(man + kLife, 1u);
        msa::write32(man + kBox, kCrewBox);
    }
    const int gone = static_cast<int>(get(tank, kCrewGone));
    if (gone != 0 && step >= gone + kHatchShutsAfter + kHatchShuts) does(tank, kBlows);
}

bool tank_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t tank = cpu->R[0];
    if (!g_loaded || !a_tank(tank)) return false;
    if (get(tank, kMark) != kMarked) {
        begin(tank);
        write16(tank + kLife, static_cast<std::uint32_t>(s16(tank + kLife) * 3 / 2));  // As much again and a half as the green one.
        does(tank, kIdles);
    }
    if (get(tank, kDoes) >= kWreck) {
        wreck(tank);
        guest_call(kAnimates, tank);
    } else {
        alive(tank);
        guest_call(kAnimates, tank);
        msa::write32(tank + kBox, kTankBox);
        const int before = s16(tank + kLife);
        guest_call(kTankStepEnds, tank);  // Its hits. Far behind the view it goes away here.
        const std::uint32_t state = msa::read32(tank + kState);
        if (state == kTankDies) breaks(tank);
        else if (state != kFreeActor && before - s16(tank + kLife) >= kStrongHit) set(tank, kShaken, static_cast<std::uint32_t>(std::size(kShakenFrames)));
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

// ----- What it fires.

bool hits_something(std::uint32_t shot, std::uint32_t record) {
    if ((msa::read8(shot + kFlip) & kOnGround) != 0u || (msa::read8(shot + kDeadByte) & kAgainstWall) != 0u) return true;
    return (guest_call(kAttacks, shot, record) & 0xFFFFu) != 0u;
}

void goes(std::uint32_t actor, double along, double up) {
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::write32(body + kBodyGoesX, fixed(along));
    msa::write32(body + kBodyGoesUp, fixed(up));
}

bool shell_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t shell = cpu->R[0];
    if (!g_loaded || !ours(shell)) return false;
    const std::uint32_t step = get(shell, kStep);
    set(shell, kStep, step + 1u);
    goes(shell, step != 0u ? kShellSpeed * way_of(shell) : 0.0, 0.0);
    guest_call(kMovesInAir, shell);
    guest_call(kAnimates, shell);
    if (hits_something(shell, kShellHits)) guest_call(kShellEnds, shell);
    else if (std::abs(from_the_middle(shell)) > kAwakeX) guest_call(kRemove, shell);
    msa::guest_return(cpu);
    return true;
}

// The soldier's rocket: slow, and it bends up or down after whoever it goes for.
bool rocket_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t rocket = cpu->R[0];
    if (!g_loaded || !ours(rocket)) return false;
    const std::uint32_t step = get(rocket, kStep), soldier = target_of(rocket);
    set(rocket, kStep, step + 1u);
    int angle = static_cast<int>(get(rocket, kAngle));
    if (soldier != 0u && step % 4u == 3u) {
        const int ahead = (x_of(soldier) - x_of(rocket)) * way_of(rocket), up = y_of(soldier) + 18 - y_of(rocket);
        if (ahead > 8) {
            const int wanted = std::clamp(kRocketFlat - static_cast<int>(std::lround(std::atan2(up, ahead) / kAngleStep)), 0, kRocketAngles - 1);
            angle += std::clamp(wanted - angle, -1, 1);
            set(rocket, kAngle, static_cast<std::uint32_t>(angle));
        }
    }
    const double tilt = (kRocketFlat - angle) * kAngleStep, speed = step != 0u ? kRocketSpeed : 0.0;
    goes(rocket, speed * std::cos(tilt) * way_of(rocket), speed * std::sin(tilt));
    guest_call(kMovesInAir, rocket);
    guest_call(kAnimates, rocket);
    if (hits_something(rocket, kRocketHits) || step > static_cast<std::uint32_t>(kRocketLasts)) guest_call(kShellEnds, rocket);
    else if (std::abs(from_the_middle(rocket)) > kAwakeX) guest_call(kRemove, rocket);
    msa::guest_return(cpu);
    return true;
}

// The tube he throws away, turning as it falls.
bool tube_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t tube = cpu->R[0];
    if (!g_loaded || !ours(tube)) return false;
    const std::uint32_t step = get(tube, kStep);
    set(tube, kStep, step + 1u);
    goes(tube, -1.2 * way_of(tube), 5.0 - .5 * step);
    guest_call(kMovesInAir, tube);
    guest_call(kAnimates, tube);
    if ((msa::read8(tube + kFlip) & kOnGround) != 0u || step > 60u) guest_call(kRemove, tube);
    msa::guest_return(cpu);
    return true;
}

// ----- Who comes out of it.

constexpr int kOutSteps = 9, kOutFrames = 7, kAimHeld = 34, kFiredSteps = 10, kFiredHeld = 36, kEscapeFrames = 11, kNotDrawnYet = 1;

// He leaps off as a common soldier: at the one he goes for, or after his shot to the other side.
void leaps(std::uint32_t man, std::uint32_t tank, bool away) {
    const std::uint32_t soldier = target_of(man);
    const int to = soldier != 0u && x_of(soldier) > x_of(man) ? 1 : -1, way = away ? -to : to;
    const std::uint32_t made = msa::spawn_enemy(kSoldierType, x_of(man), y_of(man) + 10);
    if (made != 0u) {
        const std::uint32_t words[] = {0u, 0u, 45u, 900u, 0u, get(man, kColor), 0u};  // The fifth: in the air. With any other he is put on the floor under him.
        for (std::uint32_t i = 0u; i < std::size(words); ++i) set(made, i * 2u, words[i]);
        guest_call(kSameGroup, tank, made);
        set(made, kLeapMark, kLeaps + (way > 0 ? kLeapsRight : 0u) + (away ? kLeapsAway : 0u));
    }
    set(tank, kCrewGone, std::max(1u, get(tank, kStep)));
    msa::write32(man + kBox, 0u);
    does(man, kIsOff);
}

// The game starts a soldier's fall with no speed at all (0x08032B00), and looking where it wants, so on his first step of it he gets the leap's: as in the
// player's clips, high over the one he goes for, or low. His sideways speed stays, as that is what the state eases it to.
void soldier_falls(std::uint32_t) {
    const std::uint32_t soldier = g_cpu.R[0];
    if (msa::actor_number(soldier) < 0 || msa::read16(soldier + kType) != kSoldierType) return;
    const std::uint32_t leap = get(soldier, kLeapMark) - kLeaps;
    if (leap > (kLeapsRight | kLeapsAway)) return;
    set(soldier, kLeapMark, 0u);
    write8(soldier + kFlip, (msa::read8(soldier + kFlip) & ~kLooksRight) | ((leap & kLeapsRight) != 0u ? kLooksRight : 0u));
    const bool away = (leap & kLeapsAway) != 0u;
    const double along = (away ? 2.4 : 1.85) * way_of(soldier);
    goes(soldier, along, away ? 2.5 : 7.2);
    msa::write32(soldier + kSpeedAlong, fixed(along));
}

// Climbing out from the start, the first three frames faster, or on from where he fired.
int escape_frame(int step, bool from_the_start) {
    if (!from_the_start) return 4 + step / 2;
    return step < 5 ? step * 3 / 5 : 3 + (step - 5) / 2;
}

void crew_dies(std::uint32_t man, std::uint32_t tank) {
    const bool thrown_right = static_cast<std::int8_t>(msa::read8(man + kHitSide)) >= 0;
    const msa::DeathKind kind = msa::death_kind(man);
    msa::SheetDeath death{thrown_right == to_the_right(man) ? "dyingl" : "dyingr"};
    death.floats = true;  // Over the edge of the hatch, which is no floor.
    death.scream = msa::scream_of(kind);
    death.shadow = false;
    msa::sheet_death(sheet_in(get(man, kColor)), man, death);
    if (msa::new_deaths()) msa::splash_blood(man, kind, 4, 7);
    set(tank, kCrewGone, std::max(1u, get(tank, kStep)));
    msa::write32(man + kBox, 0u);
    msa::write32(man + kState, kBeaten);
}

void crew_goes_on(std::uint32_t man, std::uint32_t tank) {
    const bool armed = get(man, kTimes) == kWithRocket;
    const std::uint32_t doing = get(man, kDoes);
    const int step = static_cast<int>(get(man, kStep));
    set(man, kStep, static_cast<std::uint32_t>(step) + 1u);
    if (doing == kClimbsOut && armed) {
        if (step + 1 >= kOutSteps) does(man, kTakesAim);
    } else if (doing == kClimbsOut) {
        if (escape_frame(step + 1, true) >= kEscapeFrames) leaps(man, tank, false);
    } else if (doing == kTakesAim) {
        if (step + 1 < kAimHeld) return;
        // The rocket leaves from the end of the tube.
        if (const std::uint32_t rocket = make(man, kRocket, kShellType, -22, 19, kShotDepth)) set(rocket, kAngle, static_cast<std::uint32_t>(kRocketFlat));
        effect(man, "front", -14, 20, 1);
        effect(man, "back", 20, 20, 1);
        guest_call(kSong, kRocketSound);
        does(man, kHasFired);
    } else if (doing == kHasFired) {
        if (step + 1 < kFiredSteps + kFiredHeld) return;
        make(man, kTube, kShellType, 6, 24, kShotDepth);
        does(man, kEscapes);
    } else if (escape_frame(step + 1, false) >= kEscapeFrames) {
        leaps(man, tank, true);
    }
}

bool crew_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t man = cpu->R[0], tank = msa::read32(man + kParent);
    if (!g_loaded || !ours(man)) return false;
    if (!a_tank(tank) || !ours(tank)) {
        guest_call(kRemove, man);
    } else if (get(man, kDoes) == kIsOff) {  // Still seen on the steps that the game takes to draw the new one.
        const std::uint32_t step = get(man, kStep) + 1u;
        set(man, kStep, step);
        if (step > static_cast<std::uint32_t>(kNotDrawnYet)) guest_call(kRemove, man);
        else animates(man, 0u);
    } else {
        animates(man, kCrewBox);
        guest_call(kTakesHits, man);
        if ((msa::read8(man + kDeadByte) & kIsDead) != 0u) crew_dies(man, tank);
        else crew_goes_on(man, tank);
    }
    msa::guest_return(cpu);
    return true;
}

// ----- Pictures.

const msa::SheetCel* tank_cel(std::uint32_t tank) {
    const std::uint32_t doing = get(tank, kDoes), shaken = get(tank, kShaken);
    const std::size_t step = static_cast<std::size_t>(std::max(0, static_cast<int>(get(tank, kStep)) - 1));
    const auto at = [step](const auto& frames) { return static_cast<int>(frames[std::min(step, std::size(frames) - 1u)]); };
    const auto cel = [](const char* name, int frame) { return frame == kAsItStands ? msa::sheet_cel(sheet_in(0u), "drive", 0u) : msa::sheet_cel(sheet_in(0u), name, static_cast<std::size_t>(frame)); };
    switch (doing) {
        case kIdles: return shaken != 0u ? cel("shaken", kShakenFrames[std::size(kShakenFrames) - std::min<std::size_t>(shaken, std::size(kShakenFrames))]) : cel("idle", at(kIdleFrames));
        case kStarts: return cel("start", at(kStartFrames));
        case kGoes: return cel("drive", static_cast<int>((1u + step / 2u) % 6u));
        case kStops: return cel("stop", at(kStopFrames));
        case kAims: return cel("prep", at(kAimFrames));
        case kFires: return at(kFireFrames) >= kOfAiming ? cel("prep", at(kFireFrames) - kOfAiming) : cel("shoot", at(kFireFrames));
        case kTurns: return cel("turn", at(kTurnFrames));
        case kBlows: return step < static_cast<std::size_t>(kGoneAt) ? cel("hatch", kShutFrame) : nullptr;
        default: break;
    }
    if (step < std::size(kDeathFrames)) return cel("death", at(kDeathFrames));
    if (step < static_cast<std::size_t>(kHatchOpens) || msa::read8(data_of(tank) + kDataCrew) == kNobody) return cel("death", 5);
    const int gone = static_cast<int>(get(tank, kCrewGone)), shuts = gone != 0 ? static_cast<int>(step) - gone - kHatchShutsAfter : -1;
    if (shuts >= 0) return cel("hatch", std::min(kShutFrame, 6 + shuts / 2));
    return cel("hatch", kHatchFrames[std::min(step - static_cast<std::size_t>(kHatchOpens), std::size(kHatchFrames) - 1u)]);
}

// The same one all in the flat red of the game's blink, on the steps that it blinks one that was hit: the palette it would draw it with then.
const msa::SheetCel* lit(std::uint32_t tank, const msa::SheetCel* cel) {
    const int count = static_cast<std::int8_t>(msa::read8(tank + kFlash));
    if (cel == nullptr || count < 0 || (count & 1) == 0) return cel;
    const auto all_alike = [](msa::Sheet& sheet) {
        for (msa::SheetCel& one : sheet.cels)
            for (auto& pixels : one.pixels)
                for (std::uint16_t& pixel : pixels)
                    if (pixel != 0u) pixel = 0x4001u;
    };
    const std::size_t which = static_cast<std::size_t>(cel - sheet_in(0u).cels.data());
    msa::Sheet& blinking = msa::sheet_worn(g_sheet, kBlink, all_alike);
    msa::sheet_cel(blinking, "drive", 0u);  // Asking for any of them gives all their colors.
    return &blinking.cels[which];
}

const msa::SheetCel* crew_cel(std::uint32_t man) {
    msa::Sheet& worn = sheet_in(get(man, kColor));
    const std::uint32_t doing = get(man, kDoes);
    const int step = std::max(0, static_cast<int>(get(man, kStep)) - 1);
    const auto cel = [&worn](const char* name, int frame, int most) { return msa::sheet_cel(worn, name, static_cast<std::size_t>(std::min(frame, most - 1))); };
    if (doing == kClimbsOut && get(man, kTimes) == kWithRocket) return cel("out", step * kOutFrames / kOutSteps, kOutFrames);
    if (doing == kClimbsOut) return cel("escape", escape_frame(step, true), kEscapeFrames);
    if (doing == kTakesAim) return cel("out", step / 8 % 2 == 0 ? 6 : 5, kOutFrames);
    if (doing == kIsOff) return cel("escape", kEscapeFrames - 1, kEscapeFrames);
    if (doing == kHasFired) return cel("fire", step < kFiredSteps ? step / 2 : 0, kFiredSteps / 2);
    return cel("escape", escape_frame(step, false), kEscapeFrames);
}

// ----- The cannon in a tree stump, type 0xCB, the game's own, of Mission 2 part 0. It fires the shell of this tank, so it has its pictures (the player's
// word of 2026-12-22), and in the arcade's modes the light, the flash and the smoke that go with a shot. Nothing else of it changes.
bool of_a_stump(std::uint32_t actor) { return g_loaded && msa::actor_number(actor) >= 0 && msa::read16(actor + kType) == kStump; }

// Its shell's step, with how many it has flown at its data.
void stump_shell_flies(std::uint32_t) {
    const std::uint32_t shell = g_cpu.R[0], stump = msa::read32(shell + kParent);
    if (!of_a_stump(shell)) return;
    const std::uint32_t flown = get(shell, kStumpFlown);
    set(shell, kStumpFlown, flown + 1u);
    if (!msa::arcade_enemies() || !of_a_stump(stump)) return;
    if (flown == 0u) effect(stump, "flash", kStumpX, kStumpY, 1);
    if (flown == static_cast<std::uint32_t>(kSmokeAfter)) effect(stump, "smoke", kStumpX, kStumpY, 2);
}

void stump_waits(std::uint32_t) {
    const std::uint32_t stump = g_cpu.R[0];
    if (!of_a_stump(stump) || !msa::arcade_enemies()) return;
    const int left = static_cast<int>(get(stump, kStumpWait));
    if (left == kAimSteps - kFirstCharge || left == kAimSteps - kSecondCharge) effect(stump, "charge", kStumpX, kStumpY, 1);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (of_a_stump(actor) && msa::read32(actor + kState) == (kStumpShell | 1u)) {
        *picture = msa::sheet_picture(*msa::sheet_cel(sheet_in(0u), "shell", get(actor, kStumpFlown) % 4u), flipped);
        return true;
    }
    if (!g_loaded || !ours(actor)) return false;
    const std::uint32_t state = msa::read32(actor + kState) & ~1u, step = get(actor, kStep);
    static const msa::SheetCel kNothing{};
    const msa::SheetCel* cel = nullptr;
    if (a_tank(actor)) cel = state == (kBeaten & ~1u) ? nullptr : lit(actor, tank_cel(actor));
    else if (state == kShell) cel = msa::sheet_cel(sheet_in(0u), "shell", step % 4u);
    else if (state == kRocket) cel = msa::sheet_cel(sheet_in(0u), step / 2u % 3u == 0u ? "rocketb" : step / 2u % 3u == 1u ? "rocketo" : "rocket", std::min<std::size_t>(get(actor, kAngle), kRocketAngles - 1));
    else if (state == kTube) cel = msa::sheet_cel(sheet_in(0u), "tube", step % 16u);
    else if (state == kCrew) cel = crew_cel(actor);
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
    g_log = std::getenv("MSA_DICOKKA_LOG") != nullptr;
    g_loaded = msa::load_sheet("dicokka.bin", kUniforms,
                               {"idle", "drive", "start", "stop", "turn", "prep", "shoot", "shaken", "death", "hatch", "charge", "flash", "smoke", "shell", "out", "fire", "escape", "dyingl", "dyingr",
                                "rocket", "rocketb", "rocketo", "front", "back", "tube"},
                               &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::replace("dicokka", kTank, tank_step);
    msa::before(kStumpShell, stump_shell_flies);
    msa::before(kStumpWaits, stump_waits);
    msa::replace("dicokka_ram", kMakesHit, makes_hit);
    msa::before(kSoldierFalls, soldier_falls);
    msa::replace("dicokka_turret", kTurret, turret_starts);
    msa::replace("dicokka_shell", kShell, shell_step);
    msa::replace("dicokka_crew", kCrew, crew_step);
    msa::replace("dicokka_rocket", kRocket, rocket_step);
    msa::replace("dicokka_tube", kTube, tube_step);
}

}  // namespace

MSA_FEATURE(dicokka, "dicokka", nullptr, install, frame);
