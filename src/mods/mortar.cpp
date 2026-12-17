// The mortar soldier, type 0x16, drawn from the player's sheet, which tools/mortar.py cuts into build/mortar.bin: what he does with all the arcade's
// frames, the ring of smoke, the shell and the tube thrown as he dies at each angle, which the GBA makes by turning one frame. Feature mortar_art.
// See CLAUDE.md, "The mortar soldier". Only pictures: nothing feeds the game.
//
// The shell also leaves a trail of smoke, which the GBA does not have, so it goes with the modes: msa::arcade_enemies, from shields.cpp.
#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kPriority = 0x2Fu, kAnimation = 0x78u, kBody = 0xA4u;
constexpr std::uint32_t kBodyX = 0x16u, kBodyY = 0x1Au, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kMortar = 0x16u, kPalette = 0x014u;
// His code and his ring's, with the tube's two states between.
constexpr std::uint32_t kCodeFirst = 0x08033AE8u, kTubeStarts = 0x08033DFDu, kTubeTurns = 0x08033E75u, kShellStarts = 0x08033F61u, kShellFlies = 0x08034071u;
constexpr std::uint32_t kTrailDepth = 0x1000u;  // Behind soldiers, and explosions, which are at 0x1001.
constexpr int kTrailEvery = 3, kTrailPace = 1;  // In steps, by eye: there is no measure of the arcade's.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// In the colors of his uniform.
msa::Sheet& worn(std::uint32_t actor) { return msa::sheet_worn(g_sheet, msa::uniform_of(actor, kPalette)); }

// An angle is in 256ths of a turn, to the left from up for the shell, and from the GBA's own frame, its mouth to the left, for the tube.
const msa::SheetCel* shell(msa::Sheet& sheet, int angle, bool* mirrored) {
    *mirrored = angle > 128;
    return msa::sheet_cel(sheet, "shell", static_cast<std::size_t>(((*mirrored ? 256 - angle : angle) * 15 + 64) / 128));
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state > kShellFlies) return false;
    const int angle = msa::read8(msa::read32(actor + kAnimation) + kRecordAngle);
    msa::Sheet& sheet = worn(actor);
    const msa::SheetCel* cel = nullptr;
    if (state == kShellStarts || state == kShellFlies) {
        cel = shell(sheet, angle, &flipped);
    } else if (msa::read16(actor + kType) != kMortar) {
        return false;
    } else if (state == kTubeStarts || state == kTubeTurns) {
        cel = msa::sheet_cel(sheet, "tube", static_cast<std::size_t>(((angle + 8) >> 4) & 15));
    } else {
        cel = msa::sheet_cel(sheet, actor);
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

// A puff where the shell is before it moves, so behind it.
void shell_flies(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (!g_on || !g_loaded || !msa::arcade_enemies() || msa::actor_number(actor) < 0) return;
    if ((msa::read16(kSteps) + static_cast<std::uint32_t>(msa::actor_number(actor))) % kTrailEvery != 0u) return;
    const std::uint32_t body = msa::read32(actor + kBody);
    msa::sheet_effect(worn(actor), "trail", static_cast<std::int16_t>(msa::read16(body + kBodyX)), static_cast<std::int16_t>(msa::read16(body + kBodyY)),
                      msa::read8(actor + kPriority) & 3, kTrailDepth, kTrailPace);
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("mortar.bin", kPalette, {"shell", "tube", "trail"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kShellFlies & ~1u, shell_flies);
}

}  // namespace

MSA_LIVE_FEATURE(mortar_art, "mortar_art", nullptr, install, nullptr, changed);
