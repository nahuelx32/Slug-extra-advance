// The Japanese soldiers of Mission 2 part 1 and the Dungeon, types 0x36 to 0x3A: drawn with the arcade's animations, and more of them, that do not
// blow themselves up. See CLAUDE.md, "The Japanese soldiers". Two features:
//
// japanese_art: the player's rip of the arcade's, cut by tools/japanese.py into build/japanese.bin. The GBA has one of every two or three of those
// frames, so each frame its animations show gives way to the arcade's two or three, by how far the game's wait for it has gone: what the game counts
// by its animations stays as it was. It also draws their deaths, which go on by themselves after the game's actor is gone.
//
// more_japanese: one more soldier by each that the levels have, the first time it comes. The game has five other deaths for them (0x0809FD94, by data
// +0x10) which no level asks for, as all have 0 there, the one that lights a fuse. Those that this makes do not light it, and the game's own do
// only when a bullet, the laser or the knife kills them: what is stronger, and fire, kill them at once (the player's word, 2026-12-16).
//
// MSA_JAPANESE_LOG=1 prints each one made and each death.
#include "mods.h"

#include "gba_ppu.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kSteps = 0x03002B00u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLevelLoads = 0x08009090u, kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u;
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kStartSong = 0x08071FA8u, kAfterAnimationSound = 0x08011A6Bu;
constexpr std::uint32_t kType = 4u, kState = 8u, kFlip = 0x27u, kPriority = 0x2Fu, kDepth = 0x34u, kAnimation = 0x78u, kBody = 0xA4u, kDead = 0xBCu,
                        kData = 0xCCu;
constexpr std::uint32_t kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kIsDead = 0x80u, kOnGround = 0x80u, kLooksRight = 1u;

// Its types, by what it does: throws bombs, cuts with the sword, both (and quicker), and the same two with a count of bombs and no place of its own.
constexpr std::uint32_t kFirstType = 0x36u, kLastType = 0x3Au, kBombs = 0x36u, kSword = 0x37u, kBombsCounted = 0x39u;
// Its code, the end of each type's first state, and its death, which goes by data +0x10: 0 lights the fuse, 3 falls back, letting go of the sword.
constexpr std::uint32_t kCodeFirst = 0x0803C480u, kCodeEnd = 0x08040200u, kLeaving = 0x0805BB61u;
constexpr std::uint32_t kBegins = 0x0803CC6Cu, kDies = 0x0803EBACu;
constexpr std::uint32_t kDataDrops = 8u, kDataDeath = 0x10u, kDataAtOnce = 0x12u, kDataMark = 0x70u, kRecordWords = 0x18u;
constexpr std::uint32_t kFuse = 0u, kFallsBack = 3u, kMark = 0xA5C7u;
// A bomb's two first states, thrown standing and on all fours, with how many steps of the thrower's animation come before the one it leaves in. The game
// makes the bomb as that animation starts, with the soldier still standing there, and he lifts his clothes when it is long gone; in the arcade it comes
// out of them, as the sheet's reference has it. So it waits, and does not come out if he is killed or falls before that.
constexpr std::uint32_t kBombStands = 0x0803FC78u, kBombOnFours = 0x0803FC90u, kThrows = 0x0803E561u, kRemoveActor = 0x08004334u, kDataWaits = 0x72u;
constexpr std::uint32_t kStandsWait = 17u, kOnFoursWait = 11u, kReturnsHere = 0xF0000001u;
// The bomb's animation is one frame, and what turns it is its record's angle.
constexpr std::uint32_t kBombAnimation = 0x08631724u, kBombAnimationEnd = 0x08631732u, kRecordAngle = 0x1Fu, kRecordLeft = 0x18u;

// Which of the levels' soldiers have had their other one, by where they come: kept in memory that a saved state brings. A count, then places.
constexpr std::uint32_t kKept = 0x0200FC80u, kKeptPlaces = kKept + 4u, kMostPlaces = 40u;

constexpr const char* kFireScream = "grito fuego";
constexpr const char* kHeavyScream = "scream artilleria pesada";
constexpr int kScreamGain = 20;  // As soldier_deaths.cpp has it.

