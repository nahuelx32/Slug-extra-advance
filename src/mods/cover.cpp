// Rifle soldiers who take cover, in the few places of the levels that have a step to sit behind: one more in each, part of the modes' rule "Arcade
// enemies" (msa::arcade_enemies, from shields.cpp). See CLAUDE.md, "Rifle soldiers behind a step".
//
// The game has most of it and never uses it, in the code of type 0x18 (0x0804A33C to 0x0804A750): sitting down with the back to a step, waiting there,
// loading and getting up. But that one never fires, and turns the wrong way as it sits. So these are of type 0x17, marked in their data, and go around:
// sits down, loads, waits, gets up, fires over the step and sits down again. With the player no longer ahead of him he gets up and is as any other.
//
// MSA_COVER_LOG=1 prints each one made and what it does.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kUpdateButtons = 0x0800315Cu, kLevelLoads = 0x08009090u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kPlayer = 0x020048A0u, kReturnsHere = 0xF0000001u;
constexpr std::uint32_t kState = 8u, kParent = 0x14u, kFlip = 0x27u, kBody = 0xA4u, kDead = 0xBCu, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kIsDead = 0x80u, kLooksRight = 1u;
constexpr std::uint32_t kRifle = 0x17u, kRemoveActor = 0x08004334u;
// His states: running, as he starts, and thinking what to do, sitting down and sitting, getting up, the same for one left alone, firing, and the bolt after.
constexpr std::uint32_t kRuns = 0x0804A0F0u, kThinks = 0x08049C90u, kSitsDown = 0x0804A6C4u, kSits = 0x0804A654u, kGetsUp = 0x0804A33Cu, kLeaves = 0x0804A5A4u, kFires = 0x08049E5Cu,
                        kBolt = 0x08049DA4u;
constexpr std::uint32_t kWatcher = 0x0804AEC4u;  // An actor he makes as he sits, in front of him, which takes the shots. Here the step is enough.
// In his data: the steps until he gets up, whether he loads as he sits down, and from +0x70 on, which nothing of the game uses, this file's.
constexpr std::uint32_t kDataWait = 0x1Eu, kDataLoads = 0x2Du, kDataMark = 0x70u, kDataDoes = 0x72u, kDataHeld = 0x74u;
constexpr std::uint32_t kMark = 0xA5C8u;
enum Does : std::uint32_t { kComes = 0u, kIsDown, kRises, kShoots, kGoes };
constexpr std::uint32_t kMade = 0x0200FD40u;  // A bit for each place of this part that has had its own.

// While shots go by he stays down, so many steps at most.
constexpr int kShotsNear = 88, kShotsUnder = -8, kShotsOver = 64, kMostHeld = 90, kStaysDown = 8;
constexpr std::uint32_t kShotsFirst = 0x08018600u, kShotsEnd = 0x0801B6A0u;  // The states of what the players fire on foot.
constexpr int kComesFrom = 216, kRowsAway = 150;  // From the middle of the GBA's picture.

// Where: the part, the floor under him, and which way he looks, with the step 18 ahead of him, 16 to 24 tall. These are the ones on the way through
// Mission 5 and the Dungeon. Left out, by the player's word: those of Mission 3 part 0, which has only natives, and those over high beams, as in Mission 5
// part 18, where one does not get to.
struct Place {
    std::uint8_t mission, part;
    std::int16_t x, y;
    bool right;
};
constexpr Place kPlaces[] = {{4u, 1u, 1026, 128, false}, {5u, 8u, 338, 64, false}, {5u, 10u, 394, 64, false}, {5u, 20u, 466, 96, false}};

bool g_log = false, g_calling = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

// A call that the replacements below let through.
void guest_call(std::uint32_t target, std::uint32_t r0) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    const bool was = g_calling;
    g_calling = true;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_calling = was;
    g_cpu = saved;
}

std::uint32_t data_of(std::uint32_t actor) { return msa::read32(actor + kData); }
bool hides(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && msa::read16(data_of(actor) + kDataMark) == kMark; }

void does(std::uint32_t actor, Does what) {
    write16(data_of(actor) + kDataDoes, what);
    if (g_log) std::fprintf(stderr, "[cover] step %u: %08X goes on to %u\n", msa::read16(kSteps), actor, static_cast<unsigned>(what));
}

// The game turns him as he sits, and then finds nobody ahead of him: he looks over the step all along.
void sit_down(std::uint32_t actor, bool loads) {
    const std::uint32_t flip = msa::read8(actor + kFlip), data = data_of(actor);
    does(actor, kIsDown);
    write16(data + kDataHeld, 0u);
    write8(data + kDataLoads, loads ? 1u : 0u);
    guest_call(kSitsDown, actor);
    write8(actor + kFlip, (msa::read8(actor + kFlip) & ~kLooksRight) | (flip & kLooksRight));
}

