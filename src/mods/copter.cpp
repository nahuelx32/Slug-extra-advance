// The SVH-03, the Slug Copter of Metal Slug 3, in the last mission: feature copter, not in settings.ini, so on, and there with the modes' rule for vehicles, "Tanks by mission".
//
// The GBA has nothing of it. As the submarine, mariner.cpp's, it is the game's own plane, type 6, with a mark in its data: who rides it, its life, its gun's aim, the second player's and
// going from one part to the next are the game's. On the bridge there is one next to the level's own plane, also for one player alone, in place of the second plane that
// two_players.cpp made: the player's word of 2026-12-24. Whoever goes on in one has it in the air battle, and the other one the plane.
//
// How it goes, its tilts, its gun's bullets and its bomb are measured in the player's two clips of Metal Slug 3 of that day, where a step is two pictures. All of its pictures are
// tools/slug_copter.py's, but for the gun's, which is the Slug Flyer's, from slugs.cpp. Getting in it, a hit, what it does with no life left and its end are from a third clip of that
// day: the light as one gets in, its colors, the seat that throws them out, and the explosions.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "enemy_sheets.h"
#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kFirst = 0x020048A0u, kState = 8u, kParent = 0x14u, kFacing = 0x27u, kDepth = 0x34u, kOrder = 0x32u, kPriority = 0x2Fu, kFramesTable = 0x3Cu, kBody = 0xA4u, kBox = 0xACu, kData = 0xCCu;
constexpr std::uint32_t kLocalX = 0u, kLocalY = 4u, kSpeedX = 8u, kSpeedY = 0xCu, kPlaceX = 0x14u, kPlaceY = 0x18u, kLastX = 0x1Cu, kLastY = 0x20u;  // A body's.
constexpr std::uint32_t kStep = 0x03002B00u, kManagerState = 0x02000108u, kFree = 0x080040A9u, kPartStarts = 0x08009281u, kPartPlays = 0x08009319u, kScript = 0x030019B8u;
constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelRegions = 0xCu, kLayers = 0x03002BB0u, kLayerRegions = 0x10u, kRomBase = 0x08000000u;
constexpr std::uint32_t kRides = 0x03004730u, kSecondRides = 0x0203E040u;            // The record of what each one rides: the low half of its actor, or 0.
constexpr std::uint32_t kFirstCarries = 0x03004490u, kSecondCarries = 0x0203E0D0u;  // What each one brings to the next part, by its kind.
constexpr std::uint32_t kRight = 1u, kLeft = 2u, kUp = 4u, kDown = 8u, kOnGround = 0x80u;

// The plane's code, as in mariner.cpp.
constexpr std::uint32_t kPlane = 6u, kKindOfAPlane = 2u, kPlaneFrames = 0x08531DE8u, kPlaneFirst = 0x0801EF94u, kPlaneEnds = 0x0801FA48u, kGoesOff = 0x0801F718u, kLeftAlone = 0x0801F6A4u, kUpdateButtons = 0x0800315Cu;
// What throws out who rides it, with no life for 96 steps, counted down in its data, and as it blows up, by that or by going off against something: rows of fragments, by where each
// call returns to, and a blast.
constexpr std::uint32_t kThrowsOut = 0x0801F674u, kNoLife = 0x0801F8E4u, kNoLifeLeft = 0x20u, kSafeFor = 6u, kSafeSteps = 0x1Eu, kHitTaken = 0x0801FBA2u, kHitBy = 0xB4u, kSpeedKept = 0xC0u;
constexpr std::uint32_t kEndFragments[] = {0x0801F9E0u, 0x0801F9F0u, 0x0801F9FEu, 0x0801FA0Cu, 0x0801F804u, 0x0801F814u, 0x0801F822u}, kEndBlasts[] = {0x0801FA16u, 0x0801F82Cu}, kGoldenBlast = 0x0802C791u;
// A soldier thrown out of a vehicle, its state's start and where it has its speed sideways.
constexpr std::uint32_t kThrown = 0x08015280u, kThrownAlong = 0x080152C8u;
constexpr std::uint32_t kMakesHit = 0x0805D948u, kDead = 0xBCu, kDeadOrSafe = 0xC0u, kLife = 0xA8u, kType = 4u;
constexpr std::uint32_t kSteers = 0x0801FEB0u, kMoves = 0x0801FE54u, kAfterHoverMoves = 0x0801F4D8u, kRiddenStep = 0x0801FAC8u, kIsFor = 0x0801C628u;
constexpr std::uint32_t kGunPlaceByTilt = 0x08020110u, kGunPlaceByNumber = 0x08020148u, kGunX = 0x14u, kGunY = 0x15u, kJetX = 0x10u, kJetY = 0x11u;
constexpr int kPlaneGunX = 11, kPlaneGunY = 18;  // What the plane's gun turns on as it is left behind, from the plane's place.
constexpr std::uint32_t kGunStep = 0x0801B854u, kGunInterval = 5u, kGunShots = 7u, kGunKind = 4u, kPlaneGun = 1u, kGunFrames = 0x08588368u, kLostGunFrame = 4u;
constexpr std::uint32_t kBulletStep = 0x08018664u, kBulletOf = 0xEu, kOfThePlane = 0x15u;
constexpr std::uint32_t kMissileMade = 0x0802007Cu, kMissile = 0x080206D5u, kMissileSpeeds = 0x080207B0u, kMissileEnds = 0x080208C0u, kScaleAcross = 0x22u, kScaleUp = 0x24u, kSways = 0x18u;
constexpr std::uint32_t kFragments = 0x0802CA20u, kFragmentsUp = 0x08020846u, kFragmentsAhead = 0x08020856u, kCanGetOn = 0x0801278Cu, kRunningActor = 0x02000630u, kAttacks = 0x0805E018u;

// Its mark in the plane's data, and in its bomb's and its bullets', at places free there.
constexpr std::uint32_t kMark = 0x38u, kIsOne = 0xA5DB0000u, kBombMark = 0x70u, kIsABomb = 0xA5DCu, kBombAge = 0x30u, kBulletAge = 0x60u, kBulletMark = 0x64u, kIsAShot = 0xA5DE0000u;
constexpr std::uint32_t kKept = 0x0200FBC8u;  // Whether what each player rides is one, a byte each, for the next part. After fat.cpp's.
constexpr std::uint32_t kSeat = 0x0200FBCAu;  // And the step each one is on in the seat that throws them out of one, a byte each, 0 for none.

constexpr std::uint32_t kBridge = 51u;
constexpr int kStandsX = 92, kStandsY = 99, kComesAgain = 60;

