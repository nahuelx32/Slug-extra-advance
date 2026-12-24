// The soldiers with a shield of Missions 3 to 5 and the Dungeon, types 0x2D to 0x2F, drawn from the player's sheet, which tools/shields.py cuts into
// build/shields.bin, and what they can do with its frames. See CLAUDE.md, "The soldiers with a shield".
//
// shield_art: only pictures, the arcade's animations in the game's time, the fire of the gun and the shield that flies off.
// arcade_enemies: the game has the code for one that holds his shield up, with the player over him, or low, with the player under him, and lets the player
// stand on it, by a bit of his data that nothing sets. What it lacks is its animations, which all say the standing one, and the shot: the two functions
// that make it are there, and nobody calls them. This sets the bit, gives each state its animation and makes the shot. And he jumps up a step that stops
// him, or to a floor over him where the player is, which is this port's. It needs the sheet, as the game has no frames for it.
//
// MSA_SHIELD_LOG=1 prints each state a soldier goes to.
#include "enemy_sheets.h"

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kSteps = 0x03002B00u, kRomBase = 0x08000000u;
constexpr std::uint32_t kType = 4u, kState = 8u, kParent = 0x14u, kFlip = 0x27u, kAnimation = 0x78u, kBody = 0xA4u, kHitBox = 0xACu, kFlags = 0xBCu, kGround = 0xC6u, kData = 0xCCu;
constexpr std::uint32_t kBodySpeedX = 8u, kBodySpeedY = 0xCu, kBodyParent = 0x10u, kBodyX = 0x16u, kBodyY = 0x1Au, kRecordStart = 8u;
constexpr std::uint32_t kLooksRight = 1u, kOnGround = 0x80u, kIsDead = 0x80u, kStopped = 1u;
constexpr std::uint32_t kFirstType = 0x2Du, kLastType = 0x2Fu, kMoves = 0x2Du, kPalette = 0x00Du;

// His code, and in it the states by their functions: what an actor has at +8 is one more.
constexpr std::uint32_t kCodeFirst = 0x080442A4u, kCodeEnd = 0x080462A4u, kBegins = 0x080442D0u, kStands = 0x08044380u, kRuns = 0x08044640u, kRunEnds = 0x080446DCu;
constexpr std::uint32_t kFallStarts = 0x08044598u, kFalls = 0x080445D4u;
// Those with the shield up or low, by the bit 8 of his flags: putting it there, holding it, putting it back, aiming, firing, after that, and hit.
constexpr std::uint32_t kRaises = 0x08044F38u, kHolds = 0x08044FE8u, kPutsBack = 0x0804511Cu, kAimStarts = 0x08045168u, kAims = 0x080451C4u, kShoots = 0x08045208u, kShot = 0x08045260u, kAimEnds = 0x08045324u,
                        kIsHit = 0x080453FCu, kUpOrDownFirst = 0x08044EE4u, kUpOrDownEnd = 0x08045440u;
