// The SVX-17M, the Slug Mariner, in the two waters that water.cpp leads to: feature mariner, not in settings.ini, so on. The GBA has a picture of it and nothing else (type 7).
//
// It is the game's own plane, type 6, as in the arcade both go alike: it hovers, only opens on a floor, with down held and jump, and with the grenade's other button goes
// off ahead by itself, by the same sums as in the player's clip of Metal Slug 3, and blows up. So who rides it, its life, its gun's aim, the second player's, and going from one
// part to the next are the game's. In those two parts, and in the shores before them, any plane is one of these: how fast it goes, its bullets, which sink, its torpedo, and all of its
// pictures, tools/mariner.py's, are from here, measured in the player's clips of 2026-12-23, where a step is two pictures.
//
// The shores were made to go into the water and for nothing else, so there it is a scene: one for each player waits by the edge, afloat, they walk to it, get in, and it goes under.
// Fire or jump leaves it out.
#include <algorithm>
#include <array>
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

constexpr std::uint32_t kFirst = 0x020048A0u, kType = 4u, kState = 8u, kParent = 0x14u, kFacing = 0x27u, kDepth = 0x34u, kPriority = 0x2Fu, kFramesTable = 0x3Cu, kRecord = 0x78u, kBody = 0xA4u, kBox = 0xACu,
                        kFlags = 0xBCu, kData = 0xCCu;
constexpr std::uint32_t kLocalX = 0u, kLocalY = 4u, kSpeedX = 8u, kSpeedY = 0xCu, kPlaceX = 0x14u, kPlaceY = 0x18u, kLastX = 0x1Cu, kLastY = 0x20u;  // A body's.
constexpr std::uint32_t kStep = 0x03002B00u, kManagerState = 0x02000108u, kFree = 0x080040A9u, kPartStarts = 0x08009281u, kPartPlays = 0x08009319u, kScript = 0x030019B8u, kCameraZone = 0x03002274u;
constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelRegions = 0xCu, kLayers = 0x03002BB0u, kLayerRegions = 0x10u, kRomBase = 0x08000000u, kPalettes = 0x083CD108u;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu, kReadButtons = 0x08013390u, kButtons = 0x030019B0u, kSecondButtons = 0x0203E00Cu, kNewKeys = 0x03004448u;
constexpr std::uint32_t kRides = 0x03004730u, kSecondRides = 0x0203E040u;  // The record of what each one rides: the low half of its actor, or 0.
constexpr std::uint32_t kRight = 1u, kLeft = 2u, kUp = 4u, kDown = 8u, kJump = 0x20u, kIsDead = 0x80u, kOnGround = 0x80u, kLooksLeft = 1u;

// The plane's code: its states, and what they call.
constexpr std::uint32_t kPlane = 6u, kPlaneFrames = 0x08531DE8u, kCarriedStarts = 0x0801EF94u, kFalls = 0x0801F0CCu, kWaits = 0x0801F13Cu, kGotIn = 0x0801F1C8u, kFlies = 0x0801F374u, kHovers = 0x0801F470u,
                        kLands = 0x0801F534u, kGoesOff = 0x0801F718u, kLeftAlone = 0x0801F6A4u, kBlowsUp = 0x0801F7E4u, kPlaneEnds = 0x0801FA48u;
constexpr std::uint32_t kSteers = 0x0801FEB0u, kAnimates = 0x0801FDACu, kMoves = 0x0801FE54u, kAfterHoverMoves = 0x0801F4D8u, kGetsIn = 0x0801FD68u, kRiddenStep = 0x0801FAC8u, kEmptyStep = 0x0801FBF0u, kAfterBlowsUp = 0x0801F7CEu;
constexpr std::uint32_t kGunPlaceByTilt = 0x08020110u, kGunPlaceByNumber = 0x08020148u, kGunX = 0x14u, kGunY = 0x15u, kJetX = 0x10u, kJetY = 0x11u;
constexpr std::uint32_t kGunState = 0x0801B855u, kGunFrames = 0x08588368u, kGunKind = 4u, kPlaneGun = 1u, kMissile = 0x080206D5u, kMissileSpeeds = 0x080207B0u, kNearestTarget = 0x03004B58u;
constexpr std::uint32_t kFragments = 0x0802CA20u, kFragmentsUp = 0x08020846u, kFragmentsAhead = 0x08020856u, kMissileEnds = 0x080208C0u, kScaleAcross = 0x22u, kScaleUp = 0x24u;  // What the missile makes as it ends, and where its two calls return to.
constexpr std::uint32_t kCanGetOn = 0x0801278Cu, kLevelLoads = 0x08009090u, kFirstCarries = 0x03004490u, kSecondCarries = 0x0203E0D0u, kGoesToLevel = 0x08009734u, kAskedMission = 0x0300228Au, kMissions = 0x083CD2D0u;  // The mission asked for, and next to it the part.
constexpr std::uint32_t kVehiclesKept = 0x080091D8u, kComesInPlace = 0x08013D34u, kComesInRiding = 0x08013BF4u, kGives = 0x0800969Cu, kKindOfAPlane = 2u;  // The last function, (who, kind), fills in what is carried of a kind, but not its first byte, the kind.
constexpr std::uint32_t kBulletStep = 0x08018664u, kBulletOf = 0xEu, kOfThePlane = 0x15u;

