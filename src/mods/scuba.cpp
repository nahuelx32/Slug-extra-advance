// Swimming, for Walter and Tyra, in the two parts under water that water.cpp leads to: feature swimming, not in settings.ini, so on. The GBA has those parts and no way of
// swimming in them: a soldier walks on their bottom, and the way out of Mission 4's is at the top of a well. So here they float, and go where the pad says, as in Metal Slug 3.
//
// A soldier under water is kept in the game's own state for a fall, so what they fire, throw and carry, and what hits them, is the game's as ever. What changes is its speed,
// which the state asks for at 0x0801353C, the buttons for aiming up and down, crouching and jumping, which it never gets, the box to be hit, and all of the pictures. The
// speeds and the time of each picture are measured in the player's clip of Metal Slug 3 of 2026-12-23, where a step is two pictures. The pictures are tools/scuba.py's.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

#include "enemy_sheets.h"
#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kFirst = 0x020048A0u, kState = 8u, kFacing = 0x27u, kDepth = 0x34u, kPriority = 0x2Fu, kFramesTable = 0x3Cu, kRecord = 0x78u, kBody = 0xA4u, kBox = 0xACu, kFlags = 0xBCu, kData = 0xCCu;
constexpr std::uint32_t kLocalX = 0u, kLocalY = 4u, kSpeedX = 8u, kSpeedY = 0xCu, kPlaceX = 0x14u, kPlaceY = 0x18u, kLastX = 0x1Cu, kLastY = 0x20u;  // A body's.
constexpr std::uint32_t kArmsAhead = 2u, kArmsUp = 3u, kTimer = 0x14u, kArms = 0x1Cu, kFalling = 0x40u, kTwoHands = 0x44u, kTurns = 0x4Au, kInAir = 0x4Cu;  // A soldier's data.
constexpr std::uint32_t kStep = 0x03002B00u, kManagerState = 0x02000108u, kFree = 0x080040A9u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kButtons = 0x030019B0u, kSecondButtons = 0x0203E00Cu;
constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelRegions = 0xCu, kLayers = 0x03002BB0u, kLayerRegions = 0x10u, kRomBase = 0x08000000u;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu, kReadButtons = 0x08013390u, kSpeedInAir = 0x0801353Cu, kIsTarget = 0x0805E654u, kPlaceBody = 0x08009F20u, kStartsLegs = 0x08013214u;
constexpr std::uint32_t kInTheAir = 0x03004460u, kFallList = 0x0807EC44u, kFalls = 0x08014E11u, kOnFootFirst = 0x08014000u, kOnFootEnd = 0x08015300u, kSalutes = 0x080140B9u, kSeated = 0x080150A8u, kThrownOut = 0x08015280u, kThrown = 0x08016AF1u, kThrownLands = 0x08016B85u, kThrownOff = 0x0801713Du;  // From sitting in a vehicle, or waiting for the one brought from the part before, up to being thrown out of it.
constexpr std::uint32_t kDies = 0x08016C05u, kDyingOnGround = 0x08016D55u, kDyingInAir = 0x08016D89u, kIsDead = 0x80u, kLooksLeft = 1u, kUpsideDown = 2u;
constexpr std::uint32_t kWalterFrames = 0x0842F458u, kTyraFrames = 0x08456C64u;
constexpr std::uint32_t kRides = 0x03004730u, kSecondRides = 0x0203E040u;  // The submarine that each one is in, or 0.
constexpr std::uint32_t kRight = 1u, kLeft = 2u, kUp = 4u, kDown = 8u, kJump = 0x20u, kLeftOut = kUp | kDown | kJump;

// Mission 3 part 6 and Mission 4 part 5.
constexpr std::uint32_t kWaters[] = {16u, 25u};

// Pixels a step: 4 to a side and 3 up or down, or 3 and 2 at once, and how much of that comes or goes in a step.
constexpr double kAcross = 4.0, kAcrossBoth = 3.0, kAlong = 3.0, kAlongBoth = 2.0, kGainsAcross = 0.8, kGainsAlong = 0.45, kLoses = 0.42;
constexpr std::uint32_t kCameraZone = 0x03002274u, kPartPlays = 0x08009319u, kScript = 0x030019B8u;
constexpr int kUnderSurface = 160 - 44, kOutAtTheTop = 160 - 24, kWellZone = 600;  // From the highest place of the camera in a zone: all in view, but in the well, whose way out is at its top.
// What the rocks stop, around the middle of the body: the map's own walls there are for someone 48 wide and 40 tall, and kept them far from what is seen.
constexpr int kMiddle = 28, kHalfWide = 13, kHalfTall = 12, kEdgePoints = 24;
constexpr std::uint32_t kMapRead = 0x08000F64u, kMovingActor = 0x030045B8u;

