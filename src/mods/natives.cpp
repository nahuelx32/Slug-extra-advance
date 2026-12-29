// The natives with feathers of Mission 3 and the Dungeon, types 0x71 to 0x73, drawn from the sheet the player gave, Yossho's, made from SNK's sprites
// (CREDITS.md), which tools/natives.py cuts into build/natives.bin: more frames for each of the game's animations, in the game's time, a turn that
// the GBA does not have, and deaths that go on by themselves. Feature native_art. See CLAUDE.md, "The natives". Only pictures: nothing feeds the game.
//
// MSA_NATIVES_LOG=1 prints each death, and the places of the game's animations with nothing in the sheet.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kAnimation = 0x78u, kDead = 0xBCu, kIsDead = 0x80u;
constexpr std::uint32_t kFlip = 0x27u, kHitKind = 0xB4u, kHitSide = 0xB5u, kData = 0xCCu, kGuards = 0x28u;
constexpr std::uint32_t kFirstType = 0x71u, kLastType = 0x73u, kPalette = 0x011u;
// Its code, up to that of its torches, which are of its type and go as the game has them, and in it its death: the two states a killed one goes to, on
// the ground and in the air, and from there to the end.
constexpr std::uint32_t kCodeFirst = 0x08062B00u, kCodeEnd = 0x08063E74u, kLeaving = 0x0805BB61u;
constexpr std::uint32_t kDiesOnGround = 0x08063804u, kDiesInAir = 0x08063880u, kDeathEnds = 0x08063990u;
// Its animations with empty hands, standing and running, where the turn goes. The game turns it at once.
constexpr std::uint32_t kEmptyHands = 0x0863E630u, kEmptyHandsEnd = 0x0863E6A0u;
constexpr int kFallLies = 7;  // The eighth frame of its fall is the first one on the ground (the player's word, 2026-12-16).
constexpr int kFallShakes = 3;  // Its first ones, on its feet and bent over, in which it shakes under more bullets (bodies.cpp).
constexpr std::uint8_t kTurn[] = {0u, 1u, 1u, 2u};  // A picture of the turn for each step.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

struct Facing {
    bool right = false;
    std::uint16_t turned = 0u, seen = 0u;  // The steps.
};
std::unordered_map<std::uint32_t, Facing> g_facing;

bool is_one(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t type = msa::read16(actor + kType), state = msa::read32(actor + kState);
    return type >= kFirstType && type <= kLastType && ((state >= kCodeFirst && state < kCodeEnd) || state == kLeaving);
}

// Which picture of the turn it is on, or -1: it starts as it is seen to look the other way than on the last step.
int turning(std::uint32_t actor, bool right) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto found = g_facing.find(actor);
    if (found == g_facing.end() || static_cast<std::uint16_t>(now - found->second.seen) > 1u) {
        g_facing[actor] = {right, static_cast<std::uint16_t>(now - 100u), now};
        return -1;
    }
    Facing& facing = found->second;
    facing.seen = now;
    if (facing.right != right) facing.right = right, facing.turned = now;
    const std::uint16_t since = static_cast<std::uint16_t>(now - facing.turned);
    return since < sizeof(kTurn) ? kTurn[since] : -1;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || !is_one(actor)) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (msa::sheet_death_of(actor)) return true;
    if (msa::new_deaths() && (msa::read8(actor + kDead) & kIsDead) != 0u && ((state >= kDiesOnGround && state < kDeathEnds) || state == kLeaving)) return true;
    const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
    const msa::SheetCel* cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) {
        static std::uint32_t last = 0u;
        if (g_log && at != last) std::fprintf(stderr, "[natives] step %u: the game's own frame, at %08X, state %08X\n", msa::read16(kSteps), last = at, state);
        return false;
    }
    const int turn = turning(actor, flipped);
    if (turn >= 0 && at >= kEmptyHands && at < kEmptyHandsEnd) {
        // The sheet's turn starts looking its own way, to the left.
        cel = msa::sheet_cel(g_sheet, "turn", static_cast<std::size_t>(turn));
        flipped = !flipped;
    }
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void dies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::new_deaths() || msa::actor_number(actor) < 0) return;
    const msa::DeathKind kind = msa::death_kind(actor);
    const bool one = (msa::sheet_chance(actor) & 1u) != 0u;
    // They cry with the game's own sound for them, song 96, which has files of the arcade's natives in sounds.ini, but for fire, which has one for all.
    msa::SheetDeath death{"burst", nullptr, false, false, false, msa::Scream::None};
    const msa::SheetDeath fall{"fall", nullptr, false, true, false, msa::Scream::None, kFallLies};
    bool bleeds = false;
    switch (kind) {
        // Falling back has no blood of its own in the sheet, so it gets the soldiers'.
        case msa::DeathKind::Shot: death = fall, death.shakes = kFallShakes, bleeds = true; break;
        case msa::DeathKind::Clubbed: death = fall; break;  // With no blood.
        case msa::DeathKind::Knife:
            bleeds = one;
            death = one ? fall : msa::SheetDeath{"burst", nullptr, false, false};
            break;
        case msa::DeathKind::Thrown: death = {"fall", nullptr, false, true, true, msa::Scream::None, kFallLies}; break;
        case msa::DeathKind::Burn: death = {"burn", "burnfall", true, true, false, msa::Scream::Fire}; break;
        default: break;
    }
    if (g_log) std::fprintf(stderr, "[natives] step %u actor %08X dies, kind %d, set %s\n", msa::read16(kSteps), actor, static_cast<int>(kind), death.set);
    msa::sheet_death(g_sheet, actor, death);
    if (bleeds) msa::splash_blood(actor, kind);
}

void changed(bool on) {
    g_on = on;
    if (!on) msa::clear_sheet_deaths();
}

void install() {
    g_log = std::getenv("MSA_NATIVES_LOG") != nullptr;
    g_loaded = msa::load_sheet("natives.bin", kPalette, {"turn", "fall", "burst", "burn", "burnfall"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kDiesOnGround, dies);
    msa::before(kDiesInAir, dies);
}

}  // namespace

// 0x08062CFC, each step of theirs: with data+0x28 set, as from when they get ready to jump until they land, a bullet or a blade from ahead does not kill, and the dead bit that
// 0x0805DB08 has just written is taken off (0x08062DDC). By the kind and the side of the hit, which 0x0805D948 writes first.
bool msa::native_guards(std::uint32_t native) {
    if (msa::actor_number(native) < 0 || msa::read16(native + kType) < kFirstType || msa::read16(native + kType) > kLastType) return false;
    const std::uint32_t state = msa::read32(native + kState), kind = msa::read8(native + kHitKind);
    if (state < kCodeFirst || state >= kCodeEnd || msa::read8(msa::read32(native + kData) + kGuards) == 0u) return false;
    if (kind != 2u && kind != 3u && kind != 6u && kind != 15u) return false;
    const bool to_the_left = (msa::read8(native + kHitSide) & 0x80u) != 0u;
    return to_the_left == ((msa::read8(native + kFlip) & 1u) != 0u);
}

MSA_LIVE_FEATURE(native_art, "native_art", nullptr, install, nullptr, changed);