// Pixels a step, and as much less at an angle.
constexpr double kFast = 4.95, kGains = 0.6, kAslant = 0.7071, kBobs = 2.3, kBobSteps = 65.0, kTurn = 6.283185307179586;
// The gun's ball from its place, which is the middle of its skids.
constexpr int kBallX = 0, kBallY = 14;
// A press gives five bullets, one every two steps, the first one to be seen 46 from the ball, and 16 a step. Each one is a size larger, up to the sixth, and an eighth and a half of half a turn on.
constexpr std::uint32_t kStepsABullet = 2u, kBulletsAPress = 5u;
constexpr double kBulletSpeed = 16.0, kBulletComes = 46.0;
constexpr int kShotSizes = 6, kShotTurns = 16, kShotTurnsAStep = 3;
// Its bomb: from the ball, its speed ahead, which goes down, and down, by its steps, and its picture on each one. It does not take the copter's own speed.
constexpr double kBombX = 11.7, kBombY = -9.0, kBombAhead = 7.6, kBombDrag = 0.85, kBombFalls = 4.9, kBombGains = 0.28, kBombMost = 12.0;
constexpr double kBombDrops[] = {1.0, 1.5, 2.0, 2.8, 3.6};
constexpr int kBombShows[] = {1, 2, 3, 4, 4, 5, 5, 6, 6, 6, 7, 7, 7, 7, 7, 7, 8};
constexpr std::uint32_t kBehindIt = 0x8800u;  // Its depth, under the copter's 0x8810.

// Its box to be hit, a copy of the plane's, and what its rotor does to who touches it: the knife's blow, with a box of its own.
constexpr std::uint32_t kOurBox = 0x087EC040u, kPlaneBox = 0x08080CD4u, kBoxPlace = 0xCu, kOurRotor = 0x087EC080u, kKnife = 0x0807F1B0u, kRecordSize = 0x18u, kMetal = 2u;
constexpr int kBoxOurs[] = {-20, 8, 46, 28}, kRotorBox[] = {-27, 38, 54, 12};
constexpr std::uint32_t kRotorEvery = 6u;
// Whom it runs over: any soldier that touches it from its skids up to its rotor, which on the same floor as him is over his head (the player's wish of 2026-12-24).
constexpr int kOver[] = {-27, 0, 54, 50};
constexpr std::uint32_t kSoldier = 6u, kKnifeHurts = 30u, kShieldFirst = 0x080462D4u, kShieldEnd = 0x080466C0u;  // His shield, and his legs while he holds it up, are actors apart.

constexpr int kTilts = 5, kLevel = 2, kRotors = 12, kFreeEvery = 3, kFreePictures = 6;
// Getting in: a picture of the hatch a step, the last one two, with the light and its glow by turns on the first six, and the rotor's sound on the ninth.
constexpr int kHatches = 6, kHatchSteps = 7, kLights = 6, kTakesOff = 9;
// A hit has it lit every other step for these, as many as it is safe for.
constexpr std::uint32_t kHitSteps = 44u;
// With no life left, by the step since: lit once, then hot every third step, and the others redder and redder. The seat throws them out with these steps left.
constexpr int kNoLifeSteps = 96, kLitOnce = 5, kHotFrom = 8, kHotEvery = 3, kReddens = 15, kRedFrom = 21, kReds = 5, kSeatLeaves = 14;
constexpr int kOffLit = 3, kOffHotFrom = 10;  // The same, of one left to go off by itself.
// The seat: how fast it goes up, straight, how much slower each step, and how many steps until they leave it.
constexpr double kSeatUp = 13.9, kSeatSlows = 0.75;
constexpr std::uint32_t kSeatSteps = 25u;
// Held by the top of the view, as in the clip of the Slug Flyer (2026-12-22, 20:33): it stays there, sinks as anything that falls, and they leave it sooner. Its step goes on from
// kSeatHeld then.
constexpr std::uint32_t kSeatHeld = 64u, kSeatHeldSteps = 13u;
constexpr double kSeatSinks = 0.32, kSeatPushes = 4.0;
// Its end: the screen white for two steps, the large explosion, and after five steps two rows of small ones, one every two steps, by the middle of each from the gun's ball.
constexpr int kEndWhite = 2, kRowsFrom = 5, kRowsEvery = 2;
constexpr int kRowLong = 11, kRows[2][kRowLong][2] = {{{-23, 71}, {-34, 84}, {-45, 94}, {-56, 99}, {-67, 99}, {-78, 95}, {-89, 90}, {-100, 82}, {}, {}, {}}, {{48, 54}, {61, 60}, {74, 63}, {87, 62}, {100, 57}, {113, 48}, {126, 36}, {139, 20}, {}, {}, {}}};
// The plane's, by its place, from its own clip: they start with the large one, one goes back over it and down again, and the other falls. The last six of that one are past the clip's edge,
// so they go on as the ones before.
constexpr int kPlaneRowsFrom = 0, kPlaneRows[2][kRowLong][2] = {{{0, 15}, {-13, 35}, {-26, 52}, {-40, 68}, {-52, 80}, {-67, 88}, {-81, 91}, {-95, 91}, {-106, 89}, {-117, 81}, {-129, 68}},
                                                                {{0, 14}, {10, 5}, {17, -4}, {24, -16}, {32, -29}, {39, -43}, {46, -58}, {53, -74}, {60, -91}, {67, -109}, {74, -128}}};
constexpr int kLeans = 1, kLeansAll = 9, kTurnsBack = 3;  // Steps going one way until the first tilt and the second one, and how many it takes off each step of going the other way.
constexpr int kWide = 104, kTall = 84, kMiddleX = 52, kMiddleY = 48;  // The canvas of its picture, and the ball on it.
const std::vector<std::string> kSets = {"fly", "free", "hatch", "walter", "tyra", "whatch", "thatch", "bomb", "shot", "lost", "light", "glow", "seat", "blast"};
constexpr std::uint32_t kTyraFrames = 0x08456C64u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false, g_given = false;

