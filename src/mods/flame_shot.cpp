// The flame shot drawn as the arcade's, feature flame_shot. See CLAUDE.md, "The flame shot as the arcade's".
//
// The GBA keeps the arcade's shot, one that goes ahead and nine clouds that it leaves behind, born on the same steps, but draws them otherwise: the
// tongue that comes out of the gun is its last cloud and not its first, seven of them are its normal explosion in blocks, some only start to show
// when they are about over, and each lasts nearly twice as long. Here the game's actors go on as they are, with their hits, and nothing they draw shows.
// In its place go the arcade's nine clouds, whose frames are those of the ROM, each at the place it has in the player's clips of Metal Slug X
// (2026-12-16, and 2026-12-21 for all that is here now), from the point the shot starts at.
#include "big_flame.h"
#include "mods.h"

#include "gba_ppu.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kLevelLoads = 0x08009090u;
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u, kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kState = 8u, kParent = 0x14u, kPriority = 0x2Fu, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kData = 0xCCu;
// The shot going ahead, its end, and a cloud. Its data has the way it goes in the high byte of its first half, 0 right, 0x40 up, the steps it has left
// at +4, and at +0xE a byte that is not 0 for the big one, weapon 9 (big_weapons.cpp). The next one makes it another kind that was not seen, left as the game has it.
constexpr std::uint32_t kGoes = 0x0801B14Du, kEnding = 0x0801B285u, kEnded = 0x0801B2C1u, kCloud = 0x0801B545u, kDataWay = 0u, kDataWeapon = 3u, kDataLeft = 4u, kDataKind = 0xEu;
constexpr int kDepth = 0xE000;

// All the frames of each of the ROM's rows. The tongue is of the row that the GBA has for its last cloud to a side, and of the other one up and down.
// The last three are the big shot's, from the player's sheet: its flash and its clouds. Its tongue is the normal one's.
enum Set { kFlash, kTongue, kCloudSet, kTongueUp, kCloudUp, kBigDisc, kBigCloud, kBigCloudUp, kSetCount };
constexpr const char* kSetNames[kSetCount] = {"flash", "tongue", "cloud", "tongueup", "cloudup", "bigdisc", "bigcloud", "bigcldup"};

