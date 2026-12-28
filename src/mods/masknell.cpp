// The Marksnell, the small helicopter, types 0x55 to 0x58, drawn from the player's sheet, which tools/masknell.py cuts into build/masknell.bin: the rotor
// with the arcade's six pictures in place of three, at each of its eight poses, and its shots in the arcade's colors. Feature masknell_art. See CLAUDE.md,
// "The Marksnell". Only pictures: nothing feeds the game.
#include <algorithm>
#include <cmath>
#include <map>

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

msa::Sheet g_sheet, g_red;  // The second one is the sheet's "Ringleader", for the one that leads a row (helicopters.cpp).
bool g_on = true, g_loaded = false;

// Over the soldier it hovers by a fraction of a pixel, around the edge between two, so that its picture went a pixel up and down every four steps, and to a side every five
// or six, on the GBA too: it shook (the player's bug mark of 2026-12-24). So it stays at a pixel until it is this far past it.
constexpr std::uint32_t kBody = 0xA4u, kPlaceX = 0x14u, kPlaceY = 0x18u;
constexpr double kStays = 0.6;
struct Held {
    std::uint16_t step = 0u;
    int x = 0, y = 0;
};
std::map<std::uint32_t, Held> g_held;

int held(int at, double place) { return place >= at - kStays && place < at + 1 + kStays ? at : static_cast<int>(std::floor(place)); }

// How far its picture goes from the pixel the game draws it at.
void steady(std::uint32_t actor, int* dx, int* dy) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const double x = static_cast<std::int32_t>(msa::read32(body + kPlaceX)) / 65536.0, y = static_cast<std::int32_t>(msa::read32(body + kPlaceY)) / 65536.0;
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, added] = g_held.try_emplace(actor);
    Held& one = found->second;
    const bool goes_on = !added && static_cast<std::uint16_t>(now - one.step) <= 2u;
    one = {now, goes_on ? held(one.x, x) : static_cast<int>(std::floor(x)), goes_on ? held(one.y, y) : static_cast<int>(std::floor(y))};
    *dx = one.x - static_cast<int>(std::floor(x));
    *dy = one.y - static_cast<int>(std::floor(y));
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
    const std::size_t pose = msa::read16(kPose);
    const bool flies = at >= kFlies && at < kFliesEnd && pose < kPoses;
    const msa::SheetCel* cel = nullptr;
    msa::Sheet& sheet = msa::leads_a_row(actor) ? g_red : g_sheet;
    if (flies) {
        const bool stopped = msa::read16(msa::read32(actor + kAnimation) + kRecordSpeed) == 0u;
        cel = msa::sheet_cel(sheet, "fly", pose * kRotors + (stopped ? kStopped[(at - kFlies) / kFliesSize] : msa::read16(kSteps) % kRotors));
    } else {
        cel = msa::sheet_cel(sheet, actor);
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(sheet, actor, cel), flipped);
    if (flies) {
        int dx = 0, dy = 0;
        steady(actor, &dx, &dy);
        picture->left += dx;
        picture->top -= dy;
    }
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("masknell.bin", kPalette, {"fly"}, &g_sheet) && g_sheet.sets["fly"].size() == kPoses * kRotors;
    if (!g_loaded) return;
    // Each color of the first row of that picture for the one under it.
    g_red = g_sheet;
    if (const auto found = g_sheet.sets.find("red"); found != g_sheet.sets.end() && !found->second.empty()) {
        const msa::SheetCel colors = g_sheet.cels[found->second[0]];
        for (const std::uint32_t number : g_sheet.sets["fly"]) {
            for (std::vector<std::uint16_t>& side : g_red.cels[number].pixels) {
                for (std::uint16_t& pixel : side) {
                    const auto first = colors.pixels[0].begin(), last = first + colors.width, at = std::find(first, last, pixel);
                    if (pixel != 0u && at != last) pixel = *(at + colors.width);
                }
            }
        }
    }
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(masknell_art, "masknell_art", nullptr, install, nullptr, changed);