// The box to be hit: a copy of the game's record, with its left, bottom, width and height from +0xC on, around the body, which lies between 11 and 45 over the place.
constexpr std::uint32_t kOurBoxes = 0x087EB000u, kBoxSize = 0x20u, kUsualBox = 0x083CB404u;
constexpr int kBoxLeft = -12, kBoxBottom = 16, kBoxWidth = 24, kBoxHeight = 24;

const std::vector<std::string> kSets = {"still", "Li", "tr", "trL", "trh", "hi", "dies", "helm", "arrive", "bore", "hbore", "bubbles", "blank", "turni", "a0", "L4", "b3", "bomb", "jet"};

// Of the lie of the body, from upright to head down: which of the sheet's five, after the one still. Legs and what is over them have the same.
constexpr const char* kLies[] = {"i", "2", "1", "0", "3", "4"};
constexpr int kStill = 0, kUpwards = 1, kLevel = 2, kDownwards = 5, kStepsALie = 2, kLiesInTransit = 4;
constexpr int kKick[] = {8, 7, 6, 5, 4, 5, 6, 7, 8, 17, 16, 15, 14, 13, 14, 15, 16, 17};  // The legs, two steps each, and with them the arms.
constexpr int kBreath[] = {0, 1, 2, 3, 4, 3, 2, 1};                                       // Still, five steps each.
constexpr int kStroke = 18, kStrokeFrom = 5;  // The arms' own round after a shot or a turn, before they go with the legs.
constexpr int kTurnShows[] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 3, 2, 2, 1, 1, 1, 0, 0, 0, 0};
constexpr int kTurnedAt = 9;
constexpr int kTurnSwims[] = {0, 1, 1, 2, 2, 3, 3, 3, 3, 2, 2, 1, 1, 0};
constexpr int kTurnedSwimming = 7;
constexpr int kDeathSteps = 84, kBlinksFrom = 52, kRestLeast = 90, kRestMost = 190, kStepsAGesture = 3;
constexpr int kBubblesEvery = 44, kBubblesPace = 2;

// Their bomb, which is not the grenade: it goes up, stops and sinks, turning, and blows up on the first thing it touches. Measured in the player's clip of
// 2026-12-24, in six throws: it leaves from the tank at the soldier's back, with
// a jet, and is first seen 13 ahead and 66 up from where they stand. From there it goes at 8.5 pixels a step to a side and 13 up, and at each step an eighth of the way to
// sinking at 16. A fire bomb is one too there.
constexpr std::uint32_t kGrenadeFlies = 0x08017C88u, kGrenadeSpent = 0x08017E5Du, kGrenadeStarts = 0x08017B84u, kBlowsUp = 0x08017E28u, kHitSomeone = 0x08017E14u, kFireBombStarts = 0x08017F38u, kBombKind = 0x19u, kBombAge = 0x44u, kGrenade = 1u, kFireBomb = 2u;
constexpr std::uint32_t kTestsHit = 0x0805E018u, kMoves = 0x0800FB98u, kAnimates = 0x0801162Cu, kFarAway = 0x0802A708u, kOneLess = 0x08017B04u, kGoes = 0x08004334u, kOffTheCount = 0x18u, kTouched = 0x80u;
constexpr std::uint32_t kBombHits[] = {0x0807F360u, 0x0807F3A8u}, kBombCard = 0x1Bu;
constexpr double kBombAcross = 8.5, kBombUp = 13.0, kBombSinks = -16.0, kBombGoes = 1.0 / 8.0, kBombAhead = 13.5, kBombOver = 66.0, kBombLeast = 26.0;
constexpr int kBombShows[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10}, kBombLoops = 12;

msa::Sheet g_sheets[2];  // Walter and Tyra.
bool g_loaded[2] = {false, false}, g_on = true, g_log = false;
std::uint32_t g_last_step = 0xFFFFFFFFu;

constexpr int kLeftOf = 88, kOver = 96, kWide = 176, kTall = 200;
struct Swimmer {
    std::uint32_t step = 0u, held = 0u, held_step = 0xFFFFFFFFu;
    bool in = false, looks_right = true, transit = false;
    int lie = kStill, lie_steps = 0, kick = 0, breath = 0, turn = -1, turn_shows = 0, stroke = -1, still = 0, wait = kRestLeast, gesture = -1, dead = -1, bubbles = 0;
    bool acted = false, turns_still = false;
    std::uint32_t drawn_step = 0xFFFFFFFFu;
    double helmet = 0.0, helmet_speed = 0.0;
    int next = 0;
    std::array<std::vector<std::uint16_t>, 4> pixels;
};
Swimmer g_swimmers[2];

std::uint8_t* rom(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }
int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
int s8(std::uint32_t address) { return static_cast<std::int8_t>(msa::read8(address)); }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

std::uint32_t soldier(int who) { return who == 0 ? kFirst : msa::second_soldier(); }
int who_is(std::uint32_t actor) { return actor == kFirst ? 0 : actor != 0u && actor == msa::second_soldier() ? 1 : -1; }

