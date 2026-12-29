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
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kSteps = 0x03002B00u, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kType = 4u, kState = 8u, kFlip = 0x27u, kOnGround = 0x80u, kAnimation = 0x78u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kDead = 0xBCu, kData = 0xCCu, kIsDead = 0x80u;

// Its types, by what it does: throws bombs, cuts with the sword, both (and quicker), and the same two with a count of bombs and no place of its own.
constexpr std::uint32_t kFirstType = 0x36u, kLastType = 0x3Au, kBombs = 0x36u, kSword = 0x37u, kBombsCounted = 0x39u, kPalette = 0x00Fu;
// Its code, the end of each type's first state, and its death, which goes by data +0x10: 0 lights the fuse, 3 falls back, letting go of the sword.
constexpr std::uint32_t kCodeFirst = 0x0803C480u, kCodeEnd = 0x08040200u, kLeaving = 0x0805BB61u;
constexpr std::uint32_t kBegins = 0x0803CC6Cu, kDies = 0x0803EBACu;
constexpr std::uint32_t kDataDrops = 8u, kDataDeath = 0x10u, kDataAtOnce = 0x12u, kDataMark = 0x70u, kRecordWords = 0x18u;
constexpr std::uint32_t kFuse = 0u, kFallsBack = 3u, kMark = 0xA5C7u;
// A bomb's two first states, thrown standing and on all fours, with how many steps of the thrower's animation come before the one it leaves in. The game
// makes the bomb as that animation starts, with the soldier still standing there, and he lifts his clothes when it is long gone; in the arcade it comes
// out of them, as the sheet's reference has it. So it waits, and does not come out if he is killed or falls before that.
constexpr std::uint32_t kBombStands = 0x0803FC78u, kBombOnFours = 0x0803FC90u, kThrows = 0x0803E561u, kRemoveActor = 0x08004334u, kDataWaits = 0x72u;
constexpr std::uint32_t kStandsWait = 21u, kOnFoursWait = 11u, kReturnsHere = 0xF0000001u;
// The bomb's animation is one frame, turned by its record's angle. Its flight and its rolling are the arcade's, step by step (measured), but it turns
// slower there than in the arcade, where it shows the next of its twelve pictures each step, or less often once its spin, data +0x24, goes down with it.
constexpr std::uint32_t kBombAnimation = 0x08631724u, kBombAnimationEnd = 0x08631732u, kBombFrames = 12u, kDataSpin = 0x24u, kMostSpin = 0x1556u;
// Right after its move in the bomb's step, with the actor in r6, its data in r7 and its speed up before that in r5. What this keeps in its data: how far
// round it is, in 65536ths, whether it has been seen, and whether it came down on the last step, and where.
constexpr std::uint32_t kBombMoved = 0x0803FDD2u, kDataTurned = 0x74u, kDataNow = 0x76u, kDataDownX = 0x78u, kDataDownY = 0x7Au, kSeen = 1u, kCameDown = 2u;
constexpr std::uint32_t kPriority = 0x2Fu, kDepth = 0x34u, kPictureOfTheFuse = 7u;  // The one with the fuse under it.
constexpr int kFallsHard = -0x10000;  // Faster than this it bounces, and leaves a puff.

// Which of the levels' soldiers have had their other one, by where they come: kept in memory that a saved state brings. A count, then places.
constexpr std::uint32_t kKept = 0x0200FC80u, kKeptPlaces = kKept + 4u, kMostPlaces = 40u;

// Under more bullets he shakes in the first frames of that one, bent over, and then goes on with it, or with the other one from where its blood is gone.
constexpr int kBackShakes = 3, kShotNoBlood = 9;
constexpr int kBackLies = 11;  // The first frame on the ground of his fall onto his back.

msa::Sheet g_sheet, g_red;
bool g_art = true, g_loaded = false, g_more = true, g_log = false;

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

// ----- The living.

// The arcade's in red are the kamikazes, those that light their fuse as they are killed, and those in green just die. On the GBA they are all kamikazes, and
// all green (the player's word, 2026-12-28, and so is the sheet, whose row of that death starts in the red one's colors). The one more by each does not blow up.
msa::Sheet& sheet_of(std::uint32_t actor) { return msa::read16(msa::read32(actor + kData) + kDataMark) == kMark ? g_sheet : g_red; }

