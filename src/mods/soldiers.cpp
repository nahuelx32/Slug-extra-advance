// The common soldier, types 0x0B to 0x15, and all others who do what he does, drawn from the player's two sheets, which tools/soldiers.py cuts into
// build/soldiers.bin: how he stands, runs, jumps, turns, crouches, lies down, takes fright, throws and uses the knife, and what he throws, with how his
// grenade and his mine blow up. Feature soldier_art. See CLAUDE.md, "The common soldier". Only pictures: nothing feeds the game.
//
// The little that is in neither sheet stays the game's. He keeps the colors he has in the game, green, yellow, blue or red, and the grenade in his hand
// goes by them, as in the player's art/sprites/paletas.png.
//
// MSA_SOLDIERS_LOG=1 prints each place of his animations that has no picture.
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kActorSlot = 0x26u, kAnimation = 0x78u, kBody = 0xA4u, kData = 0xCCu, kRecordAngle = 0x1Fu;
constexpr std::uint32_t kBodyGoesX = 8u, kBodyGoesUp = 0xCu;  // Its speeds, 16.16, with Y up.
constexpr std::uint32_t kGreen = 0x006u, kYellow = 1u, kPaletteBlue = 0x04Bu, kPaletteOrange = 0x04Cu;
// The code of those who have his animations, which are told by their place: his own, and that of the ones who become one.
constexpr std::uint32_t kCodeFirst = 0x0802D600u, kCodeEnd = 0x08054000u;
constexpr std::uint32_t kPlaces = 0x085FFFE8u, kPlacesEnd = 0x086009D0u;  // Where the commands of his animations are.
// What he throws: the states of each, from its first to its last.
constexpr std::uint32_t kGrenade = 0x0802CC1Cu, kGrenadeEnd = 0x0802CE60u, kMine = 0x0802CEC0u, kMineLies = 0x0802CFEDu, kMineEnd = 0x0802D0D8u, kBall = 0x0802D14Cu, kBallEnd = 0x0802D358u,
                        kRocket = 0x0802D3D4u, kRocketEnd = 0x0802D5A0u;
// Where the grenade and the mine have just made their explosion, in r0, each in r4.
constexpr std::uint32_t kGrenadeExplodes = 0x0802CE72u, kMineExplodes = 0x0802D0E4u;
constexpr std::uint32_t kMineLeft = 2u;  // In its data, the steps until it goes off once it lies, from 32.
constexpr std::size_t kTurns = 16u, kOpens = 7u, kSpins = 33u;
constexpr int kTilts = 6;  // The rocket points up or down from a 6th of its speed ahead on.

// The grenade in his hand, from light to dark: as the sheet has it, which the green one keeps, and the others'.
constexpr std::uint16_t rgb(std::uint32_t color) {
    return static_cast<std::uint16_t>(0x8000u | (color >> 19 & 31u) | (color >> 11 & 31u) << 5 | (color >> 3 & 31u) << 10);
}
constexpr std::size_t kShades = 5u;
constexpr std::uint16_t kInHand[kShades] = {rgb(0xF0E0A0u), rgb(0xC0B070u), rgb(0x908040u), rgb(0x504000u), rgb(0x000000u)};
constexpr std::uint16_t kGray[kShades] = {rgb(0xD0D0C0u), rgb(0xA0A090u), rgb(0x787868u), rgb(0x505040u), rgb(0x101000u)};
constexpr std::uint16_t kOrange[kShades] = {rgb(0xF8D080u), rgb(0xF0B060u), rgb(0xE08850u), rgb(0xC86040u), rgb(0x801800u)};

msa::Sheet g_sheet;  // As it is in the file. Never drawn from: the first use of a sheet puts its colors in.
bool g_on = true, g_loaded = false, g_log = false;

// The step each thing thrown was first seen at. Kept in the host, as it is only for the picture.
struct Thrown {
    std::uint16_t first = 0u, last = 0u;
};
std::unordered_map<std::uint32_t, Thrown> g_thrown;

// The grenade in his hand, in a new copy.
void color_hand(msa::Sheet& sheet) {
    const std::uint32_t color = msa::soldier_color(sheet.palette);
    if (color == 0u) return;
    const std::uint16_t* const hand = color == kYellow ? kGray : kOrange;
    for (const auto& [at, slot] : sheet.slots) {
        for (const std::uint32_t cel : slot.cels) {
            for (std::vector<std::uint16_t>& pixels : sheet.cels[cel].pixels) {
                for (std::uint16_t& pixel : pixels) {
                    const std::uint16_t* const shade = std::find(kInHand, kInHand + kShades, pixel);
                    if (shade != kInHand + kShades) pixel = hand[shade - kInHand];
                }
            }
        }
    }
}

