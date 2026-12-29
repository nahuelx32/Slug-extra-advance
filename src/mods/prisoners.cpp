// The old prisoners, Hyakutaro among them, and Rumi, types 0x5C to 0x61, 0x64 and 0x65, drawn from the player's sheet, which tools/prisoners.py cuts into
// build/prisoners.bin: all that they do, with the arcade's pictures between the GBA's and its colors, and the ropes, the trunk and the ball that go
// with them. Feature prisoner_art. The young ones of Mission 1 have frames of their own, and are not here. See CLAUDE.md, "The prisoners and Allen Jr.".
// Only pictures: nothing feeds the game.
//
// Rumi's walk, by the player's clip of Metal Slug X of 2026-12-27: 16 pictures a round, each with a move of its own that keeps the foot on the ground where it was. The game has every
// second one, and moves her by what both would, up to 12 pixels at once: the same 44 pixels in the same time. So here each picture is shown when and where the arcade has it, up to
// 7 pixels from her place, and the game has her where it had her.
//
// And Madoka, who is Rumi in other colors, those that the sheet has beside hers, for one that spawns.cpp marks as her: also with the feature off, as the game has no picture of her.
//
// MSA_SHEETS_LOG=1 prints, once each, the places of the animations that the sheet has nothing for.
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <set>
#include <string_view>
#include <unordered_map>

namespace {

constexpr std::uint32_t kAnimation = 0x78u, kFrames = 0x3Cu, kPrisonerFrames = 0x085FFE58u, kPalette = 0x139u, kSteps = 0x03002B00u;
constexpr std::uint32_t kBallFlies = 0x085F11E3u;  // Where the ball's one wait is, which goes on for as long as it flies.

// Her two walks, with what she carries and without: where the first picture's commands are, what the loop goes back from, where the second one's are, with 13 bytes for each of the
// rest, and when each of the game's pictures starts, in halves of a step. Then the arcade's: the set, when each starts and how far she has gone by then, measured in the clip.
struct Walk {
    std::uint32_t start, loops, second;
    int from[8];
    const char* set;
    int shown[16], at[16];
};
constexpr Walk kWalks[] = {
    {0x085F11E5u, 0x085F124Eu, 0x085F11F3u, {0, 14, 22, 36, 52, 66, 74, 88}, "rumiwalk", {0, 6, 10, 14, 20, 28, 38, 44, 52, 58, 62, 66, 72, 80, 90, 96}, {0, 4, 5, 6, 4, 8, 15, 17, 20, 26, 26, 26, 25, 30, 39, 40}},
    {0x085F1250u, 0x085F12B7u, 0x085F125Cu, {0, 10, 18, 26, 36, 46, 54, 62}, "rumilite", {0, 4, 8, 12, 16, 20, 26, 30, 36, 40, 44, 48, 52, 56, 62, 66}, {0, 5, 5, 6, 4, 10, 15, 17, 20, 26, 26, 26, 25, 30, 39, 42}},
};
constexpr int kWalked[] = {0, 4, 9, 19, 20, 26, 32, 44};  // How far the game has taken her as each of its pictures starts.
constexpr std::uint32_t kWaitLeft = 0x18u, kPictureBytes = 13u, kMoveBytes = 3u, kFlip = 0x27u;

struct Ahead {
    std::uint32_t step;
    int pixels;
};
std::unordered_map<std::uint32_t, Ahead> g_ahead;  // Of each one's place, to where she looks.

msa::Sheet g_sheet, g_madoka;
bool g_on = true, g_loaded = false, g_log = false;
std::set<std::uint32_t> g_missing;

// Which picture of the arcade's walk she shows and how far ahead of her place, or null if she is not walking.
const msa::SheetCel* walks(msa::Sheet& sheet, std::uint32_t record, int* pixels) {
    const std::uint32_t at = msa::read32(record);
    for (const Walk& walk : kWalks) {
        if (at < walk.start || at > walk.loops) continue;
        const std::uint32_t past = at - walk.second;
        std::size_t which = 0u;
        if (at >= walk.second && at != walk.loops) {
            if (past % kPictureBytes != 0u && past % kPictureBytes != kMoveBytes) return nullptr;
            which = past / kPictureBytes + 1u;
        }
        if (which >= std::size(walk.from)) return nullptr;
        const auto slot = sheet.slots.find(at);
        if (slot == sheet.slots.end()) return nullptr;
        const int length = static_cast<int>(slot->second.length), left = static_cast<std::int16_t>(msa::read16(record + kWaitLeft));
        const int now = walk.from[which] + (left <= 0 ? 0 : std::clamp(length - (left + 0xFF >> 8), 0, length - 1));
        const std::size_t shown = static_cast<std::size_t>(std::upper_bound(std::begin(walk.shown), std::end(walk.shown), now) - std::begin(walk.shown)) - 1u;
        *pixels = walk.at[shown] - kWalked[which];
        return msa::sheet_cel(sheet, walk.set, shown);
    }
    return nullptr;
}

// As she stops, back to her place a pixel a step.
bool goes_back(std::uint32_t actor, int* pixels) {
    const auto found = g_ahead.find(actor);
    if (found == g_ahead.end()) return false;
    Ahead& kept = found->second;
    const std::uint32_t now = msa::read32(kSteps);
    if (now == kept.step + 1u && kept.pixels != 0) kept = {now, kept.pixels - (kept.pixels > 0 ? 1 : -1)};
    if (now != kept.step || kept.pixels == 0) return g_ahead.erase(found), false;
    *pixels = kept.pixels;
    return true;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_loaded || msa::actor_number(actor) < 0 || msa::read32(actor + kFrames) != kPrisonerFrames) return false;
    const bool madoka = msa::is_madoka(actor);
    // Hyakutaro, by the steps of what he does, as in the arcade. The GBA has no picture of his kick.
    const char* set = nullptr;
    std::size_t index = 0u;
    if (msa::hyakutaro_shows(actor, &set, &index) && (g_on || std::string_view(set) == "hykick")) {
        const std::size_t count = g_sheet.sets[set].size();
        const msa::SheetCel* const his = count != 0u ? msa::sheet_cel(g_sheet, set, index % count) : nullptr;
        if (his == nullptr) return false;
        *picture = msa::sheet_picture(*his, flipped);
        return true;
    }
    if (!g_on && !madoka) return false;
    msa::Sheet& sheet = madoka ? g_madoka : g_sheet;
    const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
    int ahead = 0;
    const msa::SheetCel* cel = walks(sheet, msa::read32(actor + kAnimation), &ahead);
    const bool leaps = cel != nullptr || goes_back(actor, &ahead);
    if (cel != nullptr) g_ahead[actor] = {msa::read32(kSteps), ahead};
    else cel = msa::sheet_cel(sheet, actor);
    if (cel == nullptr) {
        if (g_log && g_missing.insert(at).second) std::fprintf(stderr, "[prisoners] nothing for %08X, state %08X\n", at, msa::read32(actor + 8u));
        return false;
    }
    if (at >= kBallFlies - 10u && at <= kBallFlies) cel = msa::sheet_cel(g_sheet, "ball", msa::read16(kSteps) & 1u);
    *picture = msa::sheet_picture(*cel, flipped);
    if (leaps) {
        const int moved = (msa::read8(actor + kFlip) & 1u) != 0u ? -ahead : ahead;  // Her frames look to the right.
        picture->left += moved;
        msa::picture_moved(actor, moved);
    }
    return true;
}

