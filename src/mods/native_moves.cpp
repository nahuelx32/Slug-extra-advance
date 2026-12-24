// What the natives of Mission 3 and the Dungeon do, less passive than on the GBA (the player's mark of 2026-12-24). Goes with the modes' rule "Arcade enemies"
// (msa::arcade_enemies, from shields.cpp). See CLAUDE.md, "The natives' moves".
//
// The game has them attack each time a count of theirs runs out, wherever they are, and only inside the GBA's picture. So one past its sides, where the wider
// view shows it, stood there for good; one with an axe struck the air at 55 pixels and then waited for up to five seconds; and one on a ledge, kept there by
// walls that are only for enemies, hopped on the spot over a soldier who stood under it. Here:
//
// - The picture is what the view shows, and one that waits half out of it comes in.
// - One with an axe whose time has come runs at the soldier, and strikes once they are in reach.
// - One over the soldier goes to the end of its ledge and drops, where there is a floor to drop to. The walls on its ledge do not stop it, and those further
//   down do, as they are what keeps it out of the pits.
// - One that hops and gets nowhere stands its ground for a while, and is ready to attack sooner.
//
// Nothing else of them changes: their life, what they throw, how they guard and die. What it keeps is in their data, so states bring it.
// MSA_NATIVES_LOG=1 prints what each one goes on to do.
#include "mods.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kFlip = 0x27u, kBody = 0xA4u, kLife = 0xA8u, kDeadByte = 0xBCu, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kLooksRight = 1u, kIsDead = 0x80u, kFirstType = 0x71u, kLastType = 0x73u;
// In their data: how far the soldier can be before it runs after them, the count to its next attack, what it saw this step (0x08062E48), what it holds, and
// which soldier it goes for, under 0 with none.
constexpr std::uint32_t kWait = 0x1Cu, kSees = 0xEu, kHolds = 0x20u, kGoesFor = 0x29u, kInThePicture = 8u, kAxe = 0u;
// This file's, also in their data: what it is up to, for how many steps more, where it hopped from, and how long someone has been under it.
constexpr std::uint32_t kUpTo = 0x60u, kLeft = 0x62u, kHoppedFrom = 0x64u, kUnder = 0x66u;
enum UpTo : std::uint32_t { kNothing, kCharges = 0xA5E1u, kDropsLeft = 0xA5E2u, kDropsRight = 0xA5E3u, kStandsItsGround = 0xA5E4u, kComesIn = 0xA5E5u };

// Where 0x08062E48, what one sees, has worked out whether it is in the picture, with its data in r6 and the actor in r7; and the end of every step of theirs,
// with what comes next already in its state, and who called it in r14.
constexpr std::uint32_t kPictureTested = 0x08062F58u, kStepEnds = 0x08062CFCu;
constexpr std::uint32_t kAfterStanding = 0x08063171u, kAfterStandingWithAxe = 0x08063287u, kAfterRunning = 0x0806347Fu, kAfterRunningBack = 0x080635DFu, kAfterStopping = 0x0806365Fu, kAfterLanding = 0x080636C9u;
constexpr std::uint32_t kStands = 0x08063069u, kStandsWithAxe = 0x080631C1u, kRuns = 0x080633C1u, kStartsToRun = 0x08063351u, kStartsBack = 0x08063495u, kStopsRunning = 0x080635F1u, kFalls = 0x0806329Du,
                        kJumps = 0x080636D9u, kAttacks = 0x08063B35u, kTurnsAndRuns = 0x08063339u;
// A move along a floor, once it has started (0x0800FE40, with the actor in r4), and the byte that has the walls only for enemies count for nothing.
constexpr std::uint32_t kMovesOnFloor = 0x0800FE48u, kNoEnemyWalls = 0x030044F8u;

