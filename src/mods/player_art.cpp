// Walter and Tyra drawn with all of the arcade's frames, from the player's sheets of each, which tools/walter.py and tools/tyra.py cut into build/walter.bin and
// build/tyra.bin. Features walter_art and tyra_art. Only pictures: nothing feeds the game. What a file has no picture for stays the GBA's, whose colors and
// places are the same.
//
// A soldier on foot is one actor with two animations, the legs' at the actor's own record and the other half's in the soldier's data, +0x1C, drawn one after
// the other (0x080157DE), or one alone for the whole of them, as crouched. The game's function that draws an animation, 0x08011638, has its record in r6 as
// it calls the drawer.
//
// Three things are not picture for picture. Standing still, the arcade's soldiers drink, sneeze, wipe their brow and so on after a while, which the GBA's never
// do. With a mission won Tyra sits down until the prisoners are counted, and then cheers, and Walter has his thumb up all along, where the GBA's salute. And out
// of a slug they go around in 12 pictures, where the GBA turns one: forwards from the plane and backwards from the rest.
#include <algorithm>
#include <string>
#include <vector>

#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kFrames = 0x3Cu, kStackPalette = 4u;

constexpr std::uint32_t kFirst = 0x020048A0u, kState = 8u, kFacing = 0x27u, kRecord = 0x78u, kBody = 0xA4u, kData = 0xCCu, kArms = 0x1Cu, kAngle = 0x1Fu, kTwoHands = 0x44u;
constexpr std::uint32_t kStep = 0x03002B00u, kManagerState = 0x02000108u;
constexpr std::uint32_t kStands = 0x080142F5u, kStandsUp = 0x080142B1u, kPlaysOnce = 0x080140B9u;
// The level manager's from the mission's end to its fade out.
constexpr std::uint32_t kEnds = 0x08009404u, kEndsLast = 0x08009545u, kEndLetters = 0x08009501u;
constexpr int kAnimationCount = 0x94, kLegsStill = 0x4E, kPistolStill = 1, kGunStill = 2, kOutOfASlug = 0x7E, kSalutes = 0x7F, kSalutesOn = 0x80;
constexpr int kRollFrames = 12;
// What a soldier rides (two_players.cpp), and the plane's code.
constexpr std::uint32_t kRidden = 0x03004730u, kSecondRidden = 0x0203E040u, kPlaneFirst = 0x0801F000u, kPlaneEnd = 0x08020980u;
// Steps standing before they do something, at random between the two. In the clips it was from half a second to four.
constexpr int kRestLeast = 75, kRestMost = 165;
// With no tally to wait for, the steps of the big letters after which she cheers.
constexpr int kCheersAlone = 90;

// Each soldier's tables in the ROM, the same animations by number, and what they do by themselves, with the pistol and with both hands on a gun. What Tyra does
// takes all of her, and Walter only moves what is over his legs.
struct Soldier {
    const char* file;
    std::uint32_t frames, animations, palette;
    std::vector<const char*> sets, pistol, gun;
    bool whole, sits;
    msa::Sheet sheet;
    bool on = true, loaded = false;
    std::vector<std::pair<std::uint32_t, int>> starts;
};
Soldier g_soldiers[2] = {
    {"walter.bin", 0x0842F458u, 0x08406A50u, 0x000u, {"drink", "nap", "gunnap", "yawn", "gunyawn", "scratch", "gunscr", "radio", "victory", "gunwin", "roll", "blank"},
     {"drink", "nap", "yawn", "scratch"}, {"radio", "gunnap", "gunyawn", "gunscr"}, false, false, {}, true, false, {}},
    {"tyra.bin", 0x08456C64u, 0x08431660u, 0x003u, {"sneeze", "sweat", "gunsweat", "guntap", "sit", "wait", "victory", "roll", "blank"},
     {"sneeze", "sweat"}, {"guntap", "gunsweat"}, true, true, {}, true, false, {}},
};

