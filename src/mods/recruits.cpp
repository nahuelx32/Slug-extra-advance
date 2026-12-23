// The recruits of Mission 1, the young prisoners (types 0xBF to 0xC4) and those with a rifle (0x66 and 0x67), drawn from the player's sheets, which
// tools/recruits.py cuts into build/recruits.bin: walking, running, with the rifle and saluting. The sheets have no more, and what is only of this
// game, tied, let go, the cage and the sack, stays the GBA's, whose colors are the same. Feature recruit_art. Only pictures: nothing feeds the game.
#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kFrames = 0x3Cu, kRecruitFrames = 0x087A09B0u, kPalette = 0x1A9u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0 || msa::read32(actor + kFrames) != kRecruitFrames) return false;
    const msa::SheetCel* cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("recruits.bin", kPalette, {}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(recruit_art, "recruit_art", nullptr, install, nullptr, changed);
