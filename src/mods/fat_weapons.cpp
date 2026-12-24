// What the fat soldiers fire and throw, and the dust they raise as they land: in the arcade each weapon has another shape for them, by the player's clip of Metal Slug X
// of 2026-12-23. Feature fat_weapons, for whoever fat.cpp draws fat. See CLAUDE.md, "The fat soldiers' weapons".
//
// Each shot is the game's own actor, with its hits and its place among those in the air, marked as it is made (kFatMark). The bullets, the shotgun, the laser,
// the flame shot and the enemy chaser go as the game has them, and only their pictures change, and where they leave from. The rocket, the iron lizard, the
// drop shot and the super grenade fly in another way in the arcade, so their step is this file's: it moves them with the game's own functions for that, hits
// with the records the game would, and leaves them to the game as they blow up. What a flight goes by is kept in the actor's data, so that a state has it.
// The pictures are tools/fat_fx.py's, and what is kept here is only for those.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

#include "enemy_sheets.h"
#include "fat_flame.h"

#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kParent = 0x14u, kFlip = 0x27u, kPriority = 0x2Fu, kDrawDepth = 0x32u, kDepth = 0x34u, kAnimation = 0x78u, kBody = 0xA4u, kData = 0xCCu;
constexpr std::uint32_t kPlaceX = 0u, kPlaceY = 4u, kSpeedX = 8u, kSpeedY = 0xCu, kWorldX = 0x14u, kWorldY = 0x18u, kLastX = 0x1Cu, kLastY = 0x20u, kAlongFloor = 0xC0u, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kSteps = 0x03002B00u, kUpdateButtons = 0x0800315Cu, kManagerState = 0x02000108u, kPartComesIn = 0x08009281u, kLevelLoads = 0x08009090u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u, kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kLooksLeft = 1u, kHitSomething = 0x20u, kOnTheGround = 0x80u, kReturnsHere = 0xF0000001u, kNoActor = 0x020004E0u;

// Where a soldier's animation has just made a shot, with it in r0, the angle to the right in r6, where it goes from the soldier in sb and r5, the weapon in r7
// and the soldier on the stack; the smoke at the gun, with it in r0 and the soldier in r7; and the laser, which is one actor for as long as it goes.
constexpr std::uint32_t kShotMade = 0x0801675Eu, kSmokeMade = 0x08017844u, kLaserMade = 0x0801A7D8u, kLaserAsked = 0x0801A7B4u, kStackSoldier = 4u, kShotsFired = 0x46u, kInHand = 0x5Du;
// While the animation of a soldier's upper half runs, the body is that much ahead and higher, by the soldier's data, and it is so if this return is on the stack.
constexpr std::uint32_t kAfterTheArms = 0x080157E3u, kArmsAhead = 2u, kArmsUp = 3u, kStackLooked = 80u;
constexpr std::uint32_t kUp = 64u, kDown = 192u, kLeft = 128u;

// What this file keeps in a shot's data, past what the game uses.
constexpr std::uint32_t kMark = 0x70u, kWeapon = 0x72u, kHow = 0x73u, kMadeAt = 0x74u, kPhase = 0x76u, kCount = 0x77u, kTurn = 0x78u, kTouches = 0x79u, kShows = 0x7Bu, kFromX = 0x7Cu, kFromY = 0x7Eu;
constexpr std::uint32_t kModel = 0x40u;  // Up to six words of its flight, in 65536ths.
constexpr std::uint32_t kFatMark = 0xFA70u, kSmokeMark = 0xFA71u;
constexpr std::uint32_t kGoesUp = 1u, kGoesDown = 2u, kLow = 4u, kToTheLeft = 8u;
constexpr int kLowIsUnder = 19;  // A shot ahead that leaves from lower than this over the feet is of one who crouches.

enum Weapon : std::uint32_t { kPistol = 0, kShotgun = 2, kRocket = 3, kFlame = 4, kMachineGun = 5, kLaser = 6, kBigShotgun = 7, kBigRocket = 8, kBigFlame = 9, kBigMachineGun = 10, kBigLaser = 11, kChaser = 12, kLizard = 13, kDropShot = 14, kSuperGrenade = 15,
                              kRoundBomb = 0x21, kLamp = 0x22, kBigStone = 0x23 };  // What they throw, by the kind of bomb, from 0x20.

// The first state of each shot, and those that matter after it.
constexpr std::uint32_t kPistolLeaves = 0x08018540u, kMachineGunLeaves = 0x080184D0u, kBulletFlies = 0x08018665u, kBulletEnds = 0x080189E9u;
constexpr std::uint32_t kShotgunLeaves = 0x08019B0Cu, kShotgunWhite = 0x08019BA0u, kShotgunEnd = 0x08019C80u;
constexpr std::uint32_t kSmoke = 0x08017935u, kLauncherPuffFirst = 0x08019298u, kLauncherPuffEnd = 0x08019374u;
constexpr std::uint32_t kRocketLeaves = 0x08018B70u, kRocketFlies = 0x08018C7Cu, kRocketBlows = 0x08018E80u, kRocketEnd = 0x08018F2Cu;
constexpr std::uint32_t kChaserLeaves = 0x08018F2Cu, kChaserFlies = 0x08019059u, kChaserEnds = 0x080191FDu, kChaserBlown = 0x0801926Cu, kChaserEnd = 0x08019298u;
constexpr std::uint32_t kLizardLeaves = 0x08019374u, kLizardFalls = 0x080194E8u, kLizardDrops = 0x080195F0u, kLizardLands = 0x08019795u, kLizardBlows = 0x08019934u, kLizardGoes = 0x080199C4u, kLizardMoves = 0x08019A18u,
                        kLizardEnd = 0x080199C0u, kLizardSlots = 0x08019508u, kLizardSlot = 8u, kLizardHits = 0xCu, kLizardWaits = 0xBEu, kLizardVoice = 0x57u;
constexpr std::uint32_t kDropLeaves = 0x08019CD4u, kDropFlies = 0x08019DD8u, kDropTests = 0x0801A1A8u, kDropEnds = 0x0801A221u, kDropBlast = 0x0801A24Eu, kDropBounces = 88u;
constexpr std::uint32_t kSuperLeaves = 0x0801A368u, kSuperFlies = 0x0801A480u, kSuperEnds = 0x0801A5B1u, kSuperBlast = 0x0801A5BCu, kSuperGoes = 0x0801A5E4u, kShellBlastFirst = 0x0801A2A0u, kShellBlastEnd = 0x0801A354u;
constexpr std::uint32_t kLaserFirst = 0x0801A840u, kLaserFades = 0x0801AAF5u, kLaserFadesUp = 0x0801ABBDu, kLaserEnd = 0x0801AD00u, kLaserWay = 1u, kLaserFed = 8u, kLaserHeight = 0xEu,
                        kShotFrames = 0x086F4D54u, kSplashFrame = 42u, kSplashFrames = 3u;
constexpr std::uint32_t kFlameGoes = 0x0801B14Du, kFlameLeft = 4u, kFlameIsBig = 0xEu;

// What they throw. Where the animation has just made it, with it in r0, the kind in r5, how far ahead and up in r7 and sb and the soldier in sl. The grenade, as
// which the stone goes too: its start, in the air, as it blows up and then, with how far it has turned at its data's +6, 8192 a turn. And the fire bomb: its
// start and its end, and the nine flames it makes along the floor, each first at the bomb's place, with how many times 16 it goes from there at its data's
// +0xA, and then where it burns, which calls the last of these as it is drawn.
constexpr std::uint32_t kThrown0 = 0x20u, kBombMade = 0x08016952u, kGrenadeLeaves = 0x08017B84u, kGrenadeFlies = 0x08017C89u, kGrenadeBlows = 0x08017E5Cu, kGrenadeEnd = 0x08017F1Cu, kGrenadeTurn = 6u;
constexpr std::uint32_t kFireBombLeaves = 0x08017F38u, kFireBombFlies = 0x08018019u, kFlameMade = 0x080182B4u, kFlameShown = 0x08018394u, kFlameEnd = 0x080183D8u, kFlameWay = 0xAu;

// The game's functions: who a shot's box touches, for a record; a step of an actor by its speed, against the map; if it is so far out of the view; one shot
// less in the air; an actor that goes; the noise that enemies hear; a sound; its animation, which draws it; and its splash as it goes into water, once.
constexpr std::uint32_t kTestsHit = 0x0805E018u, kMoves = 0x0800FB98u, kFarAway = 0x08008D98u, kOneLess = 0x08013140u, kGoes = 0x08004334u, kIsHeard = 0x0805EE40u, kSays = 0x08002F4Cu, kAnimates = 0x0801162Cu, kSplashes = 0x0802C1C4u, kIsWet = 0x7Au;
constexpr std::uint32_t kWhatItTouched = 0x030045A1u, kWhatStopped = 0x030045A8u, kAgainstAWall = 0x20u, kRocketReach = 0x0807F858u, kLizardReach = 0x0807F860u, kSuperReach = 0x0807FB64u;
constexpr std::uint32_t kSuperCard = 0x1Au, kSuperHits[2][2] = {{0x0807FB6Cu, 0x0807FBE4u}, {0x0807FB84u, 0x0807FBFCu}};

// The depths: a shot's, in front of the soldiers, and an explosion's of the game. What goes behind the soldier has the one under theirs.
constexpr std::uint32_t kInFront = 0xE000u, kBlastDepth = 0x1001u;