// The arcade's clouds, of a shot ahead, one down and one up: the step of the shot each is born on, if it is mirrored, how many steps it lasts, and on each
// of them which of the ROM's frames it shows, the later ones going through them quicker, and where it is, with Y up: from the soldier's feet for the shot
// ahead, and from where the GBA's shot starts for the others. The first cloud is the tongue. The earlier ones go in front. Found in the player's clip,
// cloud by cloud. Steps where a cloud is all under others go in a line between those seen, and up, all but the first two, which the clip's top and its
// panel hide, go on as those two do. The first line of each is the middle of the round flash that goes ahead, behind all the fire.
struct Place {
    int x, y;
};
constexpr int kMostFrames = 15, kFlashSteps = 9, kClouds = 9;
struct Step {
    int frame, x, y;
};
struct Cloud {
    int born;
    bool mirrored;
    int steps;
    Step at[kMostFrames];
};
struct Way {
    Place flash[kFlashSteps];
    Cloud clouds[kClouds];
};
constexpr Way kAhead = {
    {{34, 21}, {44, 21}, {52, 22}, {60, 22}, {68, 23}, {75, 24}, {80, 25}, {85, 27}, {89, 28}},
    {
        {1, false, 14, {{0, 32, 9}, {3, 38, 9}, {5, 44, 9}, {8, 49, 9}, {11, 54, 9}, {13, 59, 9}, {15, 63, 9}, {16, 67, 9}, {18, 70, 9}, {20, 73, 8}, {21, 76, 8}, {22, 79, 8}, {23, 82, 8}, {24, 84, 9}}},
        {2, true, 15, {{0, 48, 10}, {3, 52, 10}, {5, 56, 10}, {8, 60, 11}, {10, 64, 12}, {12, 67, 13}, {14, 70, 15}, {15, 73, 16}, {17, 76, 17}, {18, 78, 17}, {19, 81, 18}, {20, 83, 18}, {21, 85, 20}, {23, 87, 21}, {24, 89, 21}}},
        {4, true, 15, {{0, 65, 11}, {3, 69, 11}, {5, 73, 12}, {8, 77, 13}, {10, 80, 15}, {12, 83, 16}, {14, 86, 18}, {15, 89, 19}, {17, 91, 21}, {18, 93, 21}, {19, 95, 22}, {20, 97, 23}, {22, 98, 24}, {23, 100, 25}, {24, 101, 26}}},
        {5, true, 15, {{0, 72, 10}, {3, 74, 12}, {5, 76, 13}, {8, 78, 14}, {10, 80, 16}, {12, 82, 18}, {14, 84, 19}, {15, 86, 21}, {17, 88, 22}, {18, 89, 22}, {19, 90, 24}, {21, 92, 25}, {22, 93, 26}, {24, 94, 27}, {25, 95, 28}}},
        {7, true, 14, {{0, 82, 14}, {3, 84, 15}, {5, 86, 16}, {8, 88, 17}, {10, 90, 19}, {12, 92, 20}, {14, 94, 22}, {15, 95, 23}, {17, 96, 25}, {18, 97, 25}, {20, 98, 27}, {21, 99, 28}, {23, 100, 29}, {25, 101, 31}}},
        {9, true, 13, {{0, 90, 17}, {3, 92, 18}, {5, 94, 18}, {8, 95, 19}, {10, 97, 20}, {12, 98, 21}, {14, 99, 23}, {15, 100, 24}, {17, 101, 25}, {19, 102, 26}, {21, 103, 27}, {22, 103, 27}, {24, 104, 29}}},
        {10, true, 13, {{0, 96, 24}, {3, 97, 25}, {5, 98, 26}, {8, 99, 28}, {10, 100, 30}, {12, 101, 32}, {14, 102, 34}, {16, 103, 36}, {18, 104, 38}, {20, 105, 40}, {21, 106, 41}, {23, 107, 43}, {25, 107, 45}}},
        {12, false, 12, {{0, 101, 29}, {3, 103, 30}, {5, 105, 32}, {8, 106, 34}, {10, 107, 36}, {12, 109, 38}, {15, 110, 41}, {17, 111, 43}, {19, 112, 45}, {21, 113, 47}, {23, 113, 49}, {24, 114, 49}}},
        {13, true, 12, {{0, 103, 32}, {3, 104, 33}, {5, 105, 35}, {8, 106, 37}, {10, 107, 39}, {13, 108, 42}, {15, 109, 45}, {17, 110, 47}, {19, 111, 49}, {21, 112, 51}, {23, 112, 53}, {25, 113, 55}}},
    }};