// Mission 3 part 6 and Mission 4 part 5, and the shores that lead to each: the edge, and the surface.
constexpr std::uint32_t kWaters[] = {16u, 25u};
struct Shore {
    std::uint32_t level, to;
    int edge, surface, waits;  // The first one's place. The second one's is as far again as a submarine is long.
};
constexpr Shore kShores[] = {{17u, 16u, 136, 24, 178}, {24u, 25u, 144, 16, 196}};
constexpr int kApart = 60, kAfloat = -4;  // How deep its place is under the surface.
// The map of those parts was made for someone 48 wide and 40 tall, whose place is their middle: its floors are 24 over the ones drawn. So the pictures go that much under its place.
constexpr int kMiddleOver = 20;

// Pixels a step.
constexpr double kAcross = 4.6, kUpwards = 3.3, kDownwards = 2.7, kGains = 1.0 / 3.0;
constexpr double kBobs = 5.0, kBobSteps = 120.0, kTurn = 6.283185307179586;
constexpr double kBulletSpeed = 9.7, kBulletDrag = 0.042, kBulletSinks = 0.42, kBulletLeaves = 12.0, kBulletFrom = 24.0;
constexpr double kTorpedoLeaves = 4.2, kTorpedoDrag = 0.9, kTorpedoSlow = 1.2, kTorpedoFastest = 14.0, kTorpedoSinks = 1.1, kTorpedoTilt = 0.29;
constexpr int kTorpedoX = 4, kTorpedoY = 2, kTorpedoLevel = 9, kTorpedoLights = 17, kPuffEvery = 2, kPuffBehind = 18;
constexpr std::uint32_t kAge = 0x30u, kLit = 0x34u, kSinks = 0x38u, kSways = 0x18u;  // In its data, free there. The last is what the rocket launcher's rocket and the plane's missile go up and down by, 8 bytes.

// Its box to be hit, a copy of the plane's with another place and size.
constexpr std::uint32_t kOurBox = 0x087EC000u, kPlaneBox = 0x08080CD4u, kBoxPlace = 0xCu;
constexpr int kBoxOurs[] = {-22, -14, 44, 34};
constexpr int kUnderSurface = 104, kOutAtTheTop = 136, kWellZone = 600;
constexpr int kGunBehind = -11, kGunOver = -7;

constexpr int kTilts = 29, kLevelTilt = 14, kNoseUp = 27, kNoseDown = 1, kTorpedoTilts = 9, kStepsAHatch = 2, kHatchShut = 5;
constexpr int kChurnEvery = 12, kSmallEvery = 46, kStillWaves = 4, kWaves = 10, kStepsAWave = 5;
const std::vector<std::string> kSets = {"hull", "walter", "tyra", "hatch", "lost", "torpedo", "puff", "launch", "churn", "small", "waves"};
constexpr std::uint32_t kArrowFrames = 0x08786EA4u, kTyraFrames = 0x08456C64u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_dives = false, g_log = false, g_given = false;

// What only its picture goes by.
struct Look {
    std::uint32_t step = 0u, drawn = 0xFFFFFFFFu;
    double tilt = kLevelTilt;
    int hatch = 0, moved = 0, small = 0, under = -1;
    bool ridden = false;
    std::vector<std::uint16_t> pixels;
};
std::map<std::uint32_t, Look> g_looks;

// The scene at a shore.
struct Actor {
    int leap = -1, from_x = 0, from_y = 0, in = 0;
    double depth = 0.0;
};
struct Scene {
    std::uint32_t regions = 0u, last = 0u;
    int steps = 0;
    bool left = false;
    Actor who[2];
};
Scene g_scene;
constexpr int kLeapSteps = 20, kLeapHigh = 30, kHatchY = 13, kHatchX = -4, kEdgeRoom = 14, kShuts = 22, kGoesUnder = 46, kPatience = 700;
constexpr std::uint32_t kSceneMark = 0x38u, kIsWaiting = 0xA5D80000u;

std::uint8_t* rom(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }
int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
double fixed(std::uint32_t address) { return static_cast<std::int32_t>(msa::read32(address)) / 65536.0; }
void write_fixed(std::uint32_t address, double value) { msa::write32(address, static_cast<std::uint32_t>(static_cast<std::int32_t>(value * 65536.0))); }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void put(std::uint32_t actor, double x, double y) {
    const std::uint32_t body = msa::read32(actor + kBody);
    for (const std::uint32_t at : {kLocalX, kPlaceX, kLastX}) write_fixed(body + at, x);
    for (const std::uint32_t at : {kLocalY, kPlaceY, kLastY}) write_fixed(body + at, y);
}

void guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u) {
    constexpr std::uint32_t kReturnsHere = 0xF0000001u;
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

bool level_is(std::uint32_t level) { return msa::read32(msa::read32(kLevels + level * kLevelSize) + kLevelRegions) == msa::read32(kLayers + kLayerRegions); }

const Shore* shore_here() {
    if (!g_on || !g_loaded || !msa::feature_on("water_paths") || msa::read32(kManagerState) == kFree) return nullptr;
    for (const Shore& shore : kShores) {
        if (level_is(shore.level)) return &shore;
    }
    return nullptr;
}

bool in_the_water() {
    return g_on && g_loaded && msa::read32(kManagerState) != kFree && std::any_of(std::begin(kWaters), std::end(kWaters), level_is);
}

bool here() { return in_the_water() || shore_here() != nullptr; }

bool is_hull(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState) & ~1u;
    return msa::read32(actor + kFramesTable) == kPlaneFrames && ((state >= kCarriedStarts && state < kPlaneEnds));
}

std::uint32_t soldier(int who) { return who == 0 ? kFirst : msa::second_soldier(); }
int who_is(std::uint32_t actor) { return actor == kFirst ? 0 : actor != 0u && actor == msa::second_soldier() ? 1 : -1; }
bool plays(int who) {
    const std::uint32_t actor = soldier(who);
    return actor != 0u && msa::read32(actor + kState) != kFree && (msa::read8(actor + kFlags) & kIsDead) == 0u;
}
// Who is in it, or -1.
int rider_of(std::uint32_t hull) {
    for (int who = 0; who < 2; ++who) {
        if (soldier(who) != 0u && msa::read16(who == 0 ? kRides : kSecondRides) == (hull & 0xFFFFu)) return who;
    }
    return -1;
}

// Steering, as the plane's, with its own speeds and more slowly to them.
bool steers(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], held = cpu->R[1];
    if (!here() || !is_hull(actor)) return false;
    const std::uint32_t body = msa::read32(actor + kBody);
    const double across = (held & kRight) != 0u ? kAcross : (held & kLeft) != 0u ? -kAcross : 0.0, along = (held & kUp) != 0u ? kUpwards : (held & kDown) != 0u ? -kDownwards : 0.0;
    const double vx = fixed(body + kSpeedX), vy = fixed(body + kSpeedY);
    // As for who swims, scuba.cpp: not over the surface, which the zone of the camera gives, but out of the well by its top.
    const std::uint32_t zone = msa::read32(kCameraZone);
    const bool well = zone != 0u && s16(zone + 2u) > kWellZone, leaves = well && msa::read32(kScript) != 0u;
    // Over it, as it comes in from the shore, it sinks.
    const double top = zone == 0u || leaves ? 99.0 : std::max(-kDownwards, static_cast<double>(s16(zone + 2u) + (well ? kOutAtTheTop : kUnderSurface)) - fixed(body + kPlaceY));
    write_fixed(body + kSpeedX, vx + ((leaves ? 0.0 : across) - vx) * kGains);
    write_fixed(body + kSpeedY, std::min(top, vy + ((leaves ? kUpwards : along) - vy) * kGains));
    msa::guest_return(cpu);
    return true;
}

// Still, it goes up and down a little, and more slowly than the plane.
void moves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if ((g_cpu.R[14] & ~1u) != kAfterHoverMoves || !here() || !is_hull(actor)) return;
    const std::uint32_t zone = msa::read32(kCameraZone), body = msa::read32(actor + kBody);
    if (zone != 0u && s16(zone + 2u) <= kWellZone && s16(body + kPlaceY + 2u) > s16(zone + 2u) + kUnderSurface + static_cast<int>(kBobs)) return write_fixed(body + kSpeedY, -kDownwards);
    write_fixed(body + kSpeedY, kBobs * kTurn / kBobSteps * std::cos(msa::read32(kStep) * kTurn / kBobSteps));
}

// Where the gun and the jets are, by the tilt: the ball stays in one place.
bool gun_place(std::uint32_t pc, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], data = msa::read32(actor + kData);
    if (!here() || !is_hull(actor)) return false;
    for (const std::uint32_t at : {kGunX, kJetX}) write8(data + at, static_cast<std::uint32_t>(kGunBehind));
    for (const std::uint32_t at : {kGunY, kJetY}) write8(data + at, static_cast<std::uint32_t>(kGunOver));
    cpu->R[0] = cpu->R[1] + ((pc & ~1u) == kGunPlaceByNumber ? 2u : 0u);
    msa::guest_return(cpu);
    return true;
}

// Under water one floats past it, so it takes going down on it, as a jump does.
bool can_get_on(std::uint32_t, ArmCpuState* cpu) {
    if (!in_the_water()) return false;
    const std::uint32_t actor = msa::second_is_the_player() ? msa::second_soldier() : kFirst;
    if (actor != 0u && fixed(msa::read32(actor + kBody) + kSpeedY) < -0.6) return false;
    cpu->R[0] = 0xFFFFFFFFu;
    msa::guest_return(cpu);
    return true;
}