std::uint32_t picture_of_bomb(std::uint32_t data) { return msa::read16(data + kDataTurned) * kBombFrames >> 16u; }

// What an actor draws in place of its frame. Its animation's record keeps where the game reads from while it waits, and how much of the wait is left.
bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_art || !g_loaded || !is_one(actor)) return false;
    // One whose death is drawn apart, also when that is over, as what comes apart is, before the game's actor goes.
    if (msa::sheet_death_of(actor)) return true;
    if ((msa::read8(actor + kDead) & kIsDead) != 0u && msa::read16(msa::read32(actor + kData) + kDataDeath) == kFallsBack && msa::read32(actor + kState) >= kDies) return true;
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const msa::SheetCel* cel = nullptr;
    if (at >= kBombAnimation && at < kBombAnimationEnd) {
        // Twelve frames drawn at each angle, so nothing turns them, and what the light comes from stays as it is. To the right they go the other way
        // round, from the one with the fuse where it is in a mirror.
        const std::uint32_t turned = picture_of_bomb(msa::read32(actor + kData));
        cel = msa::sheet_cel(g_sheet, "bomb", (msa::read8(actor + kFlip) & 1u) != 0u ? (kBombFrames + 1u - turned) % kBombFrames : turned);
        flipped = false;
    } else {
        cel = msa::sheet_cel(sheet_of(actor), actor);
    }
    if (cel == nullptr) {
        // The sword one lets go of, and what else has no frames of its own in the sheet.
        static std::uint32_t last = 0u;
        if (g_log && at != last) std::fprintf(stderr, "[japanese] step %u: the game's own frame, at %08X, state %08X\n", msa::read16(kSteps), last = at, msa::read32(actor + kState));
        return false;
    }
    *picture = msa::sheet_picture(*cel, flipped);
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

// It turns, and leaves a puff of dust where it comes down hard and sparks each time that its fuse goes by under it on the ground, as in the arcade.
void bomb_moved(std::uint32_t) {
    if (!g_art || !g_loaded) return;
    const std::uint32_t bomb = g_cpu.R[6], data = g_cpu.R[7], body = msa::read32(bomb + kBody), now = msa::read16(data + kDataNow);
    const bool down = (msa::read8(bomb + kFlip) & kOnGround) != 0u, right = (msa::read8(bomb + kFlip) & 1u) != 0u;
    const std::uint32_t depth = msa::read16(bomb + kDepth) - 1u;
    const int priority = msa::read8(bomb + kPriority) & 3;
    if ((now & kCameDown) != 0u) msa::sheet_effect(g_sheet, "puff", s16(data + kDataDownX), s16(data + kDataDownY), priority, depth, 1, false, right);
    if ((now & kSeen) != 0u) {
        const std::uint32_t before = picture_of_bomb(data);
        const std::uint32_t spin = std::min<std::uint32_t>(static_cast<std::uint32_t>(std::abs(s16(data + kDataSpin))), kMostSpin);
        write16(data + kDataTurned, msa::read16(data + kDataTurned) + spin);
        if (down && before != kPictureOfTheFuse && picture_of_bomb(data) == kPictureOfTheFuse) {
            msa::sheet_effect(g_sheet, "sparks", s16(body + kBodyX), s16(body + kBodyY), priority, depth, 1, false, right);
        }
    }
    const bool hard = down && static_cast<std::int32_t>(g_cpu.R[5]) < kFallsHard;
    if (hard) {
        write16(data + kDataDownX, msa::read16(body + kBodyX));
        write16(data + kDataDownY, msa::read16(body + kBodyY));
    }
    write16(data + kDataNow, kSeen | (hard ? kCameDown : 0u));
}

// ----- The deaths.

