// Soldiers on the look-out at the end of a ledge: one more in each of a few places of the levels, part of the modes' rule "Arcade enemies"
// (msa::arcade_enemies, from shields.cpp). See CLAUDE.md, "Soldiers on the look-out".
//
// The game has soldiers who stand and chat until someone comes near or fires, take fright and only then fight (0x08033194, 0x080331DC and 0x080332B8), and a
// look with a hand over the eyes, his animation 0x29, that nothing asks for. These are of that kind, marked in their data, with that look in place of
// the chat, and a step of their own, as the game's would see a soldier 256 rows away: they have to be in the view for a moment first.
//
// MSA_LOOKOUT_LOG=1 prints each one made and what wakes him.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kUpdateButtons = 0x0800315Cu, kLevelLoads = 0x08009090u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kReturnsHere = 0xF0000001u;
constexpr std::uint32_t kState = 8u, kFlip = 0x27u, kTable = 0x38u, kBody = 0xA4u, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kSpeedAlong = 0xC0u, kLooksRight = 1u, kOnGround = 0x80u;
constexpr std::uint32_t kSoldier = 0x0Cu, kLook = 0x29u;
// The chat: its start and its step, then the fright. What his step calls: his move on a floor, his animation, which says if it has ended, and what all his states end with.
constexpr std::uint32_t kChats = 0x08033194u, kChatting = 0x080331DCu, kFright = 0x080332B8u, kMoves = 0x0800FE40u, kAnimates = 0x0801162Cu, kStepEnds = 0x080332ACu, kAnimation = 0x080115BCu;
// In his data: his record's words, then from +0x70 on, which nothing of the game uses, this file's.
constexpr std::uint32_t kDataMark = 0x70u, kDataSeen = 0x72u, kDataTurn = 0x74u;
constexpr std::uint32_t kMark = 0xA5CAu;
constexpr std::uint16_t kWords[] = {0u, 0u, 60u, 0x384u, 3u, 0u, 0u};  // As those of Mission 1. The fifth: chatting, 3 to the left and 4 to the right.
constexpr std::uint32_t kMade = 0x0200FD44u;                            // A bit for each place of this part that has had its own.

constexpr int kComesFrom = 216, kRowsAway = 190;                 // From the middle of the GBA's picture.
constexpr int kInViewX = 136, kInViewY = 75, kMustShow = 30;    // In the view, and for how many steps before he can see anyone.
constexpr int kSeesAhead = 120, kSeesBehind = 40, kSeesRows = 160, kHears = 72;
constexpr std::uint32_t kShotsFirst = 0x08018600u, kShotsEnd = 0x0801B6A0u;  // The states of what the players fire on foot.

// His five pictures go from looking ahead to looking behind him: how long he stays at each end, and each one between.
constexpr int kStays = 24, kTurns = 3, kPictures = 5, kRound = 2 * (kStays + (kPictures - 2) * kTurns);

// Where: the part, the floor under him, and which way he looks, over the edge.
struct Place {
    std::uint8_t mission, part;
    std::int16_t x, y;
    bool right;
};
constexpr Place kPlaces[] = {{0u, 5u, 206, 192, false}, {0u, 5u, 98, 448, true}, {1u, 0u, 1350, 224, false}, {2u, 9u, 1430, 80, false}, {3u, 1u, 1062, 928, false}};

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

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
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

std::uint32_t data_of(std::uint32_t actor) { return msa::read32(actor + kData); }
bool looks_out(std::uint32_t actor) { return msa::actor_number(actor) >= 0 && msa::read16(data_of(actor) + kDataMark) == kMark; }

void starts_look(std::uint32_t actor) { guest_call(kAnimation, actor, msa::read32(msa::read32(actor + kTable) + kLook * 4u), 0x100u); }

bool sees(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const int x = s16(body + kBodyX), y = s16(body + kBodyY), way = (msa::read8(actor + kFlip) & kLooksRight) != 0u ? 1 : -1;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = msa::soldier_playing(who);
        if (soldier == 0u) continue;
        const std::uint32_t its = msa::read32(soldier + kBody);
        const int ahead = (s16(its + kBodyX) - x) * way;
        if (ahead <= kSeesAhead && ahead >= -kSeesBehind && std::abs(s16(its + kBodyY) - y) <= kSeesRows) return true;
    }
    return false;
}

