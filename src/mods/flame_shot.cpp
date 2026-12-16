// The flame shot drawn as the arcade's, feature flame_shot. See CLAUDE.md, "The flame shot as the arcade's".
//
// The GBA keeps the arcade's shot, one that goes ahead and nine clouds that it leaves behind, born on the same steps, but draws them otherwise: the
// tongue that comes out of the gun is its last cloud and not its first, seven of them are its normal explosion in blocks, some only start to show
// when they are about over, and each lasts nearly twice as long. Here the game's actors go on as they are, with their hits, and nothing they draw shows.
// In its place go the arcade's nine clouds, whose frames are those of the ROM, each at the place it has in the player's video of Metal Slug X
// (2026-12-16), where this gives all of the fire's pixels, from the point the shot starts at.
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
constexpr std::uint32_t kState = 8u, kPriority = 0x2Fu, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kData = 0xCCu;
// The shot going ahead, its end, and a cloud. Its data has the way it goes in the high byte of its first half, 0 right, 0x40 up, the steps it has left
// at +4, and two bytes at +0xE that are not 0 for another kind of shot, larger or slower, which is left as the game has it.
constexpr std::uint32_t kGoes = 0x0801B14Du, kEnding = 0x0801B285u, kEnded = 0x0801B2C1u, kCloud = 0x0801B545u, kDataWay = 0u, kDataLeft = 4u, kDataKind = 0xEu;
constexpr int kDepth = 0xE000;

enum Set { kFlash, kTongue, kCloudSet, kTongueUp, kCloudUp, kSetCount };
constexpr const char* kSetNames[kSetCount] = {"flash", "tongue", "cloud", "tongueup", "cloudup"};
constexpr int kMostFrames = 15;

// The arcade's clouds: the step of the shot each is born on, if it is mirrored, and where it is on each of its steps, from the soldier's feet, with Y
// up. The first is the tongue, 14 steps long; the rest 15. The earlier ones go in front. The last steps of the last four are past the video's end, or
// under others, and go on as they were going.
struct Place {
    int x, y;
};
struct Cloud {
    int born;
    bool mirrored;
    Place at[kMostFrames];
};
constexpr Cloud kClouds[] = {
    {1, false, {{32, 9}, {37, 10}, {41, 11}, {46, 11}, {50, 12}, {53, 13}, {57, 13}, {60, 14}, {63, 14}, {66, 14}, {68, 14}, {71, 15}, {73, 15}, {75, 15}, {77, 15}}},
    {2, false, {{50, 7}, {54, 7}, {58, 6}, {61, 6}, {65, 7}, {68, 7}, {71, 8}, {74, 8}, {76, 9}, {79, 8}, {81, 9}, {83, 9}, {85, 10}, {87, 10}, {88, 10}}},
    {4, false, {{66, 9}, {70, 9}, {73, 9}, {76, 10}, {79, 11}, {81, 12}, {84, 13}, {86, 14}, {88, 15}, {90, 15}, {91, 16}, {93, 16}, {94, 17}, {95, 18}, {96, 18}}},
    {5, true, {{72, 10}, {74, 10}, {77, 11}, {79, 12}, {82, 13}, {84, 14}, {86, 16}, {87, 17}, {89, 18}, {90, 18}, {92, 19}, {93, 20}, {94, 21}, {95, 22}, {95, 23}}},
    {7, true, {{81, 12}, {83, 12}, {84, 12}, {86, 13}, {87, 14}, {88, 15}, {89, 16}, {90, 17}, {91, 18}, {91, 18}, {92, 19}, {92, 20}, {93, 20}, {93, 21}, {93, 21}}},
    {9, true, {{90, 18}, {91, 19}, {92, 20}, {93, 22}, {93, 24}, {94, 26}, {95, 28}, {95, 29}, {96, 31}, {96, 32}, {97, 33}, {97, 34}, {97, 35}, {97, 36}, {97, 37}}},
    {10, false, {{95, 19}, {97, 20}, {99, 20}, {101, 22}, {103, 23}, {104, 25}, {105, 26}, {106, 27}, {107, 29}, {108, 29}, {108, 30}, {109, 31}, {109, 32}, {110, 33}, {110, 34}}},
    {12, true, {{98, 29}, {99, 31}, {100, 33}, {100, 35}, {100, 37}, {100, 40}, {101, 43}, {101, 45}, {101, 46}, {101, 48}, {102, 49}, {102, 50}, {102, 52}, {102, 53}, {102, 54}}},
    {13, false, {{103, 31}, {105, 34}, {107, 36}, {108, 39}, {110, 41}, {111, 45}, {112, 47}, {112, 48}, {113, 50}, {113, 52}, {114, 53}, {114, 55}, {114, 56}, {115, 57}, {115, 58}}},
};
constexpr int kTongueSteps = 14, kCloudSteps = 15, kAllSteps = 28;
// The round flash behind all, for two steps.
constexpr Place kFlashAt[] = {{34, 12}, {45, 12}};
// Where the GBA's shot starts from the feet, and where the arcade's does, 13 lower, so that its fire runs along the ground.
constexpr int kStartsAhead = 24, kArcadeHeight = 9, kLower = 13;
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
    return (state == kGoes || state == kEnding || state == kEnded || state == kCloud) && msa::read16(msa::read32(actor + kData) + kDataKind) == 0u;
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
    if (shot.ahead_x != 0) {
        // A soldier that ducks fires from lower: no lower than the arcade's is from the ground then.
        const int over = over_the_floor(shot.x, shot.y);
        shot.lower = over < 0 ? kLower : std::clamp(over - kArcadeHeight, 0, kLower);
    }
    g_shots.push_back(shot);
}