// What only its picture goes by.
struct Look {
    std::uint32_t step = 0u;
    int across = 0, along = 0;  // Steps going to a side and up or down, right and down being more.
    std::uint32_t steered = 0u, held = 0u, safe = 0u;
    int hatch = 0, boarded = -1, off = 0;  // Which step of the hatch, or -1 with nobody in it, and the steps since someone got in, or -1, and since it was left to go off.
    bool ridden = false, shown = false;
    int x = 0, y = 0, priority = 0;
    std::uint32_t depth = 0u;
    std::vector<std::uint16_t> pixels;
};
std::map<std::uint32_t, Look> g_looks;
std::uint32_t g_gone_at = 0u;
// Its end, only pictures.
struct End {
    std::uint32_t step = 0u;
    int age = 0, x = 0, y = 0, priority = 0;
    std::uint32_t depth = 0u;
    bool plane = false;  // The game's own.
};
std::vector<End> g_ends;
bool g_stood[2] = {false, false};  // Whether each one has stood on the bridge since the part started.

std::uint8_t* rom(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }
int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
double fixed(std::uint32_t address) { return static_cast<std::int32_t>(msa::read32(address)) / 65536.0; }
void write_fixed(std::uint32_t address, double value) { msa::write32(address, static_cast<std::uint32_t>(static_cast<std::int32_t>(value * 65536.0))); }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}
void write16(std::uint32_t address, std::uint32_t value) {
    write8(address, value);
    write8(address + 1u, value >> 8);
}

void moved(std::uint32_t actor, double x, double y) {
    const std::uint32_t body = msa::read32(actor + kBody);
    for (const std::uint32_t at : {kLocalX, kPlaceX, kLastX}) write_fixed(body + at, fixed(body + at) + x);
    for (const std::uint32_t at : {kLocalY, kPlaceY, kLastY}) write_fixed(body + at, fixed(body + at) + y);
}

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
    constexpr std::uint32_t kReturnsHere = 0xF0000001u;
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

bool level_is(std::uint32_t level) { return msa::read32(msa::read32(kLevels + level * kLevelSize) + kLevelRegions) == msa::read32(kLayers + kLayerRegions); }

bool is_hull(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState) & ~1u;
    return msa::read32(actor + kFramesTable) == kPlaneFrames && state >= kPlaneFirst && state < kPlaneEnds;
}
// Once made they stay what they are, also with the rule turned off.
bool is_one(std::uint32_t hull) { return g_loaded && is_hull(hull) && msa::read32(msa::read32(hull + kData) + kMark) == kIsOne; }
bool is_bomb(std::uint32_t actor) { return g_loaded && msa::actor_number(actor) >= 0 && msa::read16(msa::read32(actor + kData) + kBombMark) == kIsABomb; }

std::uint32_t soldier(int who) { return who == 0 ? kFirst : msa::second_soldier(); }
// Who is in it, or -1.
int rider_of(std::uint32_t hull) {
    for (int who = 0; who < 2; ++who) {
        if (soldier(who) != 0u && msa::read16(who == 0 ? kRides : kSecondRides) == (hull & 0xFFFFu)) return who;
    }
    return -1;
}

// ---- How it goes.

bool steers(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], held = cpu->R[1];
    if (!is_one(actor)) return false;
    const std::uint32_t body = msa::read32(actor + kBody);
    double across = (held & kRight) != 0u ? kFast : (held & kLeft) != 0u ? -kFast : 0.0, along = (held & kUp) != 0u ? kFast : (held & kDown) != 0u ? -kFast : 0.0;
    if (across != 0.0 && along != 0.0) across *= kAslant, along *= kAslant;
    const double vx = fixed(body + kSpeedX), vy = fixed(body + kSpeedY);
    write_fixed(body + kSpeedX, vx + (across - vx) * kGains);
    write_fixed(body + kSpeedY, vy + (along - vy) * kGains);
    Look& look = g_looks[actor];
    look.steered = msa::read32(kStep);
    look.held = held;
    msa::guest_return(cpu);
    return true;
}

// Still, it goes up and down a little, in as many steps as in the clip.
void moves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if ((g_cpu.R[14] & ~1u) != kAfterHoverMoves || !is_one(actor)) return;
    write_fixed(msa::read32(actor + kBody) + kSpeedY, kBobs * kTurn / kBobSteps * std::cos(msa::read32(kStep) * kTurn / kBobSteps));
}

bool gun_place(std::uint32_t pc, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], data = msa::read32(actor + kData);
    if (!is_one(actor)) return false;
    for (const std::uint32_t at : {kGunX, kJetX}) write8(data + at, static_cast<std::uint32_t>(kBallX));
    for (const std::uint32_t at : {kGunY, kJetY}) write8(data + at, static_cast<std::uint32_t>(kBallY));
    cpu->R[0] = cpu->R[1] + ((pc & ~1u) == kGunPlaceByNumber ? 2u : 0u);
    msa::guest_return(cpu);
    return true;
}

// Which way it aims, all around, is written by mariner.cpp for both.
void gun_steps(std::uint32_t) {
    const std::uint32_t gun = g_cpu.R[0], data = msa::read32(gun + kData);
    if (msa::read8(data + kGunKind) != kPlaneGun || !is_one(msa::read32(gun + kParent))) return;
    write8(data + kGunInterval, kStepsABullet);
    write8(data + kGunShots, kBulletsAPress);
}

// Whose bullet it is, as it does not say: of the two there may be, the nearer one's.
std::uint32_t hull_near(double x, double y) {
    std::uint32_t nearest = 0u;
    double least = 0.0;
    for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
        const std::uint32_t hull = msa::actor_at(i);
        if (!is_hull(hull)) continue;
        const std::uint32_t body = msa::read32(hull + kBody);
        const double away = std::hypot(fixed(body + kPlaceX) - x, fixed(body + kPlaceY) + kBallY - y);
        if (nearest == 0u || away < least) nearest = hull, least = away;
    }
    return nearest;
}

void bullet_flies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0], data = msa::read32(actor + kData);
    if (!g_loaded || msa::read8(data + kBulletOf) != kOfThePlane) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    if ((msa::read32(data + kBulletMark) & 0xFFFF0000u) != kIsAShot) {
        const double x = fixed(body + kLocalX), y = fixed(body + kLocalY);
        const std::uint32_t hull = msa::read32(data + kBulletMark) != 0u ? 0u : hull_near(x, y);
        if (hull == 0u || !is_one(hull)) return msa::write32(data + kBulletMark, 1u);
        msa::write32(data + kBulletMark, kIsAShot | (msa::sheet_chance(actor) & (kShotTurns - 1)));
        msa::write32(data + kBulletAge, 0u);
        const double vx = fixed(body + kSpeedX), vy = fixed(body + kSpeedY), fast = std::hypot(vx, vy);
        if (g_log) std::fprintf(stderr, "[copter] step %u: a bullet at %.1f,%.1f of the ball, %.1f,%.1f a step\n", msa::read16(kStep), x - fixed(msa::read32(hull + kBody) + kPlaceX) - kBallX, y - fixed(msa::read32(hull + kBody) + kPlaceY) - kBallY, vx, vy);
        if (fast > 0.0) {
            write_fixed(body + kSpeedX, vx / fast * kBulletSpeed);
            write_fixed(body + kSpeedY, vy / fast * kBulletSpeed);
        }
        return;
    }
    msa::write32(data + kBulletAge, msa::read32(data + kBulletAge) + 1u);
}

