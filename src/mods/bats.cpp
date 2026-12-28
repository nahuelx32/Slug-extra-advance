// The bats of Mission 3, types 0x32 to 0x35 and 0xD2, drawn from the player's sheet, which tools/bats.py cuts into build/bats.bin: twelve frames to fly
// in place of six, its colors, and a death that comes apart, by the knife and by what hits hard. Shot, they fall as the game has it, and fire burns
// them as the game has it too, with its own frames (0x080347AC: for a hit of kind 7, which are the flame shot's and the fire bomb's). Feature bat_art.
// See CLAUDE.md, "The bats". Only pictures: nothing feeds the game.
//
// MSA_BATS_LOG=1 prints each death.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u;
constexpr std::uint32_t kFirstType = 0x32u, kLastType = 0x35u, kFromTheHole = 0xD2u, kPalette = 0x023u;
constexpr std::uint32_t kCodeFirst = 0x08034290u, kCodeEnd = 0x080355B4u, kDies = 0x080347ACu;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

bool is_one(std::uint32_t actor) {
    if (msa::actor_number(actor) < 0 || msa::is_golden_bat(actor)) return false;
    const std::uint32_t type = msa::read16(actor + kType), state = msa::read32(actor + kState);
    return ((type >= kFirstType && type <= kLastType) || type == kFromTheHole) && state >= kCodeFirst && state < kCodeEnd;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || !is_one(actor)) return false;
    if (msa::sheet_death_of(actor)) return true;
    const msa::SheetCel* cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) return false;  // Burning.
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void dies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::new_deaths() || msa::actor_number(actor) < 0 || msa::is_golden_bat(actor)) return;
    const msa::DeathKind kind = msa::death_kind(actor);
    if (g_log) std::fprintf(stderr, "[bats] step %u actor %08X dies, kind %d\n", msa::read16(kSteps), actor, static_cast<int>(kind));
    if (kind == msa::DeathKind::Shot || kind == msa::DeathKind::Clubbed || kind == msa::DeathKind::Burn) return;
    msa::SheetDeath death{"burst", nullptr, false, false};
    death.floats = true;
    msa::sheet_death(g_sheet, actor, death);
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_BATS_LOG") != nullptr;
    g_loaded = msa::load_sheet("bats.bin", kPalette, {"burst"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kDies, dies);
}

}  // namespace

MSA_LIVE_FEATURE(bat_art, "bat_art", nullptr, install, nullptr, changed);