// Where each one leaves from: how far ahead of the soldier's column and over the feet, ahead, up, down and crouched, by the clip. A bullet goes its first step
// at once, and the rest on the next one.
struct Place {
    double x, y;
};
struct Starts {
    Place ahead, up, down, low;
};
constexpr Starts kPistolStarts = {{25, 24}, {9, 48}, {17, 13}, {17, 16}}, kGunStarts = {{25, 23}, {9.65, 47}, {17.2, 14.5}, {17, 15}}, kBigGunStarts = {{25, 24}, {9.5, 48}, {16.5, 15}, {17, 16}},
                 kRocketStarts = {{26.5, 22.5}, {9.5, 48}, {17.3, 13}, {18.5, 14.3}}, kBigRocketStarts = {{26.7, 22.3}, {8.6, 49.4}, {18.5, 13.4}, {18.5, 14.2}},
                 kChaserStarts = {{26.5, 22.5}, {8.5, 48}, {17.4, 12.5}, {18.5, 14.3}}, kLizardStarts = {{25.97, 24.4}, {9.93, 47.95}, {17.97, 15.6}, {30.06, 16.4}},
                 kDropStarts = {{27.5, 22.5}, {10.5, 54.5}, {18.5, 6.3}, {19.5, 14.5}}, kSuperStarts = {{23, 23}, {10, 45}, {18, 19}, {15, 15}},
                 kBombStarts = {{0.4, 20}, {0.4, 20}, {0.4, 20}, {0.4, 16}}, kLampStarts = {{1, 20}, {1, 20}, {1, 20}, {1, 16}}, kStoneStarts = {{3.4, 20}, {3.4, 20}, {3.4, 20}, {3.4, 16}};
// The machine guns as they turn, each 11.25 degrees, up and down.
constexpr Place kTurning[2][7] = {{{24, 27.8}, {23.4, 32.6}, {21.6, 36.6}, {20.3, 39.7}, {17.1, 42.8}, {15, 45.8}, {12.2, 46.9}},
                                  {{24.3, 21}, {24.4, 19.3}, {22.7, 17.8}, {22, 17}, {20.5, 15.4}, {20, 14.8}, {18, 15.3}}};
constexpr int kWobble[] = {0, 1, 0, -1};  // The four of a press, a row up or down.
constexpr int kSpreadIs = 3, kBigSpreadIs = 4, kBallShows = 2, kBallSizes = 6, kOvalLies = 16;

// The smoke at the gun, ten pictures, from the step after the shot is made.
constexpr int kSmokePictures = 10;

// The rocket: a ball that wags its tail. Along the way it was fired it goes quicker each step, and its angle swings back to that way. How much
// it swings at first is by chance, between the least and the most of the clip's 17.
constexpr double kSwingBack = 0.029, kSwingLoses = 0.0917, kRocketPush = 0.2173, kRocketDrag = 0.0762, kRocketLeavesAt = 1.457, kRocketLift = 0.4154, kLeastSwing = -4.2, kMostSwing = 9.2, kPi = 3.14159265358979;
constexpr int kRocketHolds = 3, kRocketLies = 32;  // On something it stays a step, and then nothing shows for two, before it blows up.

// The iron lizard: thrown as a ball, it walks, quicker each step, and sometimes stops to look around, or trips over and blows up where it lies.
constexpr double kThrown = 8.0, kWalksAt = 12.0;
constexpr int kWalk[] = {0, 1, 1, 2, 2, 3, 11, 4, 5, 6, 6, 7, 7, 8, 9, 10}, kLie[] = {0, 0, 1, 1, 2, 3, 4, 5, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11};
constexpr int kTripsAt = 7, kTripsOne = 8, kStopsOne = 14, kLookSteps = 3, kLooks = 6, kBallTurns = 6, kLiesStill = 2;
enum Phase : std::uint32_t { kNew = 0, kInTheAir = 1, kWalks = 2, kLooksAround = 3, kLies = 4, kHeld = 5 };

// The drop shot: a ball that flattens as it bounces, and at its fourth touch blows up.
constexpr double kFirstFall = 2.0, kLaterFall = 1.3125, kBounces = 0.875;
constexpr std::uint32_t kLastTouch = 4u;
// The super grenade: how fast its nose goes on each step, up to 12, and one down a bit quicker to start with.
constexpr int kSuperFastest = 12, kSuperDown[] = {8, 10, 11, 11, 12, 12};

// The round bomb turns by its spin, 16 pictures; the lamp goes through its 16, one a step; and the big stone through its 8, one every two, from the seventh.
constexpr int kBombPictures = 16, kBombFrom = 112, kStonePictures = 8, kStoneFrom = 6;

// The laser, by the numbers of tools/fat_fx.py: how it shakes on each of 9 steps, ahead, crouched or up, and down; how far its waves start from the soldier.
constexpr int kShakes[3][9] = {{-1, 0, 1, 2, -2, -1, 1, 0, 0}, {1, 0, -1, -2, 2, 1, 0, -1, -1}, {1, -1, -2, -3, 2, 1, 0, -1, -1}};
constexpr int kWave = 16, kStillFed = 3, kGoingOut = 4, kLaserAhead[2] = {34, 41}, kLaserDownRoot[2] = {-7, 2}, kLaserDownPast[2] = {0, 9}, kLaserUpRoot[2] = {55, 64}, kFarthest = 400, kFloorWithin = 240, kRings = 6;
constexpr int kBeamColumn = 18;  // Of the way down, where the floor is looked for and the sparks come from.
// The sparks it throws from the floor: four ways seen in the clip, each step's place from where the beam ends, ahead and under it, with those not seen put in between.
struct Point {
    std::int16_t x, y;
};
const std::vector<Point> kSparks[] = {
    {{-11, 5}, {-11, 0}, {-10, -4}, {-10, -8}, {-9, -12}, {-8, -14}, {-7, -16}, {-6, -17}, {-6, -18}, {-5, -18}, {-4, -17}, {-3, -16}, {-3, -14}, {-2, -12}, {-1, -11}},
    {{-5, 5}, {-3, 3}, {-1, 2}, {2, 1}, {4, 1}, {7, 2}, {10, 3}, {11, 5}, {14, 7}, {16, 11}, {19, 14}, {21, 19}, {23, 24}, {26, 30}, {28, 36}, {31, 43}},
    {{-8, 15}, {-7, 16}, {-6, 17}, {-6, 18}, {-6, 19}, {-6, 19}, {-6, 20}, {-6, 20}, {-6, 20}, {-5, 20}, {-3, 20}, {-2, 20}, {0, 19}, {1, 19}, {3, 18}, {5, 17},
     {6, 16}, {8, 15}, {9, 13}, {11, 12}, {13, 10}, {14, 8}, {16, 6}, {18, 3}, {20, 0}, {21, -2}, {23, -5}, {24, -7}, {25, -10}, {27, -13}, {29, -17}, {30, -20}},
    {{-10, 5}, {-14, 1}, {-16, -2}, {-20, -5}, {-23, -7}, {-25, -9}, {-28, -11}, {-28, -12}, {-30, -12}, {-31, -12}, {-33, -12}, {-35, -11}}};
constexpr int kSparkEvery = 4, kSparkCells = 8;

// The trail of the rocket and of the enemy chaser: a chain of puffs, one more every other step, each one hanging from the one ahead of it, so that it swings.
// How far from it, by its age, and how much more for each pixel a step it goes.
constexpr int kPuffLasts = 16;
constexpr double kRocketLinks[] = {3.2, 4.6, 6.0, 8.6, 10.6, 13.6}, kChaserLinks[] = {6.5, 6.0, 6.6, 12.0, 13.8, 15.5}, kMostLink = 16.0, kLastPuff[] = {19.5, 20.9, 23.0, 26.5, 29.3, 31.0};

// The dust: six pictures, one a step, from the step they are down on, if they were in the air for so many before.
constexpr std::uint32_t kDustDepth = 0x8800u;
constexpr int kInTheAirFor = 3;

msa::Sheet g_sheet;
bool g_loaded = false, g_log = false;  // MSA_FAT_WEAPONS_LOG=1: each shot as it is made and as it ends.
int g_in_the_air[2] = {0, 0};
std::uint32_t g_laser_asked[2] = {0u, 0u};  // The last step that each one's animation asked for the laser to go on, and one.
std::uint32_t g_last_step = 0xFFFFFFFFu, g_last_built = 0xFFFFFFFFu, g_manager = 0u;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
std::int32_t s32(std::uint32_t address) { return static_cast<std::int32_t>(msa::read32(address)); }
double fixed(std::uint32_t address) { return s32(address) / 65536.0; }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write_fixed(std::uint32_t address, double value) { msa::write32(address, static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(value * 65536.0)))); }

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

bool touches(std::uint32_t actor, std::uint32_t record) { return (guest_call(kTestsHit, actor, record) & 0xFFFFu) != 0u; }

// What the game draws of a shot is left out by sprite_art.cpp, so without that feature this one does nothing.
bool works() { return g_loaded && msa::feature_on("sprite_art"); }

std::uint32_t mark_of(std::uint32_t actor) { return msa::actor_number(actor) < 0 ? 0u : msa::read16(msa::read32(actor + kData) + kMark); }
bool is_fat(std::uint32_t actor) { return mark_of(actor) == kFatMark; }
int age_of(std::uint32_t data) { return static_cast<std::uint16_t>(msa::read16(kSteps) - msa::read16(data + kMadeAt)); }

// A number from 0 to under one that is the same each time for the same shot and the same step of it, as a state has both.
double chance(std::uint32_t actor, std::uint32_t data, std::uint32_t which) {
    std::uint32_t value = (actor + which * 0x9E3779B9u) ^ static_cast<std::uint32_t>(msa::read16(data + kMadeAt)) << 16 ^ static_cast<std::uint32_t>(age_of(data)) << 3;
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    value ^= value >> 16;
    return (value >> 8) / 16777216.0;
}

std::uint32_t first_or_second(std::uint32_t shot) { return msa::is_seconds(shot) && msa::second_soldier() != 0u ? msa::second_soldier() : kPlayer; }
std::uint32_t behind(std::uint32_t soldier) { return msa::read16(soldier + kDepth) - 1u; }

// As they are made ------------------------------------------------------------------------------------------------------------------------------------------