// What else is of his type: his shield, which draws itself while he fires or cuts and takes the hits, that shield flying off, what the game would draw
// over the one that holds it up, and the fire of his gun.
constexpr std::uint32_t kShieldStep = 0x08046360u, kShieldBoxed = 0x080463F2u, kShieldFlies = 0x08046480u, kShieldEnds = 0x08046618u, kOverlayEnds = 0x080466C4u, kFireStarts = 0x08046A30u, kFire = 0x08046AF0u, kFireEnds = 0x08046B24u;
constexpr std::uint32_t kChooses = 0x080473CCu, kStillThere = 0x0804742Cu, kCanShoot = 0x0804746Cu, kPlayerInBox = 0x080071C0u, kDamage = 0x0805DB08u;
constexpr std::uint32_t kMakeActor = 0x080041E0u, kPlaceChild = 0x0800750Cu, kAnimate = 0x080115BCu, kStandOn = 0x0800F684u, kGuards = 0x08044EE4u, kTurns = 0x08044548u, kRunStops = 0x08044718u, kGoesBack = 0x080447B0u, kBulletUp = 0x080466FDu, kBulletDown = 0x08046725u;
constexpr std::uint32_t kPlatformLeft = 0x080A015Cu, kPlatformRight = 0x080A0170u, kShieldBox = 0x083CBCD4u, kGrounds = 0x030022B8u, kGroundSize = 0x58u;
// His data: flags, of which 4 is the one nothing sets and 8 says up, and two words of this file's, free in it: a mark and the step.
constexpr std::uint32_t kDataFlags = 0x2Au, kWalks = 1u, kKnowsUpAndDown = 4u, kUp = 8u, kDataMark = 0x70u, kDataSince = 0x72u, kDataGuards = 0x74u, kDataStays = 0x76u, kDataPose = 0x78u, kDataWaits = 0x25u, kDataTurn = 0x23u, kJumps = 0xA5D1u, kLands = 0xA5D2u;
// He follows a player that jumps near him: from so far over his feet, at this angle or steeper (twice the height at least the way there), and no further
// away than this. The shield goes by the angle: in front of him and tilted, three poses, and then overhead.
constexpr int kSeesOver = 14, kLosesUnder = 6, kSeesAway = 96, kLosesAway = 112, kOverhead = 3, kHead = 34, kPassed = 5, kStraightUp = 22;
// With the gun out sideways the shield is behind him: while he fires, and in the last frame of drawing it and the first of putting it away.
constexpr std::uint32_t kDraws = 0x08044884u, kFiresAhead = 0x0804490Cu, kPutsAway = 0x080449BCu, kDrawn = 0x08629A40u, kStillOut = 0x08629A70u;
constexpr int kOverHim = 28, kUnderHim = 6;  // Where what hits him is, for the shield up or low to stop it.
constexpr int kGuardSteps = 20;  // With the shield up or low before he aims.
constexpr int kAheadOfHim = 14, kStepDown = 24, kWaitsAtTheEnd = 0x1D;  // 0x1E there is the game's for a wall, and he turns around.
constexpr int kLandSteps = 6, kJumpAgain = 60, kGravityHalf = 0x8000, kJumpSide = 0x1C000, kHighest = 48, kLowest = 12, kTall = 36;
// Where each shot leaves the gun: its end in the frames that fire, as tools/shields.py prints it, forwards and up.
constexpr int kUpX = -7, kUpY = 50, kDownX = -8, kDownY = 4;
// The shot down would end on the floor he stands on, so it starts under it, if it is no thicker than this. Through a thicker one he does not aim.
constexpr int kThinFloor = 32;

// What the game has no data for goes where its ROM has nothing, 232,920 bytes of 0xFF from 0x087C7228 on, in the copy in memory: the animations, whose
// frames are never drawn but tell their place, and boxes: those of the shield held up and low, and how far sideways the player can go before he gives up.
constexpr std::uint32_t kOurs = 0x087D0000u, kFrameSize = 10u, kGameFrame = 8u;
struct Script {
    const char* set;
    bool backwards, loops, sounds;
    int wait;  // Of each frame, in halves of a step.
    std::uint32_t at = 0u, first = 0u, end = 0u;
};
enum : std::size_t { kTilt, kRaise, kHigh, kHeld, kRaiseBack, kAimUp, kShootUp, kAimUpBack, kHitUp, kLower, kLow, kLowerBack, kAimDown, kShootDown, kAimDownBack, kHitDown, kFlash, kScripts };
Script g_scripts[kScripts] = {{"tilt", false, false, false, 2}, {"raise", false, false, false, 2}, {"high", false, true, false, 8}, {"hold", false, true, false, 8}, {"raise", true, false, false, 4}, {"upaim", false, false, false, 4},
                              {"up", false, false, true, 4}, {"upaim", true, false, false, 4}, {"hold", false, false, false, 4}, {"lower", false, false, false, 4}, {"low", false, true, false, 8},
                              {"lower", true, false, false, 4}, {"downaim", false, false, false, 4}, {"down", false, false, true, 4}, {"downaim", true, false, false, 4}, {"lowhit", false, false, false, 4},
                              {"flash", false, false, false, 2}};
std::uint32_t g_boxes[kOverhead] = {}, g_box_up = 0u, g_box_low = 0u, g_reach_up = 0u, g_reach_down = 0u;

msa::Sheet g_sheet;
bool g_art = true, g_moves = false, g_loaded = false, g_written = false, g_log = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

// One of the game's functions, as test_rooms.cpp has it. What it returns.
std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
    constexpr std::uint32_t kReturnsHere = 0xF0000001u;
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0, g_cpu.R[1] = r1, g_cpu.R[2] = r2, g_cpu.R[3] = r3;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