int sheet_of(std::uint32_t actor) {
    const std::uint32_t frames = msa::read32(actor + kFramesTable);
    const int which = frames == kWalterFrames ? 0 : frames == kTyraFrames ? 1 : -1;
    return which >= 0 && g_loaded[which] && msa::feature_on("sprite_art") ? which : -1;
}

bool under_water() {
    if (!g_on || msa::read32(kManagerState) == kFree) return false;
    const std::uint32_t regions = msa::read32(kLayers + kLayerRegions);
    return std::any_of(std::begin(kWaters), std::end(kWaters), [&](std::uint32_t level) { return msa::read32(msa::read32(kLevels + level * kLevelSize) + kLevelRegions) == regions; });
}

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
    constexpr std::uint32_t kReturnsHere = 0xF0000001u;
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

bool dying(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    return (msa::read8(actor + kFlags) & kIsDead) != 0u && (state == kDies || state == kDyingOnGround || state == kDyingInAir);
}

// As 0x08014F68 starts a fall, less its look for a floor 16 rows under, and off the floor there may be.
void floats(std::uint32_t actor) {
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    guest_call(kPlaceBody, body, kInTheAir, msa::read32(body + kPlaceX), msa::read32(body + kPlaceY) + (2u << 16));
    msa::write32(body + kSpeedX, 0u);
    msa::write32(body + kSpeedY, 0u);
    write8(data + kFalling, 3u);
    write8(data + kInAir, 1u);
    guest_call(kStartsLegs, actor, kFallList);
    msa::write32(actor + kState, kFalls);
}

void bubbles(int who, std::uint32_t actor) {
    Swimmer& one = g_swimmers[who];
    if (++one.bubbles < kBubblesEvery) return;
    one.bubbles = 0;
    const std::uint32_t body = msa::read32(actor + kBody);
    const int ahead = one.lie == kStill ? 6 : 12;
    msa::Sheet& sheet = g_sheets[sheet_of(actor)];
    msa::sheet_effect(msa::sheet_worn(sheet, sheet.palette), "bubbles", s16(body + kPlaceX + 2u) + (one.looks_right ? ahead : -ahead), s16(body + kPlaceY + 2u) + 38, msa::read8(actor + kPriority) & 3,
                      msa::read16(actor + kDepth) + 1u, kBubblesPace, true);
}

// Once a step, before the logic: whoever the game has on their feet floats.
void step(std::uint32_t) {
    const std::uint32_t now = msa::read32(kStep);
    if (now == g_last_step) return;
    g_last_step = now;
    if (!under_water()) return;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t actor = soldier(who);
        if (actor == 0u || msa::read16(who == 0 ? kRides : kSecondRides) != 0u) continue;
        const std::uint32_t state = msa::read32(actor + kState);
        if (msa::read32(kManagerState) != kPartPlays && !dying(actor)) write8(actor + kFacing, msa::read8(actor + kFacing) & ~kLooksLeft);  // Both roads go to the right.
        if (state == kDyingInAir && dying(actor)) {
            // The body stays where it was hit, and the death lasts as the arcade's.
            const std::uint32_t body = msa::read32(actor + kBody), data = msa::read32(actor + kData);
            msa::write32(body + kSpeedX, 0u);
            msa::write32(body + kSpeedY, 0u);
            msa::write32(data + kTimer, static_cast<std::uint32_t>(kDeathSteps));
            msa::write32(actor + kState, kDyingOnGround);
            continue;
        }
        if ((msa::read8(actor + kFlags) & kIsDead) != 0u) continue;
        // Hit and still alive, the game throws them, with nothing here to land on: they stay where they were, with its blink.
        const bool thrown = state == kThrown || state == kThrownLands || state == kThrownOff;
        if (thrown || (state >= kOnFootFirst && state < kOnFootEnd && state != kFalls && state != kSalutes && !(state >= kSeated && state < kThrownOut))) floats(actor);
        if (state == kFalls && sheet_of(actor) >= 0) bubbles(who, actor);
    }
}

// They only fire ahead, as the arcade's divers, and up and down are for swimming.
void reads_buttons(std::uint32_t) {
    const int who = who_is(g_cpu.R[0]);
    if (who < 0 || !under_water()) return;
    const std::uint32_t at = who == 0 ? kButtons : kSecondButtons, words = msa::read32(at), now = msa::read32(kStep);
    Swimmer& one = g_swimmers[who];
    if (one.held_step != now) {
        one.held = words >> 16;
        one.held_step = now;
    }
    msa::write32(at, words & ~(kLeftOut | kLeftOut << 16));
}

double towards(double speed, double wanted, double gains) {
    const double by = std::fabs(wanted) > std::fabs(speed) || wanted * speed < 0.0 ? gains : kLoses;
    return speed < wanted ? std::min(speed + by, wanted) : std::max(speed - by, wanted);
}