// from_x and from_y are where the game puts it, ahead of the soldier's body and over it as it is just now.
void mark(std::uint32_t shot, std::uint32_t soldier, std::uint32_t as, std::uint32_t weapon, std::uint32_t angle, int from_x, int from_y) {
    const std::uint32_t data = msa::read32(shot + kData);
    for (std::uint32_t at = 0u; at < kStackLooked; ++at) {
        if (msa::read32(g_cpu.R[13] + at * 4u) != kAfterTheArms) continue;
        const std::uint32_t arms = msa::read32(soldier + kData);
        from_x += static_cast<std::int8_t>(msa::read8(arms + kArmsAhead));
        from_y += static_cast<std::int8_t>(msa::read8(arms + kArmsUp));
        break;
    }
    std::uint32_t how = angle == kUp ? kGoesUp : angle == kDown ? kGoesDown : angle < 32u && from_y < kLowIsUnder ? kLow : 0u;
    if ((msa::read8(soldier + kFlip) & kLooksLeft) != 0u) how |= kToTheLeft;
    write16(data + kMark, as);
    write8(data + kWeapon, weapon);
    write8(data + kHow, how);
    write16(data + kMadeAt, msa::read16(kSteps));
    write8(data + kPhase, kNew);
    write8(data + kCount, msa::read8(msa::read32(soldier + kData) + kShotsFired) & 3u);
    write16(data + kFromX, static_cast<std::uint32_t>(from_x));
    write16(data + kFromY, static_cast<std::uint32_t>(from_y));
    if (g_log && as == kFatMark) std::fprintf(stderr, "[msa] fat_weapons: step %u, weapon %u, angle %u, from %d,%d, %08X\n", msa::read16(kSteps), weapon, angle, from_x, from_y, shot);
}

// An angle of the soldier's animation to one of the four ways, or as it is: the machine gun's own spread is put aside.
std::uint32_t way_of(std::uint32_t angle) {
    const int off = static_cast<int>((angle + 32u) & 63u) - 32;
    return std::abs(off) < 6 ? (angle - static_cast<std::uint32_t>(off)) & 0xFFu : angle;
}

void shot_made(std::uint32_t) {
    const std::uint32_t shot = g_cpu.R[0], soldier = msa::read32(g_cpu.R[13] + kStackSoldier);
    if (!works() || shot == kNoActor || msa::actor_number(shot) < 0 || !msa::drawn_fat(soldier)) return;
    mark(shot, soldier, kFatMark, g_cpu.R[7] & 0xFFu, way_of(g_cpu.R[6] & 0xFFu), static_cast<std::int16_t>(g_cpu.R[9]), static_cast<std::int16_t>(g_cpu.R[5]));
}

void smoke_made(std::uint32_t) {
    const std::uint32_t smoke = g_cpu.R[0], soldier = g_cpu.R[7];
    if (!works() || smoke == kNoActor || msa::actor_number(smoke) < 0 || !msa::drawn_fat(soldier)) return;
    mark(smoke, soldier, kSmokeMark, g_cpu.R[9] & 0xFFu, way_of(g_cpu.R[6] & 0xFFu), static_cast<std::int16_t>(g_cpu.R[5]), static_cast<std::int16_t>(g_cpu.R[10]));
}

void laser_made(std::uint32_t) {
    const std::uint32_t beam = g_cpu.R[0], soldier = g_cpu.R[6];
    if (!works() || beam == kNoActor || msa::actor_number(beam) < 0 || !msa::drawn_fat(soldier)) return;
    mark(beam, soldier, kFatMark, kLaser, 0u, 0, 0);
}

void laser_asked(std::uint32_t) { g_laser_asked[g_cpu.R[0] == kPlayer ? 0 : 1] = msa::read16(kSteps) + 1u; }

// How far a laser is in the round of its soldier's pictures, nine steps while it is asked for and up to twelve after that, on the step after this one.
constexpr std::uint32_t kLitRound = 9u, kLitSteps = 12u;
std::uint32_t lit_next(std::uint32_t beam, std::uint32_t data) {
    const std::uint32_t next = msa::read8(data + kShows) + 1u;
    if (next >= kLitRound && g_laser_asked[first_or_second(beam) == kPlayer ? 0 : 1] == msa::read16(kSteps) + 1u) return 0u;
    return std::min(next, kLitSteps);
}

// A step of an actor by a speed, X to the right and Y up, against the map. False if something was in its way.
bool moved(std::uint32_t actor, double x, double y) {
    const std::uint32_t body = msa::read32(actor + kBody);
    write_fixed(body + kSpeedX, x);
    write_fixed(body + kSpeedY, y);
    guest_call(kMoves, actor);
    return (msa::read8(actor + kFlip) & (kHitSomething | kOnTheGround)) == 0u;
}

// Moves a shot that has just been placed to where it leaves from here, as far as the map lets it: against a wall it stays on this side of it, and ends there.
void leaves_from(std::uint32_t actor, std::uint32_t data, Place from) {
    const std::uint32_t body = msa::read32(actor + kBody);
    double x = from.x - s16(data + kFromX);
    const double y = from.y - s16(data + kFromY);
    if ((msa::read8(data + kHow) & kToTheLeft) != 0u) x = -x;
    const std::uint32_t speed_x = msa::read32(body + kSpeedX), speed_y = msa::read32(body + kSpeedY), flip = msa::read8(actor + kFlip);
    moved(actor, x, y);
    msa::write32(body + kSpeedX, speed_x);
    msa::write32(body + kSpeedY, speed_y);
    write8(actor + kFlip, flip);
}

Place start_of(const Starts& starts, std::uint32_t how) { return (how & kGoesUp) != 0u ? starts.up : (how & kGoesDown) != 0u ? starts.down : (how & kLow) != 0u ? starts.low : starts.ahead; }

// A bullet: its spread as the arcade's, and where it comes out.
void bullet_leaves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData), how = msa::read8(data + kHow), weapon = msa::read8(data + kWeapon);
    if (weapon != kMachineGun && weapon != kBigMachineGun) return leaves_from(actor, data, start_of(kPistolStarts, how));
    const bool left = (how & kToTheLeft) != 0u, big = weapon == kBigMachineGun;
    const std::uint32_t fired = msa::read8(data), angle = left ? (kLeft - fired) & 0xFFu : fired, way = way_of(angle);
    if (way != angle || (way & 63u) == 0u) {
        const int off = static_cast<std::int8_t>(angle - way), spread = big ? kBigSpreadIs : kSpreadIs;
        const std::uint32_t to = way + static_cast<std::uint32_t>(off == 0 ? 0 : off > 0 ? spread : -spread);
        write8(data, left ? kLeft - to : to);
        Place from = start_of(big ? kBigGunStarts : kGunStarts, how);
        const int wobble = kWobble[msa::read8(data + kCount) & 3u];
        if ((how & kGoesUp) != 0u) from.x -= wobble;
        else if ((how & kGoesDown) != 0u) from.x += wobble;
        else from.y += wobble;
        return leaves_from(actor, data, from);
    }
    const int turned = static_cast<std::int8_t>(angle), step = std::clamp((std::abs(turned) + 4) / 8, 1, 7) - 1;
    leaves_from(actor, data, kTurning[turned > 0 ? 0 : 1][step]);
}

void rocket_leaves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData);
    leaves_from(actor, data, start_of(msa::read8(data + kWeapon) == kBigRocket ? kBigRocketStarts : kRocketStarts, msa::read8(data + kHow)));
    write_fixed(data + kModel, 0.0);                                                // Its angle, in degrees to the left from the way it was fired,
    write_fixed(data + kModel + 4u, kLeastSwing + chance(actor, data, 1u) * (kMostSwing - kLeastSwing));  // how fast it turns,
    write_fixed(data + kModel + 8u, kRocketLeavesAt);                               // and its speed along that way and to its left.
    write_fixed(data + kModel + 12u, 0.0);
}

template <const Starts& starts>
void just_leaves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData);
    leaves_from(actor, data, start_of(starts, msa::read8(data + kHow)));
}

// What they throw flies as the game has it, by whose sums the arcade's goes too.
void bomb_made(std::uint32_t) {
    const std::uint32_t bomb = g_cpu.R[0], soldier = g_cpu.R[10], kind = g_cpu.R[5];
    if (!works() || bomb == kNoActor || msa::actor_number(bomb) < 0 || !msa::drawn_fat(soldier) || kind == 0u || kind > kBigStone - kThrown0) return;
    mark(bomb, soldier, kFatMark, kThrown0 + kind, 0u, static_cast<std::int16_t>(g_cpu.R[7]), static_cast<std::int16_t>(g_cpu.R[9]));
}

void bomb_leaves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData), weapon = msa::read8(data + kWeapon);
    leaves_from(actor, data, start_of(weapon == kLamp ? kLampStarts : weapon == kBigStone ? kStoneStarts : kBombStarts, msa::read8(data + kHow)));
}

// Their flights ---------------------------------------------------------------------------------------------------------------------------------------------

void effect(const char* set, std::uint32_t actor, std::uint32_t depth = kBlastDepth) {
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::sheet_effect(g_sheet, set, s16(body + kWorldX + 2u), s16(body + kWorldY + 2u), msa::read8(actor + kPriority) & 3, depth, 1, false);
}

void splashes(std::uint32_t actor, std::uint32_t data) {
    if (msa::read8(data + kIsWet) == 0u && (guest_call(kSplashes, actor) & 0xFFu) != 0u) write8(data + kIsWet, 1u);
}

void ended(std::uint32_t actor, const char* how) {
    if (g_log) std::fprintf(stderr, "[msa] fat_weapons: step %u, %08X %s\n", msa::read16(kSteps), actor, how);
}

bool rocket_flies(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!is_fat(actor)) return false;
    const std::uint32_t data = msa::read32(actor + kData), how = msa::read8(data + kHow), weapon = msa::read8(data + kWeapon), hits = msa::read32(data + ((how & (kGoesUp | kGoesDown)) != 0u ? 0x14u : 0x10u));
    const auto blows = [&] {
        guest_call(kRocketBlows, actor);
        effect("rcktboom", actor);
        ended(actor, "blows up");
    };
    if (msa::read8(data + kPhase) == kHeld) {
        const std::uint32_t held = msa::read8(data + kCount) + 1u;
        write8(data + kCount, held);
        guest_call(kAnimates, actor);
        if (held >= static_cast<std::uint32_t>(kRocketHolds) || touches(actor, hits)) blows();
    } else {
        if (msa::read8(data + kPhase) == kNew && weapon == kBigRocket) {
            write16(actor + kDrawDepth, behind(first_or_second(actor)));
            write16(actor + kDepth, behind(first_or_second(actor)));
        }
        write8(data + kPhase, kInTheAir);
        double angle = fixed(data + kModel), turns = fixed(data + kModel + 4u), along = fixed(data + kModel + 8u), aside = fixed(data + kModel + 12u);
        angle += turns;
        turns -= kSwingBack * angle + kSwingLoses * turns;
        along += kRocketPush * std::cos(angle * kPi / 180.0);
        aside += kRocketLift * std::sin(angle * kPi / 180.0) - kRocketDrag * aside;
        write_fixed(data + kModel, angle);
        write_fixed(data + kModel + 4u, turns);
        write_fixed(data + kModel + 8u, along);
        write_fixed(data + kModel + 12u, aside);
        double x = along, y = aside;
        if ((how & kGoesUp) != 0u) x = -aside, y = along;
        else if ((how & kGoesDown) != 0u) x = aside, y = -along;
        if ((how & kToTheLeft) != 0u) x = -x;
        if (!moved(actor, x, y)) {
            write8(data + kPhase, kHeld);
            write8(data + kCount, 0u);
        }
        guest_call(kAnimates, actor);
        if (touches(actor, hits)) {
            blows();
        } else if (guest_call(kFarAway, actor, kRocketReach) != 0u) {
            guest_call(kOneLess, msa::read8(data + 2u), msa::read8(data + 0x25u));
            guest_call(kGoes, actor);
        }
    }
    msa::guest_return(cpu);
    return true;
}