struct Cel {
    int left = 0, top = 0, width = 0, height = 0;
    std::vector<std::uint16_t> pixels[2];  // As the sheet is, to the left, and mirrored.
};
struct Slot {
    std::uint32_t length = 0u;  // Of the game's wait, in halves of a step.
    std::vector<std::uint32_t> cels;
};
std::vector<Cel> g_cels;
std::unordered_map<std::uint32_t, Slot> g_slots;
enum Set { kSetBomb, kSetShot, kSetBack, kSetBurst, kSetBurnRun, kSetBurnFall, kSetBlaze, kSetChar, kSetCount };
constexpr const char* kSetNames[kSetCount] = {"bomb", "shot", "back", "burst", "burnrun", "burnfall", "blaze", "char"};
std::vector<std::uint32_t> g_sets[kSetCount];

// A death, in 16ths of a pixel a step with Y up, as soldier_deaths.cpp has them.
constexpr int kUnit = 16, kGravity = 9, kFallMost = -6 * kUnit, kThrownSide = 34, kThrownUp = 72, kBurnSpeed = 20, kBurnSteps = 40;
constexpr int kFeetCanClimb = 6, kFeetCanDrop = 10, kHoldSteps = 20, kBlinkSteps = 12, kStepsAFrame = 2, kMostDeaths = 48;
struct Death {
    std::uint32_t actor = 0u;  // While the game's is still there.
    int set = kSetShot, next = -1, frame = 0, steps = 0, held = 0, loops = 0;
    int x = 0, y = 0, vx = 0, vy = 0;
    bool mirrored = false, airborne = false, stays = true, silent = false, done = false;
    int priority = 1;
    std::uint32_t depth = 0u;
};
std::vector<Death> g_deaths;

struct Shown {
    const Cel* cel;
    int left, top, key;
    bool mirrored;
};
Shown g_built[kMostDeaths], g_shown[kMostDeaths];
int g_built_count = 0, g_shown_count = 0;

bool g_art = true, g_loaded = false, g_more = true, g_log = false, g_faded = false;
std::uint16_t g_levels[3][32];
std::uint32_t g_last_step = 0xFFFFFFFFu;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

bool is_one(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t type = msa::read16(actor + kType), state = msa::read32(actor + kState);
    return type >= kFirstType && type <= kLastType && ((state >= kCodeFirst && state < kCodeEnd) || state == kLeaving);
}

std::uint32_t mix(std::uint32_t value) {
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    return value ^ (value >> 16);
}

// ----- The living.

// What an actor draws in place of its frame. Its animation's record keeps where the game reads from while it waits, and how much of the wait is left.
bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_art || !g_loaded || !is_one(actor)) return false;
    for (const Death& death : g_deaths) {
        if (death.actor == actor) return true;  // Its death is drawn apart.
    }
    // One whose picture is over, as what comes apart is, before the game's actor goes.
    if ((msa::read8(actor + kDead) & kIsDead) != 0u && msa::read16(msa::read32(actor + kData) + kDataDeath) == kFallsBack && msa::read32(actor + kState) >= kDies) return true;
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const Cel* cel = nullptr;
    if (at >= kBombAnimation && at < kBombAnimationEnd) {
        const auto& frames = g_sets[kSetBomb];
        cel = &g_cels[frames[msa::read8(record + kRecordAngle) * frames.size() / 256u]];
        // Twelve frames drawn at each angle, so nothing turns them, and what the light comes from stays as it is.
        flipped = false;
    } else {
        const auto found = g_slots.find(at);
        if (found == g_slots.end()) {
            // The sword one lets go of, and what else has no frames of its own in the sheet.
            static std::uint32_t last = 0u;
            if (g_log && at != last) std::fprintf(stderr, "[japanese] step %u: the game's own frame, at %08X, state %08X\n", msa::read16(kSteps), last = at, msa::read32(actor + kState));
            return false;
        }
        const Slot& slot = found->second;
        const int left = s16(record + kRecordLeft), all = static_cast<int>(slot.length) << 8;
        const int gone = left <= 0 ? 0 : std::clamp(all - left, 0, all - 1);
        cel = &g_cels[slot.cels[static_cast<std::size_t>(gone) * slot.cels.size() / static_cast<std::size_t>(all)]];
    }
    *picture = {flipped ? -(cel->left + cel->width) : cel->left, cel->top, cel->width, cel->height, cel->pixels[flipped ? 1 : 0].data()};
    return true;
}

