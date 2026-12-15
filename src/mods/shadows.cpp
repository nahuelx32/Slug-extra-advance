// Shadows on the ground under the sprites, as at noon, the player's wish of 2026-12-10. Each actor that can be hit (it has a box at +0xAC), the
// soldiers, and what a vehicle carries gives the frames it drew in the step, squashed to a quarter of their height and upside down, so that the
// feet touch the ground and the head is furthest, laid on the floor under it, column by column: a jump, or a helicopter high up, leaves its shadow on
// the floor. Frames scaled or turned are effects, and the HUD's have priority 0: none of those. The soldiers' deaths of soldier_deaths.cpp give
// their own pictures. Darkened, not drawn: the renderer's shade (patches/0022-shade-row.patch) makes what is seen there darker if it is behind
// what casts it, by the keys the renderer sorts by: layers, and sprites such as the final battle's platforms, which are not layers. What casts it
// and all in front of it, as the HUD, stay as they are. Only a picture: nothing feeds the game. MSA_SHADOW_LOG=1 lists each step's shadows.
#include "mods.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "gba_ppu.h"

namespace {

constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kSteps = 0x03002B00u;
constexpr std::uint32_t kPlayer = 0x020048A0u, kLevelManager = 0x02000100u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kActorState = 8u, kActorParent = 0x14u, kActorBox = 0xACu;
constexpr std::uint32_t kVehicleCode = 0x0801BC00u, kVehicleCodeEnd = 0x08024000u;  // A vehicle's own, its gun's and its rider's picture's.
constexpr std::uint32_t kPartTiles = 0x083CCFB8u, kPartWidths = 0x083CD000u, kPartHeights = 0x083CD018u;

constexpr int kSquash = 4;                 // A quarter of the height.
constexpr int kMostDrop = 320;             // How far under its lowest pixel a floor is looked for.
constexpr int kDarkness = 120;             // Out of 256: what is under a shadow keeps a little over half its light.
constexpr std::uint32_t kSpriteList = 0x03000D90u, kSpriteListSize = 12u, kSpriteListDepth = 8u, kSpriteCount = 0x03000C80u;
constexpr int kMostFrames = 512, kMostShadows = 128, kMostSide = 256, kMostRows = 64;
constexpr int kMovingGroundRows = 8;       // How deep a shadow goes into a ground that moves, which has no map of its depth.
// A shadow starts at the feet's lowest row, the floor's top + 1, which the sprite covers, so that it touches them: measured in the test room, a
// soldier's feet at the floor's top + 1, and starting at the first solid row it showed a row of nothing between them. Its first rows are over the
// floor; the rest only goes where the floor is solid, so that it does not hang under a thin one.
constexpr int kOverTheFloor = 2;
// Only what the view shows, at least in part, casts one: a prisoner hanging 183 rows over the view in Mission 2 laid a shadow with nothing over it.
constexpr int kCanvasWidth = 320, kCanvasHeight = 224;
constexpr int kFirstSlope = 0xDC;          // Shapes of the map's tiles whose ground goes up or down inside them, 0xDC to 0xFF (counted in all the levels).
constexpr int kRunReach = 16, kMostTiles = 80;  // Tiles looked at past a silhouette's sides for a slope's ends, and in all.
constexpr int kLookFromOver = 8;           // Over the lowest pixel, where the floor is looked for from.
constexpr int kStepAllowed = 4;            // Rows the ground may go up or down from a column to the next: more is a step, an edge or a wall.
constexpr std::uint32_t kLayers = 0x03002BB0u, kLayerId = 0x0Cu, kBgControl = 0x08u;  // BG0CNT, in the IO page the frame gives (msa::read16 has no IO).

struct Captured {
    std::uint32_t actor, frame;
    int x, y;  // Where the frame's origin is in the GBA's picture, flips' offsets in.
    bool flip_x, flip_y;
    int priority;
    std::uint32_t depth;
};
Captured g_captured[kMostFrames];
int g_captured_count = 0;

struct Shadow {
    int left = 0, width = 0;          // Its first column, in the GBA's picture.
    int first[kMostSide];             // For each column, the picture's row of the shadow's first row, or a huge number for none.
    std::uint64_t rows[kMostSide];    // Which of its rows are dark, from the first.
    int top = 0, bottom = 0;          // The rows it covers, for a quick test.
    int key = 0;                      // What it darkens: what is seen with a key of at least this, all behind what casts it.
};
std::vector<Shadow> g_built, g_shown;
int g_built_count = 0, g_shown_count = 0;
int g_built_last = 0, g_shown_last = 0;  // The level layer's key, the last that a shadow darkens.

bool g_on = true, g_log = false;
const std::uint8_t* g_io = nullptr;
unsigned g_frame = 0u;

int s16(std::uint32_t address) {
    return static_cast<std::int16_t>(msa::read16(address));
}

bool in_a_level() {
    return msa::read32(kLevelManager + kActorState) != kFreeActor;
}

bool an_actor(std::uint32_t actor) {
    return actor == kPlayer || msa::actor_number(actor) >= 0;
}

// Whether an actor's frames cast a shadow: what can be hit, the soldiers, and the pieces a vehicle that can be hit has on it.
bool casts(std::uint32_t actor) {
    if (actor == kPlayer || (actor != 0u && actor == msa::second_soldier())) return true;
    if (msa::actor_number(actor) < 0 || msa::death_drawn_by_sheet(actor)) return false;
    if (msa::read32(actor + kActorBox) != 0u) return true;
    const std::uint32_t state = msa::read32(actor + kActorState), parent = msa::read32(actor + kActorParent);
    return state >= kVehicleCode && state < kVehicleCodeEnd && an_actor(parent) && msa::read32(parent + kActorBox) != 0u;
}

// Each frame on its way to the screen from an actor's animation, at 0x080026DC(frame, x, y, dx, ...), with dy, the palette's slot, the tile, the flips,
// the scale, the turn and the priority on the stack. It always declines: the game and the other features go on as they were.
bool frame_drawn(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || g_captured_count == kMostFrames || (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet)) return false;
    const std::uint32_t actor = cpu->R[8];
    if (!casts(actor)) return false;
    const std::uint32_t stack = cpu->R[13];
    if ((msa::read32(stack + 0x14u) & 0xFFFFu) != 0x100u || (msa::read32(stack + 0x18u) & 0xFFFFu) != 0x100u) return false;
    if ((msa::read32(stack + 0x1Cu) & 0xFFFFu) != 0u || (msa::read32(stack + 0x20u) & 3u) == 0u) return false;
    const bool flip_x = (msa::read32(stack + 0xCu) & 0xFFu) != 0u, flip_y = (msa::read32(stack + 0x10u) & 0xFFu) != 0u;
    const int dx = static_cast<std::int16_t>(cpu->R[3]), dy = static_cast<std::int16_t>(msa::read32(stack));
    const int x = static_cast<std::int16_t>(cpu->R[1]), y = static_cast<std::int16_t>(cpu->R[2]);
    g_captured[g_captured_count++] = {actor, cpu->R[0], x + (flip_x ? -dx : dx), y + (flip_y ? -dy : dy), flip_x, flip_y,
                                      static_cast<int>(msa::read32(stack + 0x20u) & 3u), msa::read32(stack + 0x28u) & 0xFFFFu};
    return false;
}