constexpr Way kDown = {
    {{0, -23}, {0, -33}, {0, -42}, {0, -50}, {0, -57}, {0, -62}, {0, -66}, {0, -69}, {0, -72}},
    {
        {1, false, 15, {{0, -1, -39}, {3, -2, -44}, {5, -3, -48}, {9, -3, -52}, {11, -4, -55}, {13, -4, -58}, {15, -5, -61}, {16, -6, -64}, {18, -6, -67}, {19, -6, -69}, {20, -7, -72}, {21, -7, -74}, {22, -7, -76}, {23, -8, -78}, {24, -8, -79}}},
        {2, false, 15, {{0, -1, -50}, {3, -1, -54}, {5, -1, -59}, {8, -2, -65}, {10, -2, -71}, {12, -3, -77}, {14, -2, -82}, {15, -3, -85}, {17, -3, -90}, {18, -3, -94}, {19, -3, -97}, {20, -3, -100}, {21, -3, -103}, {23, -4, -106}, {24, -4, -109}}},
        {4, true, 15, {{0, -2, -65}, {3, -2, -68}, {5, -2, -70}, {8, -2, -75}, {10, -2, -80}, {12, -2, -84}, {14, -3, -88}, {15, -3, -90}, {17, -3, -94}, {18, -3, -96}, {19, -3, -98}, {20, -3, -101}, {22, -3, -104}, {23, -3, -106}, {24, -3, -107}}},
        {5, true, 15, {{0, -1, -72}, {3, 0, -74}, {5, 0, -77}, {8, 1, -81}, {10, 1, -87}, {12, 3, -91}, {14, 2, -95}, {15, 2, -97}, {17, 2, -101}, {18, 3, -103}, {19, 3, -106}, {21, 3, -109}, {22, 3, -111}, {24, 3, -112}, {25, 3, -113}}},
        {7, true, 14, {{0, -2, -81}, {3, -3, -83}, {5, -3, -85}, {8, -4, -89}, {10, -4, -94}, {12, -4, -98}, {14, -5, -101}, {15, -6, -103}, {17, -6, -107}, {18, -6, -108}, {20, -7, -111}, {21, -7, -113}, {23, -7, -115}, {25, -7, -116}}},
        {9, true, 13, {{0, -1, -85}, {3, 0, -86}, {5, 0, -87}, {8, 0, -88}, {10, 0, -89}, {12, 2, -91}, {14, 1, -93}, {15, 1, -94}, {17, 1, -95}, {19, 1, -97}, {21, 1, -99}, {22, 2, -99}, {24, 2, -100}}},
        {10, false, 13, {{0, 0, -85}, {3, 0, -85}, {5, 0, -84}, {8, 0, -86}, {10, 1, -88}, {12, 0, -90}, {14, 1, -92}, {16, 1, -94}, {18, 1, -95}, {20, 1, -96}, {21, 1, -97}, {23, 1, -98}, {25, 1, -99}}},
        {12, false, 12, {{0, 1, -82}, {3, 2, -84}, {5, 2, -86}, {8, 3, -89}, {10, 4, -92}, {12, 3, -94}, {15, 5, -97}, {17, 5, -99}, {19, 6, -101}, {21, 6, -103}, {23, 6, -105}, {24, 6, -106}}},
        {13, false, 12, {{0, -1, -80}, {3, -1, -82}, {5, -1, -84}, {8, -1, -85}, {10, -2, -87}, {13, -2, -90}, {15, -2, -92}, {17, -2, -93}, {19, -2, -95}, {21, -2, -96}, {23, -2, -98}, {25, -2, -99}}},
    }};