void guest_call(std::uint32_t target, std::uint32_t r0) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

bool bomb_waits(std::uint32_t pc, ArmCpuState* cpu) {
    const std::uint32_t bomb = cpu->R[0];
    if (!g_art || !g_loaded || msa::actor_number(bomb) < 0) return false;
    const std::uint32_t body = msa::read32(bomb + kBody), data = msa::read32(bomb + kData), waited = msa::read16(data + kDataWaits);
    if (waited >= ((pc & ~1u) == kBombStands ? kStandsWait : kOnFoursWait)) return false;
    // Whose it is: the one that is throwing nearest to it, which stands still meanwhile.
    bool thrown = false;
    for (int number = 0; number < msa::actors_made() && !thrown; ++number) {
        const std::uint32_t actor = msa::actor_at(number);
        if (msa::read32(actor + kState) != kThrows || !is_one(actor) || (msa::read8(actor + kDead) & kIsDead) != 0u) continue;
        const std::uint32_t its = msa::read32(actor + kBody);
        thrown = std::abs(s16(its + kBodyX) - s16(body + kBodyX)) <= 40 && std::abs(s16(its + kBodyY) - s16(body + kBodyY)) <= 24;
    }
    if (!thrown) guest_call(kRemoveActor, bomb);
    else write16(data + kDataWaits, waited + 1u);
    msa::guest_return(cpu);
    return true;
}

// ----- The deaths.

bool floor_under(int x, int y) { return msa::map_flags_at(x, y - 1) != 0u; }

bool walk(Death& death, int way) {
    const int x = death.x / kUnit, y = death.y / kUnit, next = x + way;
    if (msa::map_flags_at(next, y + kFeetCanClimb) != 0u) return false;
    int floor = y + kFeetCanClimb;
    while (floor > y - kFeetCanDrop && !floor_under(next, floor)) --floor;
    if (floor <= y - kFeetCanDrop) return false;
    death.x += way * kUnit;
    death.y = floor * kUnit;
    return true;
}

void fly(Death& death) {
    const int y = death.y / kUnit;
    death.vy = std::max(death.vy - kGravity, kFallMost);
    if (death.vx != 0 && msa::map_flags_at((death.x + death.vx) / kUnit, y + kFeetCanClimb) == 0u) death.x += death.vx;
    const int next_y = (death.y + death.vy) / kUnit;
    for (int row = y; death.vy < 0 && row >= next_y; --row) {
        if (!floor_under(death.x / kUnit, row)) continue;
        death.y = row * kUnit;
        death.vx = death.vy = 0;
        death.airborne = false;
        return;
    }
    death.y += death.vy;
}

void scream(Death& death, const char* name) {
    if (!msa::has_sound(name)) return;
    msa::stop_sound(kFireScream);
    msa::stop_sound(kHeavyScream);
    msa::play_sound(name, false, kScreamGain);
    death.silent = true;
}

void start_death(std::uint32_t actor, msa::DeathKind kind) {
    if (static_cast<int>(g_deaths.size()) >= kMostDeaths || msa::japanese_death_drawn(actor)) return;
    const std::uint32_t body = msa::read32(actor + kBody), chance = mix(actor ^ msa::read16(kSteps) << 16);
    Death death;
    death.actor = actor;
    death.x = s16(body + kBodyX) * kUnit;
    death.y = s16(body + kBodyY) * kUnit;
    death.mirrored = (msa::read8(actor + kFlip) & kLooksRight) != 0u;
    death.airborne = (msa::read8(actor + kFlip) & kOnGround) == 0u && !floor_under(death.x / kUnit, death.y / kUnit);
    death.priority = msa::read8(actor + kPriority) & 3;
    death.depth = msa::read16(actor + kDepth);
    switch (kind) {
        case msa::DeathKind::Shot: case msa::DeathKind::Knife:
            death.set = (chance & 1u) != 0u ? kSetShot : kSetBack;
            break;
        case msa::DeathKind::Thrown:
            death.set = kSetBack;
            death.vx = death.mirrored ? -kThrownSide : kThrownSide;
            death.vy = kThrownUp;
            death.airborne = true;
            scream(death, kHeavyScream);
            break;
        case msa::DeathKind::Burn:
            // It runs about and falls, or burns where it stands down to ashes.
            death.set = (chance & 1u) != 0u ? kSetBurnRun : kSetBlaze;
            death.next = death.set == kSetBurnRun ? kSetBurnFall : kSetChar;
            death.stays = death.set == kSetBurnRun;
            scream(death, kFireScream);
            break;
        default:
            death.set = kSetBurst;
            death.stays = false;
            scream(death, kHeavyScream);
            break;
    }
    if (g_log) std::fprintf(stderr, "[japanese] step %u actor %08X dies, kind %d, set %s at %d,%d\n", msa::read16(kSteps), actor, static_cast<int>(kind), kSetNames[death.set], death.x / kUnit, death.y / kUnit);
    g_deaths.push_back(death);
}

