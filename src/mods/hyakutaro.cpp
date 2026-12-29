// Hyakutaro, the prisoner who goes with who freed him and fights, as in the arcade: feature hyakutaro, not in settings.ini, so on. Only spawns.txt brings him. All of it is measured in
// the player's clip of Metal Slug 2 of 2026-12-28, 30 pictures a second, one for each step of this game. See CLAUDE.md, "Hyakutaro".
//
// The ROM has nearly all of the arcade's code for him, down to numbers that are for a screen of 320 and not of 240, but no level calls it, and it was left half done:
// - His pictures look to the other side than the rest of the game's, so that what he throws left from behind him, and what is right in front of him was looked for at his back.
// - He threw at the first thing that takes a hit, as the leaves of the scenery, with soldiers in front of him. Now at the nearest enemy that is in the view, and with none at what holds
//   something, as in the arcade.
// - What he throws came 10 steps after the light it comes with, and he did it every 28 steps. The arcade's leaves with the light, on step 42 of 54.
// - His kick is there, its test (0x080516D8) and its hit (0x080518B0), and nothing asks for either. It goes to a soldier who is next to him, on either side.
// - He goes back into the picture when he is under 64 from its left side: the canvas's, here.
// The way it flies is the ROM's, which is the arcade's to the pixel: 16 a step, turning a 32nd of a turn a step to who it is for, for 15 steps.
//
// What he does is in his data from 0x60 on, and in his ball's from 0x40, so states bring it. His pictures are prisoners.cpp's, which asks here for the ones that go by a step.
// MSA_HYAKUTARO_LOG=1 prints whom he goes for, each throw and each kick.
#include "mods.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <unordered_map>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_arm.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kState = 8u, kFlip = 0x27u, kSide = 0xB6u, kBody = 0xA4u, kBox = 0xACu, kFlags = 0xBCu, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kIsDead = 0x80u, kLooksLeft = 1u;
constexpr std::uint32_t kSteps = 0x03002B00u, kCameraY = 0x0300443Eu, kReturnsHere = 0xFFFFFFF0u;

// His states and the game's functions for them.
constexpr std::uint32_t kStandStarts = 0x08050FD1u, kStands = 0x08050FFDu, kWalkStarts = 0x08051055u, kWalks = 0x080510A5u, kGoesInStarts = 0x080510E5u, kGoesIn = 0x0805115Du, kTurns = 0x080511CDu;
constexpr std::uint32_t kAttackStarts = 0x080511F4u, kAttacks = 0x08051230u, kTurnsAround = 0x080511B0u, kEndOfAttack = 0x08051288u;
constexpr std::uint32_t kAims = 0x0805170Cu, kFriendIsFar = 0x08051740u, kFriendIsNear = 0x08051780u, kOutOfPlace = 0x080517C0u, kOutOfPicture = 0x080517F0u;
constexpr std::uint32_t kBallStarts = 0x080514A5u, kBallTurns = 0x08051568u, kBallGoes = 0x08051610u, kBallEnds = 0x08051659u, kSpeedOfBall = 0x08051694u, kAngleOf = 0x0802C358u;
constexpr std::uint32_t kStops = 0x080074F8u, kFalls = 0x0800FB98u, kAnimates = 0x0801162Cu, kStartsAnimation = 0x080115BCu, kNew = 0x080041E0u, kPutAt = 0x0800750Cu, kHitTest = 0x0805E018u, kIsOver = 0x08009804u;
constexpr std::uint32_t kLastState = 0x080514A0u, kFirstState = 0x08050F94u;

// In his data: whom he goes for, his friend, and ours: the mark, the step of what he does, and what he has thrown at that is no enemy, with how many times.
constexpr std::uint32_t kTarget = 0u, kFriend = 8u, kThankedWho = 0x2Du, kMark = 0x60u, kStep = 0x62u, kThing = 0x64u, kThrown = 0x68u, kStoppedAt = 0x6Au, kLastX = 0x6Cu, kStopped = 0x6Eu, kThrows = 0x4A01u, kKicks = 0x4A02u;
// In what he throws: whom it is for, which way it leaves, in 32nds, and ours.
constexpr std::uint32_t kBallWay = 0x18u, kBallFor = 0x40u, kBallMark = 0x44u, kBallBorn = 0x46u, kIsBall = 0x4A03u, kBallAngle = 0x16u, kBallTurnsLeft = 0x14u;

