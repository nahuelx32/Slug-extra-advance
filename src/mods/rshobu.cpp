// The R-Shobu, the helicopter with bombs, types 0x4D and 0x59 to 0x5B, drawn from the player's sheet, which tools/rshobu.py cuts into build/rshobu.bin. The
// game works out one of seven tilts for it, by its speed, and draws them all alike: here each has its own picture, and its own five of the rotor. Its
// bombs swing as they fall, and the smoke that they leave has eight pictures in place of five. Feature rshobu_art. See CLAUDE.md, "The R-Shobu". Only
// pictures: nothing feeds the game.
#include "enemy_sheets.h"

#include <algorithm>
#include <iterator>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kParent = 0x14u, kData = 0xCCu, kTilt = 0x2Bu, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kPalette = 0x01Du;
// The code of each of its parts, which are actors of their own: itself, its rotor, a bomb and the smoke that a bomb leaves where it was.
constexpr std::uint32_t kBodyFirst = 0x080355B4u, kBodyEnd = 0x08035E38u, kRotorFirst = 0x08036640u, kRotorEnd = 0x080366F4u, kBombFirst = 0x08036980u, kBombEnd = 0x08036B58u, kSmokeEnd = 0x08036BD0u;
constexpr int kTilts = 7, kLevel = 3, kBlades = 5;
// A bomb swings from side to side around the straight one, the fourth, a picture every two steps. By eye: there is no measure from the arcade.
constexpr std::uint8_t kSwing[] = {3, 4, 5, 6, 6, 5, 4, 3, 2, 1, 0, 0, 1, 2};
constexpr std::uint32_t kSwingPace = 2u;
// As it turns its mast moves to the middle, and the rotor with it: by the pictures of that set, in pixels back from where it is in flight.
constexpr int kMastMoves[] = {1, 2, 3, 4, 5, 6, 6};

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// Since when each bomb falls. Kept in the host, as it is only for the picture.
struct Seen {
    std::uint16_t first = 0u, last = 0u;
};
std::unordered_map<std::uint32_t, Seen> g_bombs;

std::uint32_t falling_for(std::uint32_t bomb) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, is_new] = g_bombs.try_emplace(bomb, Seen{now, now});
    if (static_cast<std::uint16_t>(now - found->second.last) > 1u) found->second.first = now;
    found->second.last = now;
    return static_cast<std::uint16_t>(now - found->second.first);
}

// The game's goes from nose down, forward, to nose up, and the pictures the other way.
int tilt_of(std::uint32_t actor) { return kTilts - 1 - std::clamp<int>(static_cast<std::int8_t>(msa::read8(msa::read32(actor + kData) + kTilt)), 0, kTilts - 1); }

// Its place among those of it turning, or -1 if this is none of them.
int turning(const msa::SheetCel* cel) {
    const std::vector<std::uint32_t>& set = g_sheet.sets["turn"];
    const auto found = cel == nullptr ? set.end() : std::find(set.begin(), set.end(), static_cast<std::uint32_t>(cel - g_sheet.cels.data()));
    return found == set.end() ? -1 : static_cast<int>(found - set.begin());
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    const msa::SheetCel* cel = nullptr;
    int back = 0;
    if (state >= kBodyFirst && state < kBodyEnd) {
        cel = msa::sheet_cel(g_sheet, actor);  // Turning.
        if (cel == nullptr) cel = msa::sheet_cel(g_sheet, "fly", static_cast<std::size_t>(tilt_of(actor)));
    } else if (state >= kRotorFirst && state < kRotorEnd) {
        // The game draws it on every other step.
        const int turn = turning(msa::sheet_cel(g_sheet, msa::read32(actor + kParent))), tilt = turn >= 0 ? kLevel : tilt_of(actor);
        cel = msa::sheet_cel(g_sheet, "rotor", static_cast<std::size_t>(tilt * kBlades) + msa::read16(kSteps) / 2u % kBlades);
        if (turn >= 0) back = kMastMoves[turn];
    } else if (state >= kBombFirst && state < kBombEnd) {
        cel = msa::sheet_cel(g_sheet, "bomb", kSwing[falling_for(actor) / kSwingPace % std::size(kSwing)]);
    } else if (state >= kBombEnd && state < kSmokeEnd) {
        cel = msa::sheet_cel(g_sheet, actor);
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    picture->left += flipped ? -back : back;
    return true;
}

void level_loads(std::uint32_t) { g_bombs.clear(); }

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("rshobu.bin", kPalette, {"fly", "turn", "rotor", "bomb"}, &g_sheet) && g_sheet.sets["fly"].size() == static_cast<std::size_t>(kTilts) &&
               g_sheet.sets["turn"].size() == std::size(kMastMoves) && g_sheet.sets["rotor"].size() == static_cast<std::size_t>(kTilts * kBlades);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(rshobu_art, "rshobu_art", nullptr, install, nullptr, changed);
