// The Sarubia, the tall tank with a cannon, type 0x4E, drawn from the player's sheet, which tools/sarubia.py cuts into build/sarubia.bin: what it does with
// all the arcade's frames, the jolt of starting and stopping, the recoil of its shot, the shake of an explosion, how it breaks, and the smoke of its
// cannon. Feature sarubia_art. See CLAUDE.md, "The Sarubia". Only pictures: nothing feeds the game.
//
// The GBA's frames follow its animations. What it lacks goes by the clock, from when the tank began what it is doing, and gives way to whatever the game
// has it do next.
#include "enemy_sheets.h"

#include <algorithm>
#include <iterator>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kAnimation = 0x78u, kRecordAngle = 0x1Fu, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kData = 0xCCu, kHitKind = 0x3Cu;
constexpr std::uint32_t kPalette = 0x018u, kLevelLoads = 0x08009090u, kCodeFirst = 0x08057308u, kCodeEnd = 0x08058800u;
// The states of what it makes: the smoke of its cannon, and its casing.
constexpr std::uint32_t kSmokeFirst = 0x0805800Cu, kSmokeEnd = 0x08058098u, kCaseEnd = 0x080581C0u;
// Where the commands of its animations are, in the ROM.
constexpr std::uint32_t kStands = 0x08664B14u, kAhead = 0x08664B2Eu, kBack = 0x08664B54u, kFires = 0x08664B7Au, kHasFired = 0x08664BC4u, kTurns = 0x08664BEDu, kBreaks = 0x08664C24u, kBreaksEnd = 0x08664C34u;
constexpr std::uint32_t kShotDepth = 0xE0F0u;
constexpr int kJoltPace = 2, kHurtPace = 2, kSmokeUp = 32;
// How many steps each picture of the recoil lasts, from the one that lights up, the second. Its lid is open until the casing comes out, 8 steps on.
constexpr int kRecoil[] = {2, 3, 4, 2, 2, 2, 2, 2, 2, 2, 2};
// And of it breaking, over the 30 that the game gives it, in one of two ways, by chance: the sheet's row has the four pictures of one, thrown up and coming
// down on its broken tracks, and then the two of the other, with its side torn off (the player's word of 2026-12-22: one after the other they were two
// different ends).
constexpr int kFalls[] = {3, 3, 3, 21}, kTorn[] = {5, 25}, kFirstTorn = static_cast<int>(std::size(kFalls));
constexpr int kNever = 1000;

enum class Does { kStand, kAhead, kBack, kFire, kTurn, kBreak, kOther };

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false;

// What each tank is doing and for how many steps. Kept in the host, as it is only for the picture.
struct Tank {
    Does does = Does::kOther, before = Does::kOther;
    int since = kNever, fired = kNever, hurt = kNever;
    bool torn = false;
    std::uint16_t last = 0u;
};
std::unordered_map<std::uint32_t, Tank> g_tanks;

Does what_it_does(std::uint32_t at) {
    if (at >= kStands && at < kAhead) return Does::kStand;
    if (at >= kAhead && at < kBack) return Does::kAhead;
    if (at >= kBack && at < kFires) return Does::kBack;
    if (at >= kFires && at < kTurns) return Does::kFire;
    if (at >= kTurns && at < kBreaks) return Does::kTurn;
    return at >= kBreaks && at < kBreaksEnd ? Does::kBreak : Does::kOther;
}

// Grenades, rockets, the shotgun and a vehicle's shell shake it. Bullets, fire and the knife do not.
bool shakes_it(std::uint32_t tank) {
    const std::uint8_t kind = msa::read8(msa::read32(tank + kData) + kHitKind);
    return kind == 5u || kind == 9u || kind == 10u || kind == 12u || kind == 13u;
}

// Which of a set whose pictures last so many steps each, or -1 once it is over.
template <std::size_t N>
int at_step(const int (&lasts)[N], int step) {
    for (std::size_t i = 0u; i < N; ++i) {
        if (step < lasts[i]) return static_cast<int>(i);
        step -= lasts[i];
    }
    return -1;
}

const msa::SheetCel* cel(const char* set, int index) {
    const int most = static_cast<int>(g_sheet.sets[set].size()) - 1;
    return msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(std::clamp(index, 0, most)));
}