bool of_type(std::uint32_t actor) {
    const std::uint32_t type = msa::read16(actor + kType);
    return msa::actor_number(actor) >= 0 && type >= kFirstType && type <= kLastType;
}
std::uint32_t function_of(std::uint32_t actor) { return msa::read32(actor + kState) & ~1u; }
bool a_soldier(std::uint32_t actor) { return of_type(actor) && function_of(actor) >= kCodeFirst && function_of(actor) < kCodeEnd; }
bool up_or_down(std::uint32_t actor) { return function_of(actor) >= kUpOrDownFirst && function_of(actor) < kUpOrDownEnd; }
bool moves(std::uint32_t actor) { return g_moves && g_art && g_written && msa::actor_number(actor) >= 0 && msa::read16(actor + kType) == kMoves; }
bool aims_up(std::uint32_t actor) { return (msa::read8(msa::read32(actor + kData) + kDataFlags) & kUp) != 0u; }

// Whether a soldier stands on the shield of this one, which is a ground that moves.
bool stood_on(std::uint32_t actor) {
    const int ground = static_cast<std::int8_t>(msa::read8(actor + kGround));
    if (ground < 0 || ground >= 8) return false;
    for (const std::uint32_t soldier : {kPlayer, msa::second_soldier()}) {
        if (soldier != 0u && msa::read32(msa::read32(soldier + kBody) + kBodyParent) == kGrounds + static_cast<std::uint32_t>(ground) * kGroundSize) return true;
    }
    return false;
}

int pose_of(std::uint32_t actor) { return std::min<int>(msa::read16(msa::read32(actor + kData) + kDataPose), kOverhead); }

struct Seen {
    std::uint32_t soldier = 0u;
    int side = 0, over = 0;  // From his feet, to the right and up.
};
// The player in the air near him, the nearest of both, or none.
Seen sees_a_jump(std::uint32_t actor, bool already) {
    const std::uint32_t body = msa::read32(actor + kBody);
    Seen nearest;
    for (const std::uint32_t soldier : {kPlayer, msa::second_soldier()}) {
        if (soldier == 0u || (msa::read8(soldier + kFlags) & kIsDead) != 0u || (msa::read8(soldier + kFlip) & kOnGround) != 0u) continue;
        const std::uint32_t theirs = msa::read32(soldier + kBody);
        const int side = s16(theirs + kBodyX) - s16(body + kBodyX), over = s16(theirs + kBodyY) - s16(body + kBodyY);
        if (std::abs(side) > (already ? kLosesAway : kSeesAway) || over < (already ? kLosesUnder : kSeesOver) || over > 224 || (!already && over * 2 < std::abs(side))) continue;
        if (nearest.soldier == 0u || std::abs(side) < std::abs(nearest.side)) nearest = {soldier, side, over};
    }
    return nearest;
}

// ----- The pictures.

// In the colors of his uniform.
msa::Sheet& worn(std::uint32_t actor) { return msa::sheet_worn(g_sheet, msa::uniform_of(actor, kPalette)); }

const msa::SheetCel* cel_of_script(msa::Sheet& sheet, std::uint32_t at) {
    for (const Script& script : g_scripts) {
        if (at < script.at || at >= script.end) continue;
        const auto& set = g_sheet.sets.at(script.set);
        const int count = static_cast<int>(set.size()), index = std::clamp((static_cast<int>(at - script.first) - static_cast<int>(kFrameSize)) / static_cast<int>(kFrameSize), 0, count - 1);
        return msa::sheet_cel(sheet, script.set, static_cast<std::size_t>(script.backwards ? count - 1 - index : index));
    }
    return nullptr;
}

