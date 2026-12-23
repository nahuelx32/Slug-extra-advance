// The poison maggots of Mission 3 and the Dungeon, types 0xC6 and 0xC7, drawn from the player's sheet, which tools/maggots.py cuts into
// build/maggots.bin: the arcade's pictures between the GBA's, in the same colors. As one crawls on a slope or rolls through the air the GBA turns its
// one picture, and the sheet has them drawn at those angles. Their gas stays the GBA's, and the maggot's own body while it comes out. Feature
// maggot_art. See CLAUDE.md, "The maggots and the recruits". Only pictures: nothing feeds the game.
#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kAnimation = 0x78u, kAngle = 0x1Fu, kFrames = 0x3Cu, kMaggotFrames = 0x087A603Cu, kPalette = 0x1AAu;
constexpr int kRolls = 0x0C, kPicturesOfTurn = 32;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// The picture of the same moment of crawling, for the way the ground leans.
const msa::SheetCel* on_slope(const msa::SheetCel* cel, const char* set) {
    const std::size_t count = g_sheet.sets["crawl"].size();
    for (std::size_t i = 0u; i < count; ++i)
        if (msa::sheet_cel(g_sheet, "crawl", i) == cel) return msa::sheet_cel(g_sheet, set, i);
    return nullptr;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0 || msa::read32(actor + kFrames) != kMaggotFrames) return false;
    const msa::SheetCel* cel = msa::sheet_cel(g_sheet, actor);
    // 256 a turn, to the left. The game turns the frame first and mirrors it after, as the picture is here, so the angle is the same either way.
    const int angle = msa::read8(msa::read32(actor + kAnimation) + kAngle);
    if (msa::sheet_frame(actor) == kRolls) {
        cel = msa::sheet_cel(g_sheet, "roll", static_cast<std::size_t>((kPicturesOfTurn + 8 - ((angle + 4) >> 3) % kPicturesOfTurn) % kPicturesOfTurn));
    } else if (cel != nullptr && angle >= 8 && angle < 248) {
        cel = on_slope(cel, angle < 128 ? "up" : "down");
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("maggots.bin", kPalette, {"crawl", "up", "down", "roll"}, &g_sheet) && g_sheet.sets["roll"].size() == kPicturesOfTurn;
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(maggot_art, "maggot_art", nullptr, install, nullptr, changed);
