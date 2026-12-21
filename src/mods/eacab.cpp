// The Eaca-B, the blue plane with missiles, types 0x3B and 0x3C, drawn from the player's sheet, which tools/eacab.py cuts into build/eacab.bin. The game
// works out which way each is going and draws them level all the same: here the plane banks as it climbs and dives, in nine pictures, its missile points
// where it goes, and its propeller has nine in place of three. Feature eacab_art. See CLAUDE.md, "The Eaca-B". Only pictures: nothing feeds the game.
#include "enemy_sheets.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kAnimation = 0x78u, kBody = 0xA4u, kSpeedX = 8u, kSpeedY = 0xCu, kData = 0xCCu, kDirection = 0x29u, kLevelLoads = 0x08009090u;
// The code of the one that stays and fires missiles at the player, and from there on that of the one that flies by and lets one go.
constexpr std::uint32_t kPalette = 0x01Eu, kCodeFirst = 0x0804CF60u, kFlyBy = 0x0804E32Cu, kCodeEnd = 0x0804EDD4u;
// Where the commands of its animations are: the propeller, the plane without its missile and with it, and a missile let go of, and lit.
struct Commands {
    std::uint32_t first, end;
    bool has(std::uint32_t at) const { return at >= first && at < end; }
};
constexpr Commands kPropeller{0x08694098u, 0x086940BCu}, kBare{0x086940BCu, 0x086940CCu}, kArmed{0x086940ECu, 0x086940FCu}, kDrops{0x0869416Du, 0x0869417Du}, kFlies{0x086941A2u, 0x086941BCu};
constexpr int kPoses = 9, kPropellers = 9, kFlames = 11, kLevelFlames = 3, kFalls = 6;
// As the game has it: a 32nd of a turn for each picture, by its speed up and down over two pixels a step. It goes to the next one every two steps at most.
constexpr float kTurn = 6.2831853f, kOver = 512.0f;
constexpr std::uint32_t kPace = 2u;
constexpr int kFallsASixth = 128;  // What it gains each step as it falls, in 256ths of a pixel.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// What each plane shows. Kept in the host, as it is only for the picture.
struct Bank {
    int up = 0;
    std::uint16_t changed = 0u, last = 0u;
};
std::unordered_map<std::uint32_t, Bank> g_banks;

int speed(std::uint32_t actor, std::uint32_t which) { return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + which)) >> 8; }

int part_of_a_turn(int up, float over, float parts) { return static_cast<int>(std::lround(std::atan2(static_cast<float>(up), over) / kTurn * parts)); }

// How much its nose is up, in 32nds of a turn. The one that flies by has it in its data, with the shake of a hit, as the direction it goes: 0 is right, 8 up.
int climbs(std::uint32_t plane, std::uint32_t state) {
    if (state < kFlyBy) return part_of_a_turn(speed(plane, kSpeedY), kOver, 32.0f);
    const int direction = msa::read8(msa::read32(plane + kData) + kDirection) & 31;
    if (direction >= 8 && direction <= 24) return 16 - direction;
    return direction < 8 ? direction : direction - 32;
}

std::size_t pose(std::uint32_t plane, std::uint32_t state) {
    constexpr int kMost = kPoses / 2;
    const int up = std::clamp(climbs(plane, state), -kMost, kMost);
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, is_new] = g_banks.try_emplace(plane, Bank{up, now, now});
    Bank& bank = found->second;
    if (static_cast<std::uint16_t>(now - bank.last) > 1u) bank = Bank{up, now, now};
    bank.last = now;
    if (up != bank.up && static_cast<std::uint16_t>(now - bank.changed) >= kPace) {
        bank.up += up > bank.up ? 1 : -1;
        bank.changed = now;
    }
    return static_cast<std::size_t>(kMost - bank.up);
}

const msa::SheetCel* missile(std::uint32_t actor) {
    constexpr int kMost = kFlames / 2;
    const int across = std::max(std::abs(speed(actor, kSpeedX)), 256);
    const int up = std::clamp(part_of_a_turn(speed(actor, kSpeedY), static_cast<float>(across), 64.0f), -kMost, kMost);
    // Its flame burns in three pictures, at any angle.
    const std::size_t burns = msa::read16(kSteps) % kLevelFlames;
    if (up == 0) return msa::sheet_cel(g_sheet, "level", burns);
    return msa::sheet_cel(g_sheet, "flame", static_cast<std::size_t>(kMost - up) * kLevelFlames + burns);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
    const msa::SheetCel* cel = nullptr;
    if (kPropeller.has(at)) {
        cel = msa::sheet_cel(g_sheet, "prop", msa::read16(kSteps) % kPropellers);
    } else if (kBare.has(at) || kArmed.has(at)) {
        cel = msa::sheet_cel(g_sheet, kBare.has(at) ? "bare" : "armed", pose(actor, state));
    } else if (kDrops.has(at)) {
        cel = msa::sheet_cel(g_sheet, "drop", static_cast<std::size_t>(std::clamp(-speed(actor, kSpeedY) / kFallsASixth - 1, 0, kFalls - 1)));
    } else if (kFlies.has(at)) {
        cel = missile(actor);
    } else {
        cel = msa::sheet_cel(g_sheet, actor);  // Taking another missile, and one that lights.
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, cel), flipped);
    return true;
}

void level_loads(std::uint32_t) { g_banks.clear(); }

void changed(bool on) { g_on = on; }

void install() {
    const auto has = [](const char* set, int count) { return g_sheet.sets[set].size() == static_cast<std::size_t>(count); };
    g_loaded = msa::load_sheet("eacab.bin", kPalette, {"bare", "armed", "prop", "flame", "level", "drop"}, &g_sheet) && has("bare", kPoses) && has("armed", kPoses) && has("prop", kPropellers) &&
               has("flame", kFlames * kLevelFlames) && has("level", kLevelFlames) && has("drop", kFalls);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(eacab_art, "eacab_art", nullptr, install, nullptr, changed);