// A killed one is about to choose its death by data +0x10, or one that lights its fuse by itself.
void dies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (msa::actor_number(actor) < 0) return;
    const std::uint32_t data = msa::read32(actor + kData);
    const bool killed = (msa::read8(actor + kDead) & kIsDead) != 0u, ours = msa::read16(data + kDataMark) == kMark;
    const msa::DeathKind kind = killed ? msa::death_kind(actor) : msa::DeathKind::Shot;
    const bool at_once = g_more && killed && kind != msa::DeathKind::Shot && kind != msa::DeathKind::Knife;
    if (!ours && !at_once) {
        if (g_log) std::fprintf(stderr, "[japanese] step %u actor %08X lights its fuse, kind %d\n", msa::read16(kSteps), actor, static_cast<int>(kind));
        return;
    }
    write16(data + kDataDeath, kFallsBack);
    if (g_art && g_loaded) start_death(actor, kind);
}

void step(Death& death) {
    const bool turn = ++death.steps % kStepsAFrame == 0;
    const int last = static_cast<int>(g_sets[death.set].size()) - 1;
    if (death.airborne) fly(death);
    if (death.next >= 0) {
        // On fire, around and around for a while.
        if (turn) death.frame = (death.frame + 1) % (last + 1);
        if (death.set == kSetBurnRun && !death.airborne) {
            for (int moved = (death.steps - 1) * kBurnSpeed / kUnit; moved < death.steps * kBurnSpeed / kUnit; ++moved) walk(death, death.mirrored ? 1 : -1);
        }
        if (death.steps >= kBurnSteps && !death.airborne) death.set = death.next, death.next = -1, death.frame = 0;
        return;
    }
    if (death.frame < last) {
        death.frame += turn ? 1 : 0;
    } else if (turn || death.held > 0) {
        if (!death.stays || ++death.held > kHoldSteps + kBlinkSteps) death.done = true;
    }
}

const Cel& cel_of(const Death& death) { return g_cels[g_sets[death.set][static_cast<std::size_t>(death.frame)]]; }
bool seen(const Death& death) { return death.held <= kHoldSteps || (death.held & 1) == 0; }

void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    const std::uint32_t now = msa::read16(kSteps);
    const bool new_step = now != g_last_step;
    if (!g_art || (g_last_step != 0xFFFFFFFFu && static_cast<std::int16_t>(static_cast<std::uint16_t>(now - g_last_step)) < 0)) g_deaths.clear();
    g_last_step = now;
    for (Death& death : g_deaths) {
        if (death.actor != 0u && (!is_one(death.actor) || (msa::read8(death.actor + kDead) & kIsDead) == 0u)) death.actor = 0u;
        if (new_step) step(death);
    }
    g_deaths.erase(std::remove_if(g_deaths.begin(), g_deaths.end(), [](const Death& death) { return death.done; }), g_deaths.end());
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (const Death& death : g_deaths) {
        if (!seen(death)) continue;
        const Cel& cel = cel_of(death);
        const int left = death.mirrored ? -(cel.left + cel.width) : cel.left;
        g_built[g_built_count++] = {&cel, death.x / kUnit - camera_x + left, 160 - (death.y / kUnit - camera_y) + cel.top,
                                    death.priority * 256 + std::min(msa::sprites_in_front(static_cast<int>(death.depth)), 127), death.mirrored};
    }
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
    const int line = y - shown.top - dy;
    if (line < 0 || line >= shown.cel->height) return 1;
    span->pixels = shown.cel->pixels[shown.mirrored ? 1 : 0].data() + static_cast<std::size_t>(line) * shown.cel->width;
    span->x = shown.left + dx;
    span->width = shown.cel->width;
    span->key = shown.key;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

