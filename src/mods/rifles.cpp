// The rifle soldier, types 0x17 to 0x19, drawn from the player's sheet, which tools/rifles.py cuts into build/rifles.bin: what he does with all the
// arcade's frames, the fire of his shot, and the rifle thrown as he dies at each angle, which the GBA makes by turning one frame. Feature rifle_art.
// See CLAUDE.md, "The rifle soldier". Only pictures: nothing feeds the game.
//
// He also cheers with the rifle overhead once nobody is left, which the GBA does not have, so it goes with the modes: msa::arcade_enemies.
//
// MSA_RIFLES_LOG=1 prints each place of his animations that has no picture.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kPlayer = 0x020048A0u, kState = 8u, kAnimation = 0x78u, kDead = 0xBCu, kIsDead = 0x80u, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kPalette = 0x015u;
// The code of his states, with those of what he makes: the rifle he lets go of, his bullet, and the fire of the shot.
constexpr std::uint32_t kCodeFirst = 0x08049500u, kCodeEnd = 0x0804B044u, kRifleStarts = 0x0804AB85u, kRifleTurns = 0x0804AC01u;
// Where the commands of his animations are: running, standing, and on his feet with the bolt and loading.
constexpr std::uint32_t kRuns = 0x086505DCu, kStands = 0x0865061Eu, kStandsEnd = 0x0865064Cu, kBolt = 0x086506B5u, kBoltEnd = 0x086506EAu, kLoads = 0x0865071Fu, kLoadsEnd = 0x086507AEu;
constexpr int kStopSteps = 4, kCheerPace = 3;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

// What each one was doing, for what comes between two of the game's animations. Kept in the host, as it is only for the picture.
struct Seen {
    std::uint16_t step = 0u, since = 0u;  // The last step it was seen, and the one it stood at.
    bool ran = false, stopped = false, cheers = false;
};
std::unordered_map<std::uint32_t, Seen> g_seen;

bool nobody_left() {
    const std::uint32_t second = msa::second_soldier();
    return (msa::read8(kPlayer + kDead) & kIsDead) != 0u && (second == 0u || (msa::read8(second + kDead) & kIsDead) != 0u);
}

// Standing, he puts his foot down first if he came running. When nobody is left he cheers, also in place of his work with the rifle.
const msa::SheetCel* standing(std::uint32_t actor, std::uint32_t at) {
    const std::uint16_t now = msa::read16(kSteps);
    Seen& seen = g_seen[actor];
    if (static_cast<std::uint16_t>(now - seen.step) > 1u) seen = Seen{};
    seen.step = now;
    const bool runs = at >= kRuns && at < kStands, stands = at >= kStands && at < kStandsEnd;
    const bool works = (at >= kBolt && at < kBoltEnd) || (at >= kLoads && at < kLoadsEnd);
    const bool cheers = (stands || works) && msa::arcade_enemies() && nobody_left();
    if (!stands && !cheers) {
        seen.ran = runs;
        seen.stopped = seen.cheers = false;
        return nullptr;
    }
    if (seen.ran) seen.ran = false, seen.stopped = true, seen.since = now;
    if (cheers != seen.cheers) seen.cheers = cheers, seen.stopped = false, seen.since = now;
    const std::uint16_t since = static_cast<std::uint16_t>(now - seen.since);
    if (cheers) {
        const std::uint32_t frame = since / kCheerPace;
        return msa::sheet_cel(g_sheet, "cheer", frame < 2u ? frame : 2u + frame % 4u);
    }
    if (seen.stopped && since < kStopSteps) return msa::sheet_cel(g_sheet, "stop", since * 2u / kStopSteps);
    return nullptr;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    const std::uint32_t record = msa::read32(actor + kAnimation), at = msa::read32(record);
    const msa::SheetCel* cel = nullptr;
    if (state == kRifleStarts || state == kRifleTurns) {
        cel = msa::sheet_cel(g_sheet, "rifle", static_cast<std::size_t>(((msa::read8(record + kRecordAngle) + 8) >> 4) & 15));
    } else {
        const msa::SheetCel* own = msa::sheet_cel(g_sheet, actor);
        if (own == nullptr) {
            static std::uint32_t last = 0u;
            if (g_log && at != last) std::fprintf(stderr, "[rifles] step %u: the game's own frame, at %08X, state %08X\n", msa::read16(kSteps), last = at, state);
            return false;
        }
        cel = standing(actor, at);
        if (cel == nullptr) cel = own;
    }
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void level_loads(std::uint32_t) { g_seen.clear(); }
void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_RIFLES_LOG") != nullptr;
    g_loaded = msa::load_sheet("rifles.bin", kPalette, {"rifle", "stop", "cheer"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(0x08009090u, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(rifle_art, "rifle_art", nullptr, install, nullptr, changed);
