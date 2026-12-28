// Food from the player's sheet of the arcade's items, which tools/foods.py cuts into build/foods.bin. Two things. Feature food_art, only pictures: the
// game's own food (types 0x69 and what a prisoner leaves, frames 0x0875DDB4) with the arcade's pictures between the GBA's, and bananas that turn as they
// fall. And food that the GBA has not, which only comes where spawns.txt says: for the game it is a turkey, or canned food if it goes bad, with which one it
// is in the high byte of its kind. The prisoner, the hidden place or the crate it comes from hands that word on as it is, and the item's first state, 0x0805878C, gets it here, before
// the game looks the kind up in its table (0x083E0B1C). That byte's high half is how many more of it come, for a prisoner or a crate that gives several.
//
// And what the arcade has to pick up and not to eat, from the same sheet, which only comes where spawns.txt says too. The game has five of those in its table with their pictures and no
// level with them, the gold coin (29), the gems (30 to 32) and the treasure chest (33), and the others are for it that chest, with which one in the same high byte. And the shell
// that fires as usual, its kind 18, for which it has no picture: with the A.P. one, 19, it is what changes how a tank fires (abilities.cpp).
#include <algorithm>
#include <iterator>
#include <string>

#include "enemy_sheets.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kFlip = 0x27u, kFrames = 0x3Cu, kData = 0xCCu, kOnTheGround = 0x80u, kThings = 0x0875DDB4u, kPalette = 0x050u;
constexpr std::uint32_t kItemStarts = 0x0805878Cu, kItemTaken = 0x08059EB4u, kItems = 0x08058700u, kItemsEnd = 0x0805A600u, kKind = 0x14u, kBananas = 24u;
constexpr std::uint32_t kWhich = 0x7Cu, kMark = 0xF0D0u;  // In the item's data, free there: the mark and which one of kFoods, from 1.

// To make an item as the game does: a new actor, with so many left free for others, and its body in the air.
constexpr std::uint32_t kNewActor = 0x080041E0u, kItemsParent = 0x020001D0u, kKeptFree = 0x10u, kNoActor = 0x020004E0u, kReturnsHere = 0xF0000001u, kInTheAir = 0x03004460u, kBodyPlaced = 0x08009F4Cu;
constexpr std::uint32_t kBody = 0xA4u, kLocalX = 0u, kLocalY = 4u, kSpeedX = 8u, kSpeedY = 0xCu, kBodyParent = 0x10u, kBodyX = 0x14u, kBodyY = 0x18u, kGroup = 0xCu;
constexpr int kApart = 16, kTile = 8;

// Left on the floor, fruit goes bad as canned food does: the step that plays it, and the kind it is from then on.
constexpr std::uint32_t kGoesBad = 0x08059AA9u, kBadKind = 135u, kPointsBad = 10u, kBadSteps = 2u, kFlies = 5u;  // The last pictures go around.

// A picture's steps as it falls and as it lies, and its points, the arcade's by the wiki that the player gave (ARCADE_NOTES.md). First the food and then, by
// their kinds, the chest and what goes by it, the coin, whose points are those of the first one (score.cpp), and the gems.
struct Food {
    const char* name;
    std::uint32_t falls, lies, points;
    bool once = false;  // Its way down is played once, and it stays on the last picture.
};
constexpr Food kFoods[] = {{"apple", 1u, 1u, 100u},  {"carrot", 1u, 1u, 100u}, {"single", 2u, 1u, 10u}, {"pear", 1u, 1u, 100u}, {"cabbage", 1u, 1u, 300u}, {"radish", 2u, 3u, 300u, true},
                           {"melon", 1u, 1u, 300u}, {"meat", 2u, 1u, 300u},   {"basket", 1u, 1u, 1000u}, {"dimsum", 1u, 3u, 500u},
                           {"diet", 1u, 2u, 1000u},
                           {"chest", 2u, 2u, 1000u}, {"case", 1u, 1u, 10u}, {"letter", 2u, 1u, 300u}, {"bear", 3u, 3u, 5000u}, {"medal", 3u, 3u, 500u}, {"doll", 3u, 3u, 5000u}, {"poop", 3u, 3u, 10u},
                           {"coin", 1u, 1u, 10u}, {"gemblue", 2u, 2u, 100u}, {"gemred", 2u, 2u, 100u}, {"gemyel", 2u, 2u, 100u}};