bool speed_in_air(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    const int who = who_is(actor);
    if (who < 0 || !under_water() || (msa::read8(actor + kFlags) & kIsDead) != 0u) return false;
    const std::uint32_t held = (cpu->R[1] & (kLeft | kRight)) | (g_swimmers[who].held & (kUp | kDown)), body = msa::read32(actor + kBody);
    const std::uint32_t zone = msa::read32(kCameraZone);
    const bool in_the_well = zone != 0u && s16(zone + 2u) > kWellZone, leaves = in_the_well && msa::read32(kScript) != 0u;  // Up and out of it, where the game would walk them to its side.
    const int across = leaves ? 0 : (held & kRight) != 0u ? 1 : (held & kLeft) != 0u ? -1 : 0, along = leaves ? 1 : (held & kUp) != 0u ? 1 : (held & kDown) != 0u ? -1 : 0;
    const bool both = across != 0 && along != 0;
    double vx = static_cast<std::int32_t>(msa::read32(body + kSpeedX)) / 65536.0, vy = static_cast<std::int32_t>(msa::read32(body + kSpeedY)) / 65536.0;
    vx = towards(vx, across * (both ? kAcrossBoth : kAcross), kGainsAcross);
    vy = towards(vy, along * (both ? kAlongBoth : kAlong), kGainsAlong);
    const int y = s16(body + kPlaceY + 2u);
    // Nor out of the water: the map has nothing over a pool, and only the zone of the camera says where that is.
    if (zone != 0u && vy > 0.0 && !leaves) vy = std::clamp(static_cast<double>(s16(zone + 2u) + (in_the_well ? kOutAtTheTop : kUnderSurface) - y), 0.0, vy);
    if (!leaves) {
        msa::moves_by_rock(msa::swimmer_edge(), static_cast<std::int32_t>(msa::read32(body + kPlaceX)) / 65536.0, static_cast<std::int32_t>(msa::read32(body + kPlaceY)) / 65536.0, &vx, &vy, true);
    }
    msa::write32(body + kSpeedX, static_cast<std::uint32_t>(static_cast<std::int32_t>(vx * 65536.0)));
    msa::write32(body + kSpeedY, static_cast<std::uint32_t>(static_cast<std::int32_t>(vy * 65536.0)));
    const std::uint32_t data = msa::read32(actor + kData);
    if (across != 0) write8(actor + kFacing, (msa::read8(actor + kFacing) & ~kLooksLeft) | (across < 0 ? kLooksLeft : 0u));
    write8(data + kTurns, msa::read8(data + kTurns) & ~8u);
    msa::guest_return(cpu);
    return true;
}

void can_be_hit(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    const int who = who_is(actor);
    if (who < 0) return;
    const std::uint32_t box = msa::read32(actor + kBox), ours = kOurBoxes + static_cast<std::uint32_t>(who) * kBoxSize;
    const bool is_ours = box >= kOurBoxes && box < kOurBoxes + 2u * kBoxSize;
    if (!under_water()) {
        if (is_ours) msa::write32(actor + kBox, kUsualBox);
        return;
    }
    if (box < kRomBase || is_ours) return;
    msa::write32(actor + kBox, ours);
}

// The map read for a soldier who swims has nothing: see speed_in_air. r7 has the word, as in tank_steps.cpp.
void map_word(std::uint32_t) {
    if (g_cpu.R[7] != 0u && who_is(msa::read32(kMovingActor)) >= 0 && under_water()) g_cpu.R[7] = 0u;
}

// The boxes, on the first frame, as there is no machine yet when features install, and not as someone starts to swim: a saved state may have one in use.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static bool s_written = false;
    if (s_written) return;
    s_written = true;
    const int places[] = {kBoxLeft, kBoxBottom, kBoxWidth, kBoxHeight};
    for (std::uint32_t who = 0u; who < 2u; ++who) {
        std::uint8_t* const to = rom(kOurBoxes + who * kBoxSize);
        std::copy(rom(kUsualBox), rom(kUsualBox) + 0x1Cu, to);
        for (std::uint32_t i = 0u; i < 4u; ++i) {
            to[0xCu + i * 2u] = static_cast<std::uint8_t>(places[i]);
            to[0xDu + i * 2u] = static_cast<std::uint8_t>(places[i] >> 8);
        }
    }
}

int length(const msa::Sheet& sheet, const std::string& set) {
    const auto found = sheet.sets.find(set);
    return found == sheet.sets.end() ? 0 : static_cast<int>(found->second.size());
}

// What the soldier does with their arms, by the game's animation: which row of the sheet, less the lie of the body, and which of its pictures.
struct Act {
    std::string row;
    int index = 0;
};