void bullet_flies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!here() || msa::read8(msa::read32(actor + kData) + kBulletOf) != kOfThePlane) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    double vx = fixed(body + kSpeedX), vy = fixed(body + kSpeedY);
    if (const double fast = std::hypot(vx, vy); fast > kBulletLeaves) {
        // From nearer the gun's ball than its mouth, which may be past what the submarine is up against, as the rock of Mission 3.
        for (const std::uint32_t at : {kLocalX, kPlaceX, kLastX}) write_fixed(body + at, fixed(body + at) - vx / fast * kBulletFrom);
        for (const std::uint32_t at : {kLocalY, kPlaceY, kLastY}) write_fixed(body + at, fixed(body + at) - vy / fast * kBulletFrom);
        vx *= kBulletSpeed / fast;
        vy *= kBulletSpeed / fast;
    } else {
        vx -= vx * kBulletDrag;
        vy -= vy * kBulletDrag + kBulletSinks;
    }
    write_fixed(body + kSpeedX, vx);
    write_fixed(body + kSpeedY, vy);
}

// Let go it slows down in front of the glass, goes down a little, and then its engine takes it away, more and more quickly, to the height of who is nearest.
void torpedo_goes(std::uint32_t) {
    if (!here()) return;
    const std::uint32_t actor = g_cpu.R[6], data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    const int age = static_cast<int>(msa::read32(data + kAge));
    msa::write32(data + kAge, static_cast<std::uint32_t>(age + 1));
    const bool left = (msa::read8(actor + kFacing) & kLooksLeft) != 0u;
    const int priority = msa::read8(actor + kPriority) & 3;
    if (age == 0) {
        const double x = fixed(body + kPlaceX), y = fixed(body + kPlaceY);
        msa::sheet_effect(g_sheet, "launch", static_cast<int>(x), static_cast<int>(y), priority, msa::read16(actor + kDepth) + 1u, 1, true, left);
        put(actor, x + (left ? -kTorpedoX : kTorpedoX), y + kTorpedoY);
        write_fixed(data + kLit, kTorpedoLeaves);
    }
    double fast = fixed(data + kLit), vy = age == 0 ? 0.0 : fixed(data + kSinks);
    if (age < kTorpedoLights) {
        fast = std::max(kTorpedoSlow, fast * kTorpedoDrag);
        if (age >= kTorpedoLevel) vy = std::max(-kTorpedoSinks, vy - 0.4);
    } else {
        fast = std::min(kTorpedoFastest, fast + 1.0);
        double wanted = -0.8;
        if (const std::uint32_t target = msa::read32(kNearestTarget); target != 0u) {
            const std::uint32_t there = msa::read32(target + kBody);
            const double dx = fixed(there + kPlaceX) - fixed(body + kPlaceX), dy = fixed(there + kPlaceY) + 12.0 - fixed(body + kPlaceY);
            if ((dx > 0.0) != left && std::fabs(dx) > 1.0) wanted = dy / std::fabs(dx) * fast;
        }
        vy += std::clamp(std::clamp(wanted, -kTorpedoTilt * fast, kTorpedoTilt * fast) - vy, -0.6, 0.6);
        if ((age - kTorpedoLights) % kPuffEvery == 0) {
            msa::sheet_effect(g_sheet, "puff", s16(body + kPlaceX + 2u) + (left ? kPuffBehind : -kPuffBehind), s16(body + kPlaceY + 2u), priority, msa::read16(actor + kDepth), kPuffEvery, false, left);
        }
    }
    write_fixed(data + kLit, fast);
    write_fixed(data + kSinks, vy);
    msa::write32(data + kSways, 0u);
    msa::write32(data + kSways + 4u, 0u);
    write_fixed(body + kSpeedX, left ? -fast : fast);
    write_fixed(body + kSpeedY, vy);
    g_cpu.R[3] = 0u;  // What the game adds to its speed.
}

// It goes off by itself to the end of what the view shows, and not of what the GBA's screen did.
bool blows_up(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if ((cpu->R[14] & ~1u) != kAfterBlowsUp || !here() || (msa::read8(actor + kFlags) & 1u) != 0u) return false;
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    if (s16(msa::read32(actor + kBody) + kPlaceX + 2u) >= right - 12) return false;
    guest_call(kEmptyStep, actor);
    msa::guest_return(cpu);
    return true;
}

// Its gun does not go with it.
void left_alone(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0], body = msa::read32(actor + kBody);
    if (!in_the_water() || !is_hull(actor)) return;
    msa::sheet_effect(g_sheet, "lost", s16(body + kPlaceX + 2u), s16(body + kPlaceY + 2u), msa::read8(actor + kPriority) & 3, msa::read16(actor + kDepth) + 1u, 1, true);
}

// The plane's missile leaves a row of explosions, and the torpedo only its own.
bool fragments(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t from = cpu->R[14] & ~1u;
    if (!here() || (from != kFragmentsUp && from != kFragmentsAhead)) return false;
    msa::guest_return(cpu);
    return true;
}