constexpr int kFromTheSide = 8, kWellIn = 28;  // Pixels inside the view. The game asks for 16 of the GBA's picture.
constexpr int kReach = 34, kReachUp = 64, kReachDown = 36;  // The axe's box goes 33 ahead and 43 up (0x083CBDC8), and it falls 11 steps after it starts. It goes for who is higher too.
constexpr int kMostWait = 70, kChargeLasts = 60, kAfterAMiss = 40, kGroundLasts = 60;
constexpr int kLowerBy = 32, kDropsNear = 200, kThinks = 36, kThinksMore = 36, kDropLasts = 110;
constexpr int kLedgeReach = 176, kStep = 4, kStepHeight = 9, kDeepest = 240;
constexpr double kDropSpeed = 2.5, kDropGains = 0.5;  // As they fall (0x080632D8): some 0.5 a step, and as fast sideways as they ran.

bool g_log = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

std::uint32_t data_of(std::uint32_t actor) { return msa::read32(actor + kData); }
int x_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyX); }
int y_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyY); }

bool is_native(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t type = msa::read16(actor + kType);
    return type >= kFirstType && type <= kLastType;
}

void goes_on_to(std::uint32_t native, std::uint32_t state, const char* why) {
    msa::write32(native + kState, state);
    if (g_log && why != nullptr) std::fprintf(stderr, "[natives] step %u: %08X at %d,%d %s\n", msa::read16(kSteps), native, x_of(native), y_of(native), why);
}

void is_up_to(std::uint32_t native, UpTo what, int steps) {
    write16(data_of(native) + kUpTo, what);
    write16(data_of(native) + kLeft, static_cast<std::uint32_t>(steps));
}

// Whoever it goes for: the nearer one, and the height of the ground they last stood on, so that a jump does not count. False with nobody.
bool target_of(std::uint32_t native, int* x, int* ground) {
    bool found = false;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = msa::soldier_playing(who);
        if (soldier == 0u || (found && std::abs(x_of(soldier) - x_of(native)) >= std::abs(*x - x_of(native)))) continue;
        *x = x_of(soldier), *ground = msa::soldier_ground(who), found = true;
    }
    return found;
}

// The floor of a column near a height, by how far up or down. False with none.
bool floor_near(int x, int y, int* floor) {
    for (int away = 0; away <= kStepHeight; ++away) {
        for (const int at : {y + away, y - away}) {
            if (!msa::map_solid(x, at) && msa::map_solid(x, at - 1)) return *floor = at, true;
        }
    }
    return false;
}

// A wall that is only for enemies between a column and the next, for who goes to a side: it lets them into its tile, and not out of it.
bool enemy_wall(int from, int to, int y, int way) {
    if (from >> 3 == to >> 3) return false;
    const std::uint32_t word = msa::map_flags_at(from, y), shape = word & 0xFFu;
    return word >> 8 == 0x81u && (way > 0 ? shape == 0xCAu || shape == 0xC9u : shape == 0xCBu || shape == 0xC8u);
}

// Where one that runs off its ledge to a side lands. False if there is a wall in its way, no end near, or a pit.
bool lands(std::uint32_t native, int way, int* land_x, int* land_y) {
    int x = x_of(native), y = y_of(native), floor = 0;
    const int first = x;
    for (;; x += way * kStep) {
        if (std::abs(x - first) > kLedgeReach || msa::map_solid(x, y + 20)) return false;
        if (!floor_near(x, y, &floor)) break;
        y = floor;
    }
    const int ledge = y;
    double along = x, height = y, down = 0.0;
    while (ledge - height < kDeepest && height > kStepHeight) {
        const int next = static_cast<int>(along + way * kDropSpeed);
        if (!msa::map_solid(next, static_cast<int>(height) + 12) && !(height < ledge - 8 && enemy_wall(static_cast<int>(along), next, static_cast<int>(height) + 4, way))) along += way * kDropSpeed;
        down += kDropGains;
        for (double fallen = 0.0; fallen < down; fallen += 1.0) {
            height -= 1.0;
            if (msa::map_solid(static_cast<int>(along), static_cast<int>(height) - 1)) return *land_x = static_cast<int>(along), *land_y = static_cast<int>(height), ledge - height >= kLowerBy / 2;
        }
    }
    return false;
}

