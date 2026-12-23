// Tyra drawn with all of the arcade's frames, from the player's sheet, which tools/tyra.py cuts into build/tyra.bin. Feature tyra_art. Only pictures:
// nothing feeds the game. It goes in batches: what the file has no picture for stays the GBA's, whose colors and places are the same.
//
// A soldier on foot is one actor with two animations, the legs' at the actor's own record and the other half's in the soldier's data, +0x1C, drawn one after
// the other (0x080157DE), or one alone for the whole of her, as crouched. The game's function that draws an animation, 0x08011638, has its record in r6 as
// it calls the drawer.
//
// Three things are not picture for picture. Standing still, the arcade's soldiers sneeze, wipe their brow and so on after a while, which the GBA never does.
// With a mission won they sit down until the prisoners are counted, and then cheer, where the GBA's salute. And out of a slug they go around in 12 pictures,
// where the GBA turns one: forwards from the plane and backwards from the rest.
#include <algorithm>
#include <string>
#include <vector>

#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kFrames = 0x3Cu, kTyraFrames = 0x08456C64u, kPalette = 0x003u, kStackPalette = 4u;

constexpr std::uint32_t kFirst = 0x020048A0u, kState = 8u, kFacing = 0x27u, kRecord = 0x78u, kBody = 0xA4u, kData = 0xCCu, kArms = 0x1Cu, kAngle = 0x1Fu;
constexpr std::uint32_t kStep = 0x03002B00u, kManagerState = 0x02000108u;
constexpr std::uint32_t kStands = 0x080142F5u, kStandsUp = 0x080142B1u, kPlaysOnce = 0x080140B9u;
// The level manager's from the mission's end to its fade out.
constexpr std::uint32_t kEnds = 0x08009404u, kEndsLast = 0x08009545u, kEndLetters = 0x08009501u;
constexpr std::uint32_t kAnimations = 0x08431660u;
constexpr int kAnimationCount = 0x94, kLegsStill = 0x4C, kPistolStill = 1, kGunStill = 2, kOutOfASlug = 0x7E, kSalutes = 0x7F, kSalutesOn = 0x80;
constexpr int kRollFrames = 12;
// What a soldier rides (two_players.cpp), and the plane's code.
constexpr std::uint32_t kRidden = 0x03004730u, kSecondRidden = 0x0203E040u, kPlaneFirst = 0x0801F000u, kPlaneEnd = 0x08020980u;
// Steps standing before she does something, at random between the two. In the clips it was from half a second to four.
constexpr int kRestLeast = 75, kRestMost = 165;
// With no tally to wait for, the steps of the big letters after which she cheers.
constexpr int kCheersAlone = 90;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

struct Rest {
    std::uint32_t step = 0u, x = 0u, y = 0u, facing = 0u;
    int still = 0, wait = kRestLeast, at = 0, letters = 0;
    const char* set = nullptr;
    std::size_t index = 0u;
    bool won = false, cheers = false, from_plane = false;
};
Rest g_rests[2];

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

// Which of her animations a record is in, by the place it reads from: the first number, if two start at the same place, as 0x4C to 0x4E do.
int animation_of(std::uint32_t record) {
    static std::vector<std::pair<std::uint32_t, int>> starts;
    if (starts.empty()) {
        for (int n = 0; n < kAnimationCount; ++n) starts.push_back({msa::read32(kAnimations + static_cast<std::uint32_t>(n) * 4u), -n});
        std::sort(starts.begin(), starts.end());
    }
    const auto after = std::upper_bound(starts.begin(), starts.end(), std::make_pair(msa::read32(record), 1));
    return after == starts.begin() ? -1 : -std::prev(after)->second;
}

std::size_t length(const char* set) {
    const auto found = g_sheet.sets.find(set);
    return found == g_sheet.sets.end() ? 0u : found->second.size();
}

std::uint32_t chance(std::uint32_t step) {
    std::uint32_t mixed = step * 2654435761u;
    mixed ^= mixed >> 15;
    return mixed * 2246822519u >> 16;
}