// The hits: what he throws, what is right there as he throws, and his kick, which the arcade has as the knife's.
constexpr std::uint32_t kBallHits = 0x083CBA94u, kFlashHits = 0x080A0E88u, kKickHits = 0x080A0E58u;

// The two attacks, as commands of an animation for the GBA's frames, where the ROM has nothing, in halves of a step. 05 65 is his voice. For the kick the GBA has no frames.
constexpr std::uint32_t kOurs = 0x087ED000u, kRomBase = 0x08000000u;
constexpr int kThrowSteps = 54, kLeavesAt = 42, kKickSteps = 21, kKickFrom = 13, kKickTo = 16;
struct Wait {
    int frame, halves;
};
constexpr Wait kThrow[] = {{0x34, 8}, {0x35, 8}, {0x36, 8}, {0x37, 8}, {0x38, 4}, {0x39, 48}, {-0x65, 0}, {0x3A, 4}, {0x3B, 4}, {0x3C, 4}, {0x3D, 4}, {0x42, 8}};
constexpr Wait kKick[] = {{-0x65, 0}, {0x34, 14}, {0x35, 28}};

constexpr int kFromLeft = 64, kToLeft = 288, kFar = 40, kNear = 23;  // The arcade's, from the picture's left side.
constexpr int kKickReach = 28, kKickHeight = 20, kKickLeast = 4;
constexpr int kAhead = 56, kUp = 20, kBehindCosts = 48, kInView = 6, kMostAtThing = 24, kViewRows = 224, kStoppedNear = 8;
constexpr int kOverThing = 10, kTurnsBy = 8, kTurnSteps = 15, kFlight = 22, kHitsWide = 15, kHitsTall = 13, kUnreachedCosts = 400;
constexpr double kPace = 16.0;
constexpr std::uint32_t kStoppedFor = 4u, kGoesInLeft = 0x14u;  // Steps in one place, walking, and in his data those left of the 20.
constexpr std::uint32_t kHiddenPlace = 0x0805AB25u, kBossCodeFirst = 0x08064288u, kBossCodeEnd = 0x080705F0u;

bool g_log = false, g_written = false;
std::uint32_t g_throw = 0u, g_kick = 0u;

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
int x_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyX); }
int y_of(std::uint32_t actor) { return s16(msa::read32(actor + kBody) + kBodyY); }
bool looks_left(std::uint32_t actor) { return (msa::read8(actor + kFlip) & kLooksLeft) != 0u; }
bool is_him(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    return msa::actor_number(actor) >= 0 && state >= kFirstState && state < kLastState;
}

// ----- Whom he goes for.
enum class Is { Nothing, Enemy, Thing };

Is what_is(std::uint32_t actor) {
    const std::uint32_t box = msa::read32(actor + kBox), type = msa::read16(actor + 4u), state = msa::read32(actor + kState);
    if (box == 0u || (msa::read8(actor + kFlags) & kIsDead) != 0u) return Is::Nothing;
    const std::uint32_t made_of = msa::read16(box);  // 0 is nothing that a shot stops at, and 4 a shot itself.
    if (made_of == 0u || made_of == 4u || msa::shot_of_a_sub(actor)) return Is::Nothing;
    if (state == kHiddenPlace || type == 0x69u || type == 0x6Au) return Is::Thing;  // What holds something unseen, whatever it holds, a crate and a trunk.
    const bool enemy = (type >= 0x08u && type <= 0x5Bu) || (type >= 0x71u && type <= 0x7Fu) || (type >= 0xC8u && type <= 0xCEu) || type == 0xD2u;
    return enemy || (state >= kBossCodeFirst && state < kBossCodeEnd) ? Is::Enemy : Is::Nothing;
}

bool in_view(int x, int y) {
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    const int top = s16(kCameraY) + 160 + gba::g_ws_native_view_top;
    return x >= left + kInView && x < right - kInView && y < top && y > top - kViewRows;
}

// How far over its place what he throws goes for: a soldier's chest, as in the ROM, and the middle of what holds something, whose box is all around its place.
int aimed_over(std::uint32_t target) { return msa::read32(target + kState) == kHiddenPlace ? 0 : what_is(target) == Is::Thing ? kOverThing : kUp; }

