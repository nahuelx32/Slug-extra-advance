// The Masknell, the small helicopter, types 0x55 to 0x58, drawn from the player's sheet, which tools/masknell.py cuts into build/masknell.bin: the rotor
// with the arcade's six pictures in place of three, at each of its eight poses, and its shots in the arcade's colors. Feature masknell_art. See CLAUDE.md,
// "The Masknell". Only pictures: nothing feeds the game.
#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kAnimation = 0x78u, kRecordSpeed = 0x1Au;
constexpr std::uint32_t kPalette = 0x01Cu, kCodeFirst = 0x08039DA4u, kCodeEnd = 0x0803C488u;
// Its animation is three waits, each with one frame for each pose, and which one goes by this word of the game's as it is drawn.
constexpr std::uint32_t kFlies = 0x086823ACu, kFliesEnd = 0x0868248Du, kPose = 0x03004600u;
constexpr std::size_t kPoses = 8u, kRotors = 6u;
// As it falls the game stops its animation, and the rotor with it, at any of those three: the picture here like each one, by where its wait ends.
constexpr std::uint32_t kFliesSize = 75u;
constexpr std::size_t kStopped[] = {0u, 4u, 5u};

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
    const std::size_t pose = msa::read16(kPose);
    const bool flies = at >= kFlies && at < kFliesEnd && pose < kPoses;
    const msa::SheetCel* cel = nullptr;
    if (flies) {
        const bool stopped = msa::read16(msa::read32(actor + kAnimation) + kRecordSpeed) == 0u;
        cel = msa::sheet_cel(g_sheet, "fly", pose * kRotors + (stopped ? kStopped[(at - kFlies) / kFliesSize] : msa::read16(kSteps) % kRotors));
    } else {
        cel = msa::sheet_cel(g_sheet, actor);
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("masknell.bin", kPalette, {"fly"}, &g_sheet) && g_sheet.sets["fly"].size() == kPoses * kRotors;
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(masknell_art, "masknell_art", nullptr, install, nullptr, changed);
