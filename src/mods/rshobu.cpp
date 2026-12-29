// The R-Shobu, the helicopter with bombs, types 0x4D and 0x59 to 0x5B, drawn from the player's sheet, which tools/rshobu.py cuts into build/rshobu.bin. The
// game works out one of seven tilts for it, by its speed, and draws them all alike: here each has its own picture, and its own five of the rotor. Its
// bombs swing as they fall, and the smoke that they leave has eight pictures in place of five. The one with missiles (helicopters.cpp) has its launcher, as
// it comes out and at each tilt, and the missile at the few angles it leaves at. Feature rshobu_art. See CLAUDE.md, "The R-Shobu". Only pictures: nothing
// feeds the game.
#include "enemy_sheets.h"

#include <algorithm>
#include <iterator>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kParent = 0x14u, kData = 0xCCu, kTilt = 0x2Bu, kPriority = 0x2Fu, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kPalette = 0x01Du;
// The code of each of its parts, which are actors of their own: itself, its rotor, a bomb and the smoke that a bomb leaves where it was.
constexpr std::uint32_t kBodyFirst = 0x080355B4u, kBodyEnd = 0x08035E38u, kRotorFirst = 0x08036640u, kRotorEnd = 0x080366F4u, kBombFirst = 0x08036980u, kBombEnd = 0x08036B58u, kSmokeEnd = 0x08036BD0u;
constexpr int kTilts = 7, kLevel = 3, kBlades = 5;
// A bomb swings from side to side around the straight one, the fourth, a picture every two steps. By eye: there is no measure from the arcade.
constexpr std::uint8_t kSwing[] = {3, 4, 5, 6, 6, 5, 4, 3, 2, 1, 0, 0, 1, 2};
constexpr std::uint32_t kSwingPace = 2u;
// As it turns its mast moves to the middle, and the rotor with it: by the pictures of that set, in pixels back from where it is in flight.
constexpr int kMastMoves[] = {1, 2, 3, 4, 5, 6, 6};

// The launcher and the missile. The first slides out from behind the body in the GBA's, so far up at first (0x080362A8), which the pictures have in them.
constexpr std::uint32_t kLauncherFirst = 0x080361A4u, kLauncherOpens = 0x0803628Cu, kLauncherFires = 0x080362F8u, kLauncherShuts = 0x080363B0u, kLauncherEnd = 0x08036464u, kMissileFirst = 0x08035E38u, kMissileGoes = 0x08036028u, kMissileEnd = 0x080360F8u, kBody = 0xA4u, kLocalY = 6u;
// Where the round of the one with missiles is (helicopters.cpp), and by it which of the nine pictures the launcher comes out and goes back with, one a step, as in the clip.
constexpr std::uint32_t kPhase = 0x40u, kMark = 0x46u, kMarked = 0xE11Cu, kAge = 0x60u;
constexpr std::uint32_t kFireDepth = 0xE0EFu;  // Just behind its missiles, whose own is one more, and in front of all of the helicopter.
constexpr int kOpensAt = 3, kClosesAt = 101, kSlides = 16, kLastOpen = 8;
constexpr std::uint8_t kOpening[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 8}, kClosing[] = {6, 6, 6, 5, 5, 4, 3, 2, 1, 0};
// The missile's cells: from 8 on two for each lie, level, with its tail lower and lower, three, and higher and higher. It leaves by the tilt of who fires it and comes level.
constexpr int kLies = 8, kTailLower = 10, kTailHigher = 16, kKeepsItFor = 4, kEachLie = 3, kLevelFires = 8;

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

// How the launcher looks, by the round of its helicopter, or for the one with no round by what it does and how far out it is, `lower` rows short. As it comes out
// and goes back it is also by the tilt: with the level one's, as it was, there was a gap under a body with its nose up (the player's mark of 2026-12-28).
const msa::SheetCel* launcher_of(std::uint32_t helicopter, std::uint32_t state, int lower) {
    const std::uint32_t data = msa::read32(helicopter + kData);
    const auto opened = [helicopter](int step) { return msa::sheet_cel(g_sheet, "opens", static_cast<std::size_t>(tilt_of(helicopter) * (kLastOpen + 1) + step)); };
    if (msa::read16(data + kMark) != kMarked) {
        if (state < kLauncherOpens) return msa::sheet_cel(g_sheet, "blank", 0u);
        if (state < kLauncherFires || state >= kLauncherShuts) return opened(std::clamp((kSlides - lower) / 2, 0, kLastOpen));
        return msa::sheet_cel(g_sheet, "launch", static_cast<std::size_t>(tilt_of(helicopter)));
    }
    const int phase = static_cast<int>(msa::read16(data + kPhase)) - 1;  // Which it has moved on by then.
    if (phase >= kOpensAt && phase < kOpensAt + static_cast<int>(std::size(kOpening))) return opened(kOpening[phase - kOpensAt]);
    if (phase >= kClosesAt && phase < kClosesAt + static_cast<int>(std::size(kClosing))) return opened(kClosing[phase - kClosesAt]);
    if (phase < kOpensAt || phase >= kClosesAt) return msa::sheet_cel(g_sheet, "blank", 0u);
    return msa::sheet_cel(g_sheet, "launch", static_cast<std::size_t>(tilt_of(helicopter)));
}