constexpr std::size_t kDietPills = 10u;  // Its place here: who takes them is thin again (fat.cpp).
constexpr std::size_t kFirstThing = 11u, kChests = 7u, kCoin = kFirstThing + kChests;
constexpr std::uint32_t kCoinKind = 29u, kChestKind = 33u;
constexpr std::uint32_t kLetters = 0x08758628u, kNormalShell = 18u, kTaken = 0x0805A59Du, kShellRound = 30u;

// For each actor, kept here and not in a state: how long it has fallen or lain, only for which picture shows.
struct Seen {
    std::uint32_t step = 0u, since = 0u;
    bool lies = false, bad = false;
};

msa::Sheet g_sheet;
Seen g_seen[msa::kMostActors];
bool g_on = true, g_loaded = false;

const Food* food_of(std::uint32_t item) {
    const std::uint32_t which = msa::read16(msa::read32(item + kData) + kWhich) - kMark;
    return which >= 1u && which <= std::size(kFoods) ? &kFoods[which - 1u] : nullptr;
}

// Which of kFoods a kind that something gives is, from 1, or 0 for the game's own food and weapons.
std::uint32_t which_is(std::uint32_t kind) {
    const std::uint32_t base = kind & 0xFFu, which = kind >> 8 & 0xFu;
    if (base == kChestKind) return which < kChests ? static_cast<std::uint32_t>(kFirstThing) + 1u + which : 0u;
    if (base >= kCoinKind && base < kChestKind) return static_cast<std::uint32_t>(kCoin) + 1u + base - kCoinKind;
    return which <= kFirstThing ? which : 0u;
}

bool is_bad(std::uint32_t item) { return msa::read32(item + kState) == kGoesBad || msa::read16(msa::read32(item + kData) + kKind) == kBadKind; }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0, g_cpu.R[1] = r1, g_cpu.R[2] = r2;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

// Whether something can lie at a place: out of the rock, and with a floor somewhere under it.
bool can_lie(int x, int y) {
    if (msa::map_solid(x, y + kTile / 2)) return false;
    int top = 0;
    if (msa::moving_floor_under(x, y, &top)) return true;
    for (int under = y; under >= 0; under -= kTile) {
        if (msa::map_holds(x, under)) return true;
    }
    return false;
}

// Another item like one that starts, a little to its side, in no group, as those a hidden place gives after its first.
void one_more(std::uint32_t item, std::uint32_t kind, int aside) {
    const std::uint32_t made = guest_call(kNewActor, kItemsParent, kItemStarts | 1u, kKeptFree);
    if (made == kNoActor) return;
    const std::uint32_t from = msa::read32(item + kData), data = msa::read32(made + kData), body = msa::read32(item + kBody), its = msa::read32(made + kBody);
    for (std::uint32_t at = 2u; at < kGroup; at += 2u) write16(data + at, msa::read16(from + at));
    write16(data, kind);
    write16(data + kGroup, 0xFFFFu);
    const int x = static_cast<std::int16_t>(msa::read16(body + kBodyX + 2u)), y = static_cast<std::int16_t>(msa::read16(body + kBodyY + 2u));
    // A little higher where the ground goes up, or to the other side of a wall, or else on top of the first.
    int up = 0;
    const auto fits = [&] { for (up = 0; up <= 2 * kTile; up += kTile) if (can_lie(x + aside, y + up)) return true; return false; };
    if (!fits() && (aside = -aside, !fits())) aside = up = 0;
    msa::write32(its + kLocalX, (static_cast<std::uint32_t>(x + aside) << 16) - msa::read32(kInTheAir + kBodyX));
    msa::write32(its + kLocalY, (static_cast<std::uint32_t>(y + up) << 16) - msa::read32(kInTheAir + kBodyY));
    msa::write32(its + kSpeedX, msa::read32(body + kSpeedX));
    msa::write32(its + kSpeedY, msa::read32(body + kSpeedY));
    msa::write32(its + kBodyParent, kInTheAir);
    guest_call(kBodyPlaced, its);
}

void item_starts(std::uint32_t) {
    const std::uint32_t item = g_cpu.R[0], data = msa::read32(item + kData), given = msa::read16(data), kind = given & 0xFFFu;
    if (const std::uint32_t which = which_is(kind); which != 0u) write16(data + kWhich, kMark + which);
    if (given < 0x100u) return;
    write16(data, kind & 0xFFu);
    for (std::uint32_t more = 1u; more <= given >> 12; ++more) one_more(item, kind, static_cast<int>((more + 1u) / 2u) * ((more & 1u) != 0u ? kApart : -kApart));
}

