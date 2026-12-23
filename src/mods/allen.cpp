// Allen Jr., of Mission 5, type 0x75, drawn from the player's sheet, which tools/allen.py cuts into build/allen.bin: all his frames, with the arcade's
// between them and its colors, his shirt, his hat and the gun he takes. Feature allen_art. His hit with the gun in his hands stays with
// arcade_difficulty.cpp, which has its own pictures. See CLAUDE.md, "The prisoners and Allen Jr.". Only pictures: nothing feeds the game.
//
// MSA_SHEETS_LOG=1 prints, once each, the places of the animations that the sheet has nothing for.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>
#include <set>

namespace {

constexpr std::uint32_t kAnimation = 0x78u, kFrames = 0x3Cu, kAllenFrames = 0x086BCEA8u, kPalette = 0x025u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;
std::set<std::uint32_t> g_missing;

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0 || msa::read32(actor + kFrames) != kAllenFrames || msa::allen_hits(actor)) return false;
    const msa::SheetCel* cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) {
        const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
        if (g_log && g_missing.insert(at).second) std::fprintf(stderr, "[allen] nothing for %08X, state %08X\n", at, msa::read32(actor + 8u));
        return false;
    }
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_SHEETS_LOG") != nullptr;
    g_loaded = msa::load_sheet("allen.bin", kPalette, {}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(allen_art, "allen_art", nullptr, install, nullptr, changed);