// What a frame covers, as the drawer at 0x08001DD0 places its parts: each opaque pixel, in the GBA's picture.
template <typename Fn>
void each_pixel(const Captured& drawn, Fn&& fn) {
    const std::uint32_t count = msa::read8(drawn.frame);
    if (drawn.frame < 0x08000000u || drawn.frame >= 0x0A000000u || count == 0u || count > 0x1Fu) return;
    const std::uint32_t tiles = drawn.frame + 2u + count * 6u;
    std::uint32_t next_tile = 0u;
    for (std::uint32_t part = 0u; part < count; ++part) {
        const std::uint32_t at = drawn.frame + 2u + part * 6u;
        const std::uint32_t shape = msa::read8(at);
        if (shape >= 12u) return;
        const std::uint32_t flip = msa::read8(at + 1u) ^ (drawn.flip_x ? 1u : 0u) ^ (drawn.flip_y ? 2u : 0u);
        const int part_x = static_cast<std::int16_t>(msa::read8(at + 2u) << 8 | msa::read8(at + 3u));
        const int part_y = static_cast<std::int16_t>(msa::read8(at + 4u) << 8 | msa::read8(at + 5u));
        const int width = msa::read16(kPartWidths + shape * 2u), height = msa::read16(kPartHeights + shape * 2u);
        const int left = drawn.x + (drawn.flip_x ? -part_x - width : part_x);
        const int top = drawn.y + (drawn.flip_y ? -part_y - height : part_y);
        for (int py = 0; py < height; ++py) {
            const int row = top + ((flip & 2u) != 0u ? height - 1 - py : py);
            for (int px = 0; px < width; px += 2) {
                const std::uint32_t tile = next_tile + static_cast<std::uint32_t>(py / 8 * (width / 8) + px / 8);
                const std::uint32_t byte = msa::read8(tiles + tile * 32u + static_cast<std::uint32_t>(py % 8) * 4u + static_cast<std::uint32_t>(px % 8) / 2u);
                if ((byte & 15u) != 0u) fn(left + ((flip & 1u) != 0u ? width - 1 - px : px), row);
                if ((byte >> 4) != 0u) fn(left + ((flip & 1u) != 0u ? width - 2 - px : px + 1), row);
            }
        }
        next_tile += msa::read16(kPartTiles + shape * 2u);
    }
}