void level_loads(std::uint32_t) {
    // Whether it goes from a shore to its water, by the scene or by the way out there.
    const Shore* const shore = shore_here();
    const std::uint32_t mission = msa::read8(kAskedMission), parts = mission < 6u ? msa::read32(msa::read32(kMissions + mission * 4u) + 4u) : 0u;
    g_dives = shore != nullptr && parts != 0u && msa::read16(parts + msa::read8(kAskedMission + 1u) * kLevelSize + 2u) == shore->to;
    g_scene = Scene{};
    g_looks.clear();
}

// Its explosion is the large one, as in the clip.
void torpedo_ends(std::uint32_t) {
    if (!here()) return;
    for (const std::uint32_t at : {kScaleAcross, kScaleUp}) {
        write8(g_cpu.R[0] + at, 0u);
        write8(g_cpu.R[0] + at + 1u, 2u);
    }
}

// Out of the water nobody goes on in one. The game has just kept what each one was in for the next part, whose level is not there yet.
void vehicles_kept(std::uint32_t) {
    if (g_dives) {
        // From a shore everyone goes on in one, also who left the scene out.
        g_dives = false;
        const std::uint32_t kept[3] = {msa::read32(kFirstCarries), msa::read32(kFirstCarries + 4u), msa::read32(kFirstCarries + 8u)};
        guest_call(kGives, 0u, kKindOfAPlane);
        write8(kFirstCarries, kKindOfAPlane);
        const bool second = plays(1) && msa::read8(kSecondCarries) == 0u;
        for (std::uint32_t at = 0u; at < 12u && second; at += 4u) msa::write32(kSecondCarries + at, msa::read32(kFirstCarries + at));
        if ((kept[0] & 0xFFu) == 0u && plays(0)) return;
        for (std::uint32_t at = 0u; at < 3u; ++at) msa::write32(kFirstCarries + at * 4u, kept[at]);
        return;
    }
    if (!in_the_water()) return;
    write8(kFirstCarries, 0u);
    write8(kSecondCarries, 0u);
}

// The waters' way in puts the soldier in its place and no more. In a submarine, as the ways in by which one walks do with what was ridden.
bool comes_in(std::uint32_t, ArmCpuState* cpu) {
    if (!in_the_water() || msa::read8(msa::second_is_the_player() ? kSecondCarries : kFirstCarries) == 0u) return false;
    guest_call(kComesInRiding, cpu->R[0]);
    msa::guest_return(cpu);
    return true;
}

// ---- The shore.

std::uint32_t waiting_hull(int who) {
    for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
        const std::uint32_t actor = msa::actor_at(i);
        if (msa::read16(actor + kType) == kPlane && is_hull(actor) && msa::read32(msa::read32(actor + kData) + kSceneMark) == (kIsWaiting | static_cast<std::uint32_t>(who))) return actor;
    }
    return 0u;
}

double afloat(const Shore& shore, int who) {
    return shore.surface - kAfloat + 1.5 * std::sin((msa::read32(kStep) + who * 37u) * kTurn / 70.0) - g_scene.who[who].depth;
}

void place_waiting(const Shore& shore, int who, std::uint32_t hull) {
    put(hull, shore.waits + who * kApart, afloat(shore, who));
    const std::uint32_t body = msa::read32(hull + kBody);
    msa::write32(body + kSpeedX, 0u);
    msa::write32(body + kSpeedY, 0u);
}

bool everyone_under() {
    bool any = false;
    for (int who = 0; who < 2; ++who) {
        if (!plays(who)) continue;
        if (g_scene.who[who].in < kShuts + kGoesUnder) return false;
        any = true;
    }
    return any;
}