void chaser_blown(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor) || msa::read8(msa::read32(actor + kData) + kPhase) == kHeld) return;
    write8(msa::read32(actor + kData) + kPhase, kHeld);
    effect("chsrboom", actor);
}

bool lizard_goes(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!is_fat(actor)) return false;
    msa::guest_return(cpu);
    const std::uint32_t data = msa::read32(actor + kData), how = msa::read8(data + kHow), phase = msa::read8(data + kPhase), count = msa::read8(data + kCount), body = msa::read32(actor + kBody);
    // Whoever has its place now, as only three can be. The second player's have others, which is what the game gets for that address (two_players.cpp).
    if (msa::read32(bus_read_u32(kLizardSlots) + msa::read8(data + kLizardSlot) * 4u) != actor) {
        guest_call(kLizardGoes, actor);
        return true;
    }
    const double side = (how & kToTheLeft) != 0u ? -1.0 : 1.0;
    if (phase == kNew) {
        write8(data + kPhase, kInTheAir);
        write8(data + kCount, 0u);
        write_fixed(data + kModel, (how & (kGoesUp | kGoesDown)) != 0u ? 0.0 : kThrown);
        write_fixed(data + kModel + 4u, (how & kGoesUp) != 0u ? kThrown : (how & kGoesDown) != 0u ? -kThrown : 0.0);
        return true;
    }
    const auto next = [&](std::uint32_t to) {
        write8(data + kPhase, to);
        write8(data + kCount, 0u);
    };
    bool blows = false;
    if (phase == kInTheAir) {
        const double x = fixed(data + kModel), y = fixed(data + kModel + 4u);
        moved(actor, x * side, y);
        write_fixed(data + kModel, x - x / 16.0);
        write_fixed(data + kModel + 4u, y - y / 16.0 - 1.0);
        write8(data + kCount, count + 1u);
        const std::uint32_t flip = msa::read8(actor + kFlip);
        if ((flip & kOnTheGround) != 0u && y < 1.0) {
            next(kWalks);
            // Its voice, and what goes with it by the state of the one that asks for it.
            const std::uint32_t state = msa::read32(actor + kState);
            msa::write32(actor + kState, kLizardLands);
            guest_call(kSays, kLizardVoice);
            msa::write32(actor + kState, state);
        } else if ((flip & kHitSomething) != 0u && y < 1.0) {
            blows = true;
        }
    } else {
        double speed = phase == kWalks ? fixed(data + kModel) : 0.0;
        if (phase == kWalks) speed += (kWalksAt - speed) / 16.0;
        write_fixed(data + kModel, speed);
        write_fixed(actor + kAlongFloor, speed * side);
        write_fixed(body + kSpeedX, speed * side);
        const double from = fixed(body + kWorldX);
        guest_call(kLizardMoves, actor);
        // At a wall, by the game's own test, or held still by anything else.
        const bool held = (msa::read8(actor + kFlip) & kHitSomething) != 0u && std::fabs(fixed(body + kWorldX) - from) < 1.0;
        blows = phase == kWalks && ((msa::read16(kWhatStopped) & kAgainstAWall) != 0u || held);
        write8(data + kCount, count + 1u);
        const int steps = static_cast<int>(count) + 1;
        if (phase == kWalks) {
            if (steps % 16 == kTripsAt + 1 && chance(actor, data, 2u) * kTripsOne < 1.0) {
                next(kLies);
                if (g_log) std::fprintf(stderr, "[msa] fat_weapons: step %u, %08X falls, tired\n", msa::read16(kSteps), actor);
            } else if (steps % 16 == 0 && chance(actor, data, 3u) * kStopsOne < 1.0) next(kLooksAround);
            else if (steps >= 160) write8(data + kCount, static_cast<std::uint32_t>(steps - 160));
        } else if (phase == kLooksAround) {
            if (steps >= kLooks * kLookSteps * (chance(actor, data, 0u) < 0.5 ? 1 : 2) || steps >= 2 * kLooks * kLookSteps) next(kWalks);
        } else {
            blows = steps >= static_cast<int>(std::size(kLie)) + kLiesStill;
        }
    }
    guest_call(kAnimates, actor);
    // Who it touches, if it is not waiting for that, as the game has it for its first steps.
    if (const std::uint32_t waits = msa::read8(actor + kLizardWaits)) write8(actor + kLizardWaits, waits - 1u);
    else blows = blows || touches(actor, msa::read32(msa::read32(data + kLizardHits)));
    if (blows) {
        effect("lizblast", actor);
        guest_call(kLizardBlows, actor);
        ended(actor, "blows up");
    } else if (guest_call(kFarAway, actor, kLizardReach) != 0u) {
        guest_call(kLizardGoes, actor);
    } else {
        splashes(actor, data);
        guest_call(kIsHeard, actor);
    }
    return true;
}

bool drop_flies(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!is_fat(actor)) return false;
    msa::guest_return(cpu);
    const std::uint32_t data = msa::read32(actor + kData), how = msa::read8(data + kHow), phase = msa::read8(data + kPhase), touched = msa::read8(data + kTouches);
    const double side = (how & kToTheLeft) != 0u ? -1.0 : 1.0;
    if (phase == kNew) {
        write8(data + kPhase, kInTheAir);
        write8(data + kTouches, 0u);
        write8(data + kShows, 0u);
        write_fixed(data + kModel, 0.8 + 1.8 * chance(actor, data, 4u));
        write_fixed(data + kModel + 4u, (how & kGoesUp) != 0u ? 6.0 : (how & kGoesDown) != 0u ? -9.0 : -2.0);
        guest_call(kAnimates, actor);
        return true;
    }
    if (phase == kHeld) {
        // Flatter still, a step, and at the last touch nothing for one, and then it goes off.
        if (touched >= kLastTouch) {
            msa::write32(actor + kState, kDropEnds);
            write8(data + kShows, 0xFFu);
        } else {
            write8(data + kPhase, kInTheAir);
            write8(data + kShows, 3u);
        }
        guest_call(kAnimates, actor);
        guest_call(kDropTests, actor);
        return true;
    }
    const std::uint32_t shown = msa::read8(data + kShows);
    write8(data + kShows, shown == 3u ? 2u : shown == 2u ? 1u : 0u);
    double x = fixed(data + kModel), y = fixed(data + kModel + 4u) - (touched == 0u ? kFirstFall : kLaterFall);
    if (!moved(actor, x * side, y)) {
        const int way = msa::read8(kWhatItTouched);
        if (y < 0.0 && way > 36 && way < 92) {
            write8(data + kTouches, touched + 1u);
            write8(data + kPhase, kHeld);
            guest_call(kSays, kDropBounces);  // The game's own as the thin one's touches the floor.
            write8(data + kShows, 2u);
            if (touched == 0u) {
                x = 3.0 + chance(actor, data, 5u);
                y = 12.0 + 2.0 * chance(actor, data, 6u);
            } else {
                y = -y * kBounces;
            }
        } else if (way > 164 && way < 220) {
            y = -y / 4.0;
        } else {
            x = -x / 2.0;
        }
    }
    write_fixed(data + kModel, x);
    write_fixed(data + kModel + 4u, y);
    splashes(actor, data);
    guest_call(kAnimates, actor);
    guest_call(kDropTests, actor);
    return true;
}

bool super_flies(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!is_fat(actor)) return false;
    msa::guest_return(cpu);
    const std::uint32_t data = msa::read32(actor + kData), how = msa::read8(data + kHow);
    const bool upright = (how & (kGoesUp | kGoesDown)) != 0u;
    const int step = static_cast<int>(std::min(msa::read8(data + kCount) * (msa::read8(data + kPhase) == kNew ? 0u : 1u), 200u));
    write8(data + kPhase, kInTheAir);
    write8(data + kCount, static_cast<std::uint32_t>(step + 1));
    const int speed = (how & kGoesDown) != 0u ? (step < static_cast<int>(std::size(kSuperDown)) ? kSuperDown[step] : kSuperFastest) : std::min(kSuperFastest, 8 + step);
    const double x = upright ? 0.0 : (how & kToTheLeft) != 0u ? -speed : speed, y = (how & kGoesUp) != 0u ? speed : (how & kGoesDown) != 0u ? -speed : 0.0;
    const bool free = moved(actor, x, y);
    guest_call(kAnimates, actor);
    splashes(actor, data);
    // Along a floor it goes on.
    const bool stopped = !free && (upright || (msa::read8(actor + kFlip) & kHitSomething) != 0u);
    if (touches(actor, kSuperHits[upright ? 1 : 0][msa::card_helps(kSuperCard, true) ? 1 : 0]) || stopped) msa::write32(actor + kState, kSuperEnds);
    if (guest_call(kFarAway, actor, kSuperReach) != 0u) guest_call(kSuperGoes, actor);
    else guest_call(kIsHeard, actor);
    return true;
}