// A scream in place of the game's cry, which is in the animation it goes on with.
bool song_asked(std::uint32_t, ArmCpuState* cpu) {
    if (!g_art || !g_loaded || cpu->R[14] != kAfterAnimationSound) return false;
    for (const Death& death : g_deaths) {
        if (death.actor != cpu->R[8] || !death.silent) continue;
        msa::guest_return(cpu);
        return true;
    }
    return false;
}

// ----- One more by each.

// Where a floor is near a height, with room for one over it, or -1.
int floor_near(int x, int y, int reach) {
    for (int way = 0; way <= reach; ++way) {
        for (const int row : {y + way, y - way}) {
            if (!floor_under(x, row) || msa::map_flags_at(x, row) != 0u) continue;
            if (msa::map_flags_at(x, row + 12) == 0u && msa::map_flags_at(x, row + 28) == 0u) return row;
        }
    }
    return -1;
}

// One of the levels' is in its first step, placed, with what its record says in its data.
void begins(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_more || msa::actor_number(actor) < 0 || msa::room_now() != 0) return;
    const std::uint32_t data = msa::read32(actor + kData), body = msa::read32(actor + kBody), type = msa::read16(actor + kType);
    if (msa::read16(data + kDataMark) == kMark) return;
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    const std::uint32_t place = static_cast<std::uint32_t>(x) << 16 | static_cast<std::uint16_t>(y), count = msa::read32(kKept);
    for (std::uint32_t i = 0u; i < count && i < kMostPlaces; ++i) {
        if (msa::read32(kKeptPlaces + i * 4u) == place) return;
    }
    if (count >= kMostPlaces) return;
    msa::write32(kKeptPlaces + count * 4u, place);
    msa::write32(kKept, count + 1u);
    // Past it from the player, so that it comes in after it, or on the other side.
    const int away = x >= s16(msa::read32(kPlayer + kBody) + kBodyX) ? 1 : -1, floor = floor_near(x, y, 16);
    int at_x = x + away * 8, at_y = y;
    for (const int by : {36, -36, 52, -52, 24, -24, 16, -16}) {
        const int top = floor < 0 ? y : floor_near(x + away * by, floor, 8);
        if (top < 0 || x + away * by < 16) continue;
        at_x = x + away * by;
        at_y = floor < 0 ? y : y + top - floor;
        break;
    }
    std::uint32_t words[kRecordWords / 4u];
    for (std::uint32_t i = 0u; i < kRecordWords / 4u; ++i) words[i] = msa::read32(data + i * 4u);
    // The other kind, so that the two do not do the same.
    const std::uint32_t made = msa::spawn_enemy(type == kBombs || type == kBombsCounted ? kSword : kBombs, at_x, at_y);
    if (made == 0u) return;
    const std::uint32_t its = msa::read32(made + kData);
    for (std::uint32_t i = 0u; i < kRecordWords / 4u; ++i) msa::write32(its + i * 4u, words[i]);
    write16(its + kDataDrops, 0u);
    write16(its + kDataDeath, kFallsBack);
    write16(its + kDataAtOnce, 0u);
    write16(its + kDataMark, kMark);
    if (g_log) std::fprintf(stderr, "[japanese] step %u type %02X at %d,%d: one more, %08X, at %d,%d\n", msa::read16(kSteps), type, x, y, made, at_x, at_y);
}

void level_loads(std::uint32_t) {
    msa::write32(kKept, 0u);
    g_deaths.clear();
    g_built_count = g_shown_count = 0;
}

// ----- What tools/japanese.py wrote.