void shore_step(const Shore& shore) {
    const std::uint32_t manager = msa::read32(kManagerState), regions = msa::read32(kLayers + kLayerRegions), now = msa::read32(kStep);
    if (manager != kPartStarts && manager != kPartPlays) return;
    if (g_scene.regions != regions) {
        g_scene = Scene{};
        g_scene.regions = regions;
    }
    if (g_scene.last == now) return;
    g_scene.last = now;
    ++g_scene.steps;
    for (int who = 0; who < 2; ++who) {
        if (soldier(who) == 0u) continue;
        std::uint32_t hull = waiting_hull(who);
        if (hull == 0u && !g_scene.left && g_scene.who[who].in == 0) {
            hull = msa::spawn_enemy(kPlane, shore.waits + who * kApart, shore.surface);
            if (hull == 0u) continue;
            msa::write32(msa::read32(hull + kData) + kSceneMark, kIsWaiting | static_cast<std::uint32_t>(who));
            continue;
        }
        if (hull == 0u) continue;
        Actor& one = g_scene.who[who];
        if (rider_of(hull) >= 0) {
            if (++one.in == kShuts) msa::water_splash(hull, shore.surface);
            if (one.in > kShuts) one.depth += std::min(2.6, (one.in - kShuts) * 0.12);
        } else if ((msa::read32(hull + kState) & ~1u) == kFalls) {
            msa::write32(hull + kState, kWaits | 1u);
        }
        place_waiting(shore, who, hull);
        // The leap to its hatch.
        const std::uint32_t actor = soldier(who), body = msa::read32(actor + kBody);
        if (one.in > 0 || manager != kPartPlays || msa::read32(kScript) != 0u || (msa::read8(actor + kFlags) & kIsDead) != 0u) continue;
        const int x = s16(body + kPlaceX + 2u), y = s16(body + kPlaceY + 2u);
        if (one.leap < 0) {
            if (x < shore.edge - kEdgeRoom || (msa::read8(actor + kFacing) & kOnGround) != 0u) continue;
            one.leap = 0;
            one.from_x = x;
            one.from_y = y;
        }
        const double t = std::min(1.0, ++one.leap / static_cast<double>(kLeapSteps)), to_x = shore.waits + who * kApart + kHatchX, to_y = afloat(shore, who) + kHatchY;
        put(actor, one.from_x + (to_x - one.from_x) * t, one.from_y + (to_y - one.from_y) * t + 4.0 * kLeapHigh * t * (1.0 - t));
        msa::write32(body + kSpeedX, 0u);
        write_fixed(body + kSpeedY, t < 0.9 ? 0.5 : -0.5);
    }
    const bool asked = manager == kPartPlays && (msa::read32(kNewKeys) & 0x3u) != 0u && g_scene.steps > 20;
    if (!g_scene.left && (everyone_under() || asked || g_scene.steps > kPatience)) {
        if (g_log) std::fprintf(stderr, "[mariner] step %u: off to level %u after %d\n", msa::read16(kStep), shore.to, g_scene.steps);
        g_scene.left = true;
        guest_call(kGoesToLevel, shore.to, 0u);
    }
}

// Nobody has the controls there: they walk to the edge and jump.
void reads_buttons(std::uint32_t) {
    const int who = who_is(g_cpu.R[0]);
    const Shore* const shore = who < 0 ? nullptr : shore_here();
    if (shore == nullptr || msa::read32(kScript) != 0u) return;
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kBody);
    const bool there = s16(body + kPlaceX + 2u) >= shore->edge - kEdgeRoom;
    const std::uint32_t held = msa::read32(kManagerState) != kPartPlays || rider_of(waiting_hull(who)) >= 0 ? 0u : there ? kJump : kRight;
    msa::write32(who == 0 ? kButtons : kSecondButtons, held << 16 | held);
}

// Ridden at a shore it only goes where the scene says, with all else that being ridden is.
bool ridden_at_a_shore(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t hull = cpu->R[0];
    if (shore_here() == nullptr || !is_hull(hull)) return false;
    guest_call(kAnimates, hull);  // Which is what draws it.
    guest_call(kRiddenStep, hull);
    msa::guest_return(cpu);
    return true;
}

void step(std::uint32_t) {
    if (const Shore* const shore = shore_here()) shore_step(*shore);
    if (g_given && in_the_water() && msa::read32(kManagerState) == kPartPlays && msa::read32(kStep) % 64u == 0u) {
        // MSA_MARINER=1, for tests: one by the first soldier, if there is none.
        for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
            if (is_hull(msa::actor_at(i))) return;
        }
        const std::uint32_t body = msa::read32(kFirst + kBody);
        msa::spawn_enemy(kPlane, s16(body + kPlaceX + 2u), s16(body + kPlaceY + 2u) + 30);
    }
}

void gets_in(std::uint32_t) {
    // The game has just given it the plane's box, at the end of 0x0801FD68: this is before its step ends.
    const std::uint32_t actor = g_cpu.R[0];
    if (here() && is_hull(actor) && msa::read32(actor + kBox) == kPlaneBox) msa::write32(actor + kBox, kOurBox);
}

// ---- Its pictures.

std::uint16_t shade(std::uint16_t pixel, bool orange) {
    const std::uint32_t r = pixel & 31u, g = pixel >> 5 & 31u, b = pixel >> 10 & 31u;
    if (!orange) return static_cast<std::uint16_t>(0x8000u | (((pixel >> 1) & 0x3DEFu) + 0x3DEFu));
    const std::uint32_t light = (r * 5u + g * 9u + b * 2u) / 16u;
    return static_cast<std::uint16_t>(0x8000u | std::min(31u, 16u + light) | std::min(31u, 2u + light * 26u / 31u) << 5 | light * 20u / 31u << 10);
}

template <bool Orange>
void dyed(msa::Sheet& sheet) {
    for (msa::SheetCel& cel : sheet.cels)
        for (auto& pixels : cel.pixels)
            for (std::uint16_t& pixel : pixels)
                if (pixel != 0u) pixel = shade(pixel, Orange);
}

// The sheet as the game's palette for it says: its own, lit, or all orange as it is lost.
msa::Sheet& worn() {
    const std::uint32_t id = msa::palette_id(msa::read32(g_cpu.R[13] + 4u) & 0xFFu);
    if (id == 0x130u) return msa::sheet_worn(g_sheet, id, dyed<false>);
    if (id == 0x39u) return msa::sheet_worn(g_sheet, id, dyed<true>);
    return g_sheet;
}

