// The diver who comes out of the water and throws a rocket, type 0x08, drawn from the player's sheet, which tools/divers.py cuts into build/divers.bin:
// what he does with all the arcade's frames, his fall, the rocket lit, and the one he lets go of at each angle, which the GBA makes by turning one frame.
// Feature diver_art. See CLAUDE.md, "The diver". Only pictures: nothing feeds the game.
//
// The column of water as he comes out and as he falls back in, which the GBA does not have, goes with the modes: msa::arcade_enemies.
//
// MSA_DIVERS_LOG=1 prints each state one goes to, with its place.
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kPriority = 0x2Fu, kDepth = 0x34u, kAnimation = 0x78u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kBodyGoesUp = 0xCu, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kDiver = 0x08u, kPalette = 0x021u, kCodeFirst = 0x080520ECu, kCodeEnd = 0x080529F4u;
// His states: waiting in the water, coming out, coming down, throwing as he does, back in the water, and thrown by a hit until he lands.
constexpr std::uint32_t kWaits = 0x0805215Du, kComesOut = 0x08052250u, kFalls = 0x08052360u, kThrows = 0x0805245Cu, kFallsIn = 0x080524E0u, kThrown = 0x0805258Du, kLanded = 0x080525F5u;
// The state of landing, which takes him away at once on water: not on the ground, with the last move ending on a 4. On a floor it goes on, with him in r4.
constexpr std::uint32_t kLands = 0x080525F4u, kOnFloor = 0x08052620u, kFlip = 0x27u, kOnGround = 0x80u, kMoveEnded = 0x030045ACu, kWater = 4u;
// The rocket, from its first state to its last, and the one he lets go of.
constexpr std::uint32_t kRocket = 0x080526F0u, kRocketEnd = 0x080528E4u;
constexpr std::uint32_t kWaitPace = 4u;  // Steps of each of his four frames in the water, by eye.
constexpr std::size_t kUnlitSteps = 2u, kInTheAir = 4u;  // In the air he waits at the fifth frame, as the GBA does at its third.
constexpr int kStepsAFrame = 2, kSplashPace = 1, kUnderPlace = 3;  // How far under his place in the water its line is, as tools/divers.py has it.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

// Since when each one has been a rocket, or falling. Kept in the host, as it is only for the picture.
struct Seen {
    std::uint16_t first = 0u, last = 0u;
};
std::unordered_map<std::uint32_t, Seen> g_seen;
// The height each one came out at, and if he is back under it.
struct Water {
    int y = 0;
    bool under = false;
};
std::unordered_map<std::uint32_t, Water> g_water;

std::size_t steps_of(std::uint32_t actor) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, is_new] = g_seen.try_emplace(actor, Seen{now, now});
    Seen& seen = found->second;
    if (!is_new && static_cast<std::uint16_t>(now - seen.last) > 1u) seen.first = now;
    seen.last = now;
    return static_cast<std::uint16_t>(now - seen.first);
}

std::size_t falling_frame(std::uint32_t actor) { return std::min(steps_of(actor) / kStepsAFrame, kInTheAir); }

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

// The game has him go on down in plain view, over the water. With the column he goes under it: how many of a picture's rows are still out.
int rows_out(std::uint32_t actor, std::uint32_t state, const msa::SheetCel& cel) {
    const auto found = g_water.find(actor);
    if (found == g_water.end() || !found->second.under || state < kFalls || state >= kRocket || !msa::arcade_enemies()) return cel.height;
    return std::min(cel.height, s16(msa::read32(actor + kBody) + kBodyY) - cel.top - found->second.y + kUnderPlace);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    if (msa::sheet_death_of(actor)) return true;
    const std::uint32_t state = msa::read32(actor + kState);
    if (msa::read16(actor + kType) != kDiver || state < kCodeFirst || state >= kCodeEnd) return false;
    const msa::SheetCel* cel = nullptr;
    if (state >= kRocketEnd) {
        const std::size_t turned = (msa::read8(msa::read32(actor + kAnimation) + kRecordAngle) + 16u) / 32u;
        cel = msa::sheet_cel(g_sheet, "rocket", (6u - turned) & 7u);
    } else if (state >= kRocket) {
        const std::size_t step = steps_of(actor);
        cel = step < kUnlitSteps ? msa::sheet_cel(g_sheet, "rocket", 6u) : msa::sheet_cel(g_sheet, "lit", (step - kUnlitSteps) % 4u);
    } else if (state == kWaits) {
        // The GBA keeps him still, on the last frame of an animation.
        cel = msa::sheet_cel(g_sheet, "wait", (msa::read16(kSteps) / kWaitPace + static_cast<std::uint32_t>(msa::actor_number(actor))) % 4u);
    } else if (state == kThrown || state == kLanded) {
        cel = msa::sheet_cel(g_sheet, "dead", falling_frame(actor));
    } else {
        cel = msa::sheet_cel(g_sheet, actor);
    }
    if (cel == nullptr) return false;  // Going under, and the drops.
    const int rows = rows_out(actor, state, *cel);
    if (rows <= 0) return true;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->height = rows;
    return true;
}

