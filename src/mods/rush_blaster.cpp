// Rush Blaster, the score system of Metal Slug 6 and 7: hits fill a gauge of four bars, which multiplies the points of each kill by 2, 4, 8 and, full, 16. Full it says MAX and
// empties by itself in 5 seconds, and whatever dies then leaves coins, worth more the quicker they are taken one after another. All the numbers below are measured in the
// player's video of Metal Slug XX of 2026-12-15, its score read at each of its 60 pictures a second, but where it says otherwise. See CLAUDE.md, "Rush Blaster". score.cpp gives
// the points, and draws what is written beside the bars. Needs score.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kFlags = 0xBCu, kIsDead = 0x80u;
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kUpdateButtons = 0x0800315Cu, kNewMission = 0x080125B8u, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kStepCounter = 0x03002B00u, kFade = 0x030020B0u, kSendPalettes = 0x08003B64u, kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u;
constexpr std::uint32_t kSpritesBeingBuilt = 0x03000C88u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;

// The gauge: four bars of 15 rows, kept in 256ths of a row. A level under 15 rows is x1, then x2, x4 and x8, and 60 is MAX.
constexpr int kBars = 4, kBarRows = 15, kUnit = 256, kFull = kBars * kBarRows * kUnit;
// What a hit adds, in those: a grenade's 12 rows, a rocket's 3.6, and a pistol's about 1.5, with as much again if it kills. Other hits of the same target right after, as an explosion
// goes on, add nothing. The video has only those weapons: which of them each of this game's is like is this port's choice.
constexpr int kLight = 384, kHeavy = 922, kGreat = 12 * kUnit, kKill = 384, kSameHitSteps = 6;
// It goes down by itself, a row in about 45 of the video's pictures, and all of it in 300 once full.
constexpr int kDecay = 11, kDrain = kFull / 150;
// The coins: the first is worth 10 and each one taken soon after the one before twice as much. In the video 28 pictures between two went on doubling and 116 did not, so how soon
// is a choice in between. The most one gives, from the eleventh on, is from the player's notes, the Metal Slug wiki's.
constexpr const char kCoinSound[] = "coin";  // The player's, by sounds.ini. Each one cuts the one before, as they asked.
constexpr std::uint32_t kFirstCoin = 10u, kMostCoinPoints = 6400u, kMostDoubled = 10u, kChainSteps = 45u;

// The records of a hit, as CLAUDE.md has them by weapon: the grenade's own hit and its explosions, then by class.
constexpr std::uint32_t kKnifeFirst = 0x0807F1B0u, kKnifeLast = 0x0807F2D0u, kRecordClass = 8u, kGrenadeFirst = 0x0807F360u, kGrenadeLast = 0x0807F3A8u, kFireFirst = 0x0807F3C0u, kFireLast = 0x0807F408u, kVehicleRecords = 0x08080000u, kVehicleRecordsEnd = 0x08081000u;

// Kept in memory that a saved state brings. For each player 16 bytes: the gauge, if it is emptying from MAX, how many coins in a row, the steps left to go on with them, and the last
// target hit with the step of that hit. And 32 coins of 16: its place in the world as 16.16, its speeds in 256ths of a pixel, its steps and if it is there.
constexpr std::uint32_t kKept = 0x0200F940u, kGauge = 0u, kMax = 2u, kChain = 3u, kChainLeft = 4u, kLastTarget = 6u, kLastStep = 8u, kPlayerSize = 16u;
constexpr std::uint32_t kCoins = 0x0200F980u, kCoinSize = 16u, kCoinX = 0u, kCoinY = 4u, kCoinSpeedX = 8u, kCoinSpeedY = 10u, kCoinSteps = 12u, kCoinThere = 14u;
constexpr int kMostCoins = 32;
// A coin leaves the head of who dies, up and to the sides, and falls: 24 pixels up in 11 steps. Four go twice as far apart as two.
constexpr int kCoinUp = 1126, kCoinFall = 102, kCoinApart = 435, kCoinFrom = 34, kCoinFastest = 1800;
constexpr int kCoinTakenFrom = 8, kCoinLife = 300, kCoinBlinks = 45;
constexpr int kTimesOver = 22;  // The x16, over the head of who dies.

bool g_on = false, g_log = false;

std::uint32_t at(int who, std::uint32_t what) { return kKept + static_cast<std::uint32_t>(who) * kPlayerSize + what; }
std::uint32_t coin_at(int index, std::uint32_t what) { return kCoins + static_cast<std::uint32_t>(index) * kCoinSize + what; }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