// The explosion of the last two is another actor, just made: the game's, which only hits from here on. r0 has it.
template <int from>
void shell_blows(std::uint32_t) {
    const std::uint32_t blast = g_cpu.R[0], shell = g_cpu.R[from];
    if (!is_fat(shell) || blast == kNoActor || msa::actor_number(blast) < 0) return;
    const std::uint32_t data = msa::read32(blast + kData);
    write16(data + kMark, kFatMark);
    write16(data + kMadeAt, msa::read16(kSteps));
    effect("shlblast", shell);
    ended(shell, "blows up");
}

// What is drawn here, in the world ---------------------------------------------------------------------------------------------------------------------------

struct Shown {
    const msa::SheetCel* cel;
    int left, top, key, next_x, next_y;  // And how far it goes by the next step.
    bool mirrored;
};
constexpr int kMostShown = 640;
Shown g_built[kMostShown], g_shown[kMostShown];
int g_built_count = 0, g_shown_count = 0;
bool g_faded = false;
std::uint16_t g_levels[3][32];
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int key_of(int priority, std::uint32_t depth) { return priority * 256 + std::min(msa::sprites_in_front(static_cast<int>(depth)), 127); }

// A picture of a set with its point at a place of the world, Y up. The first added goes in front of the next ones of its key.
void add(const char* set, int index, int x, int y, int key, bool mirrored, int next_x = 0, int next_y = 0) {
    if (g_built_count >= kMostShown || index < 0) return;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(index));
    if (cel == nullptr) return;
    const int left = mirrored ? -(cel->left + cel->width) : cel->left;
    g_built[g_built_count++] = {cel, x - s16(kCameraX) + left, 160 - (y - s16(kCameraY)) + cel->top, key, next_x, -next_y, mirrored};
}

// A shotgun's blast stays where it left, and goes on a bit with whoever fired it.
struct Blast {
    const char* set;
    int age = 0, priority = 1;
    std::uint32_t depth = 0u;
    double x = 0.0, y = 0.0, vx = 0.0, vy = 0.0;
    bool left = false;
};
std::vector<Blast> g_blasts;
constexpr double kBlastAlong = 0.83, kBlastUpright = 0.88, kTakesAlong = 0.8, kTakesUpright = 0.6;

void add_blast(std::uint32_t actor, int age) {
    const std::uint32_t data = msa::read32(actor + kData), how = msa::read8(data + kHow), body = msa::read32(first_or_second(actor) + kBody);
    const bool big = msa::read8(data + kWeapon) == kBigShotgun;
    Blast blast;
    blast.age = age;
    blast.set = (how & kGoesUp) != 0u ? (big ? "bshtup" : "fshtup") : (how & kGoesDown) != 0u ? (big ? "bshtdn" : "fshtdn") : (big ? "bsht" : "fsht");
    blast.left = (how & kToTheLeft) != 0u;
    const int low = (how & kLow) != 0u ? 8 : 0;
    blast.x = s16(body + kWorldX + 2u) + (blast.left ? low : -low);
    blast.y = s16(body + kWorldY + 2u) - low;
    blast.vx = (fixed(body + kWorldX) - fixed(body + kLastX)) * kTakesAlong;
    blast.vy = (fixed(body + kWorldY) - fixed(body + kLastY)) * kTakesUpright;
    if (std::abs(blast.vx) > 8.0) blast.vx = 0.0;
    if (std::abs(blast.vy) > 12.0) blast.vy = 0.0;
    blast.priority = msa::read8(first_or_second(actor) + kPriority) & 3;
    blast.depth = behind(first_or_second(actor));
    g_blasts.push_back(blast);
}

void shotgun_leaves(std::uint32_t) {
    if (is_fat(g_cpu.R[0])) add_blast(g_cpu.R[0], 0);
}

void shotgun_white(std::uint32_t) {
    if (is_fat(g_cpu.R[0])) msa::flash_white();
}

void add_blasts(bool new_step) {
    for (Blast& blast : g_blasts) {
        if (new_step && ++blast.age > 3) {
            blast.x += blast.vx;
            blast.y += blast.vy;
            blast.vx *= kBlastAlong;
            blast.vy *= kBlastUpright;
        }
        const int x = static_cast<int>(std::floor(blast.x)), y = static_cast<int>(std::floor(blast.y));
        add(blast.set, blast.age, x, y, key_of(blast.priority, blast.depth), blast.left, static_cast<int>(std::floor(blast.x + blast.vx)) - x, static_cast<int>(std::floor(blast.y + blast.vy)) - y);
    }
    g_blasts.erase(std::remove_if(g_blasts.begin(), g_blasts.end(), [](const Blast& blast) { return blast.age + 1 >= static_cast<int>(g_sheet.sets.at(blast.set).size()); }), g_blasts.end());
}

// The trails.
struct Puff {
    int age;
    double x, y, was_x, was_y;
};
struct Trail {
    std::uint32_t actor = 0u;  // While it flies.
    std::uint16_t made = 0u;
    bool chaser = false;
    double back = 16.0, x = 0.0, y = 0.0, side_x = 1.0, side_y = 0.0, speed = 0.0;
    int step = 0, last = 0, after = 0, priority = 1;
    std::uint32_t depth = 0u;
    std::vector<Puff> puffs;  // The newest first.
};
std::vector<Trail> g_trails;

double half(double value) { return std::floor(value * 2.0 + 1e-6) / 2.0; }

// Which of the 32 pictures of a turn, 0 up and 8 to the right, for an angle in degrees to the left from the right.
int lie_of(double angle) { return static_cast<int>(std::lround((90.0 - angle) / 11.25)) & 31; }

double rocket_angle(std::uint32_t data) {
    const std::uint32_t how = msa::read8(data + kHow);
    const double angle = ((how & kGoesUp) != 0u ? 90.0 : (how & kGoesDown) != 0u ? -90.0 : 0.0) + fixed(data + kModel);
    return (how & kToTheLeft) != 0u ? 180.0 - angle : angle;
}
double chaser_angle(std::uint32_t actor) { return msa::read8(msa::read32(actor + kAnimation) + kRecordAngle) * 360.0 / 256.0; }

bool leaves_a_trail(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    return (state == (kRocketFlies | 1u) || state == kChaserFlies || state == kChaserEnds) && is_fat(actor);
}

void step_trail(Trail& trail) {
    ++trail.step;
    if (trail.actor != 0u && (!leaves_a_trail(trail.actor) || msa::read16(msa::read32(trail.actor + kData) + kMadeAt) != trail.made)) trail.actor = 0u;
    if (trail.actor != 0u) {
        const std::uint32_t body = msa::read32(trail.actor + kBody), data = msa::read32(trail.actor + kData);
        trail.x = fixed(body + kWorldX);
        trail.y = fixed(body + kWorldY);
        const double angle = (90.0 - 11.25 * lie_of(trail.chaser ? chaser_angle(trail.actor) : rocket_angle(data))) * kPi / 180.0;
        trail.side_x = std::cos(angle);
        trail.side_y = std::sin(angle);
        trail.last = trail.step;
    } else {
        ++trail.after;
    }
    const bool gone = trail.actor == 0u;
    trail.speed = trail.chaser ? 8.0 + 0.25 * trail.last - 11.0 : 1.7 + 0.205 * trail.last - 5.0;
    for (Puff& puff : trail.puffs) ++puff.age;
    trail.puffs.erase(std::remove_if(trail.puffs.begin(), trail.puffs.end(), [](const Puff& puff) { return puff.age >= kPuffLasts; }), trail.puffs.end());
    if (!gone && (trail.step & 1) != 0) {
        const double x = half(trail.x - trail.back * trail.side_x), y = half(trail.y - trail.back * trail.side_y);
        trail.puffs.insert(trail.puffs.begin(), {0, x, y, x, y});
    }
    double ahead_x = trail.x, ahead_y = trail.y, was_x = trail.x, was_y = trail.y;
    for (std::size_t i = 0u; i < trail.puffs.size(); ++i) {
        Puff& puff = trail.puffs[i];
        const double old_x = puff.x, old_y = puff.y;
        if (puff.age == 1 && i == 0u && !gone) {
            puff.x = half(trail.x - (trail.back + 1.0) * trail.side_x);
            puff.y = half(trail.y - (trail.back + 1.0) * trail.side_y);
        } else if (gone && i == 0u) {
            if (trail.chaser) {
                const double x = old_x - trail.x, y = old_y - trail.y, far = std::max(std::hypot(x, y), 1.0), to = kLastPuff[std::clamp(puff.age, 1, static_cast<int>(std::size(kLastPuff))) - 1];
                puff.x = half(trail.x + to * x / far);
                puff.y = half(trail.y + to * y / far);
            }
        } else if (puff.age != 0) {
            const double x = old_x - (ahead_x + was_x) / 2.0, y = old_y - (ahead_y + was_y) / 2.0, far = std::hypot(x, y);
            const double side_x = far > 0.01 ? x / far : -trail.side_x, side_y = far > 0.01 ? y / far : -trail.side_y;
            const double (&links)[6] = trail.chaser ? kChaserLinks : kRocketLinks;
            const double link = puff.age >= 8 ? kMostLink : std::min(kMostLink, std::max(2.0, links[std::max(puff.age, 2) - 2] + (trail.chaser ? 0.55 : 0.5) * trail.speed));
            puff.x = half(ahead_x + link * side_x);
            puff.y = half(ahead_y + link * side_y);
        }
        puff.was_x = old_x;
        puff.was_y = old_y;
        ahead_x = puff.x, ahead_y = puff.y, was_x = old_x, was_y = old_y;
    }
}