// ---- Its bomb, which is the plane's missile until it lands.

void missile_made(std::uint32_t) {
    const std::uint32_t hull = g_cpu.R[5], made = g_cpu.R[0];
    if (!is_one(hull) || msa::actor_number(made) < 0) return;
    msa::write32(msa::read32(made + kData) + kBombMark, kIsABomb);
    if (g_log) std::fprintf(stderr, "[copter] step %u: a bomb\n", msa::read16(kStep));
}

void bomb_goes(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[6];
    if (!is_bomb(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    const int age = static_cast<int>(msa::read32(data + kBombAge));
    msa::write32(data + kBombAge, static_cast<std::uint32_t>(age + 1));
    if (age == 0) {
        moved(actor, kBallX + kBombX, kBallY + kBombY);
        write16(actor + kOrder, kBehindIt);
        write16(actor + kDepth, kBehindIt);
    }
    write_fixed(body + kSpeedX, kBombAhead * std::pow(kBombDrag, age));
    const int slow = static_cast<int>(std::size(kBombDrops));
    write_fixed(body + kSpeedY, -(age < slow ? kBombDrops[age] : std::min(kBombMost, kBombFalls + kBombGains * (age - slow))));
    msa::write32(data + kSways, 0u);
    msa::write32(data + kSways + 4u, 0u);
    g_cpu.R[3] = 0u;  // What the game adds to its speed.
}

// Its explosion is the large normal one, whatever it lands on, as in the clip.
void bomb_ends(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_bomb(actor)) return;
    write16(actor + kScaleAcross, 0x200u);
    write16(actor + kScaleUp, 0x200u);
}

// The game's plane leaves its pilot in the seat and ends as this one, the player's word of 2026-12-24 and their clip's, with the smoke and the canopy that slugs.cpp gives it then: by the
// same rule as those. Not the submarine, which is a plane as well.
bool ends_so(std::uint32_t hull) { return is_one(hull) || (g_loaded && msa::actor_number(hull) >= 0 && is_hull(hull) && !msa::is_mariner(hull) && msa::arcade_enemies()); }

// Neither its bomb nor its end has the plane's rows of fragments.
bool fragments(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t from = cpu->R[14] & ~1u;
    const bool bombs = (from == kFragmentsUp || from == kFragmentsAhead) && is_bomb(cpu->R[0]);
    if (!bombs && !(std::find(std::begin(kEndFragments), std::end(kEndFragments), from) != std::end(kEndFragments) && ends_so(cpu->R[0]))) return false;
    msa::guest_return(cpu);
    return true;
}

// ---- Being one.

// Its gun does not go with it, and tumbles. The plane's does it too, by the same clip, from behind it: the game only takes it away.
void left_alone(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0], body = msa::read32(actor + kBody);
    if (!ends_so(actor)) return;
    const bool one = is_one(actor);
    msa::sheet_effect(g_sheet, "lost", s16(body + kPlaceX + 2u) + (one ? kBallX : kPlaneGunX), s16(body + kPlaceY + 2u) + (one ? kBallY : kPlaneGunY), msa::read8(actor + kPriority) & 3,
                      one ? msa::read16(actor + kDepth) + 1u : msa::read16(actor + kDepth) - 1u, 1, true);
}

// The enemies' soldiers, by their types, not what they ride, a shield, prisoners or friends.
bool is_soldier(std::uint32_t actor) {
    const std::uint32_t type = msa::read16(actor + kType), box = msa::read32(actor + kBox);
    if (!((type >= 0x08u && type <= 0x5Bu) || (type >= 0x71u && type <= 0x75u) || type == 0xC6u || type == 0xC7u || type == 0xD2u)) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    return box >= kRomBase && state != kFree && (state < kShieldFirst || state >= kShieldEnd) && (msa::read8(actor + kDead) & kDeadOrSafe) == 0u && msa::read16(box) == kSoldier;
}

// Whoever it goes over, cut to pieces by its rotor, as if with the knife: at once, or one more blow every few steps for whoever takes more than one.
void runs_over(std::uint32_t hull) {
    const std::uint32_t body = msa::read32(hull + kBody);
    const int x = s16(body + kPlaceX + 2u) + kOver[0], y = s16(body + kPlaceY + 2u) + kOver[1];
    for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
        const std::uint32_t actor = msa::actor_at(i);
        if (actor == 0u || !is_soldier(actor)) continue;
        const std::uint32_t its = msa::read32(actor + kBody), box = msa::read32(actor + kBox) + kBoxPlace;
        const int width = s16(box + 4u), height = s16(box + 6u), ahead = (msa::read8(actor + kFacing) & 1u) != 0u ? -s16(box) - width : s16(box);
        const int left = s16(its + kPlaceX + 2u) + ahead, low = s16(its + kPlaceY + 2u) + s16(box + 2u);
        if (left >= x + kOver[2] || left + width <= x || low >= y + kOver[3] || low + height <= y) continue;
        if (s16(actor + kLife) > static_cast<int>(kKnifeHurts) && msa::read32(kStep) % kRotorEvery != 0u) continue;
        guest_call(kMakesHit, hull, actor, kOurRotor);
        if (g_log) std::fprintf(stderr, "[copter] step %u: goes over %08X, type %02X\n", msa::read16(kStep), actor, msa::read16(actor + kType));
    }
}

void rotor(std::uint32_t actor) {
    if (msa::read32(kManagerState) != kPartPlays || msa::read32(kScript) != 0u) return;
    runs_over(actor);
    if (msa::read32(kStep) % kRotorEvery != 0u) return;
    const std::uint32_t on = guest_call(kAttacks, actor, kOurRotor) & 0xFFFFu;
    if (g_log && on != 0u) std::fprintf(stderr, "[copter] step %u: its rotor hits, made of %u\n", msa::read16(kStep), on);
    if (on != 0u && on <= kMetal) msa::play_sound("knife on metal", true);
}