Act act_of(msa::Sheet& sheet, std::uint32_t arms, bool two_hands) {
    const msa::SheetCel* const cel = msa::sheet_cel_of(sheet, arms);
    if (cel == nullptr) return {};
    const auto number = static_cast<std::uint32_t>(cel - sheet.cels.data());
    struct Row {
        const char *marks, *pistol, *gun;
    };
    for (const Row& row : {Row{"shi", "sh", "hg"}, Row{"hfi", "sh", "hf"}, Row{"hgi", "sh", "hg"}, Row{"gri", "gr", "hr"}, Row{"kni", "kn", "hk"}}) {
        const std::vector<std::uint32_t>& list = sheet.sets.at(row.marks);
        const auto found = std::find(list.begin(), list.end(), number);
        if (found != list.end()) return {two_hands ? row.gun : row.pistol, static_cast<int>(found - list.begin())};
    }
    return {};
}

// What goes on each step, whatever is drawn.
void pose_steps(Swimmer& one, std::uint32_t actor, bool acts) {
    const std::uint32_t now = msa::read32(kStep);
    if (now == one.step) return;
    const bool right = (msa::read8(actor + kFacing) & kLooksLeft) == 0u;
    if (now != one.step + 1u || !one.in) {
        const std::uint32_t held = one.held, held_step = one.held_step;
        auto pixels = std::move(one.pixels);
        one = Swimmer{};
        one.pixels = std::move(pixels);
        one.held = held;
        one.held_step = held_step;
        one.looks_right = right;
        one.in = true;
    }
    one.step = now;
    if (dying(actor)) {
        ++one.dead;
        return;
    }
    one.dead = -1;
    const std::uint32_t body = msa::read32(actor + kBody);
    const double vx = std::abs(static_cast<std::int32_t>(msa::read32(body + kSpeedX)) / 65536.0), vy = static_cast<std::int32_t>(msa::read32(body + kSpeedY)) / 65536.0;
    const std::uint32_t held = one.held;
    const bool across = (held & (kLeft | kRight)) != 0u && vx > 0.3;
    const int wanted = (held & kUp) != 0u && vy > 0.3 ? kUpwards : (held & kDown) != 0u && vy < -0.3 ? kDownwards : across ? kLevel : kStill;
    // The body turns first, seen from ahead halfway.
    if (right != one.looks_right && one.turn < 0) {
        one.turn = 0;
        one.turns_still = one.lie == kStill && wanted == kStill;
    }
    if (one.turn >= 0) {
        if (acts) {
            one.turn = -1;
            one.looks_right = right;
        } else {
            one.turn_shows = one.turns_still ? kTurnShows[one.turn] : kTurnSwims[one.turn];
            if (one.turn == (one.turns_still ? kTurnedAt : kTurnedSwimming)) one.looks_right = right;
            if (++one.turn >= static_cast<int>(one.turns_still ? std::size(kTurnShows) : std::size(kTurnSwims))) {
                one.turn = -1;
                one.looks_right = right;
                one.stroke = 0;
                one.kick = 0;
            }
        }
    }
    if (acts) one.stroke = 0;
    else if (one.stroke >= 0 && ++one.stroke >= kStroke * 2) one.stroke = -1;
    if (++one.lie_steps >= kStepsALie && one.lie != wanted) {
        // From upright and back to it by pictures of their own.
        if (one.lie == kStill || wanted == kStill) one.transit = true;
        one.lie += one.lie < wanted ? 1 : -1;
        one.lie_steps = 0;
        if (one.lie == kStill) one.breath = 0;
    } else if (one.lie == wanted && one.lie_steps >= kStepsALie && one.transit) {
        one.transit = false;
        one.kick = 0;
        if (one.stroke < 0 || one.lie == kStill) one.stroke = -1;
    }
    if (one.lie >= kLiesInTransit) one.transit = false;
    if (one.lie != kStill) one.kick = (one.kick + 1) % (static_cast<int>(std::size(kKick)) * 2);
    one.breath = (one.breath + 1) % (static_cast<int>(std::size(kBreath)) * 5);
    // Left alone, they do something else for a while.
    const bool rests = one.lie == kStill && wanted == kStill && one.turn < 0 && !acts && vx < 0.05 && std::fabs(vy) < 0.05;
    if (!rests) {
        one.still = 0;
        one.gesture = -1;
        one.wait = kRestLeast + static_cast<int>(msa::sheet_chance(actor) % static_cast<std::uint32_t>(kRestMost - kRestLeast));
    } else if (one.gesture >= 0) {
        ++one.gesture;
    } else if (++one.still > one.wait) {
        one.gesture = 0;
        one.still = 0;
    }
}

void put(std::vector<std::uint16_t>& to, const msa::SheetCel* cel, bool flipped, int down = 0) {
    if (cel == nullptr) return;
    const msa::Picture picture = msa::sheet_picture(*cel, flipped);
    for (int row = 0; row < picture.height; ++row) {
        const int y = row + picture.top + down + kOver;
        if (y < 0 || y >= kTall) continue;
        for (int column = 0; column < picture.width; ++column) {
            const std::uint16_t color = picture.pixels[row * picture.width + column];
            const int x = column + picture.left + kLeftOf;
            if (color != 0u && x >= 0 && x < kWide) to[static_cast<std::size_t>(y * kWide + x)] = color;
        }
    }
}

