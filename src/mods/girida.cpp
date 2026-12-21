// The Girida-O, the green tank, types 0x43 to 0x45, drawn from the player's sheet, which tools/girida.py cuts into build/girida.bin: its hull and its turret,
// which are an actor each, with all the arcade's frames of it driving, starting and stopping, the hull sinking and the turret rocking back as it fires, the
// turret shaken by a strong hit, how it breaks, its ball cooling as it flies and the flash of its cannon. Feature girida_art. See CLAUDE.md, "The Girida-O".
// Only pictures: nothing feeds the game.
//
// Standing, starting and stopping follow the game's animations. Driving, breaking, the shot and the shake go by the clock, from when the tank began what it
// is doing, as the GBA has fewer frames for them or none.
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kParent = 0x14u, kFlash = 0x29u, kAnimation = 0x78u;
constexpr std::uint32_t kPalette = 0x017u, kLevelLoads = 0x08009090u, kFirstType = 0x43u, kLastType = 0x45u;
// Where the commands of its animations are, in the ROM: the hull's, and the turret's at each of its five angles, from its side to its back.
constexpr std::uint32_t kStands = 0x0865F1B8u, kStartsAhead = 0x0865F1D2u, kAhead = 0x0865F1F5u, kStopsBack = 0x0865F219u, kBack = 0x0865F25Du, kStopsAhead = 0x0865F281u, kBreaks = 0x0865F2A2u;
constexpr std::uint32_t kTurret[] = {0x0865F2F5u, 0x0865F303u, 0x0865F311u, 0x0865F31Fu, 0x0865F32Du, 0x0865F33Cu};
// The states in which each one fires: the hull's for each shot, and the turret's first step of it.
constexpr std::uint32_t kHullFires = 0x0804B6FDu, kTurretFires = 0x0804BF69u;
// What it makes: its ball, in flight and as it ends, and the flash of its cannon.
constexpr std::uint32_t kBallFirst = 0x0804C2FCu, kBallEnd = 0x0804C548u, kFlashFirst = 0x0804CEC8u, kFlashEnd = 0x0804CF60u, kBallType = 0xBBu, kFlashType = 0xBAu;
// Driving, the GBA's three frames are every other one of the sheet's ten, two steps each: so one of the sheet's a step, from the one the GBA starts on.
constexpr int kDriveFrames = 10, kAheadFrom = 6, kBackFrom = 2;
// The frames of the hull and of the turret for each step after a shot, and the turret's after a strong hit. Minus one is as it stands.
constexpr std::int8_t kHullShot[] = {1, 2, 3, 3, 2, 1}, kTurretShot[] = {0, 1, 2, 2, 1, 0}, kShaken[] = {0, 0, 2, 2, 0, 2};
constexpr int kNever = 1000, kHitFrames = 3;

enum class Does { kStand, kAhead, kBack, kBreak, kOther };

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

// What each part is doing and for how many steps, and what it made. Kept in the host, as it is only for the picture.
struct Part {
    Does does = Does::kOther;
    std::uint32_t state = 0u;
    int since = kNever, fired = kNever, shaken = kNever, phase = 0, flash = -1;
    bool ours = false;
    std::uint16_t last = 0u, born = 0u;
};
std::unordered_map<std::uint32_t, Part> g_parts;

Does what_it_does(std::uint32_t at) {
    if (at >= kAhead && at < kStopsBack) return Does::kAhead;
    if (at >= kBack && at < kStopsAhead) return Does::kBack;
    if (at >= kBreaks && at < kTurret[0]) return Does::kBreak;
    return at >= kStands && at < kBreaks ? Does::kStand : Does::kOther;
}

const msa::SheetCel* cel(const char* set, int index) {
    const int most = static_cast<int>(g_sheet.sets[set].size()) - 1;
    return msa::sheet_cel(g_sheet, set, static_cast<std::size_t>(std::clamp(index, 0, most)));
}

template <std::size_t N>
int at_step(const std::int8_t (&frames)[N], int step) {
    return step >= 0 && step < static_cast<int>(N) ? frames[step] : -1;
}

// A part as it is this step: its counts go on by the steps since it was last seen, and one not seen on the step before starts anew. True if it is new.
bool seen(std::uint32_t actor, Part** part) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto found = g_parts.find(actor);
    const bool is_new = found == g_parts.end() || static_cast<std::uint16_t>(now - found->second.last) > 2u;
    Part& one = g_parts[actor];
    if (is_new) {
        one = Part{};
        one.born = one.last = now;
    }
    const int gone = static_cast<std::uint16_t>(now - one.last);
    one.since = std::min(one.since + gone, kNever);
    one.fired = std::min(one.fired + gone, kNever);
    one.shaken = std::min(one.shaken + gone, kNever);
    one.last = now;
    *part = &one;
    return is_new;
}

// Grenades, rockets, the shotgun, a vehicle's shell and one running into it shake its turret. Bullets, fire and the knife do not.
bool shakes_it(std::uint32_t hull) {
    const msa::DeathKind kind = msa::death_kind(hull);
    return kind == msa::DeathKind::Blown || kind == msa::DeathKind::Blasted || kind == msa::DeathKind::Pierced || kind == msa::DeathKind::Vanish || kind == msa::DeathKind::Thrown;
}