// A silhouette in the GBA's picture, laid on the floor under it.
struct Silhouette {
    int left = 0, top = 0, width = 0, height = 0;
    std::vector<std::uint8_t> mask;
    void set(int x, int y) {
        const int column = x - left, row = y - top;
        if (column >= 0 && column < width && row >= 0 && row < height) mask[static_cast<std::size_t>(row * width + column)] = 1u;
    }
    void size(int x0, int y0, int x1, int y1) {
        left = x0, top = y0, width = std::min(x1 - x0, kMostSide), height = std::min(y1 - y0, kMostRows * kSquash);
        mask.assign(static_cast<std::size_t>(std::max(0, width) * std::max(0, height)), 0u);
    }
};

// A tile that something can lie on. The shape 0x02 is a ceiling, solid only for what goes up or to the right (0x0800A750, the only shape with it):
// the sky of Mission 5's air battle has nothing else, a row of them over the whole level that keeps the plane from going higher, and the planes
// above it laid their shadows on the air (the player's bug mark of 2026-12-15). In other levels a row of them lies right over a floor.
constexpr std::uint32_t kCeiling = 0x02u;
constexpr int kMostInAFloor = 16;

bool holds(int x, int y) {
    const std::uint32_t flags = msa::map_flags_at(x, y);
    return flags != 0u && (flags & 0xFFu) != kCeiling;
}

// From a place in a floor up to its top, or false for a wall, which goes on up.
bool top_of_floor(int x, int y, int* top) {
    for (int rise = 0; rise <= kMostInAFloor; ++rise) {
        if (holds(x, y + rise)) continue;
        *top = y + rise;
        return true;
    }
    return false;
}

// The floor of a column of tiles, as the game's map has it, looking down from a place: the top of its first solid tile, how many rows down from
// there it stays solid (at most kMostRows), and whether that tile is a slope, whose ground goes up or down inside it. False if it has none, or if
// what it finds is a wall that goes on up. A ground that moves, higher than that, wins.
struct TileFloor {
    bool known = false, found = false, slope = false;
    int top = 0, depth = 0;
};

TileFloor tile_floor(int tile, int from) {
    TileFloor floor;
    floor.known = true;
    const int x = tile * 8 + 4;
    for (int y = from; y > from - kMostDrop; y -= 8) {
        if (!holds(x, y)) continue;
        if (top_of_floor(x, y, &floor.top)) {
            floor.found = true;
            floor.slope = (msa::map_flags_at(x, floor.top - 1) & 0xFFu) >= kFirstSlope;
        }
        break;
    }
    int moving = 0;
    if (msa::moving_floor_under(x, from, &moving) && (!floor.found || moving > floor.top)) {
        floor.found = true;
        floor.slope = false;
        floor.top = moving;
        floor.depth = kMovingGroundRows;
        return floor;
    }
    if (!floor.found) return floor;
    while (floor.depth < kMostRows && msa::map_flags_at(x, floor.top - 1 - floor.depth) != 0u) floor.depth += 8;
    return floor;
}

// The tiles around a silhouette, looked at as needed.
struct Tiles {
    int first = 0, from = 0;
    TileFloor floors[kMostTiles];
    const TileFloor& at(int tile) {
        static const TileFloor none{true};
        const int index = tile - first;
        if (index < 0 || index >= kMostTiles) return none;
        if (!floors[index].known) floors[index] = tile_floor(tile, from);
        return floors[index];
    }
};