bool hears(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t shot = msa::actor_at(number), state = msa::read32(shot + kState);
        if (state < kShotsFirst || state >= kShotsEnd) continue;
        const std::uint32_t its = msa::read32(shot + kBody);
        if (std::abs(s16(its + kBodyX) - s16(body + kBodyX)) <= kHears && std::abs(s16(its + kBodyY) - s16(body + kBodyY)) <= kHears) return true;
    }
    return false;
}

bool chat_starts(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!looks_out(actor)) return false;
    starts_look(actor);
    msa::write32(actor + kSpeedAlong, 0u);
    msa::write32(actor + kState, kChatting | 1u);
    msa::guest_return(cpu);
    return true;
}

bool chat_step(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t actor = cpu->R[0];
    if (!looks_out(actor)) return false;
    const std::uint32_t data = data_of(actor), body = msa::read32(actor + kBody);
    guest_call(kMoves, actor);
    if (guest_call(kAnimates, actor) != 0u) starts_look(actor);
    write16(data + kDataTurn, (msa::read16(data + kDataTurn) + 1u) % static_cast<std::uint32_t>(kRound));
    const bool in_view = std::abs(s16(body + kBodyX) - s16(kCameraX) - 120) <= kInViewX && std::abs(s16(body + kBodyY) - s16(kCameraY) - 80) <= kInViewY;
    const std::uint32_t seen = std::min(msa::read16(data + kDataSeen) + (in_view ? 1u : 0u), 0x7FFFu);
    write16(data + kDataSeen, seen);
    const bool heard = in_view && hears(actor), saw = seen >= static_cast<std::uint32_t>(kMustShow) && in_view && sees(actor);
    if (heard || saw) {
        write16(data + kDataMark, 0u);
        msa::write32(actor + kState, kFright | 1u);
        if (g_log) std::fprintf(stderr, "[lookout] step %u: %08X %s, after %u in the view\n", msa::read16(kSteps), actor, saw ? "sees" : "hears", seen);
    }
    guest_call(kStepEnds, actor);
    msa::guest_return(cpu);
    return true;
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
        const std::uint32_t actor = msa::spawn_enemy(kSoldier, place.x, place.y);
        if (actor == 0u) continue;
        const std::uint32_t data = data_of(actor);
        for (std::size_t word = 0; word < std::size(kWords); ++word) write16(data + static_cast<std::uint32_t>(word) * 2u, kWords[word]);
        if (place.right) write16(data + 8u, 4u);
        write16(data + kDataMark, kMark);
        write16(data + kDataSeen, 0u);
        write16(data + kDataTurn, 0u);
        write8(actor + kFlip, (msa::read8(actor + kFlip) & ~kLooksRight) | kOnGround | (place.right ? kLooksRight : 0u));
        if (g_log) std::fprintf(stderr, "[lookout] step %u: one at %d,%d, %08X\n", msa::read16(kSteps), place.x, place.y, actor);
    }
}

void level_loads(std::uint32_t) { msa::write32(kMade, 0u); }

void install() {
    g_log = std::getenv("MSA_LOOKOUT_LOG") != nullptr;
    msa::before(kUpdateButtons, step);
    msa::before(kLevelLoads, level_loads);
    msa::replace("lookout_starts", kChats, chat_starts);
    msa::replace("lookout_step", kChatting, chat_step);
}

}  // namespace

int msa::lookout_picture(std::uint32_t actor) {
    if (!looks_out(actor) || msa::read32(actor + kState) != (kChatting | 1u)) return -1;
    int turn = msa::read16(data_of(actor) + kDataTurn);
    const bool back = turn >= kRound / 2;
    if (back) turn -= kRound / 2;
    const int picture = turn < kStays ? 0 : 1 + (turn - kStays) / kTurns;
    return back ? kPictures - 1 - picture : picture;
}

MSA_FEATURE(lookouts, "lookouts", nullptr, install, nullptr);