// Each step of one that is ridden: the game gives it the plane's box as someone gets in.
void ridden(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_one(actor)) return;
    if (msa::read32(actor + kBox) == kPlaneBox) msa::write32(actor + kBox, kOurBox);
    if ((msa::read32(actor + kState) & ~1u) < kLeftAlone) rotor(actor);
}

// A hit: safe, and lit, for as long as in the arcade.
void hit_taken(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[6];
    if (msa::actor_number(actor) < 0 || !is_one(actor) || msa::read8(actor + kHitBy) == 0u) return;
    const std::uint32_t data = msa::read32(actor + kData);
    if (msa::read16(data + kSafeFor) == kSafeSteps) write16(data + kSafeFor, kHitSteps);
}

// With no life left it falls, straight down, as in the clip and as the GBA's plane but for the speed it had, and the seat throws out whoever is in it a little before the end.
void no_life(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (msa::actor_number(actor) < 0 || !ends_so(actor)) return;
    if (is_one(actor)) msa::write32(actor + kSpeedKept, 0u);
    if (rider_of(actor) < 0) return;
    if (msa::read8(msa::read32(actor + kData) + kNoLifeLeft) <= static_cast<std::uint32_t>(kSeatLeaves)) {
        guest_call(kThrowsOut, actor, 0u);
        return;
    }
    if (is_one(actor)) rotor(actor);
}

int who_is(std::uint32_t actor) { return actor == kFirst ? 0 : actor != 0u && actor == msa::second_soldier() ? 1 : -1; }

void throws_out(std::uint32_t) {
    const std::uint32_t hull = g_cpu.R[0];
    const int who = msa::actor_number(hull) >= 0 && ends_so(hull) ? rider_of(hull) : -1;
    if (who < 0) return;
    write8(kSeat + static_cast<std::uint32_t>(who), 1u);
    if (g_log) std::fprintf(stderr, "[copter] step %u: the seat takes player %d out\n", msa::read16(kStep), who + 1);
}

void in_the_seat(std::uint32_t) {
    const int who = who_is(g_cpu.R[0]);
    if (!g_loaded || who < 0) return;
    const std::uint32_t at = kSeat + static_cast<std::uint32_t>(who), steps = msa::read8(at);
    if (steps == 0u) return;
    write8(at, (steps > kSeatSteps && steps < kSeatHeld) || steps >= kSeatHeld + kSeatHeldSteps ? 0u : steps + 1u);
}
void seat_goes_straight(std::uint32_t) {
    const int who = who_is(g_cpu.R[5]);
    const std::uint32_t body = msa::read32(g_cpu.R[5] + kBody);
    std::uint32_t steps = g_loaded && who >= 0 ? msa::read8(kSeat + static_cast<std::uint32_t>(who)) : 0u;
    if (steps < 2u) return;
    const double last = kSeatUp - kSeatSlows * (static_cast<int>(steps) - 3), rose = fixed(body + kPlaceY) - fixed(body + kLastY);
    if (g_log) std::fprintf(stderr, "[copter] step %u: seat %u of player %d at %.1f,%.1f, rose %.2f\n", msa::read16(kStep), steps, who + 1, fixed(body + kPlaceX), fixed(body + kPlaceY), rose);
    if (steps > 2u && steps < kSeatHeld && last > kSeatPushes && rose < last / 4.0) {
        steps = kSeatHeld;
        write8(kSeat + static_cast<std::uint32_t>(who), steps);
    }
    write_fixed(body + kSpeedX, 0.0);
    write_fixed(body + kSpeedY, steps >= kSeatHeld ? -kSeatSinks * (steps - kSeatHeld) : kSeatUp - kSeatSlows * (steps - 2u));
}

int rows_of(const End& end) { return end.plane ? kRowLong : 8; }
void rows_go_on(const End& end) {
    const int since = end.age - (end.plane ? kPlaneRowsFrom : kRowsFrom), n = since / kRowsEvery;
    if (since < 0 || since % kRowsEvery != 0 || n >= rows_of(end)) return;
    for (const auto& row : end.plane ? kPlaneRows : kRows) msa::sheet_effect(g_sheet, "blast", end.x + row[n][0], end.y + row[n][1], end.priority, end.depth, 1, true);
}

// The game has just made the explosion of its end, in r0, for the hull in r4: the fire bomb's large one, golden.
void blows_up(std::uint32_t) {
    const std::uint32_t hull = g_cpu.R[4], blast = g_cpu.R[0];
    if (msa::actor_number(hull) < 0 || !ends_so(hull)) return;
    const bool plane = !is_one(hull);
    if (msa::actor_number(blast) >= 0) msa::write32(blast + kState, kGoldenBlast);
    const std::uint32_t body = msa::read32(hull + kBody);
    g_ends.push_back({msa::read32(kStep), 0, s16(body + kPlaceX + 2u) + (plane ? 0 : kBallX), s16(body + kPlaceY + 2u) + (plane ? 0 : kBallY), msa::read8(hull + kPriority) & 3, 0xE0ECu, plane});
    if (plane) rows_go_on(g_ends.back());
    msa::flash_white();
}

void ends_go_on() {
    for (End& end : g_ends) {
        const std::uint32_t now = msa::read32(kStep);
        end.age = now - end.step > 60u ? 1000 : static_cast<int>(now - end.step);  // A state or a rewind takes them away.
        if (end.age < kEndWhite) msa::flash_white();
        if (end.age > 0) rows_go_on(end);
    }
    g_ends.erase(std::remove_if(g_ends.begin(), g_ends.end(), [](const End& end) { return end.age > kRowsFrom + kRowsEvery * rows_of(end); }), g_ends.end());
}

// A vehicle from the last part, for the first one or the second one.
void is_for(std::uint32_t) {
    const std::uint32_t who = g_cpu.R[1];
    if (!g_loaded || who > 1u || msa::read8(who == 0u ? kFirstCarries : kSecondCarries) != kKindOfAPlane || msa::is_mariner(g_cpu.R[0])) return;
    if (g_given || msa::read8(kKept + who) != 0u) msa::write32(msa::read32(g_cpu.R[0] + kData) + kMark, kIsOne);
}

// It stands where one comes in, who falls the last rows to the bridge, and falling on it is how one gets in: not until they have stood there.
bool can_get_on(std::uint32_t, ArmCpuState* cpu) {
    if (!is_one(msa::read32(kRunningActor)) || !level_is(kBridge) || g_stood[msa::second_is_the_player() ? 1 : 0]) return false;
    cpu->R[0] = 0xFFFFFFFFu;
    msa::guest_return(cpu);
    return true;
}

