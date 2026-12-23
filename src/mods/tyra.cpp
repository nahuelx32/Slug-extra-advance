// Tyra drawn with all of the arcade's frames, from the player's sheet, which tools/tyra.py cuts into build/tyra.bin. Feature tyra_art. Only pictures:
// nothing feeds the game. It goes in batches: what the file has no picture for stays the GBA's, whose colors and places are the same.
//
// A soldier on foot is one actor with two animations, the legs' at the actor's own record and the other half's in the soldier's data, +0x1C, drawn one after
// the other (0x080157DE), or one alone for the whole of her, as crouched. The game's function that draws an animation, 0x08011638, has its record in r6 as
// it calls the drawer.
#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kFrames = 0x3Cu, kTyraFrames = 0x08456C64u, kPalette = 0x003u, kStackPalette = 4u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// A copy lit in light blue as a weapon is taken (weapon_fx.cpp), from the colors of the palette in the low half of its number.
constexpr std::uint32_t kPalettes = 0x083CD108u, kLitShift = 16u;

void lit(msa::Sheet& sheet) {
    const std::uint32_t id = sheet.palette & 0xFFFFu, colors = msa::read32(kPalettes + (id >> 9) * 4u) + (id & 0x1FFu) * 32u;
    const bool all = sheet.palette >> kLitShift == static_cast<std::uint32_t>(msa::Lit::All);
    for (msa::SheetCel& cel : sheet.cels) {
        for (auto& pixels : cel.pixels) {
            for (std::uint16_t& pixel : pixels) {
                if (pixel == 0u) continue;
                const bool is_entry = (pixel & 0xC000u) == 0x4000u;
                const std::uint32_t entry = is_entry ? pixel & 15u : 0u, color = is_entry ? msa::read16(colors + entry * 2u) & 0x7FFFu : pixel & 0x7FFFu;
                pixel = static_cast<std::uint16_t>(0x8000u | (all || entry == 2u || entry == 3u ? msa::lit_color(color) : color));
            }
        }
    }
    sheet.colored = true;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::read32(actor + kFrames) != kTyraFrames) return false;
    // In the palette of this frame, as her blinks are others.
    const std::uint32_t id = msa::palette_id(msa::read32(g_cpu.R[13] + kStackPalette) & 0xFFu), now = static_cast<std::uint32_t>(msa::lit_soldier(actor));
    const msa::SheetCel* cel = msa::sheet_cel_of(now == 0u ? msa::sheet_worn(g_sheet, id) : msa::sheet_worn(g_sheet, id | now << kLitShift, lit), g_cpu.R[6]);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->in_order = picture->each = true;
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("tyra.bin", kPalette, {}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(tyra_art, "tyra_art", nullptr, install, nullptr, changed);