std::uint32_t soldier_of(int who) { return who == 0 ? kPlayer : msa::second_soldier(); }

void forget_gauge(int who) {
    for (std::uint32_t word = 0u; word < kPlayerSize; word += 4u) {
        if (msa::read32(at(who, word)) != 0u) msa::write32(at(who, word), 0u);
    }
}

void forget_coins() {
    for (int i = 0; i < kMostCoins; ++i) {
        if (msa::read16(coin_at(i, kCoinThere)) != 0u) write16(coin_at(i, kCoinThere), 0u);
    }
}

int times(int who) {
    if (msa::read8(at(who, kMax)) != 0u) return 16;
    return 1 << std::min(static_cast<int>(msa::read16(at(who, kGauge))) / (kBarRows * kUnit), kBars - 1);
}

int worth(std::uint32_t record) {
    if (record >= kFireFirst && record <= kFireLast) return kHeavy;
    if ((record >= kGrenadeFirst && record <= kGrenadeLast) || msa::of_stone(record) || msa::of_a_blast(record)) return kGreat;
    const std::uint32_t kind = msa::read16(record + kRecordClass);
    const bool vehicle = record >= kVehicleRecords && record < kVehicleRecordsEnd;
    switch (kind) {
        case 5: case 9: case 12: case 13: return vehicle ? kGreat : kHeavy;  // Rockets and what explodes: from a vehicle, its cannon.
        case 2: case 3: case 10: case 11: return kHeavy;                     // The knife and the shotgun.
        default: return record >= kKnifeFirst && record <= kKnifeLast ? kHeavy : kLight;
    }
}

// An enemy or a vehicle, by the type of its record in the level's script: only those give more by the gauge, and coins, by the player's notes. What is not, though it fills the gauge too:
// 1 to 7 and from 0x80 on the things of the levels, with what prisoners are tied in or hang from, 0x62 to 0x70 items, locks and ways out, and 0 what an actor makes, as its shots.
bool is_enemy(std::uint32_t target) {
    const std::uint32_t type = msa::read16(target + 4u);
    if (msa::shot_of_a_sub(target)) return false;
    return (type >= 0x08u && type <= 0x61u) || (type >= 0x71u && type <= 0x7Fu) || (type >= 0xC7u && type <= 0xCEu) || type == 0xD2u;
}

void coins_from(std::uint32_t target, int count) {
    const std::uint32_t body = msa::read32(target + kBody);
    int made = 0;
    for (int i = 0; i < kMostCoins && made < count; ++i) {
        if (msa::read16(coin_at(i, kCoinThere)) != 0u) continue;
        msa::write32(coin_at(i, kCoinX), static_cast<std::uint32_t>(s16(body + kBodyX)) << 16);
        msa::write32(coin_at(i, kCoinY), static_cast<std::uint32_t>(s16(body + kBodyY) + kCoinFrom) << 16);
        write16(coin_at(i, kCoinSpeedX), static_cast<std::uint32_t>((2 * made - (count - 1)) * kCoinApart / 2));
        write16(coin_at(i, kCoinSpeedY), static_cast<std::uint32_t>(kCoinUp));
        write16(coin_at(i, kCoinSteps), 0u);
        write16(coin_at(i, kCoinThere), 1u);
        ++made;
    }
}

// What a place has for a coin to lie on, the map's floor or a ground that moves, its top, if it is not over the coin's way there.
// Tiles with 0x81 in the high byte are only for others, as the tanks' floor over the soldiers' in the room of Mission 2's boss. And ceilings
// are no floor: in Mission 3 the coins lay in the air on one that is not seen, 88 over the ground (the player's mark of 2026-12-16).
bool solid_at(int x, int y) {
    return msa::map_solid(x, y) && (msa::map_flags_at(x, y) >> 8) != 0x81u;
}

bool floor_at(int x, int from, int to, int* top) {
    int found = to;
    if (solid_at(x, to)) {
        while (found <= from + 2 && solid_at(x, found)) ++found;
        if (found <= from + 2) {
            *top = found;
            return true;
        }
    }
    if (msa::moving_floor_under(x, from + 2, &found) && found >= to) {
        *top = found;
        return true;
    }
    return false;
}