struct Rest {
    std::uint32_t step = 0u, x = 0u, y = 0u, facing = 0u;
    int still = 0, wait = kRestLeast, at = 0, letters = 0;
    const char* set = nullptr;
    std::size_t index = 0u, pick = 0u;
    bool won = false, cheers = false, whole = true, from_plane = false;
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

// Which of the soldier's animations a record is in, by the place it reads from. The ones of the legs still, 0x4C to 0x4E, start at one place, and Walter's from
// 0x4A, so the last number is taken.
int animation_of(Soldier& soldier, std::uint32_t record) {
    std::vector<std::pair<std::uint32_t, int>>& starts = soldier.starts;
    if (starts.empty()) {
        for (int n = 0; n < kAnimationCount; ++n) starts.push_back({msa::read32(soldier.animations + static_cast<std::uint32_t>(n) * 4u), n});
        std::sort(starts.begin(), starts.end());
    }
    const auto after = std::upper_bound(starts.begin(), starts.end(), std::make_pair(msa::read32(record), kAnimationCount));
    return after == starts.begin() ? -1 : std::prev(after)->second;
}

std::size_t length(const Soldier& soldier, const char* set) {
    const auto found = soldier.sheet.sets.find(set);
    return found == soldier.sheet.sets.end() ? 0u : found->second.size();
}

std::uint32_t chance(std::uint32_t step) {
    std::uint32_t mixed = step * 2654435761u;
    mixed ^= mixed >> 15;
    return mixed * 2246822519u >> 16;
}

// Once a step: what they do by themselves, in place of the game's pictures.
void rest_steps(Soldier& soldier, Rest& rest, std::uint32_t actor) {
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
    const int legs = animation_of(soldier, msa::read32(actor + kRecord));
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
        const std::size_t at = static_cast<std::size_t>(rest.at++);
        rest.whole = true;
        if (soldier.sits) {
            const std::size_t sits = length(soldier, "sit"), waits = length(soldier, "wait");
            rest.set = rest.cheers ? "victory" : at < sits ? "sit" : "wait";
            rest.index = rest.cheers ? std::min(at, length(soldier, "victory") - 1u) : at < sits ? at : (at - sits) % waits;
        } else {
            rest.set = msa::read8(msa::read32(actor + kData) + kTwoHands) != 0u ? "gunwin" : "victory";
            rest.index = at % length(soldier, rest.set);
        }
        rest.still = 0;
        return;
    }
    rest.won = false;
    const int arms = animation_of(soldier, msa::read32(actor + kData) + kArms);
    if (!same || state != kStands || legs != kLegsStill || (arms != kPistolStill && arms != kGunStill)) {
        rest.still = 0;
        rest.wait = kRestLeast + static_cast<int>(chance(step) % static_cast<std::uint32_t>(kRestMost - kRestLeast));
        return;
    }
    if (++rest.still <= rest.wait) return;
    const std::vector<const char*>& sets = arms == kPistolStill ? soldier.pistol : soldier.gun;
    // One of the others than the last one.
    if (rest.still == rest.wait + 1) rest.pick = (rest.pick + 1u + chance(static_cast<std::uint32_t>(rest.wait) + step) % (sets.size() - 1u)) % sets.size();
    const char* set = sets[rest.pick % sets.size()];
    const std::size_t at = static_cast<std::size_t>(rest.still - rest.wait - 1);
    if (at < length(soldier, set)) {
        rest.set = set;
        rest.whole = soldier.whole;
        rest.index = at;
    } else {
        rest.still = 0;
        rest.wait = kRestLeast + static_cast<int>(chance(step) % static_cast<std::uint32_t>(kRestMost - kRestLeast));
    }
}

int soldier_of(std::uint32_t actor) { return actor == kFirst ? 0 : actor != 0u && actor == msa::second_soldier() ? 1 : -1; }

// The picture that takes the place of what this record shows, if any does.
const msa::SheetCel* by_themselves(Soldier& soldier, msa::Sheet& sheet, std::uint32_t actor) {
    const int who = soldier_of(actor);
    if (who < 0) return nullptr;
    Rest& rest = g_rests[who];
    const std::uint32_t record = g_cpu.R[6], legs = msa::read32(actor + kRecord), arms = msa::read32(actor + kData) + kArms;
    rest_steps(soldier, rest, actor);
    if (rest.set != nullptr) {
        if (record == (rest.whole ? legs : arms)) return msa::sheet_cel(sheet, rest.set, rest.index);
        if (rest.whole && record == arms) return msa::sheet_cel(sheet, "blank", 0u);
    }
    if (record == legs && animation_of(soldier, legs) == kOutOfASlug) {
        // The game takes 13 off the angle each step, of 256, so the angle says how many steps it has been: 197 is the inverse of 13.
        const std::uint32_t steps = (0u - msa::read8(record + kAngle)) * 197u & 0xFFu, index = steps % kRollFrames;
        return msa::sheet_cel(sheet, "roll", rest.from_plane ? index : (kRollFrames - index) % kRollFrames);
    }
    return nullptr;
}

// While they ride: what of.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t low = msa::read16(who == 0 ? kRidden : kSecondRidden);
        if (low == 0u) continue;
        const std::uint32_t state = msa::read32((0x02000000u | low) + kState);
        if (state >= 0x0801BC00u && state < 0x08024000u) g_rests[who].from_plane = state >= kPlaneFirst && state < kPlaneEnd;
    }
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const std::uint32_t frames = msa::read32(actor + kFrames);
    Soldier* soldier = nullptr;
    for (Soldier& one : g_soldiers) {
        if (one.frames == frames && one.on && one.loaded) soldier = &one;
    }
    if (soldier == nullptr) return false;
    if (msa::drawn_fat(actor) || msa::swims(actor) || msa::copter_seats(actor)) return false;
    msa::Sheet& sheet = msa::soldier_worn(soldier->sheet, actor);
    const msa::SheetCel* cel = by_themselves(*soldier, sheet, actor);
    if (cel == nullptr) cel = msa::sheet_cel_of(sheet, g_cpu.R[6]);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->in_order = picture->each = true;
    return true;
}

template <int kWho>
void changed(bool on) { g_soldiers[kWho].on = on; }

template <int kWho>
void install() {
    msa::keep_here("player_rests", g_rests);
    Soldier& soldier = g_soldiers[kWho];
    soldier.loaded = msa::load_sheet(soldier.file, soldier.palette, std::vector<std::string>(soldier.sets.begin(), soldier.sets.end()), &soldier.sheet);
    if (!soldier.loaded) return;
    msa::install_sheets();
    static bool asked = false;
    if (!asked) msa::actor_art(art);
    asked = true;
}

}  // namespace

// In the palette of the frame being drawn, as the blinks are others.
msa::Sheet& msa::soldier_worn(const Sheet& sheet, std::uint32_t actor) {
    const std::uint32_t id = palette_id(read32(g_cpu.R[13] + kStackPalette) & 0xFFu), now = static_cast<std::uint32_t>(lit_soldier(actor));
    return now == 0u ? sheet_worn(sheet, id) : sheet_worn(sheet, id | now << kLitShift, lit);
}

MSA_LIVE_FEATURE(walter_art, "walter_art", nullptr, install<0>, frame, changed<0>);
MSA_LIVE_FEATURE(tyra_art, "tyra_art", nullptr, install<1>, frame, changed<1>);