bool is_one(std::uint32_t actor) { return g_on && g_loaded && msa::actor_number(actor) >= 0 && msa::read16(actor + kType) == kDiver; }

// Behind him as he comes out, and over him as he goes in.
void splash(std::uint32_t actor, int y, bool over) {
    if (!is_one(actor) || !msa::arcade_enemies()) return;
    msa::sheet_effect(g_sheet, "splash", s16(msa::read32(actor + kBody) + kBodyX), y, msa::read8(actor + kPriority) & 3, msa::read16(actor + kDepth) + (over ? 1u : 0xFFFFFFFFu), kSplashPace, over);
}

// The arcade's sounds for him, of sounds.ini, with the options' "Arcade sounds".
void sounds(const char* name) {
    if (msa::feature_on("arcade_sounds")) msa::play_sound(name, true);
}

void comes_out(std::uint32_t) {
    const int y = s16(msa::read32(g_cpu.R[0] + kBody) + kBodyY);
    g_water[g_cpu.R[0]] = {y, false};
    splash(g_cpu.R[0], y, false);
}

// Coming down, at the start of each step in the air: past the water he came out of, which in some parts is no floor for the game.
void comes_down(std::uint32_t) {
    const auto found = g_water.find(g_cpu.R[0]);
    if (found == g_water.end() || found->second.under) return;
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kBody);
    if (static_cast<std::int32_t>(msa::read32(body + kBodyGoesUp)) >= 0 || s16(body + kBodyY) > found->second.y) return;
    splash(g_cpu.R[0], found->second.y, true);
    found->second.under = true;
    sounds("diver in");
}

// Where that water is a floor, the state he goes to on it, alive, and the one of landing from a hit.
void falls_in(std::uint32_t pc) {
    const std::uint32_t actor = g_cpu.R[0];
    if (pc == kLands && ((msa::read8(actor + kFlip) & kOnGround) != 0u || msa::read16(kMoveEnded) != kWater)) return;
    const auto found = g_water.find(actor);
    if (found == g_water.end() || found->second.under) return;
    splash(actor, s16(msa::read32(actor + kBody) + kBodyY), true);
    found->second.under = true;
    sounds("diver in");
}

// His rocket as it is made, its first step: the arcade's sound of him throwing it, which the GBA has none for.
void throws(std::uint32_t) {
    static std::unordered_map<std::uint32_t, std::uint16_t> thrown;
    const std::uint16_t now = msa::read16(kSteps);
    const auto [found, is_new] = thrown.try_emplace(g_cpu.R[0], now);
    if (is_new || static_cast<std::uint16_t>(now - found->second) > 1u) sounds("diver throws");
    found->second = now;
}

// The game takes him away two steps after this. Here he lies as any other soldier.
void dies_on_floor(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[4];
    if (!is_one(actor)) return;
    msa::SheetDeath death{"dead"};
    death.from = static_cast<int>(falling_frame(actor)) + 1;
    msa::sheet_death(g_sheet, actor, death);
}

void log_state(std::uint32_t pc) {
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kBody);
    std::fprintf(stderr, "[divers] step %u actor %08X state %08X at %d,%d\n", msa::read16(kSteps), g_cpu.R[0], pc, s16(body + kBodyX), s16(body + kBodyY));
}

void level_loads(std::uint32_t) {
    g_seen.clear();
    g_water.clear();
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_DIVERS_LOG") != nullptr;
    g_loaded = msa::load_sheet("divers.bin", kPalette, {"wait", "dead", "rocket", "lit", "splash"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kComesOut, comes_out);
    for (const std::uint32_t step : {kFalls, kThrows, kThrown & ~1u}) msa::before(step, comes_down);
    msa::before(kFallsIn, falls_in);
    msa::before(kRocket, throws);
    msa::before(kLands, falls_in);
    msa::before(kOnFloor, dies_on_floor);
    msa::before(0x08009090u, level_loads);
    if (!g_log) return;
    for (const std::uint32_t state : {0x080520ECu, 0x080521B0u, kComesOut, 0x08052328u, 0x08052430u, kFallsIn, 0x08052518u, 0x080525F4u, kRocket, 0x08052834u, kRocketEnd}) msa::before(state, log_state);
}

}  // namespace

void msa::water_splash(std::uint32_t actor, int y) {
    if (g_loaded) sheet_effect(g_sheet, "splash", s16(read32(actor + kBody) + kBodyX), y, read8(actor + kPriority) & 3, read16(actor + kDepth) + 1u, kSplashPace, true);
    sounds("diver in");
}

MSA_LIVE_FEATURE(diver_art, "diver_art", nullptr, install, nullptr, changed);