void take_coin(int who, int index) {
    std::uint32_t chain = msa::read16(at(who, kChainLeft)) != 0u ? msa::read8(at(who, kChain)) : 0u;
    const std::uint32_t points = std::min(kFirstCoin << std::min(chain, kMostDoubled), kMostCoinPoints);
    write8(at(who, kChain), std::min(chain + 1u, 0xFFu));
    write16(at(who, kChainLeft), kChainSteps);
    const int x = s16(coin_at(index, kCoinX) + 2u), y = s16(coin_at(index, kCoinY) + 2u);
    write16(coin_at(index, kCoinThere), 0u);
    msa::score_points(who, points);
    msa::show_number(points, false, x, y);
    msa::play_sound(kCoinSound, true);
    if (g_log) std::fprintf(stderr, "[rush] step %u: player %d takes a coin for %u\n", msa::read16(kStepCounter), who + 1, points);
}

void coins_step() {
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (int i = 0; i < kMostCoins; ++i) {
        if (msa::read16(coin_at(i, kCoinThere)) == 0u) continue;
        const std::uint32_t steps = msa::read16(coin_at(i, kCoinSteps)) + 1u;
        write16(coin_at(i, kCoinSteps), steps);
        std::int32_t x = static_cast<std::int32_t>(msa::read32(coin_at(i, kCoinX))), y = static_cast<std::int32_t>(msa::read32(coin_at(i, kCoinY)));
        int speed_x = s16(coin_at(i, kCoinSpeedX)), speed_y = s16(coin_at(i, kCoinSpeedY));
        const int from = y >> 16;
        x += speed_x * 256;
        y += speed_y * 256;
        speed_y = std::max(speed_y - kCoinFall, -kCoinFastest);
        int top = 0;
        if (speed_y < 0 && floor_at(x >> 16, from, y >> 16, &top)) {
            y = top << 16;
            // It jumps a little and then lies there, turning.
            const bool rests = speed_y > -3 * kCoinFall;
            speed_y = rests ? 0 : -speed_y * 2 / 5;
            speed_x = rests ? 0 : speed_x / 2;
        }
        const int column = (x >> 16) - camera_x, row = (y >> 16) - camera_y;
        if (steps > static_cast<std::uint32_t>(kCoinLife + kCoinBlinks) || column < -160 || column > 400 || row < -120) {
            write16(coin_at(i, kCoinThere), 0u);
            continue;
        }
        msa::write32(coin_at(i, kCoinX), static_cast<std::uint32_t>(x));
        msa::write32(coin_at(i, kCoinY), static_cast<std::uint32_t>(y));
        write16(coin_at(i, kCoinSpeedX), static_cast<std::uint32_t>(speed_x));
        write16(coin_at(i, kCoinSpeedY), static_cast<std::uint32_t>(speed_y));
        if (steps < static_cast<std::uint32_t>(kCoinTakenFrom)) continue;
        for (int who = 0; who < 2; ++who) {
            const std::uint32_t soldier = msa::soldier_playing(who);
            if (soldier == 0u) continue;
            // What it rides takes them, from its own place on the floor: the rider's is 30 over it in a tank.
            const std::uint32_t vehicle = msa::soldier_vehicle(who), body = msa::read32((vehicle != 0u ? vehicle : soldier) + kBody);
            const int across = (x >> 16) - s16(body + kBodyX), up = (y >> 16) - s16(body + kBodyY);
            // Under water a submarine's place is its middle and a swimmer lies over theirs, and neither gets as close to the rock as who stands: the coins lie on it.
            const bool wet = msa::is_under_water();
            const int wide = vehicle != 0u ? wet ? 38 : 30 : wet ? 24 : 14, under = vehicle != 0u ? wet ? 62 : 16 : wet ? 26 : 12, over = vehicle != 0u ? wet ? 24 : 60 : 38;
            if (std::abs(across) > wide || up < -under || up > over) continue;
            take_coin(who, i);
            break;
        }
    }
}

void step(std::uint32_t) {
    if (!g_on || msa::read32(kLevelManager + kState) != kManagerPlays) return;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = soldier_of(who);
        if (soldier == 0u) continue;
        // A death costs it.
        if ((msa::read8(soldier + kFlags) & kIsDead) != 0u) {
            forget_gauge(who);
            continue;
        }
        const std::uint32_t chain = msa::read16(at(who, kChainLeft));
        if (chain != 0u) write16(at(who, kChainLeft), chain - 1u);
        const int gauge = msa::read16(at(who, kGauge));
        if (gauge == 0) continue;
        const bool full = msa::read8(at(who, kMax)) != 0u;
        const int left = std::max(gauge - (full ? kDrain : kDecay), 0);
        write16(at(who, kGauge), static_cast<std::uint32_t>(left));
        if (left == 0 && full) write8(at(who, kMax), 0u);
    }
    coins_step();
}