const msa::SheetCel* missile_of(std::uint32_t missile, std::uint32_t state) {
    const int step = msa::read16(kSteps), age = msa::read16(msa::read32(missile + kData) + kAge);
    if ((state & ~1u) == kMissileGoes) return msa::sheet_cel(g_sheet, "missile", static_cast<std::size_t>(step % kLevelFires));
    // Nose up it has its tail lower.
    const int leaves = tilt_of(missile) - kLevel, since = std::max(0, age - kKeepsItFor + kEachLie) / kEachLie, off = std::max(0, std::abs(leaves) - since);
    const int cell = off == 0 ? kLies : leaves < 0 ? kTailLower + (off - 1) * 2 : kTailHigher + (off - 1) * 2;
    return msa::sheet_cel(g_sheet, "missile", static_cast<std::size_t>(cell + step % 2));
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    const msa::SheetCel* cel = nullptr;
    int back = 0, lower = 0;
    if (state >= kBodyFirst && state < kBodyEnd) {
        cel = msa::sheet_cel(g_sheet, actor);  // Turning.
        if (cel == nullptr) cel = msa::sheet_cel(g_sheet, "fly", static_cast<std::size_t>(tilt_of(actor)));
    } else if (state >= kRotorFirst && state < kRotorEnd) {
        // The game draws it on every other step.
        const int turn = turning(msa::sheet_cel(g_sheet, msa::read32(actor + kParent))), tilt = turn >= 0 ? kLevel : tilt_of(actor);
        cel = msa::sheet_cel(g_sheet, "rotor", static_cast<std::size_t>(tilt * kBlades) + msa::read16(kSteps) / 2u % kBlades);
        if (turn >= 0) back = kMastMoves[turn];
        msa::picture_goes_with(actor, msa::read32(actor + kParent));  // It is not drawn in the step before.
    } else if (state >= kBombFirst && state < kBombEnd) {
        cel = msa::sheet_cel(g_sheet, "bomb", kSwing[falling_for(actor) / kSwingPace % std::size(kSwing)]);
    } else if (state >= kBombEnd && state < kSmokeEnd) {
        cel = msa::sheet_cel(g_sheet, actor);
    } else if (state >= kLauncherFirst && state < kLauncherEnd) {
        lower = static_cast<std::int16_t>(msa::read16(msa::read32(actor + kBody) + kLocalY));
        cel = launcher_of(msa::read32(actor + kParent), state & ~1u, lower);
        msa::picture_goes_with(actor, msa::read32(actor + kParent));  // Its own place goes down and up as it comes out, and its picture does not.
    } else if (state >= kMissileFirst && state < kMissileEnd) {
        cel = missile_of(actor, state);
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    picture->left += flipped ? -back : back;
    picture->top += lower;
    return true;
}

void level_loads(std::uint32_t) { g_bombs.clear(); }

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("rshobu.bin", kPalette, {"fly", "turn", "rotor", "bomb", "opens", "launch", "missile", "blast", "blank"}, &g_sheet) && g_sheet.sets["fly"].size() == static_cast<std::size_t>(kTilts) &&
               g_sheet.sets["turn"].size() == std::size(kMastMoves) && g_sheet.sets["rotor"].size() == static_cast<std::size_t>(kTilts * kBlades) &&
               g_sheet.sets["opens"].size() == static_cast<std::size_t>(kTilts * (kLastOpen + 1));
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

void msa::rshobu_effect(std::uint32_t actor, const char* set, int x, int y, bool to_the_right) {
    if (g_on && g_loaded && g_sheet.sets.count(set) != 0u) sheet_effect(g_sheet, set, x, y, read8(actor + kPriority) & 3u, kFireDepth, 1, false, to_the_right);
}

MSA_LIVE_FEATURE(rshobu_art, "rshobu_art", nullptr, install, nullptr, changed);
