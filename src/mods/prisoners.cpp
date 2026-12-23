// The old prisoners, Hyakutaro among them, and Rumi, types 0x5C to 0x61, 0x64 and 0x65, drawn from the player's sheet, which tools/prisoners.py cuts into
// build/prisoners.bin: all that they do, with the arcade's pictures between the GBA's and its colors, and the ropes, the trunk and the ball that go
// with them. Feature prisoner_art. The young ones of Mission 1 have frames of their own, and are not here. See CLAUDE.md, "The prisoners and Allen Jr.".
// Only pictures: nothing feeds the game.
//
// MSA_SHEETS_LOG=1 prints, once each, the places of the animations that the sheet has nothing for.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>
#include <set>

namespace {

constexpr std::uint32_t kAnimation = 0x78u, kFrames = 0x3Cu, kPrisonerFrames = 0x085FFE58u, kPalette = 0x139u, kSteps = 0x03002B00u;
constexpr std::uint32_t kBallFlies = 0x085F11E3u;  // Where the ball's one wait is, which goes on for as long as it flies.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;
std::set<std::uint32_t> g_missing;

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0 || msa::read32(actor + kFrames) != kPrisonerFrames) return false;
    const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
    const msa::SheetCel* cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) {
        if (g_log && g_missing.insert(at).second) std::fprintf(stderr, "[prisoners] nothing for %08X, state %08X\n", at, msa::read32(actor + 8u));
        return false;
    }
    if (at >= kBallFlies - 10u && at <= kBallFlies) cel = msa::sheet_cel(g_sheet, "ball", msa::read16(kSteps) & 1u);
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_SHEETS_LOG") != nullptr;
    g_loaded = msa::load_sheet("prisoners.bin", kPalette, {"ball"}, &g_sheet) && g_sheet.sets["ball"].size() == 2u;
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(prisoner_art, "prisoner_art", nullptr, install, nullptr, changed);