// A place of the arcade's, for this shot's start and way: what is ahead, not past what stopped it, and the fire's rise, always up.
Place place_of(const Shot& shot, Place at) {
    int ahead = at.x - kStartsAhead;
    if (shot.stopped != 0) ahead = std::min(ahead, shot.reach + kPastTheEnd);
    const int rise = at.y - kArcadeHeight - shot.lower;
    return {shot.ahead_x * ahead, shot.ahead_y * ahead + rise};
}

void add(const Shot& shot, const std::vector<Cel>& set, int frame, Place now, Place next, bool mirrored, int key) {
    if (g_built_count >= kMostShown || frame >= static_cast<int>(set.size())) return;
    const Cel& cel = set[static_cast<std::size_t>(frame)];
    const Place at = place_of(shot, now), then = place_of(shot, next);
    const int left = mirrored ? -(cel.left + cel.width) : cel.left;
    g_built[g_built_count++] = {&cel, shot.x + at.x - s16(kCameraX) + left, 160 - (shot.y + at.y - s16(kCameraY)) + cel.top, key, then.x - at.x, at.y - then.y, mirrored};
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
        g_shots.erase(std::remove_if(g_shots.begin(), g_shots.end(), [](const Shot& shot) { return shot.age >= kAllSteps; }), g_shots.end());
        for (int number = 0; number < msa::actors_made(); ++number) {
            const std::uint32_t actor = msa::actor_at(number);
            if (msa::read32(actor + kState) != kGoes || !of_a_shot(actor)) continue;
            if (std::any_of(g_shots.begin(), g_shots.end(), [actor](const Shot& shot) { return shot.actor == actor; })) continue;
            start(actor, s16(msa::read32(actor + kData) + kDataLeft));
        }
    }
    for (const Shot& shot : g_shots) {
        const bool upright = shot.ahead_y != 0, to_the_left = shot.ahead_x < 0;
        const int key = shot.priority * 256 + std::min(msa::sprites_in_front(kDepth), 127);
        bool tongue = true;
        for (const Cloud& cloud : kClouds) {
            const int age = shot.age - cloud.born, steps = tongue ? kTongueSteps : kCloudSteps;
            const int set = tongue ? (upright ? kTongueUp : kTongue) : (upright ? kCloudUp : kCloudSet);
            tongue = false;
            // None is born once the shot is over.
            if (age < 0 || age >= steps || (shot.stopped != 0 && cloud.born >= shot.stopped)) continue;
            add(shot, g_sets[set], age, cloud.at[age], cloud.at[std::min(age + 1, kMostFrames - 1)], cloud.mirrored != to_the_left, key);
        }
        if (shot.age < 2) {
            // Its frames are drawn 8 over their point, which to a side is its height and up or down is how far it goes.
            Place at = kFlashAt[shot.age];
            if (upright) at.y = kArcadeHeight - 8;
            add(shot, g_sets[kFlash], shot.age, at, at, false, key);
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