// Where the ground is in a column, the world's row the feet stand on. The map only says where a slope is, by tiles of 8 rows: the ground goes
// in a straight line over a run of them, from the flat floor before it to the one after it (exact for Mission 1's first slope, 0xE8 and 0xEC by
// twos, 8 rows in 16 columns), or through the middles of its tiles, 4 rows under their tops, where one of those is missing.
bool ground_at(Tiles& tiles, int x, int* ground, TileFloor* floor) {
    const int tile = x >> 3;
    *floor = tiles.at(tile);
    if (!floor->found) return false;
    if (!floor->slope) {
        *ground = floor->top;
        return true;
    }
    const auto in_run = [&tiles](int from_tile, int to_tile) {
        const TileFloor& to = tiles.at(to_tile);
        return to.found && to.slope && std::abs(to.top - tiles.at(from_tile).top) <= 8;
    };
    int a = tile, b = tile;
    while (b - a < kMostTiles && in_run(a, a - 1)) --a;
    while (b - a < kMostTiles && in_run(b, b + 1)) ++b;
    const TileFloor& before = tiles.at(a - 1);
    const TileFloor& after = tiles.at(b + 1);
    const bool from_before = before.found && !before.slope && std::abs(before.top - tiles.at(a).top) <= 8;
    const bool to_after = after.found && !after.slope && std::abs(after.top - tiles.at(b).top) <= 8;
    if (from_before && to_after) {
        *ground = before.top + (after.top - before.top) * (x - a * 8) / ((b + 1 - a) * 8);
        return true;
    }
    // Least squares through the middles, with the flat floor at the run's end that there is.
    double n = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
    const auto add = [&](double px, double py) { n += 1.0, sx += px, sy += py, sxx += px * px, sxy += px * py; };
    for (int i = a; i <= b; ++i) add(i * 8 + 4.0, tiles.at(i).top - 4.0);
    if (from_before) add(a * 8.0, before.top);
    if (to_after) add((b + 1) * 8.0, after.top);
    const double spread = n * sxx - sx * sx;
    const double slope = spread > 0.0 ? (n * sxy - sx * sy) / spread : 0.0;
    *ground = static_cast<int>(std::lround(sy / n + slope * (x - sx / n)));
    return true;
}

// The renderer's key of what is behind a caster: its priority and its place among the step's sprites, front first, past all of those of its
// depth or greater, its own parts and those of the same depth among them, and one more: a picture painted in place of the game's frames, as a
// soldier's death or the player's fall, is not in the list, and has the key of the first one behind it. The game's list has them (0x03000D90,
// by 0x08002A80), which view.cpp sorts as the game does.
int key_behind(int priority, std::uint32_t depth) {
    const int count = msa::read8(kSpriteCount);
    int ahead = 0;
    for (int entry = 0; entry < count; ++entry) {
        if (msa::read16(kSpriteList + static_cast<std::uint32_t>(entry) * kSpriteListSize + kSpriteListDepth) >= depth) ++ahead;
    }
    return priority * 256 + std::min(ahead + 1, 127);
}