// The start of each of those states, for one of these, in place of the game's.
bool state_starts(std::uint32_t pc, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0], state = pc & ~1u;
    if (g_calling || !hides(actor)) return false;
    const std::uint32_t doing = msa::read16(data_of(actor) + kDataDoes);
    if (state == kRuns && doing == kComes) sit_down(actor, false);
    else if (state == kSitsDown && doing == kRises) does(actor, kShoots), guest_call(kFires, actor);
    else if (state == kSitsDown && doing == kGoes) write16(data_of(actor) + kDataMark, 0u), guest_call(kThinks, actor);
    else if (state == kBolt && doing == kShoots) sit_down(actor, true);
    else if (state == kLeaves) guest_call(kGetsUp, actor), does(actor, kGoes);
    else return false;
    msa::guest_return(cpu);
    return true;
}

bool watcher_starts(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t watcher = cpu->R[0];
    if (g_calling || msa::actor_number(watcher) < 0 || !hides(msa::read32(watcher + kParent))) return false;
    guest_call(kRemoveActor, watcher);
    msa::guest_return(cpu);
    return true;
}

void gets_up(std::uint32_t) {
    if (hides(g_cpu.R[0])) does(g_cpu.R[0], kRises);
}

bool shots_near(std::uint32_t soldier) {
    const std::uint32_t body = msa::read32(soldier + kBody);
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t shot = msa::actor_at(number), state = msa::read32(shot + kState);
        if (state < kShotsFirst || state >= kShotsEnd) continue;
        const std::uint32_t its = msa::read32(shot + kBody);
        const int up = s16(its + kBodyY) - s16(body + kBodyY);
        if (std::abs(s16(its + kBodyX) - s16(body + kBodyX)) <= kShotsNear && up >= kShotsUnder && up <= kShotsOver) return true;
    }
    return false;
}

void sits(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!hides(actor)) return;
    const std::uint32_t data = data_of(actor), held = msa::read16(data + kDataHeld);
    if (held >= static_cast<std::uint32_t>(kMostHeld) || !shots_near(actor)) return;
    write16(data + kDataHeld, held + 1u);
    if (s16(data + kDataWait) < kStaysDown) write16(data + kDataWait, kStaysDown);
}

// Each step of play: the one of a place comes just before the view gets there, or at once if the part starts with it in the view.
void step(std::uint32_t) {
    if (!msa::arcade_enemies() || msa::room_now() != 0 || msa::read32(kLevelManager + kState) != kManagerPlays) return;
    const std::uint32_t manager = msa::read32(kLevelManager + kData);
    const std::uint32_t mission = msa::read8(manager + 6u), part = msa::read8(manager + 7u);
    for (std::size_t i = 0; i < std::size(kPlaces); ++i) {
        const Place& place = kPlaces[i];
        if (place.mission != mission || place.part != part || (msa::read32(kMade) >> i & 1u) != 0u) continue;
        if (std::abs(place.x - s16(kCameraX) - 120) > kComesFrom || std::abs(place.y - s16(kCameraY) - 80) > kRowsAway) continue;
        msa::write32(kMade, msa::read32(kMade) | 1u << i);
        const std::uint32_t actor = msa::spawn_enemy(kRifle, place.x, place.y);
        if (actor == 0u) continue;
        const std::uint32_t data = data_of(actor);
        write16(data, place.right ? 1u : 0u);
        write16(data + 2u, 0u);  // On his feet.
        write16(data + kDataMark, kMark);
        does(actor, kComes);
        write8(actor + kFlip, (msa::read8(actor + kFlip) & ~kLooksRight) | (place.right ? kLooksRight : 0u));
        if (g_log) std::fprintf(stderr, "[cover] step %u: one at %d,%d, %08X\n", msa::read16(kSteps), place.x, place.y, actor);
    }
}

void level_loads(std::uint32_t) { msa::write32(kMade, 0u); }

void install() {
    g_log = std::getenv("MSA_COVER_LOG") != nullptr;
    msa::before(kUpdateButtons, step);
    msa::before(kLevelLoads, level_loads);
    msa::before(kGetsUp, gets_up);
    msa::before(kSits, sits);
    for (const std::uint32_t state : {kRuns, kSitsDown, kBolt, kLeaves}) msa::replace("cover_state", state, state_starts);
    msa::replace("cover_watcher", kWatcher, watcher_starts);
}

}  // namespace

MSA_FEATURE(rifle_cover, "rifle_cover", nullptr, install, nullptr);