// What he throws has its own colors, so it is the green one's.
msa::Sheet& worn(std::uint32_t palette) { return msa::sheet_worn(g_sheet, palette, color_hand); }

std::size_t steps_out(std::uint32_t actor) {
    const std::uint16_t now = msa::read16(kSteps);
    const auto found = g_thrown.find(actor);
    if (found == g_thrown.end() || static_cast<std::uint16_t>(now - found->second.last) > 1u) {
        g_thrown[actor] = {now, now};
        return 0u;
    }
    found->second.last = now;
    return static_cast<std::uint16_t>(now - found->second.first);
}

const msa::SheetCel* mine(std::uint32_t actor, std::uint32_t state) {
    const std::size_t out = steps_out(actor);
    const std::uint32_t left = msa::read16(msa::read32(actor + kData) + kMineLeft);
    if (state == kMineLies && left < kOpens) return msa::sheet_cel(worn(kGreen), "opens", kOpens - 1u - left);
    if (state > kMineLies) return msa::sheet_cel(worn(kGreen), "opens", kOpens - 1u);
    return out < kSpins ? msa::sheet_cel(worn(kGreen), "spin", out) : msa::sheet_cel(worn(kGreen), "lit", out / 2u % 2u);
}

const msa::SheetCel* rocket(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const std::int32_t ahead = std::abs(static_cast<std::int32_t>(msa::read32(body + kBodyGoesX))), up = static_cast<std::int32_t>(msa::read32(body + kBodyGoesUp));
    const char* const set = up > ahead / kTilts ? "rocketup" : up < -ahead / kTilts ? "rocketdn" : "rocket";
    return msa::sheet_cel(worn(kGreen), set, steps_out(actor) % 8u);
}

const msa::SheetCel* thrown(std::uint32_t actor, std::uint32_t state) {
    if (state >= kGrenade && state < kGrenadeEnd) {
        const std::uint32_t palette = msa::palette_id(msa::read8(actor + kActorSlot));
        return msa::sheet_cel(worn(kGreen), palette == kPaletteBlue ? "grenadeb" : palette == kPaletteOrange ? "grenadeo" : "grenade", steps_out(actor) % kTurns);
    }
    if (state >= kMine && state < kMineEnd) return mine(actor, state);
    if (state >= kBall && state < kBallEnd) {
        // The GBA's one picture is the second, turned to the left by so much.
        return msa::sheet_cel(worn(kGreen), "ball", ((msa::read8(msa::read32(actor + kAnimation) + kRecordAngle) + 16u) / 32u + 1u) % 8u);
    }
    if (state >= kRocket && state < kRocketEnd) return rocket(actor);
    return nullptr;
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_on || !g_loaded || msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    const msa::SheetCel* cel = thrown(actor, state);
    if (cel == nullptr) {
        if (state < kCodeFirst || state >= kCodeEnd) return false;
        const std::uint32_t at = msa::read32(msa::read32(actor + kAnimation));
        if (g_sheet.slots.count(at) == 0u) {
            static std::uint32_t last = 0u;
            if (g_log && at != last && at >= kPlaces && at < kPlacesEnd) {
                std::fprintf(stderr, "[soldiers] step %u: the game's own frame, at %08X, type %02X, state %08X\n", msa::read16(kSteps), last = at, msa::read16(actor + kType), state);
            }
            return false;
        }
        const std::uint32_t palette = msa::palette_id(msa::read8(actor + kActorSlot));
        const int look = msa::lookout_picture(actor);
        if (look >= 0) cel = msa::sheet_cel(worn(palette), "look", static_cast<std::size_t>(look));
        if (cel == nullptr) cel = msa::sheet_cel(worn(palette), actor);
        if (cel == nullptr) return false;
    }
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void grenade_explodes(std::uint32_t) {
    if (g_on && g_loaded) msa::sheet_explosion(worn(kGreen), "puff", g_cpu.R[0], g_cpu.R[4], 1);
}

void mine_explodes(std::uint32_t) {
    if (g_on && g_loaded) msa::sheet_explosion(worn(kGreen), "pillar", g_cpu.R[0], g_cpu.R[4], 2);
}

void level_loads(std::uint32_t) { g_thrown.clear(); }
void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_SOLDIERS_LOG") != nullptr;
    g_loaded = msa::load_sheet("soldiers.bin", kGreen, {"grenade", "grenadeb", "grenadeo", "ball", "rocket", "rocketup", "rocketdn", "spin", "opens", "lit", "puff", "pillar", "look"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kGrenadeExplodes, grenade_explodes);
    msa::before(kMineExplodes, mine_explodes);
    msa::before(0x08009090u, level_loads);
}

}  // namespace

MSA_LIVE_FEATURE(soldier_art, "soldier_art", nullptr, install, nullptr, changed);