const msa::SheetCel* hull_cel(std::uint32_t hull, std::uint32_t at) {
    Part* one = nullptr;
    seen(hull, &one);
    const std::uint32_t state = msa::read32(hull + kState);
    const Does does = what_it_does(at);
    const int now = msa::read16(kSteps) % kDriveFrames;
    if (does != one->does) {
        one->does = does;
        one->since = 0;
        one->phase = does == Does::kAhead ? (kAheadFrom + now) % kDriveFrames : (kBackFrom + kDriveFrames - now) % kDriveFrames;
    }
    if (state != one->state) {
        if (state == kHullFires) one->fired = 0;
        one->state = state;
    }
    if (does == Does::kBreak) return cel("wreck", one->since);
    if (does == Does::kAhead) return cel("drive", (one->phase + kDriveFrames - now) % kDriveFrames);
    if (does == Does::kBack) return cel("drive", (one->phase + now) % kDriveFrames);
    const int shot = state == kHullFires ? at_step(kHullShot, one->fired) : -1;
    return shot >= 0 ? cel("fire", shot) : msa::sheet_cel(g_sheet, hull);
}

const msa::SheetCel* turret_cel(std::uint32_t turret, std::uint32_t at) {
    Part* one = nullptr;
    seen(turret, &one);
    const std::uint32_t state = msa::read32(turret + kState), hull = msa::read32(turret + kParent);
    const int angle = static_cast<int>(std::upper_bound(std::begin(kTurret), std::end(kTurret), at) - std::begin(kTurret)) - 1;
    if (state != one->state) {
        if (state == kTurretFires) one->fired = 0;
        one->state = state;
    }
    // A hit sets its blink's count anew, which each part has.
    const int flash = static_cast<std::int8_t>(msa::read8(turret + kFlash));
    if (flash > one->flash && flash > 0 && msa::actor_number(hull) >= 0 && shakes_it(hull)) {
        one->shaken = 0;
        if (g_log) std::fprintf(stderr, "[girida] step %u turret %08X shaken at angle %d\n", msa::read16(kSteps), turret, angle);
    }
    one->flash = flash;
    const int shot = angle == 0 ? at_step(kTurretShot, one->fired) : -1, shaken = at_step(kShaken, one->shaken);
    if (shot >= 0) return cel("recoil", shot);
    if (shaken >= 0) return cel("hit", angle * kHitFrames + shaken);
    return cel("gun", angle);
}

// Its ball and its flash, by who made them: other code makes the same actors.
const msa::SheetCel* fired_cel(std::uint32_t actor, bool ball) {
    Part* one = nullptr;
    if (seen(actor, &one)) {
        const std::uint32_t parent = msa::read32(actor + kParent), type = msa::actor_number(parent) >= 0 ? msa::read16(parent + kType) : 0u;
        one->ours = type >= kFirstType && type <= kLastType;
        if (g_log) std::fprintf(stderr, "[girida] step %u %s %08X state %08X of %08X type %02X%s\n", msa::read16(kSteps), ball ? "ball" : "flash", actor, msa::read32(actor + kState), parent, type, one->ours ? "" : ", another's");
    }
    if (!one->ours) return nullptr;
    const int age = static_cast<std::uint16_t>(msa::read16(kSteps) - one->born);
    if (!ball) return cel("flash", age % 2 == 1 ? 0 : 1);  // Dark, white and dark, as the GBA's.
    const int hot = static_cast<int>(g_sheet.sets["hot"].size()), cold = static_cast<int>(g_sheet.sets["cold"].size());
    return age < hot ? cel("hot", age) : cel("cold", (age - hot) % cold);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState), type = msa::read16(actor + kType);
    const msa::SheetCel* shown = nullptr;
    if (type >= kFirstType && type <= kLastType) {
        const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
        if (at < kStands || at >= kTurret[5]) return false;
        shown = at >= kTurret[0] ? turret_cel(actor, at) : hull_cel(actor, at);
        if (shown == nullptr && g_log) std::fprintf(stderr, "[girida] step %u: the game's own frame, at %08X, state %08X\n", msa::read16(kSteps), at, state);
    } else if (type == kBallType && state >= kBallFirst && state < kBallEnd) {
        shown = fired_cel(actor, true);
    } else if (type == kFlashType && state >= kFlashFirst && state < kFlashEnd) {
        shown = fired_cel(actor, false);
    }
    if (shown == nullptr) return false;
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, shown), flipped);
    return true;
}

void level_loads(std::uint32_t) { g_parts.clear(); }

void changed(bool on) {
    g_on = on;
    g_parts.clear();
}

void install() {
    g_log = std::getenv("MSA_GIRIDA_LOG") != nullptr;
    const auto has = [](const char* set, std::size_t count) { return g_sheet.sets[set].size() == count; };
    g_loaded = msa::load_sheet("girida.bin", kPalette, {"idle", "drive", "ahead", "back", "fire", "wreck", "gun", "recoil", "hit", "flash", "hot", "cold"}, &g_sheet) && has("drive", kDriveFrames) &&
               has("fire", 4u) && has("gun", std::size(kTurret) - 1u) && has("recoil", 3u) && has("hit", (std::size(kTurret) - 1u) * kHitFrames) && has("flash", 2u);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(girida_art, "girida_art", nullptr, install, nullptr, changed);