// The pictures of the death: a step each as they are thrown, then slower, and the last one stays.
int death_picture(int steps) {
    if (steps < 10) return steps;
    if (steps < 22) return 10 + (steps - 10) / 2;
    if (steps < 34) return 16 + (steps - 22) / 3;
    return std::min(20 + (steps - 34) / 4, 22);
}

void compose(Swimmer& one, msa::Sheet& sheet, std::uint32_t actor, const Act& act, std::vector<std::uint16_t>& to) {
    const auto cel = [&](const std::string& set, int index) -> const msa::SheetCel* {
        const int count = length(sheet, set);
        return count == 0 ? nullptr : msa::sheet_cel(sheet, set.c_str(), static_cast<std::size_t>(std::clamp(index, 0, count - 1)));
    };
    const bool flipped = !one.looks_right;
    if (one.dead >= 0) {
        if (one.dead >= kBlinksFrom && (one.dead & 1) != 0) return;
        put(to, cel("dies", death_picture(one.dead)), flipped);
        // The helmet comes off, sinks and rolls where it lands.
        const std::uint32_t body = msa::read32(actor + kBody);
        const int ahead = one.looks_right ? 27 : -27;
        if (one.dead == 0) one.helmet = one.helmet_speed = 0.0;
        else if (!msa::rock_at(s16(body + kPlaceX + 2u) + ahead, s16(body + kPlaceY + 2u) + 20 - static_cast<int>(one.helmet))) one.helmet += one.helmet_speed = std::min(one.helmet_speed + 0.22, 2.8);
        put(to, cel("helm", one.dead / 5), flipped, static_cast<int>(one.helmet));
        return;
    }
    const bool two_hands = msa::read8(msa::read32(actor + kData) + kTwoHands) != 0u, acts = !act.row.empty();
    const std::string lie = kLies[one.lie];
    if (one.turn >= 0 && !acts) return put(to, cel((two_hands ? "turnh" : "turn") + lie, one.turn_shows), flipped);
    if (one.gesture >= 0 && !acts) {
        const char* const set = two_hands ? "hbore" : "bore";
        if (one.gesture < length(sheet, set) * kStepsAGesture) return put(to, cel(set, one.gesture / kStepsAGesture), flipped);
        one.gesture = -1;
    }
    const int kick = kKick[one.kick / 2], breath = kBreath[one.breath / 5];
    const bool still = one.lie == kStill && !one.transit;
    if (still && acts && (act.row == "kn" || act.row == "hk")) return put(to, cel(act.row + lie, act.index), flipped);  // Legs and all.
    put(to, still ? cel("Li", breath) : one.transit ? cel("trL", one.lie) : cel("L" + lie, kick), flipped);
    if (acts) return put(to, cel(act.row + lie, act.index), flipped);
    if (still) return put(to, cel(two_hands ? "hi" : "still", breath), flipped);
    if (one.transit) return put(to, cel(two_hands ? "trh" : "tr", one.lie), flipped);
    if (two_hands) return put(to, cel("h" + lie, kick), flipped);
    put(to, one.stroke >= 0 ? cel("b" + lie, (kStrokeFrom + one.stroke / 2) % kStroke) : cel("a" + lie, kick), flipped);
}

bool is_common(std::uint32_t kind) { return kind == kGrenade || kind == kFireBomb; }

bool is_bomb(std::uint32_t actor) {
    return msa::actor_number(actor) >= 0 && msa::read32(actor + kState) == (kGrenadeFlies | 1u) && is_common(msa::read8(msa::read32(actor + kData) + kBombKind)) && under_water() && g_loaded[0];
}

// The step between what it touches and its explosion, which the game has as the grenade, with its picture: for that step it was one (the player's mark of 2026-12-24).
bool is_spent_bomb(std::uint32_t actor) {
    return msa::actor_number(actor) >= 0 && msa::read32(actor + kState) == kGrenadeSpent && under_water() && g_loaded[0] && msa::read32(msa::read32(actor + kData) + kBombAge) != 0u;
}

