// The soldier on a motorbike, types 0x3D to 0x41, drawn from the player's sheet, which tools/bikers.py cuts into build/bikers.bin: riding on one wheel,
// jumping off, the bike that goes on flying at each angle, which the GBA makes by turning one frame, its dust and the red of a hit. Feature biker_art. See
// CLAUDE.md, "The soldier on a motorbike". Only pictures: nothing feeds the game.
//
// MSA_BIKERS_LOG=1 prints each state one goes to, with its place.
#include "enemy_sheets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kState = 8u, kHitCount = 0x29u, kAnimation = 0x78u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kPalette = 0x020u, kCodeFirst = 0x0804784Cu, kCodeEnd = 0x08048784u;
// His states, all that the levels have of him: on one wheel towards the player, about to jump off, and the bike that flies alone.
constexpr std::uint32_t kRides = 0x08048031u, kJumpsOff = 0x080480FDu, kFlies = 0x080481C9u;
constexpr std::uint32_t kLiftSteps = 3u, kLiftEnds = 7u, kJumpPace = 2u;  // The bike goes down for four steps as he lifts it, as the GBA has it.
constexpr int kAngles = 8, kStraight = 1, kAngle = 16;                   // The bike's, 16 of 256 of a turn to the right from each to the next.
constexpr int kMiddleX = 3, kMiddleY = -29;                              // The middle of the GBA's frame of it straight up, from its place.

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;

// Since when each one is in its state. Kept in the host, as it is only for the picture.
struct Seen {
    std::uint32_t state = 0u;
    std::uint16_t first = 0u, last = 0u;
};
std::unordered_map<std::uint32_t, Seen> g_seen;

std::uint32_t steps_in(std::uint32_t actor, std::uint32_t state) {
    const std::uint16_t now = msa::read16(kSteps);
    Seen& seen = g_seen[actor];
    if (seen.state != state || static_cast<std::uint16_t>(now - seen.last) > 1u) seen = {state, now, now};
    seen.last = now;
    return static_cast<std::uint16_t>(now - seen.first);
}

// The same picture in the red of a hit, on the steps the game has it: while the count lasts, every other one.
const msa::SheetCel* hit(std::uint32_t actor, const msa::SheetCel* cel) {
    const int count = static_cast<std::int8_t>(msa::read8(actor + kHitCount));
    if (count < 0 || (count & 1) == 0) return cel;
    const msa::SheetCel* const red = msa::sheet_cel(g_sheet, "hits", static_cast<std::size_t>(cel - g_sheet.cels.data()));
    return red != nullptr ? red : cel;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    if (state < kCodeFirst || state >= kCodeEnd) return false;
    const msa::SheetCel* cel = nullptr;
    int turned = 0;  // To the right, in 256ths of a turn.
    if (state == kRides) {
        const std::uint32_t step = steps_in(actor, state);
        cel = step >= kLiftSteps && step < kLiftEnds ? msa::sheet_cel(g_sheet, "eject", 1u) : msa::sheet_cel(g_sheet, "wheelie", msa::read16(kSteps) % 3u);
    } else if (state == kJumpsOff) {
        cel = msa::sheet_cel(g_sheet, "eject", std::min(steps_in(actor, state) / kJumpPace, 3u));
    } else if (state == kFlies) {
        turned = (256 - msa::read8(msa::read32(actor + kAnimation) + kRecordAngle)) & 255;
        const int index = kStraight + (turned + kAngle / 2) / kAngle;
        if (index >= kAngles) return false;  // Further than it ever got: the GBA's, turned.
        cel = msa::sheet_cel(g_sheet, "alone", static_cast<std::size_t>(index));
    } else {
        cel = msa::sheet_cel(g_sheet, actor);
    }
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*hit(actor, cel), flipped);
    if (state == kFlies) {
        // The GBA turns its frame around its place, down by the back wheel, so its middle goes around that.
        const double turn = turned * 3.14159265358979 / 128.0;
        const int x = static_cast<int>(std::lround(kMiddleX * std::cos(turn) - kMiddleY * std::sin(turn)));
        picture->left += flipped ? -x : x;
        picture->top += static_cast<int>(std::lround(kMiddleX * std::sin(turn) + kMiddleY * std::cos(turn)));
    }
    return true;
}

void log_state(std::uint32_t pc) {
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kBody);
    std::fprintf(stderr, "[bikers] step %u actor %08X state %08X at %d,%d\n", msa::read16(kSteps), g_cpu.R[0], pc, static_cast<std::int16_t>(msa::read16(body + kBodyX)),
                 static_cast<std::int16_t>(msa::read16(body + kBodyY)));
}

void level_loads(std::uint32_t) { g_seen.clear(); }

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_BIKERS_LOG") != nullptr;
    g_loaded = msa::load_sheet("bikers.bin", kPalette, {"wheelie", "eject", "alone", "hits"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(0x08009090u, level_loads);
    if (!g_log) return;
    for (const std::uint32_t state : {0x080478C8u, 0x08047FC4u, 0x080480D4u, 0x08048130u, 0x08048658u, 0x080482BCu, 0x08047EE4u}) msa::before(state, log_state);
}

}  // namespace

MSA_LIVE_FEATURE(biker_art, "biker_art", nullptr, install, nullptr, changed);