std::uint32_t read_u32(std::ifstream& file) {
    std::uint32_t value = 0u;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

bool read_list(std::ifstream& file, std::vector<std::uint32_t>* list) {
    list->resize(std::min(read_u32(file), 4096u));
    file.read(reinterpret_cast<char*>(list->data()), static_cast<std::streamsize>(list->size() * 4u));
    return file && !list->empty() && std::all_of(list->begin(), list->end(), [](std::uint32_t cel) { return cel < g_cels.size(); });
}

bool load() {
    std::ifstream file(msa::next_to_exe("japanese.bin"), std::ios::binary);
    char magic[4] = {};
    if (!file.read(magic, 4) || std::memcmp(magic, "MSAJ", 4) != 0) return false;
    g_cels.resize(std::min(read_u32(file), 4096u));
    const std::uint32_t slots = read_u32(file), sets = read_u32(file);
    for (Cel& cel : g_cels) {
        std::int16_t place[2] = {};
        std::uint16_t size[2] = {};
        file.read(reinterpret_cast<char*>(place), sizeof(place));
        file.read(reinterpret_cast<char*>(size), sizeof(size));
        cel.left = place[0], cel.top = place[1], cel.width = size[0], cel.height = size[1];
        cel.pixels[0].resize(static_cast<std::size_t>(cel.width) * cel.height);
        file.read(reinterpret_cast<char*>(cel.pixels[0].data()), static_cast<std::streamsize>(cel.pixels[0].size() * 2u));
        cel.pixels[1] = cel.pixels[0];
        for (int row = 0; row < cel.height; ++row) {
            const auto start = cel.pixels[1].begin() + static_cast<std::ptrdiff_t>(row) * cel.width;
            std::reverse(start, start + cel.width);
        }
    }
    for (std::uint32_t i = 0u; i < slots && file; ++i) {
        const std::uint32_t at = read_u32(file);
        Slot slot;
        slot.length = std::max(read_u32(file), 1u);
        if (!read_list(file, &slot.cels)) return false;
        g_slots[at] = slot;
    }
    for (std::uint32_t i = 0u; i < sets && file; ++i) {
        char name[9] = {};
        file.read(name, 8);
        std::vector<std::uint32_t> list;
        if (!read_list(file, &list)) return false;
        for (int set = 0; set < kSetCount; ++set) {
            if (std::string(name) == kSetNames[set]) g_sets[set] = list;
        }
    }
    return std::none_of(std::begin(g_sets), std::end(g_sets), [](const auto& set) { return set.empty(); });
}

void art_changed(bool on) { g_art = on; }

void art_install() {
    g_loaded = load();
    if (!g_loaded) return;
    std::fprintf(stderr, "[msa] japanese: %d frames\n", static_cast<int>(g_cels.size()));
    msa::actor_art(art);
    msa::replace("japanese_voice", kStartSong, song_asked);
    msa::replace("japanese_bomb", kBombStands, bomb_waits);
    msa::replace("japanese_bomb_fours", kBombOnFours, bomb_waits);
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    msa::before(kSendPalettes, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

void more_changed(bool on) { g_more = on; }

void more_install() {
    g_log = std::getenv("MSA_JAPANESE_LOG") != nullptr;
    msa::before(kBegins, begins);
    msa::before(kDies, dies);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

int msa::japanese_death_pictures(DeathPicture* pictures, int most) {
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    int count = 0;
    for (const Death& death : g_deaths) {
        if (count == most || !g_art) break;
        // Fire and what comes apart in the air give none.
        if (!seen(death) || (death.set != kSetShot && death.set != kSetBack)) continue;
        const Cel& cel = cel_of(death);
        const int left = death.mirrored ? -(cel.left + cel.width) : cel.left;
        pictures[count++] = {cel.pixels[death.mirrored ? 1 : 0].data(), death.x / kUnit - camera_x + left, 160 - (death.y / kUnit - camera_y) + cel.top,
                             cel.width, cel.height, false, death.priority, death.depth};
    }
    return count;
}

bool msa::japanese_death_drawn(std::uint32_t actor) {
    return g_art && std::any_of(g_deaths.begin(), g_deaths.end(), [actor](const Death& death) { return death.actor == actor; });
}

MSA_LIVE_FEATURE(japanese_art, "japanese_art", nullptr, art_install, nullptr, art_changed);
MSA_LIVE_FEATURE(more_japanese, "more_japanese", nullptr, more_install, nullptr, more_changed);