bool nobody_left() {
    const std::uint32_t second = msa::second_soldier();
    return (msa::read8(kPlayer + kFlags) & kIsDead) != 0u && (second == 0u || (msa::read8(second + kFlags) & kIsDead) != 0u);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_art || !g_loaded || !of_type(actor)) return false;
    const std::uint32_t function = function_of(actor), step = msa::read16(kSteps), at = msa::read32(msa::read32(actor + kAnimation));
    msa::Sheet& sheet = worn(actor);
    const msa::SheetCel* cel = nullptr;
    if (function >= kCodeFirst && function < kCodeEnd) {
        const std::uint32_t data = msa::read32(actor + kData), mark = msa::read16(data + kDataMark), since = (step - msa::read16(data + kDataSince)) & 0xFFFFu;
        if ((function == kHolds || function == kIsHit) && aims_up(actor) && pose_of(actor) < kOverhead) cel = msa::sheet_cel(sheet, "raise", static_cast<std::size_t>(pose_of(actor)));
        else if (at >= kOurs && at < kOurs + 0x10000u) cel = cel_of_script(sheet, at);
        else if (function == kStands && mark == kLands && since < static_cast<std::uint32_t>(kLandSteps)) cel = msa::sheet_cel(sheet, "jump", 7u + since / 2u);
        else if (g_moves && function == kStands && nobody_left()) cel = msa::sheet_cel(sheet, "laugh", (step / 4u) % 4u == 3u ? 1u : (step / 4u) % 4u);
        if (cel == nullptr) cel = msa::sheet_cel(sheet, actor);
        if (cel == nullptr) return false;
    } else if (function >= kShieldFlies && function < kShieldEnds) {
        cel = msa::sheet_cel(sheet, "shield", (step / 2u) % 8u);
    } else if (function >= kFireStarts && function < kFireEnds) {
        // Six frames, one a step, if the animation is this file's, and the first two in the game's.
        const std::uint32_t soldier = msa::read32(actor + kParent);
        const char* const set = a_soldier(soldier) && up_or_down(soldier) ? (aims_up(soldier) ? "flashup" : "flashdn") : "flash";
        const Script& script = g_scripts[kFlash];
        const std::uint32_t index = at >= script.first + kFrameSize && at < script.end ? (at - script.first) / kFrameSize - 1u : 0u;
        cel = msa::sheet_cel(sheet, set, std::min(index, 5u));
    } else if (function < kShieldStep || function >= kOverlayEnds) {
        return false;
    }
    // With no picture: his shield, which is in his own, and what goes over him.
    if (cel != nullptr) *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

// ----- What he does.

void write_ours() {
    const gba::GbaBus* bus = gbarecomp::active_bus();
    if (bus == nullptr || !g_loaded || kOurs - kRomBase + 0x10000u > bus->rom_size()) return;
    std::uint8_t* const rom = const_cast<std::uint8_t*>(bus->rom_ptr()) + (kOurs - kRomBase);
    std::uint32_t size = 0u;
    const auto put = [rom, &size](std::initializer_list<int> bytes) {
        for (const int byte : bytes) rom[size++] = static_cast<std::uint8_t>(byte);
    };
    for (Script& script : g_scripts) {
        script.at = kOurs + size;
        put({0x10, 2});  // The box he is hit in, the second of his.
        if (script.sounds) put({0x05, 0x49});
        if (script.loops) put({0x02, 0});
        script.first = kOurs + size;
        for (std::size_t frame = 0u; frame < g_sheet.sets.at(script.set).size(); ++frame) put({0x01, 0x04, 0, static_cast<int>(kGameFrame), 0, 0, 0, 0, 0x00, script.wait});
        put({script.loops ? 0x03 : 0x04, 0});
        script.end = kOurs + size;
    }
    size = (size + 3u) & ~3u;
    const auto words = [&put](std::initializer_list<int> values) {
        for (const int value : values) put({value & 0xFF, value >> 8 & 0xFF});
    };
    constexpr int kTilted[kOverhead][4] = {{-28, 8, 20, 42}, {-28, 16, 28, 36}, {-26, 28, 42, 22}};
    for (int pose = 0; pose < kOverhead; ++pose) {
        g_boxes[pose] = kOurs + size;
        words({6, 2, 0, 0, 0, 0, kTilted[pose][0], kTilted[pose][1], kTilted[pose][2], kTilted[pose][3], -32768, -32768, -32768, -32768});
    }
    g_box_up = kOurs + size;
    words({6, 2, 0, 0, 0, 0, -22, 34, 44, 16, -32768, -32768, -32768, -32768});
    g_box_low = kOurs + size;
    words({6, 2, 0, 0, 0, 0, -20, -4, 40, 28, -32768, -32768, -32768, -32768});
    g_reach_up = kOurs + size;
    words({-20, 24, 40, 224});
    g_reach_down = kOurs + size;
    words({-20, -256, 40, 224});
    g_written = true;
}

void give(std::uint32_t actor, std::size_t script) {
    if (msa::read32(msa::read32(actor + kAnimation) + kRecordStart) != g_scripts[script].at) guest_call(kAnimate, actor, g_scripts[script].at, 0x100u);
}

