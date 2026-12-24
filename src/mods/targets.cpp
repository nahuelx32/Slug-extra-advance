// Whom each enemy goes for with two players, feature "share_targets", live and not in settings.ini, so on. With one it does nothing at all.
//
// What the ROM has (read from it, tools/ana.py). The game was written for two and never finished: what asks for "the player" ends up at the first one, in ways of its own.
//  - 0x080070FC and 0x080071C0, the nearer one. They are asked again and again, so with both about as far an enemy turned from one to the other every few steps.
//  - 0x0800724C, one at random: an enemy that chose one so then asked for the nearer one, and faced one while it fired at the other.
//  - 0x08007684(&x0, &y0, &x1, &y1, &there), where both are. The tanks of Mission 2, the train and the plane go by it in 15 places, and only by the first pair: they drove at,
//    stood over and aimed at the first one alone, even with it out of the game.
//  - Common soldiers (0x08030EE0) and natives (0x08062E48) have a rule to go for each by turns, which compares the first one with itself.
//
// So here each enemy has one it goes for, kept until there is a reason to change, and all of those answer with that one, as if it were the only player:
//  - Whoever is the only one that counts: not dead, out, dropping from the sky or left out of the view.
//  - The nearer one as it starts, where rows apart count as much as columns, past a jump's. With both about as near, the one with fewer enemies on it.
//  - It changes at once for one right next to it, with its own far, after a while for one much nearer, and after a longer while to even them out.
//  - A boss goes for each by turns, changing as it goes from one thing to another, so never in the middle of an attack.
// What an enemy makes and its parts go for whoever it goes for.
#include "mods.h"

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace {

constexpr std::uint32_t kCurrentActor = 0x02000630u, kPlayer = 0x020048A0u, kSteps = 0x03002B00u, kActorMade = 0x080041E0u, kFreeList = 0x02004890u;
constexpr std::uint32_t kState = 8u, kType = 4u, kParent = 0x14u, kBody = 0xA4u, kData = 0xCCu, kWholeX = 0x16u, kWholeY = 0x1Au;

// 8 bytes for each actor, in memory that a state brings: who it goes for, 0 for nobody yet, since when, when it last asked, and what a boss was doing.
constexpr std::uint32_t kKept = 0x0203E300u, kKeptSize = 8u, kWho = 0u, kSince = 2u, kAsked = 4u, kDoing = 6u;
// And how many go for each, counted once a step: the step, then a number each.
constexpr std::uint32_t kCounted = kKept + kKeptSize * msa::kMostActors, kCountStep = kCounted, kCounts = kCounted + 2u;

// Steps, 30 a second, and pixels.
constexpr int kRowsOfAJump = 40, kAboutAsNear = 80, kMuchNearer = 64, kNextToIt = 40, kFarFromIt = 96, kLeast = 20, kEvenOut = 120, kAsksStill = 60;
constexpr int kBossTurn = 75, kBossTurnMost = 240, kSomethingElse = 10;

struct Code {
    std::uint32_t first, end;
};
// The code of enemies, by which what runs is known to be one: not prisoners, items, ways out and the like, which go on seeing the nearer one.
constexpr Code kEnemies[] = {{0x08031744u, 0x0804F000u}, {0x080520ECu, 0x080533F0u}, {0x08053D88u, 0x08058800u}, {0x0805EFACu, 0x080640F0u}, {0x080640F0u, 0x08070B00u}};
// Those that choose by themselves whoever made them: soldiers, as the ones that come out of the plane, and the final boss's minions.
constexpr Code kByThemselves[] = {{0x08031744u, 0x08033AE8u}, {0x080700B4u, 0x08070B00u}};
// The bosses, and where in their data what they are doing is. That of Mission 1 has it in its state, which changes at each shell: -1, and it is between two attacks in these.
constexpr std::uint32_t kTankDecides[] = {0x080646A5u, 0x080646DDu, 0x080647A5u, 0x08065341u, 0x080653D9u, 0x0806542Du};
struct Boss {
    Code code;
    int doing;
};
constexpr Boss kBosses[] = {{{0x08064288u, 0x080666A0u}, -1}, {{0x080666A0u, 0x08068800u}, 0x10}, {{0x08068800u, 0x0806B368u}, 0x20}, {{0x0806B368u, 0x0806E060u}, 0x22}, {{0x0806E060u, 0x080700B4u}, 0x10}};

bool g_on = true, g_log = false;

void write8(std::uint32_t address, std::uint32_t value) { gbarecomp::active_bus()->write8(address, static_cast<std::uint8_t>(value)); }
void write16(std::uint32_t address, std::uint32_t value) { gbarecomp::active_bus()->write16(address, static_cast<std::uint16_t>(value)); }
int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
int now() { return static_cast<int>(msa::read16(kSteps)); }
int since(std::uint32_t address) { return (now() - static_cast<int>(msa::read16(address))) & 0xFFFF; }
std::uint32_t kept(std::uint32_t actor) { return kKept + static_cast<std::uint32_t>(msa::actor_number(actor)) * kKeptSize; }

template <std::size_t N>
bool is_in(const Code (&codes)[N], std::uint32_t state) {
    return std::any_of(std::begin(codes), std::end(codes), [state](const Code& code) { return state >= code.first && state < code.end; });
}

bool is_enemy(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && is_in(kEnemies, msa::read32(actor + kState)); }

const Boss* boss_of(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    for (const Boss& boss : kBosses)
        if (state >= boss.code.first && state < boss.code.end) return &boss;
    return nullptr;
}

// Who chooses for an actor: itself, or for what an enemy made, as its parts and its shots, that enemy.
std::uint32_t chooser_of(std::uint32_t actor) {
    for (int up = 0; up < 4 && !is_in(kByThemselves, msa::read32(actor + kState)); ++up) {
        const std::uint32_t parent = msa::read32(actor + kParent);
        if (!is_enemy(parent)) break;
        actor = parent;
    }
    return actor;
}

// Who there is for them, a bit each. One left out of the view is not there.
int there() {
    const int left_out = msa::left_out_soldier();
    return (left_out != 1 && msa::soldier_playing(0) != 0u ? 1 : 0) | (left_out != 2 && msa::soldier_playing(1) != 0u ? 2 : 0);
}

std::uint32_t soldier(int who) { return who == 2 ? msa::second_soldier() : kPlayer; }

// How far one is: along the floor, and up or down past what a jump gets, as one on another floor is not at hand.
int far_from(std::uint32_t actor, int who) {
    const std::uint32_t from = msa::read32(actor + kBody), to = msa::read32(soldier(who) + kBody);
    return std::abs(s16(to + kWholeX) - s16(from + kWholeX)) + std::max(0, std::abs(s16(to + kWholeY) - s16(from + kWholeY)) - kRowsOfAJump);
}

// How many common enemies go for each, of those that asked lately.
int going_for(int who) {
    if (msa::read16(kCountStep) != static_cast<std::uint32_t>(now())) {
        int counts[3] = {};
        for (int number = 0; number < msa::actors_made(); ++number) {
            const std::uint32_t actor = msa::actor_at(number), one = kKept + static_cast<std::uint32_t>(number) * kKeptSize, its = msa::read8(one + kWho);
            if (its != 0u && its < 3u && since(one + kAsked) < kAsksStill && is_enemy(actor) && boss_of(actor) == nullptr) ++counts[its];
        }
        write16(kCountStep, static_cast<std::uint32_t>(now()));
        write16(kCounts, static_cast<std::uint32_t>(counts[1]));
        write16(kCounts + 2u, static_cast<std::uint32_t>(counts[2]));
    }
    return static_cast<int>(msa::read16(kCounts + static_cast<std::uint32_t>(who - 1) * 2u));
}

void goes_to(std::uint32_t chooser, int who) {
    const std::uint32_t one = kept(chooser);
    const int before = static_cast<int>(msa::read8(one + kWho));
    if (before == who) return;
    if (boss_of(chooser) == nullptr) {
        going_for(1);
        if (before != 0) write16(kCounts + static_cast<std::uint32_t>(before - 1) * 2u, static_cast<std::uint32_t>(std::max(0, going_for(before) - 1)));
        write16(kCounts + static_cast<std::uint32_t>(who - 1) * 2u, static_cast<std::uint32_t>(going_for(who) + 1));
    }
    write8(one + kWho, static_cast<std::uint32_t>(who));
    write16(one + kSince, static_cast<std::uint32_t>(now()));
}

int by_turns(std::uint32_t chooser, const Boss& boss, int its) {
    const std::uint32_t one = kept(chooser), state = msa::read32(chooser + kState), was = msa::read16(one + kDoing);
    const bool decides = std::find(std::begin(kTankDecides), std::end(kTankDecides), state) != std::end(kTankDecides);
    const std::uint32_t doing = boss.doing < 0 ? (decides ? 1u : 2u) : msa::read16(msa::read32(chooser + kData) + static_cast<std::uint32_t>(boss.doing));
    // It is on to another thing: by what it says, or as it did something in between for which it does not look at anyone.
    const bool another = boss.doing < 0 ? decides && was == 2u : doing != was || since(one + kAsked) > kSomethingElse;
    write16(one + kDoing, doing);
    if (its == 0) return far_from(chooser, 1) <= far_from(chooser, 2) ? 1 : 2;
    const int held = since(one + kSince);
    return (another && held >= kBossTurn) || (held >= kBossTurnMost && (boss.doing >= 0 || decides)) ? 3 - its : its;
}

// Whom an enemy goes for, 1 or 2, or 0 where there is nothing to choose: one player, or nobody that counts. anew is for what the game chooses at random.
int choose(std::uint32_t actor, bool anew = false) {
    if (!g_on || msa::second_soldier() == 0u) return 0;
    const int who_there = there();
    if (who_there == 0) return 0;
    const std::uint32_t chooser = chooser_of(actor), one = kept(chooser);
    int its = static_cast<int>(msa::read8(one + kWho));
    // Its place in the pool may have been another's.
    if (its > 2 || (its != 0 && since(one + kAsked) >= kAsksStill && boss_of(chooser) == nullptr)) write8(one + kWho, 0u), its = 0;
    int next = its;
    if (who_there != 3) {
        next = who_there;
    } else if (const Boss* boss = boss_of(chooser)) {
        next = by_turns(chooser, *boss, its);
    } else {
        const int far[3] = {0, far_from(chooser, 1), far_from(chooser, 2)}, nearer = far[1] <= far[2] ? 1 : 2;
        const bool as_near = std::abs(far[1] - far[2]) <= kAboutAsNear;
        if (its == 0) {
            const int fewer = going_for(1) == going_for(2) ? nearer : going_for(1) < going_for(2) ? 1 : 2;
            next = as_near ? fewer : nearer;
        } else {
            const int other = 3 - its, held = since(one + kSince);
            if (far[other] <= kNextToIt && far[its] >= kFarFromIt) next = other;
            else if (held >= kLeast && far[other] + kMuchNearer < far[its]) next = other;
            else if (held >= (anew ? kLeast : kEvenOut) && as_near && going_for(its) > going_for(other) + (anew ? 0 : 1)) next = other;
        }
    }
    goes_to(chooser, next);
    write16(one + kAsked, static_cast<std::uint32_t>(now()));
    return next;
}

// ----- MSA_TARGET_LOG=1: whom each kind of enemy got for an answer, how often that changed from one step to the next, and how often it got both in one step.
struct Tally {
    int first = 0, second = 0, turned = 0, torn = 0;
};
struct Last {
    int step = -1, who = 0;
    bool torn = false;
};
std::map<std::uint32_t, Tally> g_tallies;
std::map<std::uint32_t, Last> g_lasts;
int g_logged_at = 0;

void note(std::uint32_t actor, int who) {
    if (!g_log || msa::second_soldier() == 0u || !is_enemy(actor)) return;
    const std::uint32_t chooser = chooser_of(actor);
    const Boss* boss = boss_of(chooser);
    const std::uint32_t kind = boss != nullptr ? boss->code.first : msa::read16(chooser + kType);
    Tally& tally = g_tallies[kind];
    Last& last = g_lasts[chooser];
    if (last.step == now()) {
        if (last.who != who && !last.torn) last.torn = true, ++tally.torn;
    } else {
        if (last.step >= 0 && last.who != who && ((now() - last.step) & 0xFFFF) < 30) ++tally.turned;
        ++(who == 2 ? tally.second : tally.first);
        last.torn = false;
    }
    last.step = now(), last.who = who;
    if (std::abs(now() - g_logged_at) < 150) return;
    g_logged_at = now();
    for (const auto& [its, all] : g_tallies)
        std::fprintf(stderr, "[targets] step %d kind %X: first %d second %d turned %d torn %d\n", now(), its, all.first, all.second, all.turned, all.torn);
}

// ----- What the game asks.

// 0x08007684, where both are: for an enemy, where the one it goes for is, as with one player, whose pair comes twice with the first bit alone.
constexpr std::uint32_t kWhereBothAre = 0x08007684u;
bool where_both_are(std::uint32_t, ArmCpuState* cpu) {
    if (msa::second_soldier() == 0u) return false;
    const std::uint32_t actor = msa::read32(kCurrentActor);
    if (!is_enemy(actor)) return false;
    const int who = choose(actor);
    note(actor, who == 0 ? 1 : who);
    if (who == 0) return false;
    const std::uint32_t body = msa::read32(soldier(who) + kBody), x = msa::read16(body + kWholeX), y = msa::read16(body + kWholeY);
    write16(cpu->R[0], x);
    write16(cpu->R[1], y);
    write16(cpu->R[2], x);
    write16(cpu->R[3], y);
    write16(msa::read32(cpu->R[13]), 1u);
    msa::guest_return(cpu);
    return true;
}

// A new actor has nobody yet, as its place may have been another's.
void actor_made(std::uint32_t) {
    const std::uint32_t actor = msa::read32(kFreeList);
    if (msa::actor_number(actor) >= 0 && msa::read8(kept(actor) + kWho) != 0u) write8(kept(actor) + kWho, 0u);
}

void changed(bool on) { g_on = on; }

void install() {
    const char* log = std::getenv("MSA_TARGET_LOG");
    g_log = log != nullptr && log[0] == '1';
    msa::before(kActorMade, actor_made);
    msa::replace("targets_where_both_are", kWhereBothAre, where_both_are);
}

}  // namespace

int msa::enemy_goes_for(std::uint32_t actor, bool anew) { return is_enemy(actor) ? choose(actor, anew) : 0; }

void msa::enemy_goes_to(std::uint32_t actor, int who) {
    if (g_on && is_enemy(actor) && there() == 3) goes_to(chooser_of(actor), who);
}

void msa::note_target(std::uint32_t actor, int who) { note(actor, who); }

std::uint32_t msa::target_of(std::uint32_t actor) {
    if (const int who = enemy_goes_for(actor)) {
        note(actor, who);
        return soldier(who);
    }
    std::uint32_t best = 0u;
    const auto away = [actor](std::uint32_t one) { return std::abs(s16(msa::read32(one + kBody) + kWholeX) - s16(msa::read32(actor + kBody) + kWholeX)); };
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t one = msa::soldier_playing(who);
        if (one != 0u && (best == 0u || away(one) < away(best))) best = one;
    }
    if (best != 0u) note(actor, best == kPlayer ? 1 : 2);
    return best;
}

MSA_LIVE_FEATURE(share_targets, "share_targets", nullptr, install, nullptr, changed);