// Over a soldier for a while: off its ledge, by the end that leaves it nearer to them.
bool drops(std::uint32_t native) {
    const std::uint32_t data = data_of(native);
    int x = 0, ground = 0;
    if (!target_of(native, &x, &ground) || y_of(native) - ground < kLowerBy || std::abs(x - x_of(native)) > kDropsNear || (msa::read16(data + kSees) & kInThePicture) == 0u) return write16(data + kUnder, 0u), false;
    const int under = msa::read16(data + kUnder) + 1;
    write16(data + kUnder, static_cast<std::uint32_t>(under));
    if (under < kThinks + (native >> 4 & 0xFFu) * 37u % kThinksMore) return false;
    write16(data + kUnder, 0u);
    int best = 0, best_x = 0, best_y = 0;
    for (const int way : {-1, 1}) {
        int land_x = 0, land_y = 0;
        if (lands(native, way, &land_x, &land_y) && land_y >= ground - kLowerBy && (best == 0 || std::abs(land_x - x) < std::abs(best_x - x))) best = way, best_x = land_x, best_y = land_y;
    }
    if (best == 0) return false;
    is_up_to(native, best > 0 ? kDropsRight : kDropsLeft, kDropLasts);
    write8(native + kFlip, (msa::read8(native + kFlip) & ~kLooksRight) | (best > 0 ? kLooksRight : 0u));
    goes_on_to(native, kStartsToRun, "goes down");
    if (g_log) std::fprintf(stderr, "[natives]   to the %s, for %d,%d\n", best > 0 ? "right" : "left", best_x, best_y);
    return true;
}

// Near enough for the axe, to where it looks, and whether it is worth going there.
bool in_reach(std::uint32_t native, int x) {
    const int ahead = (x - x_of(native)) * ((msa::read8(native + kFlip) & kLooksRight) != 0u ? 1 : -1);
    return ahead >= -8 && ahead <= kReach;
}
bool gets_to(std::uint32_t native, int ground) { return ground - y_of(native) <= kReachUp && y_of(native) - ground <= kReachDown; }

bool in_view(int x, int inside) {
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    return x >= left + inside && x < right - inside;
}

std::uint32_t run_to(std::uint32_t native, int x) { return (x > x_of(native)) == ((msa::read8(native + kFlip) & kLooksRight) != 0u) ? kStartsToRun : kTurnsAndRuns; }

void stood(std::uint32_t native, std::uint32_t standing) {
    const std::uint32_t data = data_of(native), next = msa::read32(native + kState), up_to = msa::read16(data + kUpTo);
    if (next == kFalls) return;
    if (msa::read16(data + kWait) > kMostWait) write16(data + kWait, kMostWait);
    if (up_to == kStandsItsGround) {
        const int left = msa::read16(data + kLeft) - 1;
        write16(data + kLeft, static_cast<std::uint32_t>(std::max(left, 0)));
        if (left <= 0) is_up_to(native, kNothing, 0);
        if (msa::read16(data + kWait) > 1u) write16(data + kWait, msa::read16(data + kWait) - 1u);
    }
    if (next != kAttacks && drops(native)) return;
    int x = 0, ground = 0;
    if (up_to != kStandsItsGround && target_of(native, &x, &ground) && gets_to(native, ground)) {
        if (next == kAttacks && msa::read16(data + kHolds) == kAxe && !in_reach(native, x)) {
            is_up_to(native, kCharges, kChargeLasts);
            return goes_on_to(native, run_to(native, x), "runs at the soldier");
        }
        // Its count is over and it is out of the view, or nearly.
        if (next == standing && msa::read16(data + kWait) == 0u && !in_view(x_of(native), kFromTheSide)) {
            is_up_to(native, kComesIn, kChargeLasts);
            return goes_on_to(native, run_to(native, x), "comes in");
        }
    }
    if (up_to == kStandsItsGround && (next == kStartsToRun || next == kStartsBack || next == kJumps)) msa::write32(native + kState, standing);
}