// The set "madoka" is one picture of two rows, Rumi's colors and under each one hers.
void make_madoka() {
    g_madoka = g_sheet;
    const msa::SheetCel& colors = g_sheet.cels[g_sheet.sets["madoka"].front()];
    std::unordered_map<std::uint16_t, std::uint16_t> hers;
    for (int i = 0; i < colors.width; ++i) hers[colors.pixels[0][static_cast<std::size_t>(i)]] = colors.pixels[0][static_cast<std::size_t>(colors.width + i)];
    for (msa::SheetCel& cel : g_madoka.cels) {
        for (auto& pixels : cel.pixels) {
            for (std::uint16_t& pixel : pixels) {
                if (const auto found = hers.find(pixel); found != hers.end()) pixel = found->second;
            }
        }
    }
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_SHEETS_LOG") != nullptr;
    g_loaded = msa::load_sheet("prisoners.bin", kPalette, {"ball", "special", "rumiwalk", "rumilite", "madoka", "balls", "hythrow", "hykick", "hylook", "hywalk", "hyturn"}, &g_sheet) && g_sheet.sets["ball"].size() == 2u && g_sheet.sets["special"].size() == 2u &&
               g_sheet.sets["rumiwalk"].size() == 16u && g_sheet.sets["rumilite"].size() == 16u;
    if (!g_loaded) return;
    make_madoka();
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

bool msa::special_picture(Special which, ArtPicture* picture) {
    if (!g_loaded) return false;
    const SheetCel* const cel = which == Special::Madoka ? sheet_cel(g_madoka, "special", static_cast<std::size_t>(Special::Rumi)) : sheet_cel(g_sheet, "special", static_cast<std::size_t>(which));
    if (cel == nullptr) return false;
    *picture = {cel->pixels[0].data(), cel->width, cel->height};
    return true;
}

MSA_LIVE_FEATURE(prisoner_art, "prisoner_art", nullptr, install, nullptr, changed);