void lay(const Silhouette& silhouette, int camera_x, int camera_y, int key) {
    if (silhouette.width <= 0 || silhouette.height <= 0 || g_built_count == kMostShadows) return;
    Shadow& shadow = g_built[static_cast<std::size_t>(g_built_count)];
    shadow.key = key;
    const int rows = (silhouette.height + kSquash - 1) / kSquash;
    // A tile over its lowest pixel: feet on the floor find that floor and not the one under it, and a slope going up beside them is found too.
    const int lowest = camera_y + 160 - (silhouette.top + silhouette.height - 1);
    const int left = silhouette.left + camera_x, middle = left + silhouette.width / 2;
    static Tiles tiles;
    tiles.first = (left >> 3) - kRunReach;
    tiles.from = lowest + kLookFromOver;
    for (TileFloor& floor : tiles.floors) floor.known = false;
    // The ground of each column, from the one under its middle, or the nearest to it that has one, out to each side for as long as it goes on with no
    // step: past an edge, a step, a wall or a pit the shadow ends, as on the GBA's picture those are where the ground is no longer the same.
    // A step of 8 rows up beside Mission 1's first slope left a piece of shadow on top of a wall (the player's bug mark of 2026-12-10).
    int grounds[kMostSide], depths[kMostSide];
    bool has[kMostSide];
    TileFloor floor;
    int start = -1;
    for (int reach = 0; reach <= silhouette.width / 2 && start < 0; ++reach) {
        for (const int column : {silhouette.width / 2 - reach, silhouette.width / 2 + reach}) {
            if (start >= 0 || column < 0 || column >= silhouette.width) continue;
            if (ground_at(tiles, left + column, &grounds[column], &floor)) start = column, depths[column] = std::max(0, floor.depth - (floor.top - grounds[column]));
        }
    }
    if (start < 0) return;
    std::fill(has, has + silhouette.width, false);
    has[start] = true;
    for (const int way : {-1, 1}) {
        for (int column = start + way; column >= 0 && column < silhouette.width; column += way) {
            const int previous = grounds[column - way];
            if (!ground_at(tiles, left + column, &grounds[column], &floor) || std::abs(grounds[column] - previous) > kStepAllowed) break;
            depths[column] = std::max(0, floor.depth - (floor.top - grounds[column]));
            has[column] = true;
        }
    }
    shadow.left = silhouette.left;
    shadow.width = silhouette.width;
    shadow.top = 1 << 20;
    shadow.bottom = -(1 << 20);
    bool any = false;
    for (int column = 0; column < silhouette.width; ++column) {
        shadow.first[column] = 1 << 20;
        shadow.rows[column] = 0u;
        if (!has[column]) continue;
        std::uint64_t dark = 0u;
        for (int row = 0; row < silhouette.height; ++row) {
            if (silhouette.mask[static_cast<std::size_t>(row * silhouette.width + column)] != 0u)
                dark |= std::uint64_t{1} << ((silhouette.height - 1 - row) / kSquash);
        }
        // Its first rows are over the ground, the rest only where the map is solid under it.
        if (kOverTheFloor + depths[column] < rows) dark &= (std::uint64_t{1} << (kOverTheFloor + depths[column])) - 1u;
        if (dark == 0u) continue;
        shadow.first[column] = 160 + camera_y - (grounds[column] + kOverTheFloor - 1);
        shadow.rows[column] = dark;
        shadow.top = std::min(shadow.top, shadow.first[column]);
        shadow.bottom = std::max(shadow.bottom, shadow.first[column] + rows);
        any = true;
    }
    if (any) ++g_built_count;
}

// The renderer's key of the level's layer, the first of the game's (the one its map is for): a shadow darkens nothing behind it, as the far layers
// and the backdrop, which showed through where the map is solid and the level's picture is not, as the sky beside the rocks of Mission 4 part 0.
int level_layer_key() {
    const int id = static_cast<std::int16_t>(msa::read16(kLayers + kLayerId));
    if (id < 0 || id > 2) return 0;
    const int bg = id + 1;
    if (g_io == nullptr) return 0;
    return (g_io[kBgControl + static_cast<std::uint32_t>(bg) * 2u] & 3) * 256 + 128 + bg;
}

void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    const int captured = g_captured_count;
    g_captured_count = 0;
    if (!g_on || !in_a_level()) return;
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    g_built_last = level_layer_key();
    // Each actor's frames together: a soldier draws its legs and its upper half apart.
    std::sort(g_captured, g_captured + captured, [](const Captured& a, const Captured& b) { return a.actor < b.actor; });
    Silhouette silhouette;
    for (int first = 0; first < captured;) {
        int last = first;
        while (last < captured && g_captured[last].actor == g_captured[first].actor) ++last;
        int x0 = 1 << 20, y0 = 1 << 20, x1 = -(1 << 20), y1 = -(1 << 20);
        // A soldier's upper half has a depth one more than its legs: the backmost of its frames says what is behind it.
        int priority = 3;
        std::uint32_t depth = 0xFFFFu;
        for (int i = first; i < last; ++i) {
            priority = std::min(priority, g_captured[i].priority);
            depth = std::min(depth, g_captured[i].depth);
        }
        for (int i = first; i < last; ++i) {
            each_pixel(g_captured[i], [&](int x, int y) {
                x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x + 1), y1 = std::max(y1, y + 1);
            });
        }
        const int view_left = -gba::g_ws_native_view_left, view_top = -gba::g_ws_native_view_top;
        const bool seen = x1 > view_left && x0 < view_left + kCanvasWidth && y1 > view_top && y0 < view_top + kCanvasHeight;
        if (x1 > x0 && y1 > y0 && seen) {
            silhouette.size(x0, y1 - std::min(y1 - y0, kMostRows * kSquash), x1, y1);
            for (int i = first; i < last; ++i) each_pixel(g_captured[i], [&](int x, int y) { silhouette.set(x, y); });
            const int laid = g_built_count;
            lay(silhouette, camera_x, camera_y, key_behind(priority, depth));
            if (g_log && g_built_count != laid) {
                const std::uint32_t actor = g_captured[first].actor;
                const Shadow& laid_shadow = g_built[static_cast<std::size_t>(laid)];
                std::fprintf(stderr, "[shadow]   actor %08X type %02X state %08X box %08X frames %d at %d,%d %dx%d, rows %d to %d, key %d\n", actor,
                             msa::read16(actor + 4u), msa::read32(actor + kActorState), msa::read32(actor + kActorBox), last - first, silhouette.left,
                             silhouette.top, silhouette.width, silhouette.height, laid_shadow.top, laid_shadow.bottom, laid_shadow.key);
            }
        }
        first = last;
    }
    msa::DeathPicture pictures[48];
    const int deaths = msa::death_pictures(pictures, 48);
    for (int i = 0; i < deaths; ++i) {
        const msa::DeathPicture& picture = pictures[i];
        const int view_left = -gba::g_ws_native_view_left, view_top = -gba::g_ws_native_view_top;
        if (picture.left + picture.width <= view_left || picture.left >= view_left + kCanvasWidth || picture.top + picture.height <= view_top ||
            picture.top >= view_top + kCanvasHeight)
            continue;
        silhouette.size(picture.left, picture.top + picture.height - std::min(picture.height, kMostRows * kSquash), picture.left + picture.width,
                        picture.top + picture.height);
        for (int y = 0; y < picture.height; ++y) {
            for (int x = 0; x < picture.width; ++x) {
                const int at = picture.mirrored ? picture.width - 1 - x : x;
                if (picture.pixels[y * picture.width + at] != 0u) silhouette.set(picture.left + x, picture.top + y);
            }
        }
        lay(silhouette, camera_x, camera_y, key_behind(picture.priority, picture.depth));
    }
    if (g_log) {
        std::fprintf(stderr, "[shadow] %u step %u: %d frames, %d deaths, %d shadows, level layer %d, key %d\n", g_frame, msa::read16(kSteps), captured,
                     deaths, g_built_count, static_cast<std::int16_t>(msa::read16(kLayers + kLayerId)), g_built_last);
    }
}