void begins(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!moves(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData);
    const std::uint32_t flags = msa::read8(data + kDataFlags);
    // Nearly all of them stay where they come, and only four in the whole game go after the player. Here all do, and those do not leave their floor.
    write16(data + kDataStays, (flags & kWalks) == 0u ? 1u : 0u);
    write8(data + kDataFlags, flags | kKnowsUpAndDown | kWalks);
    msa::write32(data + kDataMark, 0u);
}

// The game only has the shield there to stand on while he holds it. Who falls on it as it goes up went through, and who fires down from it too.
void hold_up(std::uint32_t actor) {
    guest_call(kStandOn, actor, (msa::read8(actor + kFlip) & kLooksRight) != 0u ? kPlatformRight : kPlatformLeft);
}

bool right_over(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    for (const std::uint32_t soldier : {kPlayer, msa::second_soldier()}) {
        if (soldier == 0u) continue;
        const std::uint32_t theirs = msa::read32(soldier + kBody);
        if (std::abs(s16(theirs + kBodyX) - s16(body + kBodyX)) <= kStraightUp && s16(theirs + kBodyY) - s16(body + kBodyY) >= kOverHim - 4) return true;
    }
    return false;
}

void turn_to(std::uint32_t actor, bool right) {
    const std::uint32_t flip = msa::read8(actor + kFlip);
    write8(actor + kFlip, right ? flip | kLooksRight : flip & ~kLooksRight);
}

// With the shield up: it goes after the player a pose a step, and he with it as they go over him. One that stands on it, or right over him, is overhead.
void follows(std::uint32_t actor) {
    const std::uint32_t data = msa::read32(actor + kData);
    const Seen seen = sees_a_jump(actor, true);
    int wanted = kOverhead;
    if (seen.soldier != 0u && !stood_on(actor)) {
        if (std::abs(seen.side) >= kPassed) turn_to(actor, seen.side > 0);
        const int up = std::max(seen.over + kHead / 2 - kHead, 0), away = std::max(std::abs(seen.side), 1);
        // 35, 55 and 72 degrees over his head.
        wanted = up * 10 < away * 7 ? 0 : up * 10 < away * 14 ? 1 : up * 10 < away * 31 ? 2 : kOverhead;
    } else if (!stood_on(actor) && !right_over(actor)) {
        wanted = 0;  // They are down again.
    }
    const int pose = pose_of(actor);
    write16(data + kDataPose, static_cast<std::uint32_t>(pose + (wanted > pose ? 1 : wanted < pose ? -1 : 0)));
}

// The states with the shield up or low, each at the start of its step, with the soldier in r0.
void raised_step(std::uint32_t pc) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!moves(actor)) return;
    const bool up = aims_up(actor);
    switch (pc) {
        case kRaises:
            give(actor, up ? kTilt : kLower);
            write16(msa::read32(actor + kData) + kDataPose, 0u);
            write16(msa::read32(actor + kData) + kDataGuards, msa::read16(kSteps));
            if (up) hold_up(actor);
            break;
        case kHolds:
            if (up) follows(actor);
            give(actor, !up ? kLow : stood_on(actor) ? kHeld : kHigh);
            break;
        case kPutsBack: give(actor, !up ? kLowerBack : pose_of(actor) == 0 ? kTilt : kRaiseBack); break;
        case kAims: give(actor, up ? kAimUp : kAimDown); break;
        case kShot: give(actor, up ? kShootUp : kShootDown); break;
        case kAimEnds: give(actor, up ? kAimUpBack : kAimDownBack); break;
        case kIsHit:
            if (up) follows(actor);
            give(actor, up ? kHitUp : kHitDown);
            if (up) hold_up(actor);
            break;
        default: break;
    }
}

// How far under his feet there is air again, or 0 with the floor too thick.
int under_floor(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const int x = s16(body + kBodyX) + ((msa::read8(actor + kFlip) & kLooksRight) != 0u ? -kDownX : kDownX), y = s16(body + kBodyY);
    for (int down = 1; down <= kThinFloor; ++down) {
        if (msa::map_flags_at(x, y - down) == 0u && msa::map_flags_at(x, y - down - 8) == 0u && down > 4) return down + 2;
    }
    return 0;
}