bool shows(msa::Sheet& sheet, const char* set, int index, bool flipped, msa::Picture* picture) {
    const msa::SheetCel* const cel = msa::sheet_cel(sheet, set, static_cast<std::size_t>(index));
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void goes_on(Look& look, std::uint32_t actor, int rider) {
    const std::uint32_t now = msa::read32(kStep), body = msa::read32(actor + kBody);
    if (look.step == now) return;
    const bool fresh = look.step == 0u || now - look.step > 2u;
    look.step = now;
    if (fresh) {
        look.ridden = rider >= 0;
        look.hatch = rider >= 0 ? kHatchShut * kStepsAHatch : 0;
        look.tilt = kLevelTilt;
    }
    const bool off = (msa::read32(actor + kState) & ~1u) == kGoesOff;
    if (rider >= 0 && !look.ridden) look.hatch = 0;
    look.ridden = rider >= 0;
    if (off) look.hatch = kHatchShut * kStepsAHatch;
    else if (rider >= 0) look.hatch = std::min(look.hatch + 1, kHatchShut * kStepsAHatch);
    else look.hatch = std::max(look.hatch - 1, 0);
    const double vx = fixed(body + kSpeedX), vy = fixed(body + kSpeedY);
    const bool steered = rider >= 0 && shore_here() == nullptr;
    const double wanted = !steered || std::fabs(vy) < 0.8 ? kLevelTilt : vy > 0.0 ? kNoseUp : kNoseDown;
    look.tilt += (wanted - look.tilt) * 0.16;
    if (!steered) return;
    const int x = s16(body + kPlaceX + 2u), y = s16(body + kPlaceY + 2u), priority = msa::read8(actor + kPriority) & 3;
    const std::uint32_t depth = msa::read16(actor + kDepth);
    if (std::fabs(vx) > 1.5 && look.moved++ % kChurnEvery == 0) msa::sheet_effect(g_sheet, "churn", x - 22, y - 6, priority, depth, 2, false);
    if (std::fabs(vx) <= 1.5) look.moved = 0;
    if (++look.small % kSmallEvery == 0) msa::sheet_effect(g_sheet, "small", x - 24, y + 14, priority, depth, 3, false);
}

// At a shore the water hides what is under its surface, with its waves over that.
void cut_by_the_water(const Shore& shore, Look& look, int who, int y, msa::Picture* picture) {
    constexpr int kWide = 84, kTall = 96, kMiddle = 42, kFeet = 70;
    look.pixels.assign(static_cast<std::size_t>(kWide) * kTall, 0u);
    const int line = kFeet - (shore.surface - y);
    const auto draw = [&](int left, int top, int width, int height, const std::uint16_t* pixels, int end) {
        for (int row = 0; row < height; ++row) {
            for (int column = 0; column < width; ++column) {
                const int px = kMiddle + left + column, py = top + row;
                const std::uint16_t pixel = pixels[static_cast<std::size_t>(row) * static_cast<std::size_t>(width) + static_cast<std::size_t>(column)];
                if (pixel != 0u && px >= 0 && px < kWide && py >= 0 && py < std::min(end, kTall)) look.pixels[static_cast<std::size_t>(py) * kWide + static_cast<std::size_t>(px)] = pixel;
            }
        }
    };
    draw(picture->left, kFeet + picture->top, picture->width, picture->height, picture->pixels, line);
    const int under = g_scene.who[who].in - kShuts;
    const int wave = under <= 0 ? static_cast<int>(msa::read32(kStep) / kStepsAWave % kStillWaves) : kStillWaves + under / kStepsAWave % (kWaves - kStillWaves);
    if (const msa::SheetCel* const cel = under > 60 ? nullptr : msa::sheet_cel(g_sheet, "waves", static_cast<std::size_t>(wave))) {
        draw(cel->left, line + cel->top - 1, cel->width, cel->height, cel->pixels[0].data(), kTall);
    }
    *picture = {-kMiddle, -kFeet, kWide, kTall, look.pixels.data()};
}

bool hull_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    Look& look = g_looks[actor];
    const int rider = rider_of(actor);
    goes_on(look, actor, rider);
    msa::Sheet& sheet = worn();
    const bool shut = look.hatch >= kHatchShut * kStepsAHatch;
    bool there = false;
    if (!shut) {
        there = shows(sheet, "hatch", look.hatch / kStepsAHatch, flipped, picture);
    } else {
        const char* const set = rider < 0 ? "hull" : msa::read32(soldier(rider) + kFramesTable) == kTyraFrames ? "tyra" : "walter";
        there = shows(sheet, set, std::clamp(static_cast<int>(std::lround(look.tilt)), 0, kTilts - 1), flipped, picture);
    }
    if (!there) return false;
    picture->top += kMiddleOver;
    if (const Shore* const shore = shore_here()) {
        const std::uint32_t mark = msa::read32(msa::read32(actor + kData) + kSceneMark);
        if ((mark & 0xFFFF0000u) == kIsWaiting) cut_by_the_water(*shore, look, static_cast<int>(mark & 1u), s16(msa::read32(actor + kBody) + kPlaceY + 2u), picture);
    }
    picture->in_order = true;
    return true;
}