void mission_starts(std::uint32_t) {
    if (!g_on || g_cpu.R[0] != kPlayer) return;
    forget_gauge(0);
    forget_gauge(1);
    forget_coins();
}

void level_loads(std::uint32_t) {
    if (g_on) forget_coins();
}

// ----- The bars, see-through, and the coins, with the player's "moneda.png": 9 pictures of one turning, 2 steps each.

constexpr int kWidth = 320, kHeight = 224, kBarWidth = 8, kBarsApart = 10, kBarsFrom = 2, kBarsBottom = 15, kBarGlass = 200;
constexpr int kCoinPictures = 9, kCoinPictureSteps = 2, kCoinsKey = 256, kBarsKey = 1;
constexpr std::uint16_t kBarColors[kBars] = {0x8000u | 22u, 0x8000u | 4u << 5 | 22u, 0x8000u | 9u << 5 | 22u, 0x8000u | 17u << 5 | 22u};
constexpr std::uint16_t kWhite = 0xFFFFu, kGray = 0x8000u | 15u << 10 | 15u << 5 | 15u;

struct Bar {
    int left, rows;
    std::uint16_t pixels[kBarWidth];
};
struct CoinShown {
    int left, top, width, height;
    const std::uint16_t* pixels;
    int speed_x, speed_y;  // For the pictures between two steps.
};
Bar g_bars[2 * kBars];
int g_bar_count = 0;
CoinShown g_coins_built[kMostCoins], g_coins[kMostCoins];
int g_coins_built_count = 0, g_coin_count = 0;
int g_hud_left = 7, g_hud_down = 7;
unsigned g_settings_seen = ~0u;
std::uint16_t g_fade_levels[3][32];
bool g_faded = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

void build_coins(std::uint32_t) {
    g_coins_built_count = 0;
    if (!g_on) return;
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (int i = 0; i < kMostCoins; ++i) {
        if (msa::read16(coin_at(i, kCoinThere)) == 0u) continue;
        const int steps = msa::read16(coin_at(i, kCoinSteps));
        if (steps > kCoinLife && (steps & 1) != 0) continue;
        msa::ArtPicture picture{};
        if (!msa::art_picture("coin", (steps / kCoinPictureSteps + i) % kCoinPictures, &picture)) return;
        g_coins_built[g_coins_built_count++] = {s16(coin_at(i, kCoinX) + 2u) - camera_x - picture.width / 2, 160 - (s16(coin_at(i, kCoinY) + 2u) - camera_y) - picture.height + 1, picture.width, picture.height, picture.pixels,
                                                s16(coin_at(i, kCoinSpeedX)), s16(coin_at(i, kCoinSpeedY))};
    }
}

void coins_shown(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(g_coins_built, g_coins_built + g_coins_built_count, g_coins);
    g_coin_count = g_coins_built_count;
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = s16(kFade + channel * 2u) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_fade_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index < g_bar_count) {
        const Bar& bar = g_bars[index];
        const int row = y + gba::g_ws_native_view_top, bottom = kHeight - g_hud_down - kBarsBottom + 7;
        if (row >= bottom || row < bottom - bar.rows) return 1;
        *span = {bar.pixels, bar.left - gba::g_ws_native_view_left, kBarWidth, kBarsKey, g_faded ? g_fade_levels : nullptr, kBarGlass};
        return 1;
    }
    index -= g_bar_count;
    if (index < g_coin_count) {
        const CoinShown& coin = g_coins[index];
        int dx = 0, dy = 0;
        msa::between_shift(&dx, &dy);
        const std::int64_t part = msa::between_part();
        dx += static_cast<int>(coin.speed_x * part / (256 * 65536));
        dy -= static_cast<int>(coin.speed_y * part / (256 * 65536));
        const int line = y - coin.top - dy;
        if (line < 0 || line >= coin.height) return 1;
        *span = {coin.pixels + line * coin.width, coin.left + dx, coin.width, kCoinsKey, g_faded ? g_fade_levels : nullptr, 0};
        return 1;
    }
    return g_next_painter ? g_next_painter(index - g_coin_count, y, span) : 0;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    g_bar_count = 0;
    if (!g_on || !gba::g_ws_obj_attr_y_provider || msa::read32(kLevelManager + kState) != kManagerPlays) {
        g_coin_count = 0;
        return;
    }
    if (g_settings_seen != msa::settings_version()) {
        g_settings_seen = msa::settings_version();
        const auto hud = [](const char* key, int* value) {
            const std::string words = msa::setting(key);
            if (!words.empty()) *value = std::clamp(std::atoi(words.c_str()), 0, 64);
        };
        hud("hud.left", &g_hud_left);
        hud("hud.down", &g_hud_down);
    }
    if (msa::continue_on_screen()) return;
    for (int who = 0; who < 2; ++who) {
        if (soldier_of(who) == 0u || (who == 0 && msa::first_is_out())) continue;
        const int rows = (msa::read16(at(who, kGauge)) + kUnit - 1) / kUnit;
        // In MAX all are white and gray by turns, a step each.
        const bool full = msa::read8(at(who, kMax)) != 0u, white = (msa::read16(kStepCounter) & 1u) == 0u;
        for (int bar = 0; bar < kBars && rows > bar * kBarRows; ++bar) {
            Bar& shown = g_bars[g_bar_count++];
            shown.left = msa::corner_left(who, g_hud_left) + kBarsFrom + bar * kBarsApart;
            shown.rows = std::min(rows - bar * kBarRows, kBarRows);
            std::fill(shown.pixels, shown.pixels + kBarWidth, full ? (white ? kWhite : kGray) : kBarColors[bar]);
        }
    }
}