constexpr Way kUp = {
    {{0, 26}, {0, 38}, {0, 50}, {0, 62}, {0, 74}, {0, 82}, {0, 89}, {0, 96}, {0, 101}},
    {
        {1, false, 15, {{0, -1, 20}, {3, -1, 26}, {5, -2, 31}, {9, -2, 36}, {11, -3, 40}, {13, -3, 45}, {15, -4, 49}, {16, -4, 52}, {18, -4, 56}, {19, -5, 59}, {20, -5, 62}, {21, -5, 64}, {22, -5, 66}, {23, -5, 69}, {24, -5, 71}}},
        {2, true, 15, {{0, -1, 32}, {3, -2, 37}, {5, -2, 42}, {8, -3, 45}, {10, -3, 47}, {12, -3, 49}, {14, -4, 51}, {15, -5, 54}, {17, -5, 55}, {18, -5, 57}, {19, -5, 59}, {20, -5, 60}, {21, -5, 61}, {23, -5, 63}, {24, -5, 65}}},
        {4, false, 15, {{0, 1, 56}, {3, 0, 61}, {5, 0, 66}, {8, 0, 69}, {10, 0, 71}, {12, 0, 73}, {14, -1, 75}, {15, -1, 78}, {17, -1, 79}, {18, -1, 81}, {19, -1, 83}, {20, -1, 84}, {22, -1, 85}, {23, -1, 87}, {24, -1, 89}}},
        {5, true, 15, {{0, -3, 68}, {3, -4, 73}, {5, -4, 78}, {8, -4, 81}, {10, -4, 83}, {12, -4, 85}, {14, -5, 87}, {15, -5, 90}, {17, -5, 91}, {18, -5, 93}, {19, -5, 95}, {21, -5, 96}, {22, -5, 97}, {24, -5, 99}, {25, -5, 101}}},
        {7, false, 14, {{0, -2, 91}, {3, -3, 96}, {5, -3, 101}, {8, -3, 104}, {10, -3, 106}, {12, -3, 108}, {14, -4, 110}, {15, -4, 113}, {17, -4, 114}, {18, -4, 116}, {20, -4, 118}, {21, -4, 119}, {23, -4, 120}, {25, -4, 122}}},
        {9, true, 13, {{0, 1, 103}, {3, 0, 108}, {5, 0, 113}, {8, 0, 116}, {10, 0, 118}, {12, 0, 120}, {14, -1, 122}, {15, -1, 125}, {17, -1, 126}, {19, -1, 128}, {21, -1, 130}, {22, -1, 131}, {24, -1, 132}}},
        {10, false, 13, {{0, -4, 109}, {3, -5, 114}, {5, -5, 119}, {8, -5, 122}, {10, -5, 124}, {12, -5, 126}, {14, -6, 128}, {16, -6, 131}, {18, -6, 132}, {20, -6, 134}, {21, -6, 136}, {23, -6, 137}, {25, -6, 138}}},
        {12, true, 12, {{0, 2, 117}, {3, 1, 122}, {5, 1, 127}, {8, 1, 130}, {10, 1, 132}, {12, 1, 134}, {15, 0, 136}, {17, 0, 139}, {19, 0, 140}, {21, 0, 142}, {23, 0, 144}, {24, 0, 145}}},
        {13, false, 12, {{0, -4, 121}, {3, -5, 126}, {5, -5, 131}, {8, -5, 134}, {10, -5, 136}, {13, -5, 138}, {15, -6, 140}, {17, -6, 143}, {19, -6, 144}, {21, -6, 146}, {23, -6, 148}, {25, -6, 149}}},
    }};
constexpr int kAllSteps = 25;
constexpr int kFlashOverItsPoint = 8;  // Its frames are drawn that much over it.
// Where the GBA's shot starts from the feet, and where the arcade's does, 13 lower, so that its fire runs along the ground.
constexpr int kStartsAhead = 24, kArcadeHeight = 9, kLower = 13;
constexpr int kBehindTheGun = 12;
constexpr int kUpFromStart = 20;  // Where the first cloud of one up is.
constexpr int kPastTheEnd = 12;  // How far past what stopped the shot its clouds go.

struct Cel {
    int left = 0, top = 0, width = 0, height = 0;
    std::vector<std::uint16_t> pixels[2];  // As it is, and mirrored.
};
std::vector<Cel> g_sets[kSetCount];

struct Shot {
    std::uint32_t actor = 0u;  // The game's, while it goes.
    int left = 0;              // Its count at the last step.
    int age = 0, x = 0, y = 0, lower = 0;  // Where it started, in the world.
    int ahead_x = 1, ahead_y = 0;          // The way it goes, Y up.
    int stopped = 0;                       // Not 0: the step it ended on before its time, by something in the way, and
    int reach = 0;                         // how far it had gone.
    int priority = 1;
    bool big = false;
};
constexpr int kMostShots = 8, kMostShown = kMostShots * 10;
std::vector<Shot> g_shots;

struct Shown {
    const Cel* cel;
    int left, top, key, next_x, next_y;  // And how far it goes by the next step.
    bool mirrored;
};
Shown g_built[kMostShown], g_shown[kMostShown];
int g_built_count = 0, g_shown_count = 0;

bool g_on = true, g_loaded = false, g_faded = false;
std::uint16_t g_levels[3][32];
std::uint32_t g_last_step = 0xFFFFFFFFu;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