void add_trails(bool new_step) {
    if (new_step) {
        for (Trail& trail : g_trails) step_trail(trail);
        g_trails.erase(std::remove_if(g_trails.begin(), g_trails.end(), [](const Trail& trail) { return trail.actor == 0u && trail.after > kPuffLasts; }), g_trails.end());
        for (int number = 0; number < msa::actors_made(); ++number) {
            const std::uint32_t actor = msa::actor_at(number);
            if (!leaves_a_trail(actor)) continue;
            const std::uint32_t data = msa::read32(actor + kData);
            if (age_of(data) < 2 || std::any_of(g_trails.begin(), g_trails.end(), [actor](const Trail& trail) { return trail.actor == actor; })) continue;
            Trail trail;
            trail.actor = actor;
            trail.made = msa::read16(data + kMadeAt);
            trail.chaser = msa::read8(data + kWeapon) == kChaser;
            trail.back = trail.chaser ? 19.0 : msa::read8(data + kWeapon) == kBigRocket ? 17.5 : 16.0;
            trail.priority = msa::read8(actor + kPriority) & 3;
            trail.depth = behind(first_or_second(actor));
            g_trails.push_back(trail);
            step_trail(g_trails.back());
        }
    }
    for (const Trail& trail : g_trails) {
        const int key = key_of(trail.priority, trail.depth);
        for (const Puff& puff : trail.puffs)
            add("puff", puff.age, static_cast<int>(std::floor(puff.x)), static_cast<int>(std::floor(puff.y)), key, false, static_cast<int>(std::lround(puff.x - puff.was_x)), static_cast<int>(std::lround(puff.y - puff.was_y)));
    }
}

// The laser: the ball at the gun and the waves up to where the game's beam ends, where the soldier was a step before.
struct Spark {
    int way, age;
    int x, y;
    bool left;
};
std::vector<Spark> g_sparks;

// How far under the feet the floor is at a column, or -1.
int floor_under(int x, int y) {
    int top = 0;
    const int moving = msa::moving_floor_under(x, y, &top) ? y - top : -1;
    for (int down = 1; down <= kFloorWithin; ++down) {
        if (moving >= 0 && down > moving) return moving;
        if (msa::map_solid(x, y - down)) return down - 1;
    }
    return moving;
}

void add_laser(std::uint32_t actor, bool new_step) {
    const std::uint32_t data = msa::read32(actor + kData), state = msa::read32(actor + kState), soldier = first_or_second(actor), body = msa::read32(soldier + kBody), end = msa::read32(actor + kBody);
    const bool out = state == kLaserFades || state == kLaserFadesUp, big = msa::read8(data + 0x14u) != 0u, left = (msa::read8(actor + kFlip) & kLooksLeft) != 0u;
    const int way = static_cast<std::int8_t>(msa::read8(data + kLaserWay)), kind = big ? 1 : 0;
    const bool low = way == 0 && s16(data + kLaserHeight) < kLowIsUnder;
    if (new_step) {
        // While it is asked for it goes round its nine steps; its last ones stay as they were.
        write8(data + kShows, msa::read8(data + kPhase) == kNew ? 0u : lit_next(actor, data));
        if (msa::read8(data + kPhase) == kNew) write8(data + kPhase, kInTheAir), write8(data + kCount, 0u), write8(data + kTurn, 0u);
        else if (!out) write8(data + kTurn, (msa::read8(data + kTurn) + 1u) & 0xFFu);
        if (!out && msa::read16(data + kLaserFed) >= static_cast<std::uint32_t>(kStillFed)) write8(data + kCount, (msa::read8(data + kCount) + 1u) % 9u);
        write8(data + kTouches, out ? std::min(msa::read8(data + kTouches) + 1u, 200u) : 0u);
    }
    const int fading = static_cast<int>(msa::read8(data + kTouches));
    if (fading > kGoingOut) return;
    const int picture = fading > 0 ? 3 + fading : static_cast<int>(msa::read8(data + kTurn) & 3u);
    const int shake = kShakes[way < 0 ? 2 : way > 0 || low ? 1 : 0][(msa::read8(data + kCount) + 8u) % 9u];
    const int x = s16(body + kLastX + 2u), y = s16(body + kLastY + 2u), next_x = s16(body + kWorldX + 2u) - x, next_y = s16(body + kWorldY + 2u) - y;
    const int key = key_of(msa::read8(soldier + kPriority) & 3, kInFront), side = left ? -1 : 1;
    const auto put = [&](const char* set, int index, int ahead, int over) { add(set, index, x + side * ahead, y + over, key, left, next_x, next_y); };
    const std::string name = big ? "bls" : "las";
    if (way == 0) {
        const int less = low ? 8 : 0, reach = std::abs(s16(end + kWorldX + 2u) - x);
        put((name + "b").c_str(), picture, -less, -less - shake);
        for (int at = 0; kLaserAhead[kind] - less + at < std::min(std::max(reach, kLaserAhead[kind]), kFarthest); at += kWave) put((name + "w").c_str(), picture, at - less, -less - shake);
        return;
    }
    const std::string ball = name + (way > 0 ? "bu" : "bd"), wave = name + (way > 0 ? "wu" : "wd");
    const auto waves = [&](int from, int to) {
        for (int at = from; at < to; at += kWave) put(wave.c_str(), picture, shake, way > 0 ? at : -at);
    };
    if (way > 0) {
        const int reach = std::abs(s16(end + kWorldY + 2u) - y);
        // Firing the ball is over the first wave, and going out under it, with a wave more over itself.
        if (fading == 0) put(ball.c_str(), picture, shake, 0);
        waves(fading > 0 ? -kWave : 0, std::min(std::max(reach - kLaserUpRoot[kind], kWave), kFarthest));
        if (fading > 0) put(ball.c_str(), picture, shake, 0);
        return;
    }
    // Down: to the floor, where there is a ring, or to whoever it hits before.
    int floor = floor_under(x + side * kBeamColumn, y);
    const int reach = y - s16(end + kWorldY + 2u);
    if (reach > 0 && (floor < 0 || reach + kWave < floor)) floor = reach > kFloorWithin ? -1 : reach;
    int length = kLaserDownRoot[kind];
    while (length - kLaserDownPast[kind] < (floor < 0 ? kFarthest : floor) - 8) length += kWave;
    if (floor >= 0) {
        if (fading == 0) put((name + "ring").c_str(), static_cast<int>(msa::read8(data + kTurn)) % kRings, shake, -length);
        else put((name + "far").c_str(), picture - 4, shake, -length);
        if (new_step && fading == 0 && age_of(data) > 0 && msa::read16(kSteps) % kSparkEvery == 0u)
            g_sparks.push_back({static_cast<int>(msa::sheet_chance(actor) % std::size(kSparks)), 0, x + side * (kBeamColumn + shake), y - length, left});
    }
    if (fading == 0) put(ball.c_str(), picture, shake, 0);
    waves(fading > 0 ? -kWave : 0, length - kLaserDownRoot[kind]);
    if (fading > 0) put(ball.c_str(), picture, shake, 0);
}

void add_sparks(bool new_step) {
    if (new_step) {
        for (Spark& spark : g_sparks) ++spark.age;
        g_sparks.erase(std::remove_if(g_sparks.begin(), g_sparks.end(), [](const Spark& spark) { return spark.age >= static_cast<int>(kSparks[spark.way].size()); }), g_sparks.end());
    }
    const int color = msa::read16(kSteps) % 4;
    for (const Spark& spark : g_sparks) {
        const std::vector<Point>& way = kSparks[spark.way];
        const Point now = way[static_cast<std::size_t>(spark.age)], next = way[std::min(static_cast<std::size_t>(spark.age) + 1u, way.size() - 1u)];
        const int side = spark.left ? -1 : 1;
        add("spark", color * kSparkCells + spark.age / kSparkEvery, spark.x + side * now.x, spark.y - now.y, key_of(1, kInFront), spark.left, side * (next.x - now.x), now.y - next.y);
    }
}

// The flame shots: flame_shot.cpp's way of it, by the clip's tables for these, with a ball that goes ahead of the fire.
struct Flame {
    std::uint32_t actor = 0u;  // The game's, while it goes.
    int left = 0, age = 0, x = 0, y = 0, priority = 1, stopped = 0, reach = 0;
    std::uint32_t how = 0u, depth = 0u;
    bool big = false, second = false;
};
std::vector<Flame> g_flames;
constexpr int kFlameSteps = 42, kPastTheEnd = 12, kFlameStarts = 24, kUpStarts = 40;

void add_flame(const Flame& flame) {
    using namespace fat_flame;
    const int step = flame.age - 1;
    if (step < 0) return;
    const bool up = (flame.how & kGoesUp) != 0u, down = (flame.how & kGoesDown) != 0u, low = (flame.how & kLow) != 0u, left = (flame.how & kToTheLeft) != 0u;
    const Way& way = flame.big ? (up ? kBigUp : down ? kBigDown : flame.second ? kBigAheadSecond : kBigAhead) : up ? fat_flame::kUp : down ? fat_flame::kDown : low ? kCrouched : kAhead;
    const int less = flame.big && low ? 8 : 0, side = left ? -1 : 1, key = key_of(flame.priority, flame.depth);
    // What is ahead goes not past what stopped it, but for one down, which goes on through the ground.
    const auto place = [&](const Step& at) {
        int x = at.x - less, y = at.y - less;
        if (flame.stopped != 0 && !down) (up ? y : x) = std::min(up ? y : x, flame.reach + kPastTheEnd + (up ? kUpStarts : kFlameStarts));
        return Point{static_cast<std::int16_t>(flame.x + side * x), static_cast<std::int16_t>(flame.y + y)};
    };
    const auto draw = [&](const char* set, const Step& now, const Step& next, bool mirrored) {
        const Point at = place(now), then = place(next);
        add(set, now.frame, at.x, at.y, key, mirrored != left, then.x - at.x, then.y - at.y);
    };
    if (step < kBallSteps && (flame.stopped == 0 || down)) draw(flame.big ? (up ? "bballup" : down ? "bballdn" : "bball") : (up ? "ballup" : down ? "balldn" : "ball"), way.ball[step], way.ball[std::min(step + 1, kBallSteps - 1)], false);
    for (int number = 0; number < kPieces; ++number) {
        const Piece& piece = way.pieces[number];
        const int age = step - piece.born;
        if (age < 0 || age >= piece.steps || (flame.stopped != 0 && piece.born >= flame.stopped && !down)) continue;
        const char* const set = number == 0 ? (up ? "tongueup" : down ? "tonguedn" : "tongue") : flame.big ? (up ? "bigcldup" : down ? "bigclddn" : "bigcloud") : (up ? "cloudup" : down ? "clouddn" : "cloud");
        draw(set, piece.at[age], piece.at[std::min(age + 1, piece.steps - 1)], piece.mirrored);
    }
}