bool bomb_flies(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    if (!is_bomb(actor)) return false;
    const std::uint32_t age = msa::read32(data + kBombAge);
    msa::write32(data + kBombAge, age + 1u);
    double across = static_cast<std::int32_t>(msa::read32(body + kSpeedX)) / 65536.0, up = static_cast<std::int32_t>(msa::read32(body + kSpeedY)) / 65536.0;
    if (age == 0u) {
        // Its first move is to where it is first seen. The jet goes with who threw it. A fire bomb's start has it as one of those again.
        write8(data + kBombKind, kGrenade);
        const std::uint32_t thrower = msa::second_is_the_player() ? msa::second_soldier() : kFirst;
        const bool left = (msa::read8((thrower != 0u ? thrower : actor) + kFacing) & kLooksLeft) != 0u;
        across = left ? -kBombAhead : kBombAhead;
        up = kBombOver;
        if (thrower != 0u) {
            const std::uint32_t from = msa::read32(thrower + kBody);
            // Lower under a ceiling, or it would start in the rock.
            while (up > kBombLeast && msa::rock_at(s16(from + kPlaceX + 2u) + static_cast<int>(across), s16(from + kPlaceY + 2u) + static_cast<int>(up) + 8)) up -= 4.0;
            across -= (static_cast<std::int32_t>(msa::read32(body + kLocalX)) - static_cast<std::int32_t>(msa::read32(from + kPlaceX))) / 65536.0;
            up -= (static_cast<std::int32_t>(msa::read32(body + kLocalY)) - static_cast<std::int32_t>(msa::read32(from + kPlaceY))) / 65536.0;
            msa::sheet_effect(g_sheets[0], "jet", s16(from + kPlaceX + 2u), s16(from + kPlaceY + 2u), msa::read8(thrower + kPriority) & 3, msa::read16(thrower + kDepth) - 1u, 1, false, left, thrower);
        }
        msa::write32(data + kBombAge + 4u, left ? 1u : 0u);
        msa::write32(body + kSpeedX, static_cast<std::uint32_t>(static_cast<std::int32_t>(across * 65536.0)));
        msa::write32(body + kSpeedY, static_cast<std::uint32_t>(static_cast<std::int32_t>(up * 65536.0)));
    }
    bool over = true;
    if ((guest_call(kTestsHit, actor, kBombHits[msa::card_helps(kBombCard, true) ? 1 : 0]) & 0xFFFFu) != 0u) {
        guest_call(kHitSomeone, actor);
    } else {
        const std::int32_t from = static_cast<std::int32_t>(msa::read32(body + kPlaceY)), from_x = static_cast<std::int32_t>(msa::read32(body + kPlaceX));
        guest_call(kMoves, actor);
        // Under a ceiling, which the clip has none of, it stops going up and sinks: in a cave it would go off over whoever throws it.
        if (age > 0u && up > 1.0 && (static_cast<std::int32_t>(msa::read32(body + kPlaceY)) - from) / 65536.0 < up / 2.0) up = 0.0;
        // A wall holds it with no word of it, and it goes off there, as in the clip.
        const bool held = age > 0u && std::fabs(across) > 1.5 && std::fabs((static_cast<std::int32_t>(msa::read32(body + kPlaceX)) - from_x) / 65536.0) < std::fabs(across) / 2.0;
        if (held || (msa::read8(actor + kFacing) & kTouched) != 0u) guest_call(kBlowsUp, actor);
        else over = false;
    }
    if (!over) {
        if (age == 0u) {
            across = msa::read32(data + kBombAge + 4u) != 0u ? -kBombAcross / (1.0 - kBombGoes) : kBombAcross / (1.0 - kBombGoes);
            up = (kBombUp - kBombSinks * kBombGoes) / (1.0 - kBombGoes);
        }
        across -= across * kBombGoes;
        up += (kBombSinks - up) * kBombGoes;
        msa::write32(body + kSpeedX, static_cast<std::uint32_t>(static_cast<std::int32_t>(across * 65536.0)));
        msa::write32(body + kSpeedY, static_cast<std::uint32_t>(static_cast<std::int32_t>(up * 65536.0)));
        guest_call(kAnimates, actor);
        if (guest_call(kFarAway, actor, 0x10u, 0x20u) != 0u) {
            guest_call(kOneLess, actor, msa::read8(data), data + kOffTheCount);
            guest_call(kGoes, actor);
        }
    }
    msa::guest_return(cpu);
    return true;
}

// A fire bomb starts as the other one.
bool fire_bomb_starts(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!under_water() || !g_loaded[0]) return false;
    guest_call(kGrenadeStarts, actor);
    msa::guest_return(cpu);
    return true;
}