void step(std::uint32_t) {
    if (g_loaded) ends_go_on();
    if (!g_loaded || msa::read32(kManagerState) != kPartPlays) {
        if (g_loaded && msa::read32(kManagerState) == kFree) g_looks.clear(), g_gone_at = 0u;
        if (msa::read32(kManagerState) != kPartStarts) return;
    }
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t at = kSeat + static_cast<std::uint32_t>(who);
        if (msa::read8(at) != 0u && (soldier(who) == 0u || (msa::read32(soldier(who) + kState) & ~1u) != kThrown)) write8(at, 0u);
    }
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t low = msa::read16(who == 0 ? kRides : kSecondRides);
        const std::uint32_t hull = 0x02000000u | low;
        // As a part starts the second one's record still has the last part's, free by now, which says nothing.
        if (soldier(who) == 0u || msa::actor_number(hull) < 0 || !is_hull(hull)) continue;
        const std::uint32_t kept = is_one(hull) ? 1u : 0u;
        if (msa::read8(kKept + static_cast<std::uint32_t>(who)) != kept) write8(kKept + static_cast<std::uint32_t>(who), kept);
    }
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t actor = soldier(who);
        g_stood[who] = msa::read32(kManagerState) == kPartPlays && (g_stood[who] || (actor != 0u && (msa::read8(actor + kFacing) & kOnGround) != 0u));
    }
    if (!msa::copter_waits() || !level_is(kBridge)) return;
    for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
        if (is_one(msa::actor_at(i))) {
            g_gone_at = msa::read32(kStep);
            return;
        }
    }
    // As the level's script with its plane, it comes again if it is lost.
    if (g_gone_at != 0u && msa::read32(kStep) - g_gone_at < static_cast<std::uint32_t>(kComesAgain)) return;
    const std::uint32_t made = msa::spawn_enemy(kPlane, kStandsX, kStandsY);
    if (made == 0u) return;
    msa::write32(msa::read32(made + kData) + kMark, kIsOne);
    g_gone_at = msa::read32(kStep);
    if (g_log) std::fprintf(stderr, "[copter] step %u: one on the bridge, actor %08X\n", msa::read16(kStep), made);
}

// ---- Its pictures.

// Its colors as it is hit and as it is lost, measured in the clip for each of its own, in 5 bits; the rest, as those of who flies it, go by the ones nearest to them.
constexpr int kOwn = 11, kLit = 0, kHot = 1, kRed = 2, kDyes = kRed + kReds;
constexpr int kColors[kOwn][3] = {{2, 1, 0}, {9, 7, 2}, {16, 4, 0}, {20, 4, 0}, {13, 11, 6}, {13, 15, 13}, {18, 16, 11}, {19, 21, 19}, {23, 21, 16}, {24, 26, 22}, {31, 31, 28}};
constexpr int kDyed[kDyes][kOwn][3] = {
    {{0, 0, 0}, {14, 14, 9}, {22, 10, 0}, {27, 14, 2}, {21, 21, 17}, {21, 23, 21}, {28, 28, 24}, {24, 26, 24}, {31, 31, 31}, {29, 30, 28}, {31, 31, 31}},
    {{9, 2, 0}, {18, 8, 2}, {30, 8, 0}, {30, 14, 4}, {26, 14, 5}, {23, 7, 1}, {29, 22, 16}, {25, 16, 7}, {31, 31, 25}, {31, 27, 18}, {31, 31, 31}},
    {{5, 2, 0}, {9, 6, 2}, {19, 3, 0}, {20, 4, 0}, {13, 9, 4}, {14, 13, 9}, {17, 12, 8}, {19, 21, 15}, {25, 22, 17}, {27, 27, 22}, {31, 30, 25}},
    {{6, 2, 0}, {9, 4, 1}, {19, 2, 0}, {21, 3, 0}, {13, 8, 4}, {14, 11, 8}, {18, 12, 6}, {19, 19, 12}, {25, 22, 15}, {28, 26, 19}, {31, 30, 24}},
    {{8, 2, 0}, {10, 3, 1}, {20, 1, 0}, {22, 3, 0}, {15, 6, 2}, {17, 9, 4}, {19, 11, 5}, {20, 18, 10}, {27, 23, 15}, {29, 24, 16}, {31, 30, 23}},
    {{9, 1, 0}, {10, 1, 0}, {22, 0, 0}, {24, 2, 0}, {16, 5, 0}, {16, 7, 3}, {21, 11, 4}, {21, 14, 5}, {28, 23, 14}, {31, 23, 14}, {31, 30, 23}},
    {{11, 1, 0}, {10, 0, 0}, {22, 0, 0}, {25, 2, 0}, {17, 5, 0}, {16, 5, 0}, {22, 10, 1}, {21, 12, 3}, {30, 23, 14}, {31, 22, 12}, {31, 30, 22}},
};

// A pixel in one of those, or as it is with -1.
std::uint16_t dyed(std::uint16_t pixel, int dye) {
    static std::vector<std::uint16_t> known[kDyes];
    if (dye < 0) return pixel;
    std::vector<std::uint16_t>& table = known[dye];
    if (table.empty()) table.assign(0x8000u, 0u);
    std::uint16_t& found = table[pixel & 0x7FFFu];
    if (found != 0u) return found;
    const int its[3] = {pixel & 31, pixel >> 5 & 31, pixel >> 10 & 31};
    double weights = 0.0, sums[3] = {};
    for (int own = 0; own < kOwn; ++own) {
        double away = 0.0;
        for (int c = 0; c < 3; ++c) away += (its[c] - kColors[own][c]) * (its[c] - kColors[own][c]);
        const double weight = away == 0.0 ? 1e9 : 1.0 / (away * away);
        weights += weight;
        for (int c = 0; c < 3; ++c) sums[c] += weight * (kDyed[dye][own][c] - kColors[own][c]);
    }
    std::uint32_t code = 0x8000u;
    for (int c = 0; c < 3; ++c) code |= static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::lround(its[c] + sums[c] / weights)), 0, 31)) << c * 5;
    return found = static_cast<std::uint16_t>(code);
}