// What the game draws of it is left out by sprite_art.cpp, so without that feature this one does nothing.
bool works() { return g_on && g_loaded && msa::feature_on("sprite_art"); }

bool of_a_shot(std::uint32_t actor) {
    const std::uint32_t state = msa::read32(actor + kState);
    return (state == kGoes || state == kEnding || state == kEnded || state == kCloud) && msa::read8(msa::read32(actor + kData) + kDataKind + 1u) == 0u;
}

bool art(std::uint32_t actor, bool, msa::Picture*) { return works() && msa::actor_number(actor) >= 0 && of_a_shot(actor); }

// How high a point is over the floor under it, or -1 with none near.
int over_the_floor(int x, int y) {
    for (int down = 0; down <= 40; ++down) {
        if (msa::map_flags_at(x, y - down - 1) != 0u) return down;
    }
    return -1;
}

void start(std::uint32_t actor, int left) {
    if (static_cast<int>(g_shots.size()) >= kMostShots) g_shots.erase(g_shots.begin());
    const std::uint32_t body = msa::read32(actor + kBody), data = msa::read32(actor + kData);
    Shot shot;
    shot.actor = actor;
    shot.left = left;
    shot.x = s16(body + kBodyX);
    shot.y = s16(body + kBodyY);
    const double way = (msa::read16(data + kDataWay) >> 8) * 3.14159265358979 / 128.0;
    shot.ahead_x = static_cast<int>(std::lround(std::cos(way)));
    shot.ahead_y = static_cast<int>(std::lround(std::sin(way)));
    if (shot.ahead_y != 0) shot.ahead_x = 0;
    shot.priority = msa::read8(actor + kPriority) & 3;
    shot.big = msa::read8(data + kDataKind) != 0u && !g_sets[kBigCloud].empty();
    if (shot.ahead_y < 0) {
        // The GBA's starts down behind the gun, 6 to a side of the soldier, and the arcade's under the soldier.
        const std::uint32_t soldier = msa::read32(actor + kParent);
        if ((soldier >> 24) == 2u) {
            const int x = s16(msa::read32(soldier + kBody) + kBodyX);
            if (std::abs(x - shot.x) <= kBehindTheGun) shot.x = x;
        }
    }
    if (shot.ahead_x != 0) {
        // A soldier that ducks fires from lower: no lower than the arcade's is from the ground then.
        const int over = over_the_floor(shot.x, shot.y);
        shot.lower = over < 0 ? kLower : std::clamp(over - kArcadeHeight, 0, kLower);
    }
    g_shots.push_back(shot);
}

// A place of the arcade's, for this shot's start and way: what is ahead goes not past what stopped it. One down is not stopped, as the arcade's goes on
// over the ground.
Place place_of(const Shot& shot, Place at) {
    const int most = shot.reach + kPastTheEnd;
    if (shot.ahead_x == 0) return {at.x, shot.stopped != 0 && shot.ahead_y > 0 ? std::min(at.y, most + kUpFromStart) : at.y};
    int ahead = at.x - kStartsAhead;
    if (shot.stopped != 0) ahead = std::min(ahead, most);
    return {shot.ahead_x * ahead, at.y - kArcadeHeight - shot.lower};
}

void add(const Shot& shot, const std::vector<Cel>& set, int frame, Place now, Place next, bool mirrored, int key) {
    if (g_built_count >= kMostShown || frame >= static_cast<int>(set.size())) return;
    const Cel& cel = set[static_cast<std::size_t>(frame)];
    const Place at = place_of(shot, now), then = place_of(shot, next);
    const int left = mirrored ? -(cel.left + cel.width) : cel.left;
    g_built[g_built_count++] = {&cel, shot.x + at.x - s16(kCameraX) + left, 160 - (shot.y + at.y - s16(kCameraY)) + cel.top, key, then.x - at.x, at.y - then.y, mirrored};
}