void start_death(std::uint32_t actor, msa::DeathKind kind) {
    const bool one = (msa::sheet_chance(actor) & 1u) != 0u;
    // In the air, as one that leaps, only the fall onto his back, which waits for the ground: in the other one he is on his feet.
    const bool in_the_air = (msa::read8(actor + kFlip) & kOnGround) == 0u;
    const bool shakes = !in_the_air && msa::bodies_stand() && msa::killed_by_bullet(actor);
    const msa::SheetDeath back{"back", nullptr, false, true, false, msa::Scream::None, kBackLies};
    // They cry with the game's own sound for them, song 98, which has files of the arcade's Japanese soldiers in sounds.ini, but for fire, which has one for all.
    msa::SheetDeath death{"burst", nullptr, false, false, false, msa::Scream::None};
    switch (kind) {
        case msa::DeathKind::Shot:
            if (shakes) {
                death = back, death.shakes = kBackShakes;
                if (one) death.after = "shot", death.after_from = kShotNoBlood;
                break;
            }
            [[fallthrough]];
        case msa::DeathKind::Knife: death = one && !in_the_air ? msa::SheetDeath{"shot"} : back; break;
        case msa::DeathKind::Clubbed: death = back; break;  // With no blood.
        case msa::DeathKind::Thrown: death = back, death.thrown = true; break;
        // It runs about and falls, or burns where it stands down to ashes.
        case msa::DeathKind::Burn: death = one ? msa::SheetDeath{"burnrun", "burnfall", true, true, false, msa::Scream::Fire} : msa::SheetDeath{"blaze", "char", false, false, false, msa::Scream::Fire}; break;
        default: break;
    }
    if (g_log) std::fprintf(stderr, "[japanese] step %u actor %08X dies, kind %d, set %s\n", msa::read16(kSteps), actor, static_cast<int>(kind), death.set);
    msa::sheet_death(sheet_of(actor), actor, death);
    // Of the sheet's two falls only this one has no blood drawn, so it gets the soldiers' (the player's word, 2026-12-16).
    if ((!one || in_the_air || shakes) && (kind == msa::DeathKind::Shot || kind == msa::DeathKind::Knife)) msa::splash_blood(actor, kind);
}

// A killed one is about to choose its death by data +0x10, or one that lights its fuse by itself.
void dies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (msa::actor_number(actor) < 0) return;
    const std::uint32_t data = msa::read32(actor + kData);
    const bool killed = (msa::read8(actor + kDead) & kIsDead) != 0u, ours = msa::read16(data + kDataMark) == kMark;
    const msa::DeathKind kind = killed ? msa::death_kind(actor) : msa::DeathKind::Shot;
    const bool at_once = g_more && killed && kind != msa::DeathKind::Shot && kind != msa::DeathKind::Knife && kind != msa::DeathKind::Clubbed;
    if (!ours && !at_once) {
        if (g_log) std::fprintf(stderr, "[japanese] step %u actor %08X lights its fuse, kind %d\n", msa::read16(kSteps), actor, static_cast<int>(kind));
        return;
    }
    write16(data + kDataDeath, kFallsBack);
    if (g_art && g_loaded) start_death(actor, kind);
}

// ----- One more by each.

bool floor_under(int x, int y) { return msa::map_flags_at(x, y - 1) != 0u; }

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

void level_loads(std::uint32_t) { msa::write32(kKept, 0u); }

void art_changed(bool on) {
    g_art = on;
    if (!on) msa::clear_sheet_deaths();
}

void art_install() {
    const std::vector<std::string> sets{"bomb", "puff", "sparks", "shot", "back", "burst", "burnrun", "burnfall", "blaze", "char"};
    g_loaded = msa::load_sheet("japanese.bin", kPalette, sets, &g_sheet) && msa::load_sheet("japanese_red.bin", kPalette, sets, &g_red);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::replace("japanese_bomb", kBombStands, bomb_waits);
    msa::replace("japanese_bomb_fours", kBombOnFours, bomb_waits);
    msa::before(kBombMoved, bomb_moved);
}

void more_changed(bool on) { g_more = on; }

void more_install() {
    g_log = std::getenv("MSA_JAPANESE_LOG") != nullptr;
    msa::before(kBegins, begins);
    msa::before(kDies, dies);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(japanese_art, "japanese_art", nullptr, art_install, nullptr, art_changed);
MSA_LIVE_FEATURE(more_japanese, "more_japanese", nullptr, more_install, nullptr, more_changed);