bool art(std::uint32_t actor, bool, msa::Picture* picture) {
    if (is_bomb(actor) || is_spent_bomb(actor)) {
        const std::uint32_t data = msa::read32(actor + kData);
        const int shown = std::max(0, static_cast<int>(msa::read32(data + kBombAge)) - 1), many = static_cast<int>(std::size(kBombShows));
        const msa::SheetCel* const cel = msa::sheet_cel(g_sheets[0], "bomb", static_cast<std::size_t>(kBombShows[shown < many ? shown : kBombLoops + (shown - many) % (many - kBombLoops)]));
        if (cel == nullptr) return false;
        *picture = msa::sheet_picture(*cel, msa::read32(data + kBombAge + 4u) != 0u);
        return true;
    }
    if (!msa::swims(actor)) return false;
    const int who = who_is(actor);
    Swimmer& one = g_swimmers[who];
    msa::Sheet& sheet = msa::soldier_worn(g_sheets[sheet_of(actor)], actor);
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody), looks = msa::read8(actor + kFacing);
    // Both halves are one picture here, on the first of them that is drawn.
    if (one.drawn_step == msa::read32(kStep) && one.in) {
        *picture = msa::sheet_picture(*msa::sheet_cel(sheet, "blank", 0u), false);
        picture->in_order = picture->each = true;
        return true;
    }
    const Act act = act_of(sheet, data + kArms, msa::read8(data + kTwoHands) != 0u);
    pose_steps(one, actor, !act.row.empty());
    one.drawn_step = msa::read32(kStep);
    one.next = (one.next + 1) % static_cast<int>(one.pixels.size());
    std::vector<std::uint16_t>& pixels = one.pixels[static_cast<std::size_t>(one.next)];
    pixels.assign(static_cast<std::size_t>(kWide) * kTall, 0u);
    compose(one, sheet, actor, act, pixels);
    int x = s16(body + kPlaceX + 2u) - s16(kCameraX), y = 160 - (s16(body + kPlaceY + 2u) - s16(kCameraY));
    if (g_cpu.R[6] == data + kArms) {
        x -= (looks & kLooksLeft) != 0u ? -s8(data + kArmsAhead) : s8(data + kArmsAhead);
        y += (looks & kUpsideDown) != 0u ? -s8(data + kArmsUp) : s8(data + kArmsUp);
    }
    *picture = {x - kLeftOf - static_cast<std::int16_t>(g_cpu.R[1]), y - kOver - static_cast<std::int16_t>(g_cpu.R[2]), kWide, kTall, pixels.data()};
    picture->in_order = picture->each = true;
    if (g_log) std::fprintf(stderr, "[scuba] step %u: player %d at %d,%d lie %d transit %d kick %d turn %d stroke %d act %s %d dead %d gesture %d state %08X\n", msa::read16(kStep), who + 1, s16(body + kPlaceX + 2u),
                            s16(body + kPlaceY + 2u), one.lie, one.transit, one.kick, one.turn, one.stroke, act.row.c_str(), act.index, one.dead, one.gesture, msa::read32(actor + kState));
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_SCUBA_LOG") != nullptr;
    g_loaded[0] = msa::load_sheet("walter_scuba.bin", 0x000u, kSets, &g_sheets[0]);
    g_loaded[1] = msa::load_sheet("tyra_scuba.bin", 0x003u, kSets, &g_sheets[1]);
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kUpdateButtons, step);
    msa::before(kReadButtons, reads_buttons);
    msa::before(kIsTarget, can_be_hit);
    msa::replace("scuba_speed", kSpeedInAir, speed_in_air);
    msa::replace("scuba_bomb", kGrenadeFlies, bomb_flies);
    msa::replace("scuba_fire_bomb", kFireBombStarts, fire_bomb_starts);
    msa::before(kMapRead, map_word);
}

}  // namespace

const std::vector<std::array<int, 2>>& msa::swimmer_edge() {
    static const std::vector<std::array<int, 2>> kEdge = [] {
        std::vector<std::array<int, 2>> points;
        for (int i = 0; i < kEdgePoints; ++i) {
            const double turn = i * 6.283185307179586 / kEdgePoints;
            points.push_back({static_cast<int>(std::lround(std::cos(turn) * kHalfWide)), kMiddle + static_cast<int>(std::lround(std::sin(turn) * kHalfTall))});
        }
        return points;
    }();
    return kEdge;
}

bool msa::swims(std::uint32_t actor) { return who_is(actor) >= 0 && under_water() && sheet_of(actor) >= 0; }
bool msa::swims_down(std::uint32_t actor) { return swims(actor) && (g_swimmers[who_is(actor)].held & kDown) != 0u; }

bool msa::scuba_picture(std::uint32_t actor, Picture* picture) {
    if (!swims(actor)) return false;
    const Swimmer& one = g_swimmers[who_is(actor)];
    const std::vector<std::uint16_t>& pixels = one.pixels[static_cast<std::size_t>(one.next)];
    if (pixels.empty()) return false;
    *picture = {-kLeftOf, -kOver, kWide, kTall, pixels.data()};
    return true;
}

bool msa::is_water_bomb(std::uint32_t actor) { return is_bomb(actor) || is_spent_bomb(actor); }

bool msa::is_under_water() { return under_water(); }

const msa::SheetCel* msa::scuba_drop(std::uint32_t actor, int step) {
    if (!swims(actor)) return nullptr;
    Sheet& sheet = g_sheets[sheet_of(actor)];
    return sheet_cel(sheet_worn(sheet, sheet.palette), "arrive", static_cast<std::size_t>(std::clamp(step, 0, 6)));
}

MSA_LIVE_FEATURE(swimming, "swimming", nullptr, install, frame, changed);