// Whether what he throws gets to a place, by the sums that move it: it turns only so quickly, and what is up over him it flies around.
bool gets_there(int x, int y, bool left, int to_x, int to_y) {
    constexpr double kTurn = 2.0 * 3.14159265358979323846 / 256.0;
    double at_x = x + (left ? -kAhead : kAhead), at_y = y + kUp;
    int way = left ? 128 : 0;
    for (int step = 0; step < kFlight; ++step) {
        if (step < kTurnSteps) {
            const int off = static_cast<std::int8_t>(way - static_cast<int>(std::lround(std::atan2(to_y - at_y, to_x - at_x) / kTurn)));
            way = way + (off > 0 ? -kTurnsBy : off < 0 ? kTurnsBy : 0) & 255;
        }
        at_x += kPace * std::cos(way * kTurn);
        at_y += kPace * std::sin(way * kTurn);
        if (std::abs(at_x - to_x) <= kHitsWide && std::abs(at_y - to_y) <= kHitsTall) return true;
    }
    return std::abs(to_x - x) <= kAhead + 8 && std::abs(to_y - y - kUp) <= kUp;  // Or it is right there as he throws.
}

// The nearest one to a place, with those at the back further: an enemy, or if there is none something that holds an item, but not what he has thrown at for a while.
std::uint32_t nearest(int x, int y, bool left, std::uint32_t him) {
    std::uint32_t found = 0u;
    int least = 0;
    bool enemy = false;
    for (int n = 0; n < msa::actors_made(); ++n) {
        const std::uint32_t actor = msa::actor_at(n);
        const Is is = what_is(actor);
        if (is == Is::Nothing || (enemy && is == Is::Thing) || (is == Is::Thing && him == 0u)) continue;
        if (is == Is::Thing && msa::read32(data_of(him) + kThing) == actor && msa::read16(data_of(him) + kThrown) >= kMostAtThing) continue;
        const int its_x = x_of(actor), its_y = y_of(actor);
        if (!in_view(its_x, its_y)) continue;
        // From him: someone he cannot get to is only for when there is nobody else, and something is left alone.
        const bool gets = him == 0u || gets_there(x, y, its_x < x, its_x, its_y + aimed_over(actor));
        if (!gets && is == Is::Thing) continue;
        const int away = std::abs(its_x - x) + std::abs(its_y - y) + ((its_x < x) != left ? kBehindCosts : 0) + (gets ? 0 : kUnreachedCosts);
        if (found != 0u && away >= least && (enemy || is == Is::Thing)) continue;
        found = actor;
        least = away;
        enemy = is == Is::Enemy;
    }
    return found;
}

// A soldier next to him, for the kick.
std::uint32_t next_to(std::uint32_t him) {
    const int x = x_of(him), y = y_of(him);
    std::uint32_t found = 0u;
    int least = kKickReach + 1;
    for (int n = 0; n < msa::actors_made(); ++n) {
        const std::uint32_t actor = msa::actor_at(n);
        if (what_is(actor) != Is::Enemy || msa::read16(msa::read32(actor + kBox)) != 6u) continue;
        const int away = std::abs(x_of(actor) - x);
        if (away < kKickLeast || away >= least || std::abs(y_of(actor) - y) > kKickHeight) continue;
        found = actor;
        least = away;
    }
    return found;
}