void changed(bool on) { g_on = on; }

void install() {
    g_log = std::getenv("MSA_RUSH_LOG") != nullptr;
    msa::before(kUpdateButtons, step);
    msa::before(kNewMission, mission_starts);
    msa::before(kLevelLoads, level_loads);
    msa::before(kSortedToOamBuffer, build_coins);
    msa::before(kBufferToOam, coins_shown);
    msa::before(kSendPalettes, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

bool msa::rush_on() { return g_on; }

int msa::rush_times(int who, bool* full) {
    *full = g_on && msa::read8(at(who, kMax)) != 0u;
    return g_on ? times(who) : 1;
}

int msa::corner_left(int who, int hud_left) { return who == 0 ? hud_left : kWidth - hud_left - 60; }

// The points of a hit: a kill's go by the gauge with what that kill adds to it, and one that does not kill gives its own, MAX or not.
std::uint32_t msa::rush_hit(int who, std::uint32_t target, std::uint32_t record, bool kills, std::uint32_t points) {
    if (!g_on) return points;
    const std::uint32_t step = msa::read16(kStepCounter);
    bool full = msa::read8(at(who, kMax)) != 0u;
    int gauge = msa::read16(at(who, kGauge));
    if (!full) {
        const bool same = (target & 0xFFFFu) == msa::read16(at(who, kLastTarget)) && ((step - msa::read16(at(who, kLastStep))) & 0xFFFFu) < static_cast<std::uint32_t>(kSameHitSteps);
        const bool knife = record >= kKnifeFirst && record <= kKnifeLast;
        const int adds = kills && knife && msa::kills_up_close(who) ? kGreat : worth(record);
        // Bullets count one by one.
        gauge = std::min(gauge + (same && adds != kLight ? 0 : adds) + (kills ? kKill : 0), kFull);
        write16(at(who, kGauge), static_cast<std::uint32_t>(gauge));
        full = gauge == kFull;
        if (full) write8(at(who, kMax), 1u);
        write16(at(who, kLastTarget), target & 0xFFFFu);
        write16(at(who, kLastStep), step);
    }
    const bool counts = kills && is_enemy(target);
    const int by = times(who);
    if (counts && full) {
        // More of them the less is left: 2 with the four bars and 4 with two, in the video.
        const int left = (gauge + kBarRows * kUnit - 1) / (kBarRows * kUnit);
        coins_from(target, 2 + kBars - std::clamp(left, 1, kBars));
        const std::uint32_t body = msa::read32(target + kBody);
        msa::show_number(16u, true, s16(body + kBodyX), s16(body + kBodyY) + kTimesOver);
    }
    if (g_log) std::fprintf(stderr, "[rush] step %u: player %d %s type %02X in %08X, record %08X class %u, gauge %d%s, x%d\n", step, who + 1, kills ? "kills" : "hits", msa::read16(target + 4u), msa::read32(target + kState), record, msa::read16(record + kRecordClass), gauge * 100 / kFull, full ? " MAX" : "", by);
    return counts ? points * static_cast<std::uint32_t>(by) : points;
}

MSA_LIVE_FEATURE(rush_blaster, "rush_blaster", nullptr, install, frame, changed);