// The big one: the same tongue in front, eight clouds that each go through their whole row, a picture a step, and the flash behind them.
void add_big(const Shot& shot, int key) {
    const bool upright = shot.ahead_y != 0, to_the_left = shot.ahead_x < 0;
    const big_flame::Way& way = shot.ahead_y > 0 ? big_flame::kUp : shot.ahead_y < 0 ? big_flame::kDown : big_flame::kAhead;
    for (int number = 0; number < big_flame::kPieces; ++number) {
        const big_flame::Piece& piece = way.pieces[number];
        const int age = shot.age - piece.born;
        if (age < 0 || age >= piece.steps || (shot.stopped != 0 && piece.born >= shot.stopped && shot.ahead_y >= 0)) continue;
        const big_flame::Step& now = piece.at[age];
        const big_flame::Step& next = piece.at[std::min(age + 1, piece.steps - 1)];
        const int set = number == 0 ? (upright ? kTongueUp : kTongue) : (upright ? kBigCloudUp : kBigCloud);
        add(shot, g_sets[set], now.frame, {now.x, now.y}, {next.x, next.y}, piece.mirrored != to_the_left, key);
    }
    if (shot.age < big_flame::kDiscSteps && (shot.stopped == 0 || shot.ahead_y < 0)) {
        const big_flame::Place now = way.disc[shot.age], next = way.disc[std::min(shot.age + 1, big_flame::kDiscSteps - 1)];
        add(shot, g_sets[kBigDisc], shot.age & 1, {now.x, now.y}, {next.x, next.y}, false, key);
    }
}

void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    const std::uint32_t now = msa::read16(kSteps);
    const bool new_step = now != g_last_step;
    if (!works() || (g_last_step != 0xFFFFFFFFu && static_cast<std::int16_t>(static_cast<std::uint16_t>(now - g_last_step)) < 0)) g_shots.clear();
    g_last_step = now;
    if (!works()) return;
    if (new_step) {
        for (Shot& shot : g_shots) {
            ++shot.age;
            if (shot.actor == 0u) continue;
            const std::uint32_t state = msa::read32(shot.actor + kState);
            const int left = s16(msa::read32(shot.actor + kData) + kDataLeft);
            if (state == kGoes && left <= shot.left) {
                shot.left = left;
                const std::uint32_t body = msa::read32(shot.actor + kBody);
                shot.reach = std::max(std::abs(s16(body + kBodyX) - shot.x), std::abs(s16(body + kBodyY) - shot.y));
                continue;
            }
            if (shot.left > 0) shot.stopped = shot.age;
            shot.actor = 0u;
        }
        g_shots.erase(std::remove_if(g_shots.begin(), g_shots.end(), [](const Shot& shot) { return shot.age >= (shot.big ? big_flame::kAllSteps : kAllSteps); }), g_shots.end());
        for (int number = 0; number < msa::actors_made(); ++number) {
            const std::uint32_t actor = msa::actor_at(number);
            if (msa::read32(actor + kState) != kGoes || !of_a_shot(actor) || msa::fat_shot(actor)) continue;
            if (std::any_of(g_shots.begin(), g_shots.end(), [actor](const Shot& shot) { return shot.actor == actor; })) continue;
            start(actor, s16(msa::read32(actor + kData) + kDataLeft));
        }
    }
    for (const Shot& shot : g_shots) {
        const bool upright = shot.ahead_y != 0, to_the_left = shot.ahead_x < 0;
        const int key = shot.priority * 256 + std::min(msa::sprites_in_front(kDepth), 127);
        if (shot.big) {
            add_big(shot, key);
            continue;
        }
        const Way& way = shot.ahead_y > 0 ? kUp : shot.ahead_y < 0 ? kDown : kAhead;
        for (int number = 0; number < kClouds; ++number) {
            const Cloud& cloud = way.clouds[number];
            const bool tongue = number == 0;
            const int age = shot.age - cloud.born;
            const int set = tongue ? (upright ? kTongueUp : kTongue) : (upright ? kCloudUp : kCloudSet);
            // None is born once the shot is over, but for one down.
            if (age < 0 || age >= cloud.steps || (shot.stopped != 0 && cloud.born >= shot.stopped && shot.ahead_y >= 0)) continue;
            const Step& now = cloud.at[age];
            const Step& next = cloud.at[std::min(age + 1, cloud.steps - 1)];
            add(shot, g_sets[set], now.frame, {now.x, now.y}, {next.x, next.y}, cloud.mirrored != to_the_left, key);
        }
        if (shot.age < kFlashSteps && (shot.stopped == 0 || shot.ahead_y < 0)) {
            const Place now = way.flash[shot.age], next = way.flash[std::min(shot.age + 1, kFlashSteps - 1)];
            add(shot, g_sets[kFlash], shot.age & 1, {now.x, now.y - kFlashOverItsPoint}, {next.x, next.y - kFlashOverItsPoint}, false, key);
        }
    }
}