void ran(std::uint32_t native) {
    const std::uint32_t data = data_of(native), next = msa::read32(native + kState), up_to = msa::read16(data + kUpTo);
    if (up_to < kCharges || up_to > kComesIn || up_to == kStandsItsGround) return;
    const int left = msa::read16(data + kLeft) - 1;
    write16(data + kLeft, static_cast<std::uint32_t>(std::max(left, 0)));
    if (up_to == kDropsLeft || up_to == kDropsRight) {
        if (next == kFalls || next == kJumps || left <= 0) return is_up_to(native, next == kFalls ? kNothing : kStandsItsGround, next == kFalls ? 0 : kGroundLasts);  // At the end, or something else holds it.
        return msa::write32(native + kState, kRuns);  // Whatever it sees.
    }
    int x = 0, ground = 0;
    const bool someone = target_of(native, &x, &ground), comes_in = up_to == kComesIn;
    if (someone && !comes_in && in_reach(native, x)) return is_up_to(native, kNothing, 0), goes_on_to(native, kAttacks, "is in reach");
    if (comes_in && in_view(x_of(native), kWellIn)) return is_up_to(native, kNothing, 0), goes_on_to(native, kStopsRunning, nullptr);
    if (!someone || left <= 0) {
        is_up_to(native, kNothing, 0);
        write16(data + kWait, kAfterAMiss);
        return goes_on_to(native, kStopsRunning, "gives up");
    }
    if (next != kStopsRunning) return;
    // It would stop near, or at an edge, which it jumps from as the game has it do after someone far.
    msa::write32(native + kState, (msa::read16(data + kSees) & 0x80u) != 0u ? kJumps : kRuns);
}

void step_ends(std::uint32_t) {
    const std::uint32_t native = g_cpu.R[0], from = g_cpu.R[14] | 1u;
    if (!msa::arcade_enemies() || !is_native(native) || (msa::read8(native + kDeadByte) & kIsDead) != 0u) return;
    const std::uint32_t data = data_of(native);
    if ((msa::read8(data + kGoesFor) & 0x80u) != 0u) return;  // Nobody: it laughs.
    if (from == kAfterStanding || from == kAfterStandingWithAxe) return stood(native, from == kAfterStanding ? kStands : kStandsWithAxe);
    if (from == kAfterRunning || from == kAfterRunningBack || from == kAfterStopping) {
        const std::uint32_t up_to = msa::read16(data + kUpTo), next = msa::read32(native + kState);
        if ((up_to == kNothing || up_to == kStandsItsGround) && next != kFalls && drops(native)) return;
        return from == kAfterRunning ? ran(native) : void();
    }
    if (from == kAfterLanding && msa::read16(data + kUpTo) != kStandsItsGround) {
        // Where it was the last time it landed too: it gets nowhere.
        const std::uint32_t here = static_cast<std::uint32_t>(x_of(native)) & 0xFFFFu, next = msa::read32(native + kState);
        if (next != 0x08063031u) return;
        if (msa::read16(data + kHoppedFrom) == here) is_up_to(native, kStandsItsGround, kGroundLasts);
        write16(data + kHoppedFrom, here);
    }
}

void picture_tested(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6], native = g_cpu.R[7];
    if (!msa::arcade_enemies() || !is_native(native) || data != data_of(native)) return;
    if (in_view(x_of(native), kFromTheSide)) write16(data + kSees, msa::read16(data + kSees) | kInThePicture);
}

void moves_on_floor(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[4];
    if (!is_native(actor) || !msa::arcade_enemies()) return;
    const std::uint32_t up_to = msa::read16(data_of(actor) + kUpTo);
    if (up_to == kDropsLeft || up_to == kDropsRight) write8(kNoEnemyWalls, 0xFFu);
}

void install() {
    g_log = std::getenv("MSA_NATIVES_LOG") != nullptr;
    msa::before(kPictureTested, picture_tested);
    msa::before(kStepEnds, step_ends);
    msa::before(kMovesOnFloor, moves_on_floor);
}

}  // namespace

MSA_FEATURE(native_moves, "native_moves", nullptr, install, nullptr);