// Which one it has on this step: by the game's palette for a hit, and by its own steps with no life left or left to go off.
int dye_of(std::uint32_t actor, const Look& look) {
    const std::uint32_t state = msa::read32(actor + kState) & ~1u;
    if (state == kNoLife) {
        const int age = kNoLifeSteps - msa::read8(msa::read32(actor + kData) + kNoLifeLeft);
        if (age == kLitOnce) return kLit;
        if (age >= kHotFrom && (age - kHotFrom) % kHotEvery == 0) return kHot;
        return age < kRedFrom ? -1 : kRed + std::min((age - kRedFrom) / kReddens, kReds - 1);
    }
    if (state == kGoesOff) return look.off == kOffLit ? kLit : look.off >= kOffHotFrom && (look.off - kOffHotFrom) % kHotEvery == 0 ? kHot : -1;
    // The plane blinks too as someone gets in, and this one does not.
    return look.boarded < 0 && msa::palette_id(msa::read32(g_cpu.R[13] + 4u) & 0xFFu) == 0x130u ? kLit : -1;
}

bool shows(msa::Sheet& sheet, const char* set, int index, msa::Picture* picture) {
    const msa::SheetCel* const cel = msa::sheet_cel(sheet, set, static_cast<std::size_t>(index));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, false);
    return true;
}

// Going one way it leans that way at once, and more after eight steps, and as many back to level when it is let go.
void leans(int& steps, int way) {
    if (way == 0) steps -= steps > 0 ? 1 : steps < 0 ? -1 : 0;
    else if (steps * way < 0) steps = std::abs(steps) <= kTurnsBack ? 0 : steps + way * kTurnsBack;
    else steps = std::clamp(steps + way, -kLeansAll, kLeansAll);
}
int tilt_of(int steps) { return kLevel + (std::abs(steps) >= kLeansAll ? 2 : std::abs(steps) >= kLeans ? 1 : 0) * (steps < 0 ? -1 : 1); }

void goes_on(Look& look, std::uint32_t actor, int rider, bool off) {
    const std::uint32_t now = msa::read32(kStep), safe = msa::read16(msa::read32(actor + kData) + kSafeFor);
    if (look.step == now) return;
    const bool fresh = look.step == 0u || now - look.step > 2u;
    look.step = now;
    if (fresh) {
        look.across = look.along = 0;
        look.hatch = rider >= 0 || off ? kHatchSteps : -1;
        look.boarded = -1;
        look.off = 0;
    }
    if (rider >= 0 && !look.ridden && !fresh) look.hatch = -1, look.boarded = 0;
    else if (look.boarded >= 0) look.boarded = rider < 0 || safe > look.safe || (safe == 0u && look.boarded > kTakesOff) ? -1 : look.boarded + 1;
    look.safe = safe;
    if (look.boarded == kTakesOff) msa::play_sound("copter takes off", true);
    look.off = off ? look.off + 1 : 0;
    look.ridden = rider >= 0;
    look.hatch = off ? kHatchSteps : std::clamp(look.hatch + (rider >= 0 ? 1 : -1), -1, kHatchSteps);
    const std::uint32_t held = rider >= 0 && now - look.steered <= 1u ? look.held : off ? kRight : 0u;
    leans(look.across, (held & kRight) != 0u ? 1 : (held & kLeft) != 0u ? -1 : 0);
    leans(look.along, (held & kUp) != 0u ? -1 : (held & kDown) != 0u ? 1 : 0);
}

// What there is of it on the canvas, with whoever flies it, if anyone.
void composed(Look& look, int dye, const char* set, int index, const char* over, int other, const char* light = nullptr, int which = 0) {
    look.pixels.assign(static_cast<std::size_t>(kWide) * kTall, 0u);
    const auto lay = [&](const char* name, int number, int in) {
        msa::Picture picture;
        if (name == nullptr || !shows(g_sheet, name, number, &picture)) return;
        for (int row = 0; row < picture.height; ++row) {
            const int y = kMiddleY + picture.top + row;
            if (y < 0 || y >= kTall) continue;
            for (int column = 0; column < picture.width; ++column) {
                const int x = kMiddleX + picture.left + column;
                const std::uint16_t pixel = picture.pixels[static_cast<std::size_t>(row) * static_cast<std::size_t>(picture.width) + static_cast<std::size_t>(column)];
                if (pixel != 0u && x >= 0 && x < kWide) look.pixels[static_cast<std::size_t>(y) * kWide + static_cast<std::size_t>(x)] = dyed(pixel, in);
            }
        }
    };
    lay(set, index, dye);
    lay(over, other, dye);
    lay(light, which, -1);
}

bool hull_art(std::uint32_t actor, msa::Picture* picture) {
    Look& look = g_looks[actor];
    const std::uint32_t now = msa::read32(kStep);
    const int rider = rider_of(actor);
    const bool off = (msa::read32(actor + kState) & ~1u) == kGoesOff, tyra = rider >= 0 && msa::read32(soldier(rider) + kFramesTable) == kTyraFrames;
    goes_on(look, actor, rider, off);
    const int dye = dye_of(actor, look);
    if (look.hatch >= kHatchSteps) {
        const int tilt = tilt_of(look.along) * kTilts + tilt_of(look.across);
        // Their hair and their hands move with the rotor, half as fast.
        composed(look, dye, "fly", tilt * kRotors + static_cast<int>(now % kRotors), rider < 0 ? nullptr : tyra ? "tyra" : "walter", tilt * 2 + static_cast<int>(now / 2u % 2u));
    } else if (look.hatch >= 0 || (msa::read32(actor + kState) & ~1u) == kNoLife) {
        // Its rotor goes on as it falls open.
        const int hatch = std::clamp(look.hatch, 0, kHatches - 1), lit = look.boarded >= 0 && look.boarded < kLights ? look.boarded : -1;
        composed(look, dye, "hatch", hatch * kHatches + static_cast<int>((lit >= 0 ? static_cast<std::uint32_t>(lit) : now) % kHatches), rider < 0 ? nullptr : tyra ? "thatch" : "whatch", hatch,
                 lit < 0 ? nullptr : lit % 2 == 0 ? "light" : "glow", lit / 2);
    } else {
        composed(look, dye, "free", static_cast<int>(now / kFreeEvery % kFreePictures), nullptr, 0);
    }
    *picture = {kBallX - kMiddleX, -kBallY - kMiddleY, kWide, kTall, look.pixels.data()};
    picture->in_order = true;
    look.shown = true;
    look.x = static_cast<std::int16_t>(g_cpu.R[1]) + picture->left;
    look.y = static_cast<std::int16_t>(g_cpu.R[2]) + picture->top;
    look.priority = msa::read8(actor + kPriority) & 3;
    look.depth = msa::read16(actor + kDepth);
    return true;
}