void buffer_to_oam(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(g_built, g_built + g_built_count, g_shown);
    g_shown_count = g_built_count;
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index >= g_shown_count) return g_next_painter ? g_next_painter(index - g_shown_count, y, span) : 0;
    const Shown& shown = g_shown[index];
    int dx = 0, dy = 0;
    msa::between_shift(&dx, &dy);
    const std::int64_t part = msa::between_part();
    dx += static_cast<int>(shown.next_x * part / 65536);
    dy += static_cast<int>(shown.next_y * part / 65536);
    const int line = y - shown.top - dy;
    if (line < 0 || line >= shown.cel->height) return 1;
    span->pixels = shown.cel->pixels[shown.mirrored ? 1 : 0].data() + static_cast<std::size_t>(line) * shown.cel->width;
    span->x = shown.left + dx;
    span->width = shown.cel->width;
    span->key = shown.key;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

void level_loads(std::uint32_t) {
    g_shots.clear();
    g_built_count = g_shown_count = 0;
}

// "MSFS", then for each set 8 bytes of name, u32 cels, and each cel's s16 left and top, u16 width and height, and its pixels. From tools/sprite_art.py.
bool load() {
    std::ifstream file(msa::next_to_exe("flame_shot.bin"), std::ios::binary);
    char magic[4] = {};
    if (!file.read(magic, 4) || std::memcmp(magic, "MSFS", 4) != 0) return false;
    for (int i = 0; i < kSetCount; ++i) {
        char name[9] = {};
        std::uint32_t count = 0u;
        file.read(name, 8);
        file.read(reinterpret_cast<char*>(&count), 4);
        if (!file || std::string(name) != kSetNames[i] || count > 64u) return false;
        g_sets[i].resize(count);
        for (Cel& cel : g_sets[i]) {
            std::int16_t place[2] = {};
            std::uint16_t size[2] = {};
            file.read(reinterpret_cast<char*>(place), sizeof(place));
            file.read(reinterpret_cast<char*>(size), sizeof(size));
            cel.left = place[0], cel.top = place[1], cel.width = size[0], cel.height = size[1];
            cel.pixels[0].resize(static_cast<std::size_t>(cel.width) * cel.height);
            file.read(reinterpret_cast<char*>(cel.pixels[0].data()), static_cast<std::streamsize>(cel.pixels[0].size() * 2u));
            cel.pixels[1] = cel.pixels[0];
            for (int row = 0; row < cel.height; ++row) {
                const auto from = cel.pixels[1].begin() + static_cast<std::ptrdiff_t>(row) * cel.width;
                std::reverse(from, from + cel.width);
            }
        }
    }
    return static_cast<bool>(file);
}

void changed(bool on) { g_on = on; }

void install() {
    g_loaded = load();
    if (!g_loaded) {
        std::fprintf(stderr, "[msa] flame_shot: no flame_shot.bin, left off\n");
        return;
    }
    msa::actor_art(art);
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    msa::before(kSendPalettes, palettes_sent);
    msa::before(kLevelLoads, level_loads);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

MSA_LIVE_FEATURE(flame_shot, "flame_shot", nullptr, install, nullptr, changed);
