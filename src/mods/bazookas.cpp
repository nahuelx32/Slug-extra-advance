// The bazooka soldier, types 0x1A to 0x29 on the ground and on a parachute, drawn from the player's sheet, which tools/bazookas.py cuts into
// build/bazookas.bin: what he does with all the arcade's frames, the parachute, the bazooka thrown as he dies at each angle, which the GBA makes by turning
// one frame, and the smoke his shot ends in. Feature bazooka_art. See CLAUDE.md, "The bazooka soldier". Only pictures: nothing feeds the game.
//
// Those at a window (type 0x2C) have frames of their own, which no sheet has, and stay as the game has them. They only share the smoke and the bazooka,
// and die with seven frames of another sheet where the game has three of those, hanging over the sill. But for what blows them up, a rocket, an iron lizard or a
// grenade, and for fire: those have them leap out in flames, as on the ground or in the air (the player's word of 2026-12-22), by msa::leaps_in_flames.
//
// He also laughs once nobody is left, which the GBA does not have, so it goes with the modes: msa::arcade_enemies.
//
// MSA_BAZOOKAS_LOG=1 prints each place of his animations that has no picture.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kAnimation = 0x78u, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kPalette = 0x00Au, kCodeFirst = 0x08040200u, kCodeEnd = 0x08044280u, kBazookaStarts = 0x080428A9u, kBazookaTurns = 0x08042945u;
// Where the commands of two of his animations are: standing, and on a knee, which the GBA has with one frame and the sheet with four.
constexpr std::uint32_t kStands = 0x08613B5Cu, kStandsEnd = 0x08613B8Au, kKneels = 0x08613C56u, kKneelsEnd = 0x08613C66u;
// Aiming, the frame goes by the angle, a word of the game's, in the order of the file's sets.
constexpr std::uint32_t kAngle = 0x03004600u;
struct Aim {
    std::uint32_t first, end;
    const char* set;
};
constexpr Aim kAims[] = {{0x08613F46u, 0x08613FD9u, "aimair"}, {0x0861460Bu, 0x08614699u, "aimup"}, {0x08614699u, 0x08614707u, "aimdown"}};
// His shot's end makes the game's explosion, and here it has just been made, in r0, with the shot in r4.
constexpr std::uint32_t kExplodes = 0x08042886u;
constexpr std::uint32_t kWindowDies = 0x08043C98u;
constexpr std::uint32_t kIsDead = 0xBCu, kDeadBit = 0x80u;
constexpr std::uint8_t kLaugh[] = {0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u};
constexpr std::uint32_t kLaughPace = 3u, kKneelPace = 4u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;
bool g_leapt[256] = {};  // Of each actor, if it has left its window that way: nothing of the game's is drawn of it until it goes.

// In the colors of his uniform.
msa::Sheet& worn(std::uint32_t actor) { return msa::sheet_worn(g_sheet, msa::uniform_of(actor, kPalette)); }

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState), step = msa::read16(kSteps);
    if (msa::sheet_death_of(actor)) return true;
    if (bool& leapt = g_leapt[msa::actor_number(actor) & 0xFF]; leapt) {
        leapt = (msa::read8(actor + kIsDead) & kDeadBit) != 0u;
        if (leapt) {
            static const msa::SheetCel kNothing{};
            *picture = msa::sheet_picture(kNothing, false);
            return true;
        }
    }
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    msa::Sheet& sheet = worn(actor);
    const msa::SheetCel* cel = nullptr;
    if (state == kBazookaStarts || state == kBazookaTurns) {
        cel = msa::sheet_cel(sheet, "tube", static_cast<std::size_t>((msa::read8(record + kRecordAngle) * 24 + 128) / 256 % 24));
    } else if (at >= kStands && at < kStandsEnd && msa::arcade_enemies() && msa::nobody_stands()) {
        cel = msa::sheet_cel(sheet, "laugh", kLaugh[step / kLaughPace % sizeof(kLaugh)]);
    } else if (at >= kKneels && at < kKneelsEnd) {
        cel = msa::sheet_cel(sheet, "duck", step / kKneelPace % 4u);
    } else {
        cel = msa::sheet_cel(sheet, actor);
        for (const Aim& aim : kAims) {
            if (at < aim.first || at >= aim.end) continue;
            const std::size_t count = g_sheet.sets[aim.set].size(), angle = msa::read16(kAngle);
            cel = msa::sheet_cel(sheet, aim.set, angle < count ? angle : 0u);
        }
    }
    if (cel == nullptr) {
        static std::uint32_t last = 0u;
        if (g_log && at != last) std::fprintf(stderr, "[bazookas] step %u: the game's own frame, at %08X, state %08X\n", step, last = at, state);
        return false;
    }
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void explodes(std::uint32_t) {
    if (g_on && g_loaded) msa::sheet_explosion(worn(g_cpu.R[4]), "smoke", g_cpu.R[0], g_cpu.R[4], 1);
}

void window_dies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return;
    const msa::DeathKind kind = msa::death_kind(actor);
    bool& leapt = g_leapt[msa::actor_number(actor) & 0xFF];
    leapt = msa::leaps_in_flames(actor, kind);
    if (leapt || g_sheet.sets.count("hangs") == 0u) return;
    msa::SheetDeath death{"hangs"};
    death.floats = true;  // Over the sill, which is no floor.
    death.scream = msa::scream_of(kind);
    death.shadow = false;
    msa::sheet_death(worn(actor), actor, death);
}

void changed(bool on) {
    g_on = on;
    if (!on) msa::clear_sheet_deaths();
}

void install() {
    g_log = std::getenv("MSA_BAZOOKAS_LOG") != nullptr;
    g_loaded = msa::load_sheet("bazookas.bin", kPalette, {"tube", "smoke", "laugh", "duck", "aimair", "aimup", "aimdown"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kExplodes, explodes);
    msa::before(kWindowDies, window_dies);
}

}  // namespace

MSA_LIVE_FEATURE(bazooka_art, "bazooka_art", nullptr, install, nullptr, changed);
