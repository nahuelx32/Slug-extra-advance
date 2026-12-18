// The Melty Honey, the tank with a blade and a man at its cannon, types 0x4F to 0x54, drawn from the player's sheet, which tools/meltyhoney.py cuts into
// build/meltyhoney.bin in Metal Slug 2's dark colors: the tank, its blade and the man, which are an actor each, with all the arcade's frames, how it breaks, its
// shell pointing where it goes and the smoke of its cannon. Feature meltyhoney_art. See CLAUDE.md, "The Melty Honey". Only pictures: nothing feeds the game.
//
// Each one follows the game's animations, with the frames that the GBA lacks spread over their waits.
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kParent = 0x14u, kFlip = 0x27u, kAnimation = 0x78u, kRecordAngle = 0x1Fu, kBody = 0xA4u, kBodyX = 0x16u,
                        kBodyY = 0x1Au, kPriority = 0x2Fu, kDepth = 0x34u, kLooksRight = 1u;
constexpr std::uint32_t kSoldier = 0x006u, kLevelLoads = 0x08009090u, kFirstType = 0x4Fu, kLastType = 0x54u;
// Its code: the tank, its blade, the man, the smoke of its cannon and its shell.
constexpr std::uint32_t kTankFirst = 0x08055634u, kTankEnd = 0x08056388u, kBladeFirst = 0x08056394u, kManEnd = 0x08056810u, kSmokeEnd = 0x080568A4u,
                        kShellEnd = 0x08056E14u;
// The shell's two commands in the ROM, a frame a step: after the one with the long flame, 0x086FC7F8, and after the other.
constexpr std::uint32_t kLongFlame = 0x086FBF68u;

msa::Sheet g_sheet;
bool g_on = true, g_loaded = false, g_log = false;
// Kept in the host, as it is only for the picture: the shells and smokes seen, with whether they are a Melty Honey's, as other code (0x08061B50) makes the same two.
struct Fired {
    bool ours = false;
    std::uint16_t last = 0u;
};
std::unordered_map<std::uint32_t, Fired> g_fired;

const msa::SheetCel* cel(const char* set, std::size_t index) {
    return msa::sheet_cel(g_sheet, set, std::min(index, g_sheet.sets[set].size() - 1u));
}

int place(std::uint32_t actor, std::uint32_t which) {
    return static_cast<std::int16_t>(msa::read16(msa::read32(actor + kBody) + which));
}

// What the cannon lets out, by who made it, the first time it is seen: an actor seen on the step before is the same one.
Fired& fired_by(std::uint32_t actor, bool* is_new) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto found = g_fired.find(actor);
    *is_new = found == g_fired.end() || static_cast<std::uint16_t>(now - found->second.last) > 2u;
    Fired& fired = g_fired[actor];
    fired.last = now;
    if (*is_new) {
        const std::uint32_t parent = msa::read32(actor + kParent), type = msa::actor_number(parent) >= 0 ? msa::read16(parent + kType) : msa::read16(actor + kType);
        fired.ours = type >= kFirstType && type <= kLastType;
        if (g_log)
            std::fprintf(stderr, "[melty] step %u actor %08X state %08X type %02X of %08X type %02X flip %02X angle %02X%s\n", now, actor, msa::read32(actor + kState), msa::read16(actor + kType), parent,
                         type, msa::read8(actor + kFlip), msa::read8(msa::read32(actor + kAnimation) + kRecordAngle), fired.ours ? "" : ", another's");
    }
    return fired;
}

bool fired_art(std::uint32_t actor, std::uint32_t state, msa::Picture* picture) {
    bool is_new = false;
    if (!fired_by(actor, &is_new).ours) return false;
    static const msa::SheetCel kNothing{};
    if (state < kSmokeEnd) {
        const bool right = (msa::read8(actor + kFlip) & kLooksRight) == 0u;  // The game draws it pointing right, and turns it up.
        if (is_new) msa::sheet_effect(g_sheet, "smoke", place(actor, kBodyX), place(actor, kBodyY), msa::read8(actor + kPriority) & 3, msa::read16(actor + kDepth), 1, true, right);
        *picture = msa::sheet_picture(kNothing, false);
        return true;
    }
    // 17 angles, from up by the left to down, and the rest in a mirror. The game's goes 256 a turn to the left, and points left at 0.
    const std::uint32_t record = msa::read32(actor + kAnimation), from_up = (msa::read8(record + kRecordAngle) + 0x40u) & 0xFFu;
    const bool right = from_up > 0x80u;
    const msa::SheetCel* shown = cel(msa::read32(record) == kLongFlame ? "long" : "short", ((right ? 0x100u - from_up : from_up) + 4u) / 8u);
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, shown), right);
    return true;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState), type = msa::read16(actor + kType);
    if (state < kTankFirst || state >= kShellEnd || (state >= kTankEnd && state < kBladeFirst)) return false;
    if (state >= kManEnd) return fired_art(actor, state, picture);
    if (type < kFirstType || type > kLastType) return false;
    const msa::SheetCel* shown = msa::sheet_cel(g_sheet, actor);
    if (shown == nullptr) {
        if (g_log) std::fprintf(stderr, "[melty] step %u: the game's own frame, at %08X, state %08X\n", msa::read16(kSteps), msa::read32(msa::read32(actor + kAnimation)), state);
        return false;
    }
    *picture = msa::sheet_picture(*msa::sheet_lit(g_sheet, actor, shown), flipped);
    return true;
}

void level_loads(std::uint32_t) { g_fired.clear(); }

void changed(bool on) {
    g_on = on;
    level_loads(0u);
}

void install() {
    g_log = std::getenv("MSA_MELTY_LOG") != nullptr;
    const auto has = [](const char* set, std::size_t count) { return g_sheet.sets[set].size() == count; };
    g_loaded = msa::load_sheet("meltyhoney.bin", kSoldier, {"smoke", "short", "long"}, &g_sheet) && has("smoke", 16u) && has("short", 17u) && has("long", 17u);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kLevelLoads, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(meltyhoney_art, "meltyhoney_art", nullptr, install, nullptr, changed);