void add_flames(bool new_step) {
    if (!msa::feature_on("flame_shot")) return g_flames.clear();
    if (new_step) {
        for (Flame& flame : g_flames) {
            ++flame.age;
            if (flame.actor == 0u) continue;
            const int left = s16(msa::read32(flame.actor + kData) + kFlameLeft);
            if (msa::read32(flame.actor + kState) == kFlameGoes && left <= flame.left) {
                flame.left = left;
                const std::uint32_t body = msa::read32(flame.actor + kBody);
                flame.reach = std::max(std::abs(s16(body + kWorldX + 2u) - flame.x) - kFlameStarts, std::abs(s16(body + kWorldY + 2u) - flame.y) - kUpStarts);
                continue;
            }
            if (flame.left > 0) flame.stopped = flame.age;
            flame.actor = 0u;
        }
        g_flames.erase(std::remove_if(g_flames.begin(), g_flames.end(), [](const Flame& flame) { return flame.age > kFlameSteps; }), g_flames.end());
        for (int number = 0; number < msa::actors_made(); ++number) {
            const std::uint32_t actor = msa::actor_at(number);
            if (msa::read32(actor + kState) != kFlameGoes || !is_fat(actor)) continue;
            if (std::any_of(g_flames.begin(), g_flames.end(), [actor](const Flame& flame) { return flame.actor == actor; })) continue;
            const std::uint32_t data = msa::read32(actor + kData), soldier = first_or_second(actor), body = msa::read32(soldier + kBody);
            // From where, when and which, in its data: after a state or a rewind it is on its way, and goes on from there.
            if (msa::read8(data + kPhase) == kNew) {
                write8(data + kPhase, kInTheAir);
                write8(data + kCount, static_cast<std::uint32_t>(age_of(data)));
                write8(data + kTurn, chance(actor, data, 7u) < 0.5 ? 1u : 0u);
                write16(data + kFromX, msa::read16(body + kLastX + 2u));
                write16(data + kFromY, msa::read16(body + kLastY + 2u));
            }
            Flame flame;
            flame.actor = actor;
            flame.age = age_of(data) - msa::read8(data + kCount);
            flame.left = s16(data + kFlameLeft);
            flame.x = s16(data + kFromX);
            flame.y = s16(data + kFromY);
            flame.how = msa::read8(data + kHow);
            flame.big = msa::read8(data + kWeapon) == kBigFlame;
            flame.second = msa::read8(data + kTurn) != 0u;
            flame.priority = msa::read8(soldier + kPriority) & 3;
            flame.depth = behind(soldier);
            g_flames.push_back(flame);
        }
    }
    for (const Flame& flame : g_flames) add_flame(flame);
}

void clear() {
    g_blasts.clear();
    g_trails.clear();
    g_sparks.clear();
    g_flames.clear();
}

constexpr std::uint32_t kFlameBurns = 0x08018381u;
constexpr const char* kFires[] = {"fire0", "fire1", "fire2", "fire3", "fire4"};

// After a state or a rewind, what is kept here and not in the game's memory: the blast of a shotgun and the lamp's fire go on from the step they were at.
void put_back() {
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t actor = msa::actor_at(number), state = msa::read32(actor + kState);
        if (!is_fat(actor)) continue;
        const std::uint32_t data = msa::read32(actor + kData);
        if (state >= kShotgunLeaves && state < kShotgunEnd) add_blast(actor, std::max(age_of(data) - 1, 0));
        if (msa::read8(data + kWeapon) != kLamp || state != kFlameBurns || msa::read8(data + kPhase) != kLies) continue;
        const std::uint32_t body = msa::read32(actor + kBody);
        Blast fire;
        fire.set = kFires[msa::read8(data + kCount) % std::size(kFires)];
        fire.age = age_of(data);
        fire.x = s16(body + kWorldX + 2u);
        fire.y = s16(body + kWorldY + 2u);
        fire.priority = msa::read8(actor + kPriority) & 3;
        fire.depth = behind(first_or_second(actor));
        g_blasts.push_back(fire);
    }
    g_blasts.erase(std::remove_if(g_blasts.begin(), g_blasts.end(), [](const Blast& blast) { return blast.age + 1 >= static_cast<int>(g_sheet.sets.at(blast.set).size()); }), g_blasts.end());
}

void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    // A new part, by the level manager: the load is asked for as the picture starts to go dark, and the old part's shots go on for those 16 steps.
    const std::uint32_t manager = msa::read32(kManagerState);
    if (manager != g_manager && manager == kPartComesIn) clear();
    g_manager = manager;
    const std::uint32_t now = msa::read16(kSteps);
    const bool new_step = now != g_last_built;
    // Steps that go back, or on by many, are a state or a rewind.
    const bool jumped = g_last_built != 0xFFFFFFFFu && static_cast<std::uint16_t>(now - g_last_built) > 8u;
    if (!works() || jumped) clear();
    g_last_built = now;
    if (!works()) return;
    if (jumped) put_back();
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t actor = msa::actor_at(number), state = msa::read32(actor + kState);
        if (state >= kLaserFirst && state < kLaserEnd && is_fat(actor)) add_laser(actor, new_step);
    }
    add_sparks(new_step);
    add_trails(new_step);
    add_flames(new_step);
    add_blasts(new_step);
}

void buffer_to_oam(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(g_built, g_built + g_built_count, g_shown);
    g_shown_count = g_built_count;
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index >= g_shown_count) return g_next_painter ? g_next_painter(index - g_shown_count, y, span) : 0;
    const Shown& shown = g_shown[index];
    int dx = 0, dy = 0;
    msa::between_shift(&dx, &dy);
    const std::int64_t part = msa::between_part();
    dx += static_cast<int>(shown.next_x * part / 65536);
    dy += static_cast<int>(shown.next_y * part / 65536);
    const int line = y - shown.top - dy;
    if (line < 0 || line >= shown.cel->height) return 1;
    span->pixels = shown.cel->pixels[shown.mirrored ? 1 : 0].data() + static_cast<std::size_t>(line) * shown.cel->width;
    span->x = shown.left + dx;
    span->width = shown.cel->width;
    span->key = shown.key;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

void level_loads(std::uint32_t) {
    clear();
    g_built_count = g_shown_count = 0;
}

// What goes in place of what the game draws of a shot --------------------------------------------------------------------------------------------------------

bool cel_of(const char* set, int index, bool flipped, msa::Picture* picture) {
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(index));
    if (cel != nullptr) {
        *picture = msa::sheet_picture(*cel, flipped);
        picture->in_order = true;  // Behind the smoke at the gun, which is made after it.
    }
    return true;  // With nothing in the set for it, nothing shows.
}

bool lizard_art(std::uint32_t data, bool left, msa::Picture* picture) {
    const int count = static_cast<int>(msa::read8(data + kCount));
    switch (msa::read8(data + kPhase)) {
        case kInTheAir: return count == 0 || cel_of("lizball", count % kBallTurns, left, picture);
        case kWalks: return cel_of("lizwalk", kWalk[std::max(count - 1, 0) % 16], left, picture);
        case kLooksAround: return cel_of("lizlook", std::max(count - 1, 0) / kLookSteps % kLooks, left, picture);
        case kLies: return count > static_cast<int>(std::size(kLie)) || cel_of("lizlie", kLie[std::max(count - 1, 0)], left, picture);
        default: return true;
    }
}

bool bullet_art(std::uint32_t actor, std::uint32_t data, std::uint32_t how, bool left, msa::Picture* picture) {
    const int age = age_of(data);
    const std::uint32_t weapon = msa::read8(data + kWeapon);
    if (weapon == kBigMachineGun) {
        if (age < 1) return true;
        const int lie = static_cast<int>((actor >> 4) + msa::read16(data + kMadeAt) * 5u + static_cast<std::uint32_t>(3 * age)) % kOvalLies;  // Any to start with, and it turns.
        return cel_of("oval", std::min(kBallSizes - 1, age - 1) * kOvalLies + lie, left, picture);
    }
    if (age < kBallShows) return true;
    if (weapon == kMachineGun) return cel_of("hmgball", std::min(kBallSizes - 1, age - kBallShows), left, picture);
    return cel_of((how & kGoesUp) != 0u ? "pstlup" : (how & kGoesDown) != 0u ? "pstldn" : "pstl", 0, left, picture);
}

// The smoke at the gun goes with the game's, which drifts as the soldier went, from where it was made.
bool smoke_art(std::uint32_t data, msa::Picture* picture) {
    const int shown = age_of(data) - 1;
    const std::uint32_t how = msa::read8(data + kHow);
    if (shown < 0 || shown >= kSmokePictures) return true;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, (how & kGoesUp) != 0u ? "launchup" : (how & kGoesDown) != 0u ? "launchdn" : "launch", static_cast<std::size_t>(shown));
    if (cel == nullptr) return true;
    const bool left = (how & kToTheLeft) != 0u;
    const int low = (how & kLow) != 0u ? 8 : 0, ahead = s16(data + kFromX) + low, over = s16(data + kFromY) + low;
    *picture = msa::sheet_picture(*cel, left);
    picture->in_order = true;
    picture->left += left ? ahead : -ahead;
    picture->top += over;
    return true;
}