// Taking the first of some of the game's foods gives its card, by a list at 0x080A1670 that goes by the kind. A new one has none.
void taken(std::uint32_t) {
    if (food_of(g_cpu.R[0]) != nullptr) write16(msa::read32(g_cpu.R[0] + kData) + kKind, 0xFFFFu);
}

const msa::SheetCel* shown(const Food& food, const Seen& seen, std::uint32_t age) {
    const std::string name = food.name;
    const auto count = [](const std::string& set) { const auto found = g_sheet.sets.find(set); return found == g_sheet.sets.end() ? 0u : static_cast<std::uint32_t>(found->second.size()); };
    const std::uint32_t landing = count(name + "l"), falling = count(name + "f");
    if (const std::uint32_t bad = count(name + "b"); seen.bad && bad > kFlies) {
        const std::uint32_t at = age / kBadSteps, first = bad - kFlies;
        return msa::sheet_cel(g_sheet, (name + "b").c_str(), at < bad ? at : first + (at - bad) % kFlies);
    }
    if (!seen.lies && falling != 0u) return msa::sheet_cel(g_sheet, (name + "f").c_str(), food.once ? std::min(age / food.falls, falling - 1u) : age / food.falls % falling);
    if (!seen.lies) return msa::sheet_cel(g_sheet, name.c_str(), age / food.lies % count(name));
    if (age < landing) return msa::sheet_cel(g_sheet, (name + "l").c_str(), age);
    return msa::sheet_cel(g_sheet, name.c_str(), (age - landing) / food.lies % count(name));
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    const std::uint32_t frames = msa::read32(actor + kFrames);
    if (!g_loaded || (frames != kThings && frames != kLetters)) return false;
    const std::uint32_t state = msa::read32(actor + kState), now = msa::read16(kSteps);
    if (frames == kLetters) {
        if (msa::actor_number(actor) < 0 || state < kItems || state >= kItemsEnd || msa::read16(msa::read32(actor + kData) + kKind) != kNormalShell) return false;
        const msa::SheetCel* const shell = msa::sheet_cel(g_sheet, state == kTaken ? "normt" : "norm", state == kTaken ? 0u : now % kShellRound);
        return shell != nullptr && (*picture = msa::sheet_picture(*shell, flipped), true);
    }
    const int number = msa::actor_number(actor);
    if (number < 0 || state < kItems || state >= kItemsEnd) return false;
    const Food* const food = food_of(actor);
    const bool bananas = food == nullptr && msa::read16(msa::read32(actor + kData) + kKind) == kBananas;
    if (food == nullptr && !g_on) return false;
    if (food != nullptr || bananas) {
        Seen& seen = g_seen[number];
        const bool lies = (msa::read8(actor + kFlip) & kOnTheGround) != 0u, bad = food != nullptr && is_bad(actor);
        if (bad != seen.bad || (lies != seen.lies && !bad) || (now - seen.step & 0xFFFFu) > 4u) seen.since = now, seen.lies = lies, seen.bad = bad;  // It blinks before it goes, so some steps are missing.
        seen.step = now;
        const std::uint32_t age = now - seen.since & 0xFFFFu;
        const msa::SheetCel* const cel = food != nullptr ? shown(*food, seen, age) : lies ? nullptr : msa::sheet_cel(g_sheet, "bananaf", age % 16u);
        if (cel != nullptr) return *picture = msa::sheet_picture(*cel, flipped), true;
    }
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void changed(bool on) { g_on = on; }

void install() {
    msa::before(kItemStarts, item_starts);  // Also with no sheet, as the kind has to be one of the game's.
    msa::before(kItemTaken, taken);
    g_loaded = msa::load_sheet("foods.bin", kPalette, {"apple", "applef", "bananaf", "coin", "chest", "gemblue", "norm", "normt"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

std::uint32_t msa::food_points(std::uint32_t item) {
    const Food* const food = food_of(item);
    return food == nullptr ? 0u : is_bad(item) ? kPointsBad : food->points;
}

bool msa::is_no_food(std::uint32_t item) {
    const Food* const food = food_of(item);
    return food != nullptr && static_cast<std::size_t>(food - kFoods) >= kFirstThing;
}

bool msa::is_gold_coin(std::uint32_t item) { return food_of(item) == &kFoods[kCoin]; }

bool msa::are_diet_pills(std::uint32_t item) { return food_of(item) == &kFoods[kDietPills]; }

MSA_LIVE_FEATURE(food_art, "food_art", nullptr, install, nullptr, changed);