void smokes(std::uint32_t tank, bool flipped) {
    const std::uint32_t body = msa::read32(tank + kBody);
    const auto place = [body](std::uint32_t which) { return static_cast<int>(static_cast<std::int16_t>(msa::read16(body + which))); };
    msa::sheet_effect(g_sheet, "blast", place(kBodyX), place(kBodyY) + kSmokeUp, 1, kShotDepth, 1, true, flipped);
}

const msa::SheetCel* tank_cel(std::uint32_t tank, std::uint32_t at, bool flipped) {
    const std::uint16_t now = msa::read16(kSteps);
    Tank& one = g_tanks[tank];
    const std::uint16_t gone = static_cast<std::uint16_t>(now - one.last);
    const Does does = what_it_does(at);
    if (gone > 1u) one = Tank{does, does, kNever, kNever, kNever, false, now};
    if (gone == 1u) {
        one.since = std::min(one.since + 1, kNever);
        one.fired = std::min(one.fired + 1, kNever);
        one.hurt = std::min(one.hurt + 1, kNever);
        one.last = now;
    }
    if (does != one.does) {
        one.before = one.does;
        one.does = does;
        one.since = 0;
        if (does == Does::kBreak) one.torn = (msa::sheet_chance(tank) & 1u) != 0u;
    }
    const int shaken = static_cast<int>(g_sheet.sets["hurt"].size()) * kHurtPace, jolt = static_cast<int>(g_sheet.sets["start"].size());
    if (shakes_it(tank) && one.hurt >= shaken) one.hurt = 0;
    if (does == Does::kFire && at >= kHasFired && one.fired >= one.since) {  // Its first step since the shot: the one of a shot before is older than this state.
        one.fired = 0;
        smokes(tank, flipped);
    }
    if (does != Does::kFire && does != Does::kStand) one.fired = kNever;

    if (does == Does::kBreak) {
        const int part = one.torn ? at_step(kTorn, one.since) : at_step(kFalls, one.since), last = static_cast<int>(one.torn ? std::size(kTorn) : std::size(kFalls)) - 1;
        return cel("wreck", (one.torn ? kFirstTorn : 0) + (part < 0 ? last : part));
    }
    const int recoil = at_step(kRecoil, one.fired);
    if (does == Does::kFire && recoil >= 0) return cel("fire", recoil + 1);
    if (does == Does::kStand) {
        if (one.hurt < shaken) return cel("hurt", one.hurt / kHurtPace);
        if (recoil >= 0) return cel("fire", recoil + 1);
    }
    // Going back, the sheet says, it starts as it stops going ahead, from the last picture to the first, and the other way around.
    const int picture = one.since / kJoltPace;
    if (picture < jolt) {
        if (does == Does::kAhead) return cel("start", picture);
        if (does == Does::kBack) return cel("stop", jolt - 1 - picture);
        if (does == Does::kStand && one.before == Does::kAhead) return cel("stop", picture);
        if (does == Does::kStand && one.before == Does::kBack) return cel("start", jolt - 1 - picture);
    }
    return msa::sheet_cel(g_sheet, tank);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    static const msa::SheetCel kNothing{};
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const msa::SheetCel* shown = nullptr;
    if (state >= kSmokeFirst && state < kSmokeEnd) {
        shown = &kNothing;  // It went with the shot.
    } else if (state >= kSmokeEnd && state < kCaseEnd) {
        shown = cel("case", (12 - (msa::read8(record + kRecordAngle) + 8) / 16) & 15);
    } else if (what_it_does(at) != Does::kOther) {
        shown = tank_cel(actor, at, flipped);
    } else {
        shown = msa::sheet_cel(g_sheet, actor);  // Its ball.
    }
    if (shown == nullptr) return false;
    *picture = msa::sheet_picture(shown == &kNothing ? *shown : *msa::sheet_lit(g_sheet, actor, shown), flipped);
    return true;
}

void level_loads(std::uint32_t) { g_tanks.clear(); }

void changed(bool on) {
    g_on = on;
    g_tanks.clear();
}

void install() {
    const auto has = [](const char* set, std::size_t count) { return g_sheet.sets[set].size() == count; };
    g_loaded = msa::load_sheet("sarubia.bin", kPalette, {"idle", "start", "stop", "fire", "hurt", "wreck", "case", "blast"}, &g_sheet) && has("start", g_sheet.sets["stop"].size()) &&
               has("fire", std::size(kRecoil) + 1u) && has("wreck", std::size(kFalls) + std::size(kTorn)) && has("case", 16u);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(sarubia_art, "sarubia_art", nullptr, install, nullptr, changed);