bool torpedo_art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const int age = static_cast<int>(msa::read32(msa::read32(actor + kData) + kAge));
    if (age == 0) return true;
    // Before its engine takes it, its nose goes up little by little, and from there on it points where it goes.
    const double fast = std::max(0.5, std::fabs(fixed(body + kSpeedX))), way = fixed(body + kSpeedY) / fast / kTorpedoTilt;
    const int middle = kTorpedoTilts / 2;
    const int tilt = age < kTorpedoLights ? middle - std::clamp((age - kTorpedoLevel) / 2, 0, middle) : middle - static_cast<int>(std::lround(std::clamp(way, -1.0, 1.0) * middle));
    if (!shows(g_sheet, "torpedo", tilt, flipped, picture)) return false;
    picture->each = false;
    return true;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!here() || msa::actor_number(actor) < 0) return false;
    const std::uint32_t frames = msa::read32(actor + kFramesTable), state = msa::read32(actor + kState);
    if (frames == kGunFrames) {
        if (state != kGunState || msa::read8(msa::read32(actor + kData) + kGunKind) != kPlaneGun) return false;
        return shore_here() != nullptr;  // There it is under the surface, or on its way there.
    }
    if (frames == kArrowFrames && shore_here() != nullptr) return true;  // GO! is for who has the controls.
    if (frames != kPlaneFrames) return false;
    if (is_hull(actor)) return hull_art(actor, flipped, picture);
    if (state == kMissile) return torpedo_art(actor, flipped, picture);
    return true;  // The jets, and who sits in the plane: here behind the glass.
}

void changed(bool on) {
    g_on = on;
    g_scene = Scene{};
}

// There is no machine yet when features install, so the ROM's copy in memory is written on a frame.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static bool s_written = false;
    if (s_written || !g_loaded) return;
    s_written = true;
    std::copy(rom(kPlaneBox), rom(kPlaneBox) + 0x20u, rom(kOurBox));
    for (std::uint32_t i = 0u; i < 4u; ++i) {
        rom(kOurBox)[kBoxPlace + i * 2u] = static_cast<std::uint8_t>(kBoxOurs[i]);
        rom(kOurBox)[kBoxPlace + i * 2u + 1u] = static_cast<std::uint8_t>(kBoxOurs[i] >> 8);
    }
}

void install() {
    g_log = std::getenv("MSA_MARINER_LOG") != nullptr;
    g_given = std::getenv("MSA_MARINER") != nullptr;
    g_loaded = msa::load_sheet("mariner.bin", 0x12Au, kSets, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kUpdateButtons, step);
    msa::before(kReadButtons, reads_buttons);
    msa::before(kLevelLoads, level_loads);
    msa::before(kVehiclesKept, vehicles_kept);
    msa::replace("mariner_comes_in", kComesInPlace, comes_in);
    msa::before(kMoves, moves);
    msa::before(kLeftAlone, left_alone);
    msa::replace("mariner_fragments", kFragments, fragments);
    msa::before(kRiddenStep, gets_in);
    msa::before(kBulletStep, bullet_flies);
    msa::before(kMissileSpeeds, torpedo_goes);
    msa::before(kMissileEnds, torpedo_ends);
    msa::replace("mariner_steers", kSteers, steers);
    msa::replace("mariner_gun_place", kGunPlaceByTilt, gun_place);
    msa::replace("mariner_gun_number", kGunPlaceByNumber, gun_place);
    msa::replace("mariner_can_get_on", kCanGetOn, can_get_on);
    msa::replace("mariner_blows_up", kBlowsUp, blows_up);
    msa::replace("mariner_shore_flies", kFlies, ridden_at_a_shore);
    msa::replace("mariner_shore_hovers", kHovers, ridden_at_a_shore);
}

}  // namespace

bool msa::is_mariner(std::uint32_t actor) { return here() && msa::read32(actor + kFramesTable) == kPlaneFrames; }
bool msa::mariner_picture(std::uint32_t actor, Picture* picture) {
    if (!in_the_water() || !is_hull(actor)) return false;
    const auto look = g_looks.find(actor);
    const int rider = rider_of(actor), tilt = look == g_looks.end() ? kLevelTilt : std::clamp(static_cast<int>(std::lround(look->second.tilt)), 0, kTilts - 1);
    if (!shows(g_sheet, rider < 0 ? "hull" : msa::read32(soldier(rider) + kFramesTable) == kTyraFrames ? "tyra" : "walter", tilt, false, picture)) return false;
    picture->top += kMiddleOver;
    return true;
}
bool msa::mariner_hides_gun() { return shore_here() != nullptr; }
bool msa::mariner_scene() { return shore_here() != nullptr; }

MSA_LIVE_FEATURE(mariner, "mariner", nullptr, install, frame, changed);