void buffer_to_oam(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    for (int i = 0; i < g_built_count; ++i) g_shown[static_cast<std::size_t>(i)] = g_built[static_cast<std::size_t>(i)];
    g_shown_count = g_built_count;
    g_shown_last = g_built_last;
}

// A row of the shade, in a buffer of its own for this thread: the renderer uses it before asking for the next.
int shade_row(int y, gba::WsShadeRow* row) {
    if (!g_on || g_shown_count == 0) return 0;
    constexpr int kFrom = -160, kColumns = 560;
    thread_local std::uint8_t amounts[kColumns];
    thread_local int keys[kColumns];
    int dx = 0, dy = 0;
    msa::between_shift(&dx, &dy);
    const int line = y - dy;
    bool any = false;
    for (int i = 0; i < g_shown_count; ++i) {
        const Shadow& shadow = g_shown[static_cast<std::size_t>(i)];
        if (line < shadow.top || line >= shadow.bottom) continue;
        if (!any) std::fill(amounts, amounts + kColumns, std::uint8_t{0}), std::fill(keys, keys + kColumns, 1 << 20);
        any = true;
        for (int column = 0; column < shadow.width; ++column) {
            const int at = line - shadow.first[column];
            if (at < 0 || at >= kMostRows || (shadow.rows[column] >> at & 1u) == 0u) continue;
            const int x = shadow.left + column + dx - kFrom;
            if (x < 0 || x >= kColumns) continue;
            amounts[x] = static_cast<std::uint8_t>(kDarkness);
            keys[x] = std::min(keys[x], shadow.key);
        }
    }
    if (!any) return 0;
    row->amounts = amounts;
    row->keys = keys;
    row->x0 = kFrom;
    row->width = kColumns;
    row->key = 0;
    row->key_last = g_shown_last;
    return 1;
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    g_frame = static_cast<std::uint32_t>(info.frame_count);
    g_io = info.io;
    if (!in_a_level()) g_shown_count = 0;
}

void changed(bool on) {
    g_on = on;
    if (!on) g_shown_count = g_built_count = g_captured_count = 0;
}

void install() {
    g_log = std::getenv("MSA_SHADOW_LOG") != nullptr;
    g_built.resize(kMostShadows);
    g_shown.resize(kMostShadows);
    msa::replace("shadows_frames", kDrawFrame, frame_drawn, true);
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    gba::g_ws_shade_row = shade_row;
}

}  // namespace

MSA_LIVE_FEATURE(shadows, "shadows", nullptr, install, frame, changed);