// The shot up or down, as 0x08047638 and 0x08047688 have it, from the gun's end.
void shoots(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!moves(actor)) return;
    const bool up = aims_up(actor);
    const std::uint32_t fire = guest_call(kMakeActor, actor, kFireStarts | 1u, 0x30u);
    guest_call(kPlaceChild, actor, fire, 0u, 0u);
    write16(fire + kType, msa::read16(actor + kType));
    const std::uint32_t bullet = guest_call(kMakeActor, actor, up ? kBulletUp : kBulletDown, 0x20u);
    guest_call(kPlaceChild, actor, bullet, static_cast<std::uint32_t>(up ? kUpX : kDownX), static_cast<std::uint32_t>(up ? kUpY : -under_floor(actor)));
    write8(msa::read32(bullet + kData) + kDataFlags, msa::read8(msa::read32(actor + kData) + kDataFlags));
}

void fires(std::uint32_t) {
    const std::uint32_t fire = g_cpu.R[0];
    if (g_art && g_written && of_type(fire)) give(fire, kFlash);
}

// Whether he puts the shield up or low, as the game chooses it, but low only where the shot can get through.
bool chooses(std::uint32_t, ArmCpuState* cpu) {
    static bool inside = false;
    const std::uint32_t actor = cpu->R[0];
    if (inside || !moves(actor)) return false;
    inside = true;
    bool yes = guest_call(kChooses, actor) != 0u;
    inside = false;
    if (sees_a_jump(actor, false).soldier != 0u) {
        yes = true;
        const std::uint32_t data = msa::read32(actor + kData);
        write8(data + kDataFlags, msa::read8(data + kDataFlags) | kUp);
    }
    cpu->R[0] = yes && (aims_up(actor) || under_floor(actor) != 0) ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// Whether the player is still over or under him: the game gives 4 to each side, and he would put the shield down at each step the player takes on it.
bool still_there(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!moves(actor)) return false;
    const bool up = aims_up(actor);
    const std::uint32_t out = cpu->R[13] - 8u;
    ArmCpuState& now = g_cpu;
    now.R[13] -= 16u;
    const bool there = (up && (stood_on(actor) || sees_a_jump(actor, true).soldier != 0u)) || guest_call(kPlayerInBox, actor, out, up ? g_reach_up : g_reach_down) == 0u;
    now.R[13] += 16u;
    cpu->R[0] = there ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// With the player on the shield he has both hands on it, and he covers himself for a while first.
bool can_shoot(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!moves(actor)) return false;
    const std::uint32_t guarded = (msa::read16(kSteps) - msa::read16(msa::read32(actor + kData) + kDataGuards)) & 0xFFFFu;
    // And up he only fires straight up.
    const std::uint32_t soldier = msa::target_of(actor), body = msa::read32((soldier != 0u ? soldier : kPlayer) + kBody);
    const bool ahead = aims_up(actor) && (pose_of(actor) < kOverhead || std::abs(s16(body + kBodyX) - s16(msa::read32(actor + kBody) + kBodyX)) > kStraightUp);
    if (!stood_on(actor) && !ahead && guarded >= static_cast<std::uint32_t>(kGuardSteps)) return false;
    cpu->R[0] = 0u;
    msa::guest_return(cpu);
    return true;
}

bool gun_is_out(std::uint32_t soldier) {
    const std::uint32_t function = function_of(soldier), at = msa::read32(msa::read32(soldier + kAnimation));
    return function == kFiresAhead || (function == kDraws && at == kDrawn) || (function == kPutsAway && at <= kStillOut);
}

// The shield takes the hits where it is: up, low, or nowhere while he aims and fires with it aside. In the middle of its step, with the shield in r5: its
// animation has just put its own box, as it does at each step, and what comes next is the test.
void shield_step(std::uint32_t) {
    const std::uint32_t shield = g_cpu.R[5];
    if (msa::actor_number(shield) < 0) return;
    const std::uint32_t soldier = msa::read32(shield + kParent), now = msa::read32(shield + kHitBox), function = function_of(soldier);
    if (a_soldier(soldier) && moves(soldier) && up_or_down(soldier)) {
        const bool aside = function >= kAimStarts && function < kAimEnds + 0x40u;
        const int pose = function == kHolds || function == kIsHit ? pose_of(soldier) : function == kRaises ? 0 : kOverhead;
        msa::write32(shield + kHitBox, aside ? 0u : !aims_up(soldier) ? g_box_low : pose < kOverhead ? g_boxes[pose] : g_box_up);
    } else if (a_soldier(soldier) && moves(soldier) && gun_is_out(soldier)) {
        msa::write32(shield + kHitBox, 0u);
    } else if (now == 0u || now >= kOurs) {
        msa::write32(shield + kHitBox, kShieldBox);
    }
}