bool art(std::uint32_t actor, bool, msa::Picture* picture) {
    if (msa::copter_seats(actor)) {
        if (!shows(g_sheet, "seat", msa::read32(actor + kFramesTable) == kTyraFrames ? 1 : 0, picture)) return false;
        picture->in_order = true;
        return true;
    }
    if (!g_loaded || msa::actor_number(actor) < 0) return false;
    if (msa::copter_shot(actor)) {
        const std::uint32_t data = msa::read32(actor + kData);
        const int age = static_cast<int>(msa::read32(data + kBulletAge)), starts = static_cast<int>(msa::read32(data + kBulletMark) & (kShotTurns - 1));
        if (!shows(g_sheet, "shot", std::min(age, kShotSizes - 1) * kShotTurns + (starts + age * kShotTurnsAStep) % kShotTurns, picture)) return false;
        picture->in_order = true;
        return true;
    }
    if (msa::read32(actor + kFramesTable) != kPlaneFrames) return false;
    if (is_one(actor)) return hull_art(actor, picture);
    if (is_bomb(actor) && msa::read32(actor + kState) == kMissile) {
        const int age = static_cast<int>(msa::read32(msa::read32(actor + kData) + kBombAge)) - 1;
        if (age < 0) return true;
        if (!shows(g_sheet, "bomb", kBombShows[std::min<std::size_t>(static_cast<std::size_t>(age), std::size(kBombShows) - 1u)], picture)) return false;
        picture->in_order = true;
        return true;
    }
    const std::uint32_t parent = msa::read32(actor + kParent);
    return msa::actor_number(parent) >= 0 && is_one(parent);  // The plane's jets, and who sits in it.
}

void changed(bool on) { g_on = on; }

// There is no machine yet when features install, so the ROM's copy in memory is written on a frame.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static bool s_written = false;
    if (s_written || !g_loaded) return;
    s_written = true;
    std::copy(rom(kPlaneBox), rom(kPlaneBox) + 0x20u, rom(kOurBox));
    std::copy(rom(kKnife), rom(kKnife) + kRecordSize, rom(kOurRotor));
    for (std::uint32_t i = 0u; i < 4u; ++i) {
        for (std::uint32_t byte = 0u; byte < 2u; ++byte) {
            rom(kOurBox + kBoxPlace)[i * 2u + byte] = static_cast<std::uint8_t>(kBoxOurs[i] >> byte * 8u);
            rom(kOurRotor)[i * 2u + byte] = static_cast<std::uint8_t>(kRotorBox[i] >> byte * 8u);
        }
    }
}

void install() {
    g_log = std::getenv("MSA_COPTER_LOG") != nullptr;
    g_given = std::getenv("MSA_COPTER") != nullptr;  // For tests: whatever plane comes from the last part is one.
    g_loaded = msa::load_sheet("copter.bin", 0x12Au, kSets, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kUpdateButtons, step);
    msa::before(kIsFor, is_for);
    msa::before(kMoves, moves);
    msa::before(kLeftAlone, left_alone);
    msa::before(kRiddenStep, ridden);
    msa::before(kNoLife, no_life);
    msa::before(kHitTaken, hit_taken);
    msa::before(kThrowsOut, throws_out);
    msa::before(kThrown, in_the_seat);
    msa::before(kThrownAlong, seat_goes_straight);
    for (const std::uint32_t pc : kEndBlasts) msa::before(pc, blows_up);
    msa::before(kGunStep, gun_steps);
    msa::before(kBulletStep, bullet_flies);
    msa::before(kMissileMade, missile_made);
    msa::before(kMissileSpeeds, bomb_goes);
    msa::before(kMissileEnds, bomb_ends);
    msa::replace("copter_fragments", kFragments, fragments);
    msa::replace("copter_can_get_on", kCanGetOn, can_get_on);
    msa::replace("copter_steers", kSteers, steers);
    msa::replace("copter_gun_place", kGunPlaceByTilt, gun_place);
    msa::replace("copter_gun_number", kGunPlaceByNumber, gun_place);
}

}  // namespace

bool msa::is_copter(std::uint32_t actor) {
    if (!g_loaded || msa::actor_number(actor) < 0 || msa::read32(actor + kFramesTable) != kPlaneFrames) return false;
    if (is_one(actor) || is_bomb(actor)) return true;
    const std::uint32_t parent = msa::read32(actor + kParent);
    return msa::actor_number(parent) >= 0 && is_one(parent);
}
bool msa::copter_bomb(std::uint32_t actor) { return is_bomb(actor); }
bool msa::copter_shot(std::uint32_t actor) {
    const std::uint32_t data = msa::read32(actor + kData);
    return g_loaded && msa::read8(data + kBulletOf) == kOfThePlane && (msa::read32(data + kBulletMark) & 0xFFFF0000u) == kIsAShot;
}
bool msa::of_copter(std::uint32_t record) { return record == kOurRotor; }
bool msa::copter_seats(std::uint32_t actor) {
    const int who = g_loaded ? who_is(actor) : -1;
    return who >= 0 && msa::read8(kSeat + static_cast<std::uint32_t>(who)) != 0u && (msa::read32(actor + kState) & ~1u) == kThrown;
}
bool msa::seat_throws_out(std::uint32_t hull) { return g_loaded && msa::actor_number(hull) >= 0 && ends_so(hull); }
void msa::make_copter(std::uint32_t plane) {
    if (g_on && g_loaded && plane != 0u) msa::write32(msa::read32(plane + kData) + kMark, kIsOne);
}
bool msa::copter_waits() { return g_on && g_loaded && msa::feature_on("arcade_tanks"); }
void msa::copter_is_for(int who, bool copter) {
    if (g_loaded) write8(kKept + static_cast<std::uint32_t>(who), copter && msa::copter_waits() ? 1u : 0u);
}
bool msa::copter_with(int who) { return g_loaded && msa::read8(kKept + static_cast<std::uint32_t>(who)) != 0u; }
bool msa::copter_picture(std::uint32_t actor, Picture* picture) {
    const auto look = g_looks.find(actor);
    if (!is_one(actor) || look == g_looks.end() || look->second.pixels.empty()) return false;
    *picture = {kBallX - kMiddleX, -kBallY - kMiddleY, kWide, kTall, look->second.pixels.data()};
    return true;
}
int msa::copter_pictures(DeathPicture* pictures, int most) {
    int count = 0;
    for (auto& [hull, look] : g_looks) {
        if (look.shown && look.step == msa::read32(kStep) && count < most) pictures[count++] = {look.pixels.data(), look.x, look.y, kWide, kMiddleY + kBallY, false, look.priority, look.depth};
        look.shown = false;
    }
    return count;
}

MSA_LIVE_FEATURE(copter, "copter", nullptr, install, frame, changed);
