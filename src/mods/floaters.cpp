// The soldier who floats on a tube with a bazooka, types 0x09 and 0x0A, drawn from the player's sheet, which tools/floaters.py cuts into
// build/floaters.bin: on the water, his two shots, going under it and coming out. Feature floater_art. See CLAUDE.md, "The soldier on a tube". Only
// pictures: nothing feeds the game.
//
// New for the GBA, with the modes: his death with the arcade's blood and a column of water behind it, by msa::new_deaths, and the smoke of his shot, by
// msa::arcade_enemies.
//
// MSA_FLOATERS_LOG=1 prints each state one goes to, with its place.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kPriority = 0x2Fu, kDepth = 0x34u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kFirstType = 0x09u, kLastType = 0x0Au, kPalette = 0x016u;
constexpr std::uint32_t kCodeFirst = 0x08052C7Cu, kCodeEnd = 0x08053020u, kDies = 0x08052FD0u;
// What makes each shot, with him in r0: up, and up ahead. Where the shell comes out, from his place, with Y up; he always looks to the left.
constexpr std::uint32_t kFiresUp = 0x08053340u, kFiresAhead = 0x08053388u;
constexpr int kUpX = -8, kUpY = 32, kAheadX = -20, kAheadY = 28;
constexpr int kSplashPace = 1, kSmokePace = 1;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

bool is_one(std::uint32_t actor) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t type = msa::read16(actor + kType);
    return type >= kFirstType && type <= kLastType;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    if (msa::sheet_death_of(actor)) return true;
    const std::uint32_t state = msa::read32(actor + kState);
    if (!is_one(actor) || state < kCodeFirst || state >= kCodeEnd) return false;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) return false;  // Dying as the game has it.
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void effect(std::uint32_t actor, const char* set, int x, int y, int pace, bool over) {
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::sheet_effect(g_sheet, set, s16(body + kBodyX) + x, s16(body + kBodyY) + y, msa::read8(actor + kPriority) & 3, msa::read16(actor + kDepth) + (over ? 1u : 0xFFFFFFFFu),
                      pace, over);
}

void fires(std::uint32_t pc) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_one(actor) || !msa::arcade_enemies()) return;
    if (pc == kFiresUp) effect(actor, "smoke", kUpX, kUpY, kSmokePace, true);
    else effect(actor, "smoke", kAheadX, kAheadY, kSmokePace, true);
}

void dies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!is_one(actor) || !msa::new_deaths()) return;
    effect(actor, "splash", 0, 0, kSplashPace, false);
    msa::SheetDeath death{"die"};
    death.stays = death.shadow = false;
    death.floats = true;
    death.scream = msa::scream_of(msa::death_kind(actor));
    msa::sheet_death(g_sheet, actor, death);
}

void log_state(std::uint32_t pc) {
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kBody);
    std::fprintf(stderr, "[floaters] step %u actor %08X state %08X at %d,%d\n", msa::read16(kSteps), g_cpu.R[0], pc, s16(body + kBodyX), s16(body + kBodyY));
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_FLOATERS_LOG") != nullptr;
    g_loaded = msa::load_sheet("floaters.bin", kPalette, {"die", "splash", "smoke"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    for (const std::uint32_t shot : {kFiresUp, kFiresAhead}) msa::before(shot, fires);
    msa::before(kDies, dies);
    if (!g_log) return;
    for (const std::uint32_t state : {0x08052C7Cu, 0x08052D70u, kFiresUp, kFiresAhead, 0x08052F80u, kDies, 0x080530C0u}) msa::before(state, log_state);
}

}  // namespace

MSA_LIVE_FEATURE(floater_art, "floater_art", nullptr, install, nullptr, changed);