// What comes at the shield from its side stops there: a shot's box is tall, and by the side of his the shield is ahead of him, but up or low it is right
// next to him, and the same shot found both at once. 0x0805DB08(attacker, target), with the damage on the stack at +4.
bool stopped(std::uint32_t attacker, std::uint32_t soldier) {
    if (msa::actor_number(soldier) < 0 || !moves(soldier) || !a_soldier(soldier) || msa::is_copter(attacker)) return false;  // No shield stops the Slug Copter's rotor.
    const std::uint32_t function = function_of(soldier);
    if (function != kRaises && function != kHolds && function != kPutsBack && function != kIsHit) return false;
    const int from = s16(msa::read32(attacker + kBody) + kBodyY) - s16(msa::read32(soldier + kBody) + kBodyY);
    const int side = s16(msa::read32(attacker + kBody) + kBodyX) - s16(msa::read32(soldier + kBody) + kBodyX);
    const bool in_front = pose_of(soldier) < kOverhead && (side > 0) == ((msa::read8(soldier + kFlip) & kLooksRight) != 0u);
    return aims_up(soldier) ? from > kOverHim || in_front : from < kUnderHim;
}

void is_hit(std::uint32_t) {
    if (stopped(g_cpu.R[0], g_cpu.R[1])) msa::write32(g_cpu.R[13] + 4u, 0u);
}

// The height of a floor near a place, over a soldier's feet, with room for him and not over what a jump gets to, or 0.
int floor_over(int x, int y, int least) {
    for (int rise = least; rise <= kHighest; ++rise) {
        if (msa::map_solid(x, y + rise - 1) && !msa::map_solid(x, y + rise) && msa::map_flags_at(x, y + rise + 12) == 0u && msa::map_flags_at(x, y + rise + kTall) == 0u) return rise;
    }
    return 0;
}

// Running, stopping, turning or going back, in place of that step: a player that jumps near him stops all of it.
bool looks_up(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!moves(actor) || sees_a_jump(actor, false).soldier == 0u) return false;
    const std::uint32_t data = msa::read32(actor + kData);
    write8(data + kDataFlags, msa::read8(data + kDataFlags) | kUp);
    msa::write32(actor + kState, kGuards | 1u);
    msa::guest_return(cpu);
    return true;
}

// Running, in place of that step if he jumps: the rest of it would stop him.
bool runs(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!moves(actor) || (msa::read8(actor + kFlip) & kOnGround) == 0u) return false;
    if (looks_up(0u, cpu)) return true;
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody), step = msa::read16(kSteps);
    if (msa::read16(data + kDataMark) != 0u && ((step - msa::read16(data + kDataSince)) & 0xFFFFu) < static_cast<std::uint32_t>(kJumpAgain)) return false;
    const int x = s16(body + kBodyX), y = s16(body + kBodyY), way = (msa::read8(actor + kFlip) & kLooksRight) != 0u ? 1 : -1;
    int rise = 0, side = 0;
    if ((msa::read8(actor + kFlags) & kStopped) != 0u) {
        for (int ahead = 8; ahead <= 24 && rise == 0; ahead += 4) rise = floor_over(x + way * ahead, y, 6);
        side = way * kJumpSide;
    } else {
        const std::uint32_t goes_for = msa::target_of(actor), soldier = goes_for != 0u ? goes_for : kPlayer, player = msa::read32(soldier + kBody);
        const int over = s16(player + kBodyY) - y;
        if (over >= kLowest && over <= kHighest + 8 && std::abs(s16(player + kBodyX) - x) < 96 && (msa::read8(soldier + kFlip) & kOnGround) != 0u) rise = floor_over(x, y, kLowest);
        side = way * kJumpSide / 4;
    }
    if (rise == 0) {
        // The end of his floor: he stops, and does not try again for a while. A step down is part of it.
        const bool ends = msa::read16(data + kDataStays) != 0u && [x, y, way] {
            for (int down = -6; down <= kStepDown; ++down) {
                if (msa::map_solid(x + way * kAheadOfHim, y - down - 1)) return false;
            }
            return true;
        }();
        if (!ends) return false;
        write8(data + kDataWaits, kWaitsAtTheEnd);
        msa::write32(actor + kState, kRunEnds | 1u);
        msa::guest_return(cpu);
        return true;
    }
    if (g_log) std::fprintf(stderr, "[shields] step %u actor %08X jumps %d rows at %d,%d\n", step, actor, rise, x, y);
    write16(data + kDataMark, kJumps);
    write16(data + kDataSince, step);
    msa::write32(actor + kState, kFallStarts | 1u);
    // The speeds wait in his own, which the fall's start does not touch: up for the rise and some more, against half a pixel a step of fall.
    msa::write32(body + kBodySpeedX, static_cast<std::uint32_t>(side));
    msa::write32(body + kBodySpeedY, static_cast<std::uint32_t>(static_cast<int>(std::sqrt(static_cast<double>(rise + 8)) * 65536.0)));
    msa::guest_return(cpu);
    return true;
}