bool aims(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t him = cpu->R[0], target = nearest(x_of(him), y_of(him), looks_left(him), him);
    if (target != 0u) msa::write32(data_of(him) + kTarget, target);
    cpu->R[0] = target != 0u ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// ----- Where he is, by what the view shows, where the game's numbers were for its own picture.
int from_left(int x) {
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    return x - left;
}

// Out of the part of the picture where he stays, to which he walks 20 steps at least. Not if a wall keeps him from it: he walked against it without end, and did nothing else.
bool is_out_of_place(std::uint32_t him) {
    const std::uint32_t data = data_of(him);
    const int x = x_of(him), at = from_left(x);
    if (at >= kFromLeft && at <= kToLeft) return write16(data + kStoppedAt, 0u), false;
    if (msa::read16(data + kStoppedAt) != 0u && std::abs(static_cast<int>(msa::read16(data + kStoppedAt)) - x) <= kStoppedNear) return false;
    if (msa::read32(him + kState) == kGoesIn) {
        const std::uint32_t still = s16(data + kLastX) == x ? msa::read16(data + kStopped) + 1u : 0u;
        write16(data + kLastX, static_cast<std::uint32_t>(x));
        write16(data + kStopped, still);
        if (still >= kStoppedFor && x > 0) {
            write16(data + kStoppedAt, static_cast<std::uint32_t>(x));
            write16(data + kGoesInLeft, 0u);
            return false;
        }
    }
    return true;
}

bool out_of_place(std::uint32_t, ArmCpuState* cpu) {
    cpu->R[0] = is_out_of_place(cpu->R[0]) ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

bool out_of_picture(std::uint32_t, ArmCpuState* cpu) {
    const int at = from_left(x_of(cpu->R[0]));
    cpu->R[0] = at < 0 || at > kToLeft ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// Where he goes to be with his friend, but not so near a side that he would have to come back: he went to them and away again without end.
int friend_away(std::uint32_t him) {
    const std::uint32_t friend_ = msa::read32(data_of(him) + kFriend);
    int left = 0, right = 0;
    msa::view_sides(&left, &right);
    return std::abs(std::clamp(x_of(friend_), left + kFromLeft, left + kToLeft) - x_of(him));
}

bool friend_is_far(std::uint32_t, ArmCpuState* cpu) {
    cpu->R[0] = friend_away(cpu->R[0]) > kFar ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

bool friend_is_near(std::uint32_t, ArmCpuState* cpu) {
    cpu->R[0] = friend_away(cpu->R[0]) <= kNear ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// ----- What he does.
// The game's records and places are for what looks to the left with no flip, and he looks to the right with none.
struct AsTheRest {
    std::uint32_t actor;
    std::uint8_t flip;
    explicit AsTheRest(std::uint32_t him) : actor(him), flip(msa::read8(him + kFlip)) { write8(him + kFlip, flip ^ kLooksLeft); }
    ~AsTheRest() { write8(actor + kFlip, (msa::read8(actor + kFlip) & ~kLooksLeft) | (flip & kLooksLeft)); }
};

void throws(std::uint32_t him) {
    const std::uint32_t data = data_of(him);
    const bool left = looks_left(him);
    std::uint32_t target = msa::read32(data + kTarget);
    if (target == 0u || what_is(target) == Is::Nothing) target = nearest(x_of(him), y_of(him), left, him);  // Gone while he was at it.
    const AsTheRest as_the_rest(him);
    const bool there = (guest_call(kHitTest, him, kFlashHits) & 0xFFFFu) != 0u;
    const std::uint32_t made = guest_call(kNew, him, there ? kBallEnds : kBallStarts, there ? 0x30u : 0x20u);
    if (msa::actor_number(made) < 0) return;
    guest_call(kPutAt, him, made, static_cast<std::uint32_t>(-kAhead), kUp);
    write8(made + kSide, msa::read8(him + kSide));
    const std::uint32_t its = data_of(made);
    msa::write32(its + kTarget, target);
    write8(its + kBallWay, left ? 16u : 0u);
    msa::write32(its + kBallFor, target);
    write16(its + kBallMark, kIsBall);
    write16(its + kBallBorn, msa::read16(kSteps));
    write8(its + kThankedWho, msa::read8(data + kThankedWho));
    if (target != 0u && what_is(target) == Is::Thing) {
        const bool same = msa::read32(data + kThing) == target;
        msa::write32(data + kThing, target);
        write16(data + kThrown, same ? msa::read16(data + kThrown) + 1u : 1u);
    }
    if (g_log) std::fprintf(stderr, "[hyakutaro] step %u: throws %s at %d,%d, for type %02X at %d,%d\n", msa::read16(kSteps), there ? "at what is there" : left ? "left" : "right", x_of(him), y_of(him),
                            target != 0u ? msa::read16(target + 4u) : 0u, target != 0u ? x_of(target) : 0, target != 0u ? y_of(target) : 0);
}

void attack_goes_on(std::uint32_t him) {
    const std::uint32_t data = data_of(him);
    const bool kick = msa::read16(data + kMark) == kKicks;
    const int step = static_cast<int>(msa::read16(data + kStep) + 1u & 0xFFFFu);
    write16(data + kStep, static_cast<std::uint32_t>(step));
    guest_call(kFalls, him);
    guest_call(kAnimates, him);
    if (!kick && step == kLeavesAt) throws(him);
    if (kick && step >= kKickFrom && step <= kKickTo) {
        const AsTheRest as_the_rest(him);
        guest_call(kHitTest, him, kKickHits);
    }
    if (step >= (kick ? kKickSteps : kThrowSteps) - 1) {
        write16(data + kMark, 0u);
        msa::write32(him + kState, kStandStarts);
        if (guest_call(kIsOver, him) == 0u) {
            const std::uint32_t next = nearest(x_of(him), y_of(him), looks_left(him), him);
            if (next != 0u) {
                msa::write32(data + kTarget, next);
                msa::write32(him + kState, kAttackStarts | 1u);
            }
            if (is_out_of_place(him)) msa::write32(him + kState, kGoesInStarts);
        }
    }
    guest_call(kEndOfAttack, him);
}

bool attack_steps(std::uint32_t, ArmCpuState* cpu) {
    if (!g_written || msa::read16(data_of(cpu->R[0]) + kMark) - kThrows > kKicks - kThrows) return false;  // One from a state of before.
    attack_goes_on(cpu->R[0]);
    msa::guest_return(cpu);
    return true;
}

bool attack_starts(std::uint32_t, ArmCpuState* cpu) {
    if (!g_written) return false;
    const std::uint32_t him = cpu->R[0], data = data_of(him), beside = next_to(him), target = beside != 0u ? beside : msa::read32(data + kTarget);
    guest_call(kStops, him);
    msa::write32(data + kTarget, target);
    const int away = target != 0u ? x_of(target) - x_of(him) : 0;
    if (away != 0 && (away < 0) != looks_left(him)) {
        guest_call(kTurnsAround, him);
    } else {
        if (g_log && beside != 0u) std::fprintf(stderr, "[hyakutaro] step %u: kicks type %02X, %d away\n", msa::read16(kSteps), msa::read16(beside + 4u), away);
        write16(data + kMark, beside != 0u ? kKicks : kThrows);
        write16(data + kStep, 0xFFFFu);
        guest_call(kStartsAnimation, him, beside != 0u ? g_kick : g_throw, 0x100u);
        msa::write32(him + kState, kAttacks | 1u);
        attack_goes_on(him);
    }
    msa::guest_return(cpu);
    return true;
}

// What he threw, each step that it turns: for the one it is for, or the enemy that is nearest to it if that one is gone. The game looks for what is straight ahead, whatever it is, and
// always goes for a place 20 over it: the rest is as it does it.
bool ball_turns(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t ball = cpu->R[0], data = data_of(ball);
    if (msa::read16(data + kBallMark) != kIsBall) return false;
    std::uint32_t target = msa::read32(data + kBallFor);
    if (target == 0u || what_is(target) == Is::Nothing) {
        const std::uint32_t way = msa::read16(data + kBallAngle) & 0xFFu;
        target = nearest(x_of(ball), y_of(ball), way > 64u && way < 192u, 0u);
        msa::write32(data + kBallFor, target);
    }
    msa::write32(data + kTarget, target);
    const std::uint32_t left = msa::read16(data + kBallTurnsLeft) - 1u;
    if (target != 0u) {
        const std::uint32_t wanted = guest_call(kAngleOf, static_cast<std::uint32_t>(x_of(target) - x_of(ball)), static_cast<std::uint32_t>(y_of(target) + aimed_over(target) - y_of(ball)));
        const std::uint32_t way = msa::read16(data + kBallAngle);
        const int off = static_cast<std::int8_t>(way - wanted);
        if (off != 0) {
            const std::uint32_t now = way + static_cast<std::uint32_t>(off > 0 ? -kTurnsBy : kTurnsBy) & 0xFFu;
            write16(data + kBallAngle, now);
            guest_call(kSpeedOfBall, ball);
            write8(data + kBallWay, now >> 3u);
        }
    }
    if (target == 0u || (left & 0xFFFFu) == 0u) msa::write32(ball + kState, kBallGoes | 1u);
    write16(data + kBallTurnsLeft, left);
    guest_call(kBallGoes, ball);
    msa::guest_return(cpu);
    return true;
}

// ----- His pictures, by the steps he has been in a state: only pictures, so kept here and not in a state.
struct Seen {
    std::uint32_t state, step;
    int since;
    bool turned;
};
std::unordered_map<std::uint32_t, Seen> g_seen;

std::uint32_t write_animation(std::uint8_t* rom, std::uint32_t* size, const Wait* waits, std::size_t count) {
    const std::uint32_t at = kOurs + *size;
    for (std::size_t i = 0u; i < count; ++i) {
        if (waits[i].frame < 0) {
            rom[(*size)++] = 5u;
            rom[(*size)++] = static_cast<std::uint8_t>(-waits[i].frame);
            continue;
        }
        const std::uint8_t frame[] = {1u, 4u, 0u, static_cast<std::uint8_t>(waits[i].frame), 0u, 0u, 0u, 0u, 0u, static_cast<std::uint8_t>(waits[i].halves)};
        std::memcpy(rom + *size, frame, sizeof(frame));
        *size += static_cast<std::uint32_t>(sizeof(frame));
    }
    rom[(*size)++] = 4u;
    return at;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_written) return;
    gba::GbaBus* const bus = gbarecomp::active_bus();
    if (bus == nullptr || kOurs - kRomBase + 0x200u > bus->rom_size()) return;
    std::uint8_t* const rom = const_cast<std::uint8_t*>(bus->rom_ptr()) + (kOurs - kRomBase);
    std::uint32_t size = 0u;
    g_throw = write_animation(rom, &size, kThrow, std::size(kThrow));
    g_kick = write_animation(rom, &size, kKick, std::size(kKick));
    g_written = true;
}

void install() {
    g_log = std::getenv("MSA_HYAKUTARO_LOG") != nullptr;
    msa::replace("hyakutaro_aims", kAims, aims);
    msa::replace("hyakutaro_out_of_place", kOutOfPlace, out_of_place);
    msa::replace("hyakutaro_out_of_picture", kOutOfPicture, out_of_picture);
    msa::replace("hyakutaro_friend_is_far", kFriendIsFar, friend_is_far);
    msa::replace("hyakutaro_friend_is_near", kFriendIsNear, friend_is_near);
    msa::replace("hyakutaro_attack_starts", kAttackStarts, attack_starts);
    msa::replace("hyakutaro_attack_steps", kAttacks, attack_steps);
    msa::replace("hyakutaro_ball_turns", kBallTurns, ball_turns);
}

}  // namespace

bool msa::of_hyakutaro(std::uint32_t record) { return record == kBallHits || record == kFlashHits || record == kKickHits; }
bool msa::kick_of_hyakutaro(std::uint32_t record) { return record == kKickHits; }

bool msa::hyakutaro_is_seconds(std::uint32_t attacker) {
    return msa::actor_number(attacker) >= 0 && msa::second_soldier() != 0u && msa::read8(data_of(attacker) + kThankedWho) == 1u;
}

bool msa::hyakutaro_shows(std::uint32_t actor, const char** set, std::size_t* index) {
    const std::uint32_t data = data_of(actor), now = msa::read32(kSteps), state = msa::read32(actor + kState);
    if (msa::read16(data + kBallMark) == kIsBall && !is_him(actor)) {
        // A large one and a small one by turns, along its way, the large one first. It is the same turned half around.
        *set = "balls";
        *index = ((msa::read16(data + kBallAngle) + 4u >> 3u) & 15u) + (msa::read16(kSteps) - msa::read16(data + kBallBorn) & 1u) * 16u;
        return true;
    }
    if (!is_him(actor)) return false;
    Seen& seen = g_seen[actor];
    const std::uint32_t kind = state == kStandStarts ? kStands : state == kWalkStarts || state == kGoesInStarts || state == kGoesIn ? kWalks : state;
    if (seen.step != now) {
        const bool goes_on = seen.state == kind && now == seen.step + 1u;
        seen = {kind, now, goes_on ? seen.since + 1 : 0, now == seen.step + 1u && seen.state == kTurns};
    }
    const std::uint32_t mark = msa::read16(data + kMark);
    if (state == (kAttacks | 1u) && (mark == kThrows || mark == kKicks)) {
        *set = mark == kKicks ? "hykick" : "hythrow";
        *index = std::min<std::size_t>(msa::read16(data + kStep), static_cast<std::size_t>((mark == kKicks ? kKickSteps : kThrowSteps) - 1));
        return true;
    }
    if (kind == kTurns || (seen.turned && kind == kStands)) return *set = "hyturn", *index = 0u, true;
    if (kind != kStands && kind != kWalks) return false;
    *set = kind == kStands ? "hylook" : "hywalk";
    *index = static_cast<std::size_t>(seen.since);
    return true;
}

MSA_FEATURE(hyakutaro, "hyakutaro", nullptr, install, frame);