// Once a step: what she does by herself, in place of the game's pictures.
void rest_steps(Rest& rest, std::uint32_t actor) {
    const std::uint32_t step = msa::read32(kStep);
    if (step == rest.step) return;
    const bool goes_on = step == rest.step + 1u;
    const std::uint32_t body = msa::read32(actor + kBody), x = msa::read32(body + 0x14u) >> 16, y = msa::read32(body + 0x18u) >> 16;
    const std::uint32_t facing = msa::read8(actor + kFacing) & 1u, state = msa::read32(actor + kState), manager = msa::read32(kManagerState);
    const bool same = goes_on && x == rest.x && y == rest.y && facing == rest.facing;
    rest.step = step;
    rest.x = x;
    rest.y = y;
    rest.facing = facing;
    rest.set = nullptr;
    const int legs = animation_of(msa::read32(actor + kRecord));
    const bool ends = manager >= kEnds && manager <= kEndsLast, stands = state == kPlaysOnce || state == kStandsUp || state == kStands;
    if (ends && state == kPlaysOnce && (legs == kSalutes || legs == kSalutesOn) && !rest.won) {
        rest.won = true;
        rest.cheers = false;
        rest.at = rest.letters = 0;
    }
    if (rest.won && ends && stands) {
        if (manager == kEndLetters) ++rest.letters;
        if (!rest.cheers && (msa::feature_on("score") ? msa::soldiers_cheer() : rest.letters > kCheersAlone)) {
            rest.cheers = true;
            rest.at = 0;
        }
        const std::size_t at = static_cast<std::size_t>(rest.at++), sits = length("sit"), waits = length("wait");
        rest.set = rest.cheers ? "victory" : at < sits ? "sit" : "wait";
        rest.index = rest.cheers ? std::min(at, length("victory") - 1u) : at < sits ? at : (at - sits) % waits;
        rest.still = 0;
        return;
    }
    rest.won = false;
    const int arms = animation_of(msa::read32(actor + kData) + kArms);
    if (!same || state != kStands || legs != kLegsStill || (arms != kPistolStill && arms != kGunStill)) {
        rest.still = 0;
        rest.wait = kRestLeast + static_cast<int>(chance(step) % static_cast<std::uint32_t>(kRestMost - kRestLeast));
        return;
    }
    if (++rest.still <= rest.wait) return;
    const bool other = (chance(static_cast<std::uint32_t>(rest.wait) + (step - static_cast<std::uint32_t>(rest.still))) & 1u) != 0u;
    const char* set = arms == kPistolStill ? (other ? "sneeze" : "sweat") : other ? "guntap" : "gunsweat";
    const std::size_t at = static_cast<std::size_t>(rest.still - rest.wait - 1);
    if (at < length(set)) {
        rest.set = set;
        rest.index = at;
    } else {
        rest.still = 0;
        rest.wait = kRestLeast + static_cast<int>(chance(step) % static_cast<std::uint32_t>(kRestMost - kRestLeast));
    }
}

int soldier_of(std::uint32_t actor) { return actor == kFirst ? 0 : actor != 0u && actor == msa::second_soldier() ? 1 : -1; }

// The picture that takes the place of what this record shows, if any does.
const msa::SheetCel* by_herself(msa::Sheet& sheet, std::uint32_t actor) {
    const int who = soldier_of(actor);
    if (who < 0) return nullptr;
    Rest& rest = g_rests[who];
    const std::uint32_t record = g_cpu.R[6], legs = msa::read32(actor + kRecord);
    rest_steps(rest, actor);
    if (rest.set != nullptr) {
        if (record == legs) return msa::sheet_cel(sheet, rest.set, rest.index);
        if (record == msa::read32(actor + kData) + kArms) return msa::sheet_cel(sheet, "blank", 0u);
    }
    if (record == legs && animation_of(legs) == kOutOfASlug) {
        // The game takes 13 off the angle each step, of 256, so the angle says how many steps it has been: 197 is the inverse of 13.
        const std::uint32_t steps = (0u - msa::read8(record + kAngle)) * 197u & 0xFFu, index = steps % kRollFrames;
        return msa::sheet_cel(sheet, "roll", rest.from_plane ? index : (kRollFrames - index) % kRollFrames);
    }
    return nullptr;
}

// While they ride: what of.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_on || !g_loaded) return;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t low = msa::read16(who == 0 ? kRidden : kSecondRidden);
        if (low == 0u) continue;
        const std::uint32_t state = msa::read32((0x02000000u | low) + kState);
        if (state >= 0x0801BC00u && state < 0x08024000u) g_rests[who].from_plane = state >= kPlaneFirst && state < kPlaneEnd;
    }
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::read32(actor + kFrames) != kTyraFrames) return false;
    // In the palette of this frame, as her blinks are others.
    const std::uint32_t id = msa::palette_id(msa::read32(g_cpu.R[13] + kStackPalette) & 0xFFu), now = static_cast<std::uint32_t>(msa::lit_soldier(actor));
    msa::Sheet& sheet = now == 0u ? msa::sheet_worn(g_sheet, id) : msa::sheet_worn(g_sheet, id | now << kLitShift, lit);
    const msa::SheetCel* cel = by_herself(sheet, actor);
    if (cel == nullptr) cel = msa::sheet_cel_of(sheet, g_cpu.R[6]);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->in_order = picture->each = true;
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = msa::load_sheet("tyra.bin", kPalette, {"sneeze", "sweat", "gunsweat", "guntap", "sit", "wait", "victory", "roll", "blank"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

MSA_LIVE_FEATURE(tyra_art, "tyra_art", nullptr, install, frame, changed);