bool art(std::uint32_t actor, bool, msa::Picture* picture) {
    if (!works() || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState), marked = mark_of(actor), data = msa::read32(actor + kData);
    // The rocket launcher's puff, a child of what it has just fired.
    if (state >= kLauncherPuffFirst && state < kLauncherPuffEnd) return is_fat(msa::read32(actor + kParent));
    if (marked == kSmokeMark) return state == kSmoke && smoke_art(data, picture);
    if (marked != kFatMark) return false;
    const std::uint32_t how = msa::read8(data + kHow);
    const bool left = (how & kToTheLeft) != 0u, upright = (how & (kGoesUp | kGoesDown)) != 0u;
    const int age = age_of(data);
    if (state == kBulletFlies) return bullet_art(actor, data, how, left, picture);
    if (state >= kShotgunLeaves && state < kShotgunEnd) return true;
    if (state == (kRocketFlies | 1u)) {
        if (age < 2 || (msa::read8(data + kPhase) == kHeld && msa::read8(data + kCount) != 0u)) return true;
        const int lie = lie_of(rocket_angle(data));
        if (msa::read8(data + kWeapon) != kBigRocket) return cel_of("rocket", lie * 2 + (age & 1), false, picture);
        cel_of("bigrckt", lie, false, picture);
        return true;
    }
    if (state >= kRocketFlies && state < kRocketEnd) return true;
    if (state == kChaserFlies || state == kChaserEnds) return age < 2 || cel_of("chaser", lie_of(chaser_angle(actor)) * 2 + ((age & 1) == 0 ? 1 : 0), false, picture);
    if (state >= kChaserBlown && state < kChaserEnd) return true;
    if (state == (kLizardFalls | 1u) || state == (kLizardDrops | 1u)) return lizard_art(data, left, picture);
    if (state >= kLizardBlows && state < kLizardEnd) return true;
    if (state == (kDropFlies | 1u)) return msa::read8(data + kShows) > 3u || cel_of("drop", static_cast<int>(msa::read8(data + kShows)), left, picture);
    if (state >= kDropEnds && state < kDropEnds + 0x40u) return true;
    if (state >= kShellBlastFirst && state < kShellBlastEnd) return true;
    if (state == (kSuperFlies | 1u)) {
        // On its first step only the smoke shows. The long flame is on every other one.
        const int shown = age - 1;
        if (shown < 1) return true;
        const bool long_one = (shown & 1) != 0 && (shown > 1 || upright);
        return cel_of((how & kGoesUp) != 0u ? "shellup" : (how & kGoesDown) != 0u ? "shelldn" : "shell", long_one ? 0 : 1, left, picture);
    }
    if (state == kGrenadeFlies) {
        if (msa::read8(data + kWeapon) == kBigStone) return cel_of("bigstone", (kStoneFrom + (age - 1) / 2) % kStonePictures, left, picture);
        const int turned = s16(data + kGrenadeTurn);
        return cel_of("bomb", (((left ? -turned : turned) - kBombFrom) >> 9) & (kBombPictures - 1), left, picture);
    }
    if (state > kGrenadeBlows && state < kGrenadeEnd) return true;
    if (state == kFireBombFlies) return cel_of("lamp", (age - 1) & 15, left, picture);
    if (state > kFireBombFlies && state < kFlameEnd) return true;
    if (state >= kLaserFirst && state < kLaserEnd) {
        // All of it is drawn here but the splash on what it hits, which is weapon_fx.cpp's. Down there is a ring.
        static std::vector<std::uint32_t> splashes;
        for (std::uint32_t n = kSplashFrame; splashes.size() < kSplashFrames; ++n) splashes.push_back(msa::read32(kShotFrames + n * 4u));
        return static_cast<std::int8_t>(msa::read8(data + kLaserWay)) < 0 || std::find(splashes.begin(), splashes.end(), g_cpu.R[0]) == splashes.end();
    }
    return state >= kSuperEnds && state < kSuperEnds + 0x30u;
}

// What they throw blows up -----------------------------------------------------------------------------------------------------------------------------------

void bomb_blows(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor)) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::sheet_effect(g_sheet, "bmbblast", s16(body + kWorldX + 2u), s16(body + kWorldY + 2u), msa::read8(actor + kPriority) & 3, kBlastDepth, 1, false, (msa::read8(msa::read32(actor + kData) + kHow) & kToTheLeft) != 0u);
}

// A flame of the lamp is made, a child of it, and then it is where it burns, which is where the arcade's goes, with a start of its own by how far it is.
void flame_made(std::uint32_t) {
    const std::uint32_t flame = g_cpu.R[0], lamp = msa::read32(flame + kParent);
    if (msa::actor_number(flame) < 0 || !is_fat(lamp) || msa::read8(msa::read32(lamp + kData) + kWeapon) != kLamp) return;
    const std::uint32_t data = msa::read32(flame + kData);
    write16(data + kMark, kFatMark);
    write8(data + kWeapon, kLamp);
    write8(data + kPhase, kNew);
    write8(data + kCount, std::min<std::uint32_t>(msa::read8(data + kFlameWay), 4u));
    write16(data + kMadeAt, msa::read16(kSteps));
}

void flame_shown(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_fat(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    if (msa::read8(data + kPhase) != kNew) return;
    write8(data + kPhase, kLies);
    write16(data + kMadeAt, msa::read16(kSteps));
    if (g_log) std::fprintf(stderr, "[msa] fat_weapons: step %u, flame %u at %d,%d\n", msa::read16(kSteps), msa::read8(data + kCount), s16(body + kWorldX + 2u), s16(body + kWorldY + 2u));
    msa::sheet_effect(g_sheet, kFires[msa::read8(data + kCount)], s16(body + kWorldX + 2u), s16(body + kWorldY + 2u), msa::read8(actor + kPriority) & 3, behind(first_or_second(actor)), 1);
}

// The dust as they land --------------------------------------------------------------------------------------------------------------------------------------

void lands(int who, std::uint32_t actor) {
    if (actor == 0u || !msa::drawn_fat(actor)) {
        g_in_the_air[who] = 0;
        return;
    }
    if ((msa::read8(actor + kFlip) & kOnTheGround) == 0u) {
        ++g_in_the_air[who];
        return;
    }
    if (g_in_the_air[who] >= kInTheAirFor) effect("land", actor, kDustDepth);
    g_in_the_air[who] = 0;
}

void step(std::uint32_t) {
    const std::uint32_t now = msa::read32(kSteps);
    if (now == g_last_step) return;
    g_last_step = now;
    lands(0, kPlayer);
    lands(1, msa::second_soldier());
}

void install() {
    g_log = std::getenv("MSA_FAT_WEAPONS_LOG") != nullptr;
    g_loaded = msa::load_sheet("fat_fx.bin", 0x0000u,
                               {"land",     "pstl",     "pstlup",   "pstldn",   "hmgball",  "oval",     "fsht",     "fshtup",   "fshtdn",  "bsht",    "bshtup",  "bshtdn", "launch",  "launchup", "launchdn", "rocket",
                                "bigrckt",  "puff",     "rcktboom", "chaser",   "chsrboom", "lizball",  "lizwalk",  "lizlook",  "lizlie",  "lizblast", "drop",   "shlblast", "shell", "shellup",  "shelldn",  "lasb",
                                "lasw",     "lasbu",    "laswu",    "lasbd",    "laswd",    "lasring",  "lasfar",   "blsb",     "blsw",    "blsbu",   "blswu",   "blsbd",  "blswd",   "blsring",  "blsfar",   "spark",
                                "tongue",   "cloud",    "tongueup", "cloudup",  "bigcloud", "bigcldup", "tonguedn", "clouddn",  "bigclddn", "ball",   "ballup",  "balldn", "bball",   "bballup",  "bballdn",
                                "bomb",     "bmbblast", "lamp",     "fire0",    "fire1",    "fire2",    "fire3",    "fire4",    "bigstone", "bigdust"},
                               &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::before(kUpdateButtons, step);
    msa::before(kShotMade, shot_made);
    msa::before(kSmokeMade, smoke_made);
    msa::before(kLaserMade, laser_made);
    msa::before(kLaserAsked, laser_asked);
    msa::before(kBombMade, bomb_made);
    msa::before(kGrenadeLeaves, bomb_leaves);
    msa::before(kFireBombLeaves, bomb_leaves);
    msa::before(kGrenadeBlows, bomb_blows);
    msa::before(kFlameMade, flame_made);
    msa::before(kFlameShown, flame_shown);
    msa::before(kPistolLeaves, bullet_leaves);
    msa::before(kMachineGunLeaves, bullet_leaves);
    msa::before(kShotgunLeaves, shotgun_leaves);
    msa::before(kShotgunWhite, shotgun_white);
    msa::before(kRocketLeaves, rocket_leaves);
    msa::before(kChaserLeaves, just_leaves<kChaserStarts>);
    msa::before(kLizardLeaves, just_leaves<kLizardStarts>);
    msa::before(kDropLeaves, just_leaves<kDropStarts>);
    msa::before(kSuperLeaves, just_leaves<kSuperStarts>);
    msa::before(kChaserBlown, chaser_blown);
    msa::before(kDropBlast, shell_blows<5>);
    msa::before(kSuperBlast, shell_blows<4>);
    msa::replace("fat_rocket_flies", kRocketFlies, rocket_flies);
    msa::replace("fat_lizard_falls", kLizardFalls, lizard_goes);
    msa::replace("fat_lizard_drops", kLizardDrops, lizard_goes);
    msa::replace("fat_drop_flies", kDropFlies, drop_flies);
    msa::replace("fat_super_flies", kSuperFlies, super_flies);
    msa::actor_art(art);
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    msa::before(kSendPalettes, palettes_sent);
    msa::before(kLevelLoads, level_loads);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

bool msa::fat_shot(std::uint32_t actor) { return is_fat(actor); }

bool msa::fat_stone_touches(std::uint32_t actor) {
    if (!is_fat(actor)) return false;
    const std::uint32_t body = read32(actor + kBody);
    sheet_effect(g_sheet, "bigdust", s16(body + kWorldX + 2u), s16(body + kWorldY + 2u), read8(actor + kPriority) & 3, kInFront, 1);
    return true;
}

int msa::fat_lit(std::uint32_t soldier, const char** set) {
    const std::uint32_t weapon = read8(read32(soldier + kData) + kInHand);
    if (!works() || (weapon != kLaser && weapon != kBigLaser)) return -1;
    for (int number = 0; number < actors_made(); ++number) {
        const std::uint32_t beam = actor_at(number), state = read32(beam + kState);
        if (state < kLaserFirst || state >= kLaserEnd || !is_fat(beam) || first_or_second(beam) != soldier) continue;
        // The soldier is drawn before the beam gets to this step.
        const std::uint32_t data = read32(beam + kData), at = read8(data + kPhase) == kNew ? 0u : lit_next(beam, data);
        const int way = static_cast<std::int8_t>(read8(data + kLaserWay));
        *set = way > 0 ? "litup" : way < 0 ? "litdown" : s16(data + kLaserHeight) < kLowIsUnder ? "lowlit" : "lit";
        return at >= kLitSteps ? -1 : static_cast<int>(at < kLitRound ? at % 6u : at - 6u);
    }
    return -1;
}

MSA_FEATURE(fat_weapons, "fat_weapons", nullptr, install, nullptr);