// In the air with a jump: the way on, again after what stopped him.
void falls(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!moves(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody);
    if (msa::read16(data + kDataMark) != kJumps) return;
    if (msa::read32(body + kBodySpeedX) == 0u) msa::write32(body + kBodySpeedX, static_cast<std::uint32_t>((msa::read8(actor + kFlip) & kLooksRight) != 0u ? kJumpSide : -kJumpSide));
}

void stands(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!moves(actor)) return;
    const std::uint32_t data = msa::read32(actor + kData);
    // He turns around at once: the game has him wait half a second with the player behind him.
    write8(data + kDataTurn, 0xEu);
    if (msa::read16(data + kDataMark) != kJumps) return;
    write16(data + kDataMark, kLands);
    write16(data + kDataSince, msa::read16(kSteps));
}

void log_state(std::uint32_t pc) {
    static std::unordered_map<std::uint32_t, std::uint32_t> last;
    const std::uint32_t actor = g_cpu.R[0];
    if (last[actor] == pc) return;
    last[actor] = pc;
    const std::uint32_t body = msa::read32(actor + kBody);
    std::fprintf(stderr, "[shields] step %u actor %08X state %08X at %d,%d flags %02X%s\n", msa::read16(kSteps), actor, pc, s16(body + kBodyX), s16(body + kBodyY),
                 msa::read8(msa::read32(actor + kData) + kDataFlags), stood_on(actor) ? ", stood on" : "");
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_written) write_ours();
}

void art_install() {
    g_log = std::getenv("MSA_SHIELD_LOG") != nullptr;
    g_loaded = msa::load_sheet("shields.bin", kPalette, {"lower", "low", "lowhit", "downaim", "down", "raise", "tilt", "high", "hold", "upaim", "up", "laugh", "shield", "jump", "flash", "flashup", "flashdn"}, &g_sheet);
    if (!g_loaded) return;
    msa::actor_art(art);
    msa::before(kFire, fires);
}

void moves_install() {
    msa::before(kBegins, begins);
    for (const std::uint32_t step : {kRaises, kHolds, kPutsBack, kAims, kShot, kAimEnds, kIsHit}) msa::before(step, raised_step);
    msa::before(kShoots, shoots);
    msa::before(kShieldBoxed, shield_step);
    msa::before(kDamage, is_hit);
    msa::replace("shields_run", kRuns, runs);
    msa::before(kFalls, falls);
    msa::before(kStands, stands);
    msa::replace("shields_turn", kTurns, looks_up);
    msa::replace("shields_stop", kRunStops, looks_up);
    msa::replace("shields_back", kGoesBack, looks_up);
    msa::replace("shields_choose", kChooses, chooses);
    msa::replace("shields_still_there", kStillThere, still_there);
    msa::replace("shields_can_shoot", kCanShoot, can_shoot);
    if (std::getenv("MSA_SHIELD_LOG") != nullptr) {
        for (const std::uint32_t step : {kStands, kRuns, kFalls, kRaises, kHolds, kPutsBack, kAims, kShot, kAimEnds, kIsHit, 0x08044718u, 0x080447B0u, 0x08044884u, 0x0804490Cu, 0x080449BCu, 0x08044A44u, 0x08044AC0u, 0x08044B74u, 0x08044C1Cu, 0x08044548u}) msa::before(step, log_state);
    }
}

void art_changed(bool on) { g_art = on; }
void moves_changed(bool on) { g_moves = on; }

}  // namespace

MSA_LIVE_FEATURE(shield_art, "shield_art", nullptr, art_install, frame, art_changed);
bool msa::arcade_enemies() { return g_moves; }
bool msa::shield_stops(std::uint32_t attacker, std::uint32_t soldier) { return stopped(attacker, soldier); }

MSA_LIVE_FEATURE(arcade_enemies, "arcade_enemies", nullptr, moves_install, nullptr, moves_changed);
