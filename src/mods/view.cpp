// The arcade camera: a 320x224 canvas, the resolution of the Neo Geo Metal Slug games, around the
// game's 240x160 picture. The game moves its camera as always; the canvas is placed around it.
//
// Background layers outside the original picture are read straight from the level data, the same
// way the game's own drawing routine at 0x08000CF8 does it for each map cell. The canvas stays
// inside the level sideways, so near the level's ends the original picture slides inside the canvas.
// Sprites past the original edges are drawn too, and the game's generic tests for what is on screen
// follow the canvas. Each enemy's own tests are left alone: they still act by the original screen.
#include "mods.h"

#include "gba_ppu.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "view_config.h"

namespace {

constexpr int kWidth = 320;
constexpr int kHeight = 224;
constexpr int kNativeWidth = 240;
constexpr int kNativeHeight = 160;
// Rows the canvas has beyond the original picture, and the picture's place when centered.
constexpr int kExtraRows = kHeight - kNativeHeight;
constexpr int kCenteredLeft = (kWidth - kNativeWidth) / 2;
constexpr int kCenteredTop = kExtraRows / 2;

// The game's background layers.
constexpr std::uint32_t kLayers = 0x03002BB0u;
constexpr std::uint32_t kLayerSize = 0x82Cu;
constexpr std::uint32_t kLayerX = 0x08u;  // Position of the layer, after parallax.
constexpr std::uint32_t kLayerY = 0x0Au;
constexpr std::uint32_t kLayerId = 0x0Cu;  // Hardware background number minus one, or -1.
constexpr std::uint32_t kLayerRegions = 0x10u;
constexpr std::uint32_t kLayerWorldWidth = 0x81Au;
constexpr std::uint32_t kLayerWorldHeight = 0x81Cu;
constexpr std::uint32_t kLayerRatioX = 0x81Eu;  // Parallax, where 0x100 moves with the camera.
constexpr std::uint32_t kLayerRatioY = 0x820u;

// A region: x0, y0, x1, y1 in 16x16 cells (s16), then a pointer to its chunk.
constexpr std::uint32_t kRegionSize = 12u;
constexpr std::uint32_t kRegionChunk = 8u;
// A chunk: width in cells, a table of four tile entries per cell, and the cells.
constexpr std::uint32_t kChunkWidth = 4u;
constexpr std::uint32_t kChunkCellTiles = 8u;
constexpr std::uint32_t kChunkCells = 12u;

// The camera for the game's logic, and the position it last checked map objects against.
constexpr std::uint32_t kCameraX = 0x0300443Au;
constexpr std::uint32_t kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLastCameraX = 0x03002BA2u;
constexpr std::uint32_t kLastCameraY = 0x03002BA6u;
constexpr std::uint32_t kFirstObjectPass = 0x03004838u;
// Actors and the bodies they point to.
constexpr std::uint32_t kActorFlip = 0x27u;
constexpr std::uint32_t kActorBody = 0xA4u;
constexpr std::uint32_t kBodyFixedX = 0x14u;  // 16.16; the next two are their whole parts.
constexpr std::uint32_t kBodyFixedY = 0x18u;
constexpr std::uint32_t kBodyX = 0x16u;
constexpr std::uint32_t kBodyY = 0x1Au;
constexpr std::uint32_t kBodyLastX = 0x1Cu;
constexpr std::uint32_t kBodyLastY = 0x20u;
// The player's actor, at a fixed place, and the bit of kActorFlip set while on the ground.
constexpr std::uint32_t kPlayerActor = 0x020048A0u;
constexpr std::uint8_t kOnGround = 0x80u;
// Where the player's feet are on the canvas when it is centered on the picture and the game's camera
// has settled: the game keeps them 32 rows up from the bottom of its 160.
constexpr int kPlayerRow = kCenteredTop + kNativeHeight - 32;
// The move in the game's physics: its work area holds x and y, then their velocities (all 16.16).
constexpr std::uint32_t kMoveArea = 0x03004590u;
constexpr std::uint32_t kMoveBox = 0x03004500u;        // Pointer to x, y, width, height, from the camera.
constexpr std::uint32_t kPlayerMoveBox = 0x083CDB48u;  // 16, -16, 208, 168: the only box in use.
constexpr std::uint32_t kMoveFreeX = 0x03004508u;
constexpr std::uint32_t kMoveFreeY = 0x030044E0u;
constexpr std::uint32_t kCameraFixedX = 0x03004438u;  // 16.16; kCameraX and kCameraY are whole parts.
constexpr std::uint32_t kCameraFixedY = 0x0300443Cu;

struct Layer {
    bool active = false;
    bool parallax = false;
    std::uint32_t regions = 0;
    int x = 0, y = 0;
    int cell_x0 = 0, cell_y0 = 0, cell_x1 = 0, cell_y1 = 0;
    int shift_x = 0, shift_y = 0;  // From the hardware's position to the canvas's, for far layers.
};

Layer g_layers[4];  // By hardware background number.
int g_native_left = kCenteredLeft;
int g_native_top = kCenteredTop;
int g_canvas_top = 0;
int g_player_feet = 0;  // The row of the ground the player last stood on, from the top of the world.
int g_world_width = 0;
int g_world_height = 0;
bool g_scrolling_world = false;
const std::uint8_t* g_io = nullptr;  // The live hardware registers.

// How far down each map column of the level has art, once known. See column_art_bottom().
constexpr int kMapColumns = 512;
constexpr int kCellSize = 16;
std::int16_t g_column_art[kMapColumns];
std::uint32_t g_column_art_regions = 0;

int s16(std::uint32_t addr) {
    return static_cast<std::int16_t>(msa::read16(addr));
}

int wrap(int value, int size) {
    const int rest = value % size;
    return rest < 0 ? rest + size : rest;
}

std::uint16_t level_tile(const Layer& layer, int tile_x, int tile_y) {
    // Background layers were drawn for a smaller window: they repeat sideways, and past the top
    // and bottom of their art they reflect it, which joins without a visible seam.
    std::uint16_t flip = 0u;
    if (layer.parallax) {
        const int top = layer.cell_y0 * 2, bottom = (layer.cell_y1 + 1) * 2;
        if (tile_y < top) {
            tile_y = 2 * top - 1 - tile_y;
            flip = 0x0800u;
        } else if (tile_y >= bottom) {
            tile_y = 2 * bottom - 1 - tile_y;
            flip = 0x0800u;
        }
    }
    int cell_x = tile_x >> 1;
    const int cell_y = tile_y >> 1;
    if (layer.parallax) cell_x = layer.cell_x0 + wrap(cell_x - layer.cell_x0, layer.cell_x1 - layer.cell_x0 + 1);
    for (std::uint32_t region = layer.regions;; region += kRegionSize) {
        const std::uint32_t chunk = msa::read32(region + kRegionChunk);
        if (chunk == 0u) return 0u;
        const int x0 = s16(region), y0 = s16(region + 2u), x1 = s16(region + 4u), y1 = s16(region + 6u);
        if (cell_x < x0 || cell_x > x1 || cell_y < y0 || cell_y > y1) continue;
        const std::uint32_t index = static_cast<std::uint32_t>(cell_y - y0) * msa::read16(chunk + kChunkWidth) +
                                    static_cast<std::uint32_t>(cell_x - x0);
        const std::uint16_t cell = msa::read16(msa::read32(chunk + kChunkCells) + index * 2u);
        const std::uint32_t tiles = msa::read32(chunk + kChunkCellTiles) + (cell & 0x0FFFu) * 8u;
        const std::uint32_t corner = static_cast<std::uint32_t>((tile_y & 1) * 2 + (tile_x & 1));
        return static_cast<std::uint16_t>((cell & 0xF000u) | (msa::read16(tiles + corner * 2u) ^ flip));
    }
}

// The game writes scroll registers from the layer's position, but a frame apart from when it updates
// that position. The registers are what is on screen; the position gives the bits they lack.
int unwrap_scroll(int position, int scroll) {
    return position + wrap(scroll - position + 128, 256) - 128;
}

// How far down a map column of the level has art, in pixels, or 0 if it has none.
int column_art_bottom(const Layer& level, int column) {
    if (level.regions != g_column_art_regions) {
        g_column_art_regions = level.regions;
        std::fill(g_column_art, g_column_art + kMapColumns, static_cast<std::int16_t>(-1));
    }
    if (column < 0 || column >= kMapColumns) return 0;
    if (g_column_art[column] >= 0) return g_column_art[column];
    int bottom = 0;
    for (std::uint32_t region = level.regions;; region += kRegionSize) {
        const std::uint32_t chunk = msa::read32(region + kRegionChunk);
        if (chunk == 0u) break;
        const int x0 = s16(region), y0 = s16(region + 2u), x1 = s16(region + 4u), y1 = s16(region + 6u);
        if (column < x0 || column > x1) continue;
        const std::uint32_t cells = msa::read32(chunk + kChunkCells), tiles = msa::read32(chunk + kChunkCellTiles);
        const int width = msa::read16(chunk + kChunkWidth);
        for (int y = y1; y >= y0 && (y + 1) * kCellSize > bottom; --y) {
            const std::uint32_t index = static_cast<std::uint32_t>((y - y0) * width + (column - x0));
            const std::uint32_t entries = tiles + (msa::read16(cells + index * 2u) & 0x0FFFu) * 8u;
            bool has_art = false;
            for (std::uint32_t corner = 0; corner < 4u; ++corner)
                has_art = has_art || (msa::read16(entries + corner * 2u) & 0x03FFu) != 0u;
            if (has_art) {
                bottom = (y + 1) * kCellSize;
                break;
            }
        }
    }
    g_column_art[column] = static_cast<std::int16_t>(bottom);
    return bottom;
}

// How many of the 16 pixels along the top or bottom edge of a map cell are solid. A shape drawn to end
// leaves that line of its cell empty, so art that touches it was cut by the edge of the map.
int cell_edge_pixels(int bg, const Layer& layer, int column, int row, bool bottom_edge) {
    const int control = g_io[0x08u + static_cast<std::uint32_t>(bg) * 2u];
    const std::uint32_t characters = 0x06000000u + ((control >> 2) & 3u) * 0x4000u;
    const bool wide_colors = (control & 0x80) != 0;
    int solid = 0;
    for (int corner = 0; corner < 2; ++corner) {
        const std::uint16_t entry = level_tile(layer, column * 2 + corner, row * 2 + (bottom_edge ? 1 : 0));
        const std::uint32_t line = ((entry & 0x0800u) != 0u) != bottom_edge ? 7u : 0u;
        const std::uint32_t size = wide_colors ? 8u : 4u;
        const std::uint32_t pixels = characters + (entry & 0x03FFu) * (size * 8u) + line * size;
        for (std::uint32_t i = 0; i < size; ++i) {
            const std::uint8_t value = msa::read8(pixels + i);
            if (wide_colors)
                solid += value != 0u ? 1 : 0;
            else
                solid += ((value & 0x0Fu) != 0u ? 1 : 0) + ((value >> 4) != 0u ? 1 : 0);
        }
    }
    return solid;
}

int margin_tile(int bg, int hw_x, int screen_y, std::uint16_t* out_entry) {
    if (bg < 1 || bg > 3 || !g_layers[bg].active) return gba::kWsTilemapUnavailable;
    const Layer& layer = g_layers[bg];
    // The scroll as it is now: the game can write it after frame() read it, while the first line
    // has not been drawn yet, and the margins must match the picture next to them.
    const std::uint32_t scroll = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
    const int layer_y = unwrap_scroll(layer.y, g_io[scroll + 2u]);
    const int world_x = unwrap_scroll(layer.x, g_io[scroll]) + hw_x;
    const int world_y = layer_y + screen_y;
    if (!layer.parallax) {
        // A region's map can hold more than the world shows, such as another part of a scene.
        if (world_x < 0 || world_x >= g_world_width || world_y >= g_world_height) return gba::kWsTilemapUnavailable;
        // Past the art of this column, what the edge of the map cut goes on: its last row of cells
        // repeats. Above the world, anything that touches the edge, such as tree trunks. Below the art,
        // only solid ground, as a net or some logs would look wrong repeated, and only if the original
        // picture did not already show where it ends.
        const int column = world_x / kCellSize;
        const int art_bottom = column_art_bottom(layer, column);
        const bool above = world_y < 0;
        const bool below = !above && art_bottom != 0 && world_y >= art_bottom && art_bottom >= layer_y + kNativeHeight;
        if (above || below) {
            const int row = above ? 0 : art_bottom / kCellSize - 1;
            const int solid = cell_edge_pixels(bg, layer, column, row, below);
            if (above ? solid == 0 : solid < 16) return gba::kWsTilemapUnavailable;
            *out_entry = level_tile(layer, world_x >> 3, row * 2 + wrap(world_y >> 3, 2));
            return gba::kWsTilemapReplace;
        }
    }
    *out_entry = level_tile(layer, world_x >> 3, world_y >> 3);
    return gba::kWsTilemapReplace;
}

int map_layer(int bg, int x, int y, int* source_x, int* source_y) {
    if (bg == 0) {
        // The HUD keeps to the canvas's corner, whatever the picture's place inside the canvas.
        *source_x = x + g_native_left;
        *source_y = y + g_native_top;
        const bool inside = *source_x >= 0 && *source_x < kNativeWidth && *source_y >= 0 && *source_y < kNativeHeight;
        return inside ? 1 : -1;
    }
    *source_x = x + g_layers[bg].shift_x;
    *source_y = y + g_layers[bg].shift_y;
    return 1;
}

// Sprites. The two frame-drawing functions hide each sprite part outside the GBA's screen, and skip
// a frame whose parts are all hidden. These are the limits of those tests, widened to the canvas.
// The slack covers the picture moving between when sprites are built and when they are shown.
constexpr int kClipSlack = 8;

int sprite_clip(std::uint32_t pc, std::uint32_t, std::uint32_t* value) {
    if (!g_scrolling_world) return 0;
    switch (pc) {
        case 0x080021AAu: case 0x080021DEu: case 0x080025F2u:  // x > 240
            *value = static_cast<std::uint32_t>(kWidth - g_native_left + kClipSlack);
            return 1;
        case 0x080021BAu: case 0x080021F0u: case 0x08002602u:  // x + width - 1 < 0
            *value = static_cast<std::uint32_t>(-g_native_left - kClipSlack);
            return 1;
        case 0x080021C2u: case 0x080021F8u: case 0x0800260Au:  // y > 160
            *value = static_cast<std::uint32_t>(kHeight - g_native_top + kClipSlack);
            return 1;
        case 0x0800220Au: case 0x0800261Au:  // y + height - 1 < 0
            *value = static_cast<std::uint32_t>(-g_native_top - kClipSlack);
            return 1;
        default:
            return 0;
    }
}

// OAM holds 9 bits of X and 8 of Y, so a coordinate past the GBA's screen reads as negative. In the
// canvas those values mean something else: split the range where no sprite part can be.
int sprite_x(int raw_x, int* x) {
    if (!g_scrolling_world) return 0;
    *x = raw_x < 344 ? raw_x : raw_x - 512;
    return 1;
}

int sprite_y(int, std::uint16_t attr0, std::uint16_t attr1, std::uint16_t, int* y) {
    if (!g_scrolling_world) return 0;
    const int raw_y = attr0 & 0xFFu;
    const int above_from = kHeight - g_native_top;
    *y = raw_y < above_from ? raw_y : raw_y - 256;
    // The canvas and 32 rows above it use up the 256 values, so a taller part could be showing at
    // the bottom edge or at the top edge. Showing it at neither is better than at the wrong one.
    constexpr int kHeights[3][4] = {{8, 16, 32, 64}, {8, 8, 16, 32}, {16, 32, 32, 64}};
    const int height = kHeights[attr0 >> 14][attr1 >> 14] * ((attr0 & 0x300u) == 0x300u ? 2 : 1);
    if (raw_y < above_from && raw_y >= 256 - g_native_top - height) *y = -1000;
    return 1;
}

void read_layer_bounds(Layer& layer) {
    layer.cell_x0 = layer.cell_y0 = 0x7FFF;
    layer.cell_x1 = layer.cell_y1 = -0x8000;
    for (std::uint32_t region = layer.regions; msa::read32(region + kRegionChunk) != 0u; region += kRegionSize) {
        layer.cell_x0 = std::min(layer.cell_x0, s16(region));
        layer.cell_y0 = std::min(layer.cell_y0, s16(region + 2u));
        layer.cell_x1 = std::max(layer.cell_x1, s16(region + 4u));
        layer.cell_y1 = std::max(layer.cell_y1, s16(region + 6u));
    }
}

// Where the canvas goes along one axis, given the camera and the size of the world.
int canvas_start(int camera, int world, int canvas, int native) {
    if (world <= canvas) return (world - canvas) / 2;
    const int centered = camera - (canvas - native) / 2;
    return std::clamp(centered, 0, world - canvas);
}

// What the game's logic counts as on screen follows the canvas too: objects appear past its edges
// and bullets fly up to them. This is computed from the game's memory at each use, unlike what
// frame() keeps for drawing, so the game's behavior depends only on the game's own state. The canvas
// can be anywhere around the original picture vertically, so all of that counts as on screen.
// World coordinates for logic have Y growing up from the bottom of the world.
struct LogicCanvas {
    int left, right, bottom, top;
};

bool logic_canvas(int camera_x, int camera_y, LogicCanvas* canvas) {
    for (std::uint32_t i = 0; i < 3u; ++i) {
        const std::uint32_t base = kLayers + i * kLayerSize;
        const int id = s16(base + kLayerId);
        if (id < 0 || id > 2 || msa::read16(base + kLayerRatioX) != 0x100u) continue;
        const int width = msa::read16(base + kLayerWorldWidth);
        if (width < kWidth) return false;
        canvas->left = canvas_start(camera_x, width, kWidth, kNativeWidth);
        canvas->right = canvas->left + kWidth;
        canvas->bottom = camera_y - kExtraRows;
        canvas->top = camera_y + kNativeHeight + kExtraRows;
        return true;
    }
    return false;
}

bool current_canvas(LogicCanvas* canvas) {
    return logic_canvas(s16(kCameraX), s16(kCameraY), canvas);
}

// 0x0805B860(record): whether a map object appears now. It appears when its spot enters a box around
// the middle of the screen, unless the spot is already inside a smaller box, which is what keeps
// objects from appearing in view. On the game's first pass anything in the box appears.
bool object_appears(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas now, last;
    if (!current_canvas(&now) || !logic_canvas(s16(kLastCameraX), s16(kLastCameraY), &last)) return false;
    const int x = s16(cpu->R[0] + 4u), y = s16(cpu->R[0] + 6u);
    const auto inside = [x, y](const LogicCanvas& canvas, int half_width, int half_height) {
        return std::abs(x - (canvas.left + canvas.right) / 2) <= half_width + kCenteredLeft &&
               std::abs(y - (canvas.bottom + canvas.top) / 2) <= half_height + kExtraRows;
    };
    const bool appears = msa::read8(kFirstObjectPass) != 0u
                             ? inside(now, 0xA8, 0x80)
                             : !inside(last, 0xA8, 0x80) && inside(now, 0xA8, 0x80) && !inside(now, 0x88, 0x60);
    cpu->R[0] = appears ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// 0x08008D98(actor, box): whether a box around an actor is outside the screen and 32 more pixels.
// Most callers remove the actor when it is: shots, debris and other effects.
bool box_outside_view(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return false;
    const std::uint32_t actor = cpu->R[0], box = cpu->R[1];
    int box_x = s16(box), box_y = s16(box + 2u);
    const int box_width = s16(box + 4u), box_height = s16(box + 6u);
    const std::uint8_t flip = msa::read8(actor + kActorFlip);
    if ((flip & 2u) != 0u) box_y = -(box_y + box_height);
    if ((flip & 1u) != 0u) box_x = -(box_x + box_width);
    const std::uint32_t body = msa::read32(actor + kActorBody);
    const int x = s16(body + kBodyX) + box_x, y = s16(body + kBodyY) + box_y;
    const bool outside = y > canvas.top + 31 || y + box_height < canvas.bottom - 32 || x > canvas.right + 31 ||
                         x + box_width < canvas.left - 32;
    cpu->R[0] = outside ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// 0x0805C1AC(actor): whether an actor is over 64 pixels past the screen and not coming back. Its
// callers remove the actor, and that includes the actors that start events such as boss fights.
bool actor_far_away(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return false;
    const std::uint32_t body = msa::read32(cpu->R[0] + kActorBody);
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    const auto moved = [body](std::uint32_t now, std::uint32_t before) {
        return static_cast<std::int32_t>(msa::read32(body + now)) - static_cast<std::int32_t>(msa::read32(body + before));
    };
    const int moved_x = moved(kBodyFixedX, kBodyLastX), moved_y = moved(kBodyFixedY, kBodyLastY);
    const bool far = (x < canvas.left - 64 && moved_x <= 0) || (x > canvas.right + 64 && moved_x >= 0) ||
                     (y < canvas.bottom - 64 && moved_y <= 0) || (y > canvas.top + 64 && moved_y >= 0);
    cpu->R[0] = far ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

// 0x0802A75C and 0x0802A708(actor, margin_x, margin_y), used for the player's shots: whether an actor
// is inside the screen and some margin, and whether it is outside.
bool actor_inside_view(ArmCpuState* cpu, const LogicCanvas& canvas) {
    const std::uint32_t body = msa::read32(cpu->R[0] + kActorBody);
    const int margin_x = static_cast<std::int16_t>(cpu->R[1]), margin_y = static_cast<std::int16_t>(cpu->R[2]);
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    return x >= canvas.left - margin_x && x <= canvas.right + margin_x && y >= canvas.bottom - margin_y &&
           y <= canvas.top + margin_y;
}

bool shot_inside_view(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return false;
    cpu->R[0] = actor_inside_view(cpu, canvas) ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

bool shot_outside_view(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return false;
    cpu->R[0] = actor_inside_view(cpu, canvas) ? 0u : 1u;
    msa::guest_return(cpu);
    return true;
}

// Keeps a moved position inside limits from the camera, without pushing back what is already out.
bool limit_move(std::uint32_t from, std::uint32_t to, std::int32_t camera, int low, int size) {
    const std::int32_t start = static_cast<std::int32_t>(msa::read32(from)) - camera;
    const std::int32_t moved = static_cast<std::int32_t>(msa::read32(to)) - camera;
    const std::int32_t lowest = std::min(low * 0x10000, start);
    const std::int32_t highest = std::max(lowest + size * 0x10000, start);
    const std::int32_t limited = std::clamp(moved, lowest, highest);
    msa::write32(to, static_cast<std::uint32_t>(limited + camera));
    return limited != moved;
}

// 0x0800E7F4: applies an actor's velocity and keeps it inside a box around the screen, if the game
// asks for that. These are the invisible walls of the player, which sit 16 pixels from the edges of
// the screen: now from the edges of the canvas. The limits up and down stay as they are.
bool move_inside_view(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas) || msa::read32(kMoveBox) != kPlayerMoveBox) return false;
    const std::uint32_t x = kMoveArea, y = kMoveArea + 4u, moved_x = kMoveArea + 8u, moved_y = kMoveArea + 12u;
    msa::write32(moved_x, msa::read32(moved_x) + msa::read32(x));
    msa::write32(moved_y, msa::read32(moved_y) + msa::read32(y));
    bool limited = false;
    if (msa::read8(kMoveFreeX) == 0u) {
        limited |= limit_move(x, moved_x, static_cast<std::int32_t>(msa::read32(kCameraFixedX)),
                              canvas.left - s16(kCameraX) + s16(kPlayerMoveBox), kWidth - 2 * s16(kPlayerMoveBox));
    }
    if (msa::read8(kMoveFreeY) == 0u) {
        limited |= limit_move(y, moved_y, static_cast<std::int32_t>(msa::read32(kCameraFixedY)),
                              s16(kPlayerMoveBox + 2u), s16(kPlayerMoveBox + 6u));
    }
    cpu->R[0] = limited ? 0xFFFFFFFFu : 0u;
    msa::guest_return(cpu);
    return true;
}

int override_immediate(std::uint32_t pc, std::uint32_t original, std::uint32_t* value) {
    switch (pc) {
        case 0x0805C332u:  // Sideways distance at which some map objects remove themselves.
        case 0x0805C33Au:  // The same, up and down.
        {
            LogicCanvas canvas;
            if (!current_canvas(&canvas)) return 0;
            // Wide enough for the canvas in any place around the original picture.
            *value = original + (pc == 0x0805C332u ? kWidth - kNativeWidth : kHeight - kNativeHeight);
            return 1;
        }
        default:
            return sprite_clip(pc, original, value);
    }
}

// Where the canvas goes vertically. A jump moves the game's camera, but the canvas has rows to spare
// for that: it stays still and the original picture moves inside it. It only follows the ground the
// player stands on, gently, or moves when the picture would otherwise leave it.
//
// A world is as tall as its tallest part, so often nothing was drawn below the columns in view. The
// canvas then rises until its bottom edge meets the art: above the world there is still the far layer.
int next_canvas_top(int camera_y, int canvas_left, int world_height, const Layer& level, bool has_far_layer,
                    bool new_world) {
    int art_bottom = 0;
    for (int x = canvas_left; x < canvas_left + kWidth + kCellSize; x += kCellSize)
        art_bottom = std::max(art_bottom, column_art_bottom(level, std::min(x, canvas_left + kWidth - 1) / kCellSize));
    if (art_bottom == 0 || art_bottom > world_height) art_bottom = world_height;
    int max_top = art_bottom - kHeight;
    if (max_top < 0 && !has_far_layer) max_top = std::min(0, (world_height - kHeight) / 2);
    const int min_top = std::min(0, max_top);

    if (new_world)
        g_player_feet = camera_y + kNativeHeight - 32;
    else if ((msa::read8(kPlayerActor + kActorFlip) & kOnGround) != 0u)
        g_player_feet = world_height - s16(msa::read32(kPlayerActor + kActorBody) + kBodyY);
    const int wanted = std::clamp(g_player_feet - kPlayerRow, min_top, max_top);
    const int top = new_world ? wanted : g_canvas_top + std::clamp(wanted - g_canvas_top, -1, 1);
    return std::clamp(top, camera_y - kExtraRows, camera_y);
}

// Where a far layer starts for a canvas at some place in the world. The game's ratios make a layer's
// ends meet the world's ends on its screen: (layer - screen) / (world - screen). A layer wider than
// the canvas does the same on the canvas, so that its art does not run out. A smaller one has to
// repeat anyway, and uses the game's ratio as if the camera were centered in the canvas.
int far_layer_start(int canvas, int canvas_size, int world, int layer_size, int ratio, int centered) {
    if (layer_size > canvas_size && world > canvas_size)
        return canvas * (layer_size - canvas_size) / (world - canvas_size);
    return (((canvas + centered) * ratio) >> 8) - centered;
}

// The game places far layers from its camera, for the original picture. On the canvas they must
// depend only on where the canvas is, or they slide when the picture moves inside it. The hardware's
// scroll is the camera times the ratio, plus whatever else the game adds to the layer, which stays.
void place_far_layers(int camera_x, int camera_y) {
    unsigned mapped = 1u;  // The HUD.
    for (std::uint32_t i = 0; i < 3u; ++i) {
        const std::uint32_t base = kLayers + i * kLayerSize;
        const int id = s16(base + kLayerId);
        if (id < 0 || id > 2) continue;
        Layer& layer = g_layers[id + 1];
        if (!layer.active || !layer.parallax) continue;
        const int ratio_x = msa::read16(base + kLayerRatioX), ratio_y = msa::read16(base + kLayerRatioY);
        layer.shift_x = g_native_left - ((camera_x * ratio_x) >> 8) +
                        far_layer_start(camera_x - g_native_left, kWidth, g_world_width,
                                        msa::read16(base + kLayerWorldWidth), ratio_x, kCenteredLeft);
        layer.shift_y = g_native_top - ((camera_y * ratio_y) >> 8) +
                        far_layer_start(g_canvas_top, kHeight, g_world_height, msa::read16(base + kLayerWorldHeight),
                                        ratio_y, kCenteredTop);
        if (layer.shift_x != 0 || layer.shift_y != 0) mapped |= 1u << (id + 1);
    }
    gba::g_ws_bg_xy_provider_layers = mapped;
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    const auto io16 = [&info](std::uint32_t offset) {
        return static_cast<std::uint16_t>(info.io[offset] | (info.io[offset + 1u] << 8));
    };
    const std::uint16_t dispcnt = io16(0x00u);
    g_io = info.io;
    bool has_world = false, has_far_layer = false;
    const Layer* level = nullptr;
    int camera_x = 0, camera_y = 0, world_width = 0, world_height = 0;
    for (Layer& layer : g_layers) layer.active = false;
    for (std::uint32_t i = 0; i < 3u; ++i) {
        const std::uint32_t base = kLayers + i * kLayerSize;
        const int id = s16(base + kLayerId);
        if (id < 0 || id > 2) continue;
        const int bg = id + 1;
        if ((dispcnt & (0x100u << bg)) == 0u) continue;
        Layer& layer = g_layers[bg];
        layer.regions = msa::read32(base + kLayerRegions);
        read_layer_bounds(layer);
        if (layer.cell_x1 < layer.cell_x0) continue;
        layer.active = true;
        layer.parallax = msa::read16(base + kLayerRatioX) != 0x100u;
        const std::uint32_t scroll = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
        layer.x = unwrap_scroll(s16(base + kLayerX), io16(scroll) & 0xFFu);
        layer.y = unwrap_scroll(s16(base + kLayerY), io16(scroll + 2u) & 0xFFu);
        has_far_layer = has_far_layer || layer.parallax;
        if (!has_world && !layer.parallax) {
            has_world = true;
            level = &layer;
            camera_x = layer.x;
            camera_y = layer.y;
            world_width = msa::read16(base + kLayerWorldWidth);
            world_height = msa::read16(base + kLayerWorldHeight);
        }
    }
    static int logged_width = -1, logged_height = -1;
    const bool new_world = world_width != logged_width || world_height != logged_height;
    if (new_world) {
        logged_width = world_width;
        logged_height = world_height;
        std::fprintf(stderr, "[view] frame %llu: world %dx%d camera %d,%d\n",
                     static_cast<unsigned long long>(info.frame_count), world_width, world_height, camera_x, camera_y);
        for (int bg = 1; bg < 4; ++bg) {
            const Layer& layer = g_layers[bg];
            if (layer.active)
                std::fprintf(stderr, "[view]   BG%d cells x %d..%d y %d..%d parallax=%d regions=%08X\n", bg, layer.cell_x0,
                             layer.cell_x1, layer.cell_y0, layer.cell_y1, layer.parallax ? 1 : 0, layer.regions);
        }
    }
    g_world_width = world_width;
    g_world_height = world_height;
    // Menus and small scenes have nothing to show around the original picture: black around them.
    g_scrolling_world = has_world && world_width >= kWidth;
    gba::g_ws_pillarbox = g_scrolling_world ? 0 : 1;
    gba::g_ws_bg_xy_provider = g_scrolling_world ? map_layer : nullptr;
    if (g_scrolling_world) {
        // The picture stays inside the canvas, also when an earthquake takes it out of the world.
        const int canvas_left = std::clamp(canvas_start(camera_x, world_width, kWidth, kNativeWidth),
                                           camera_x - (kWidth - kNativeWidth), camera_x);
        g_canvas_top = next_canvas_top(camera_y, canvas_left, world_height, *level, has_far_layer, new_world);
        g_native_left = camera_x - canvas_left;
        g_native_top = camera_y - g_canvas_top;
        place_far_layers(camera_x, camera_y);
    } else {
        g_native_left = kCenteredLeft;
        g_native_top = kCenteredTop;
    }
    gba::g_ws_native_view_left = g_native_left;
    gba::g_ws_native_view_top = g_native_top;
}

void geometry(gbarecomp::ViewGeometry* view, int, int) {
    view->width = kWidth;
    view->extra_left = kCenteredLeft;
    view->extra_right = kWidth - kNativeWidth - view->extra_left;
    view->height = kHeight;
    view->extra_top = kCenteredTop;
    view->extra_bottom = kHeight - kNativeHeight - view->extra_top;
}

void configure(gbarecomp::RunOptions& opts) {
    opts.max_view_width = kWidth;
    opts.view_geometry = geometry;
}

void install() {
    gba::g_ws_tilemap_provider = margin_tile;
    gba::g_ws_authored_margin_layers = 1;
    gba::g_ws_bg_xy_provider_layers = 0x1u;
    g_runtime_thumb_alu_imm_override = override_immediate;
    gba::g_ws_obj_x_provider = sprite_x;
    gba::g_ws_obj_attr_y_provider = sprite_y;
    msa::replace("view_object_appears", 0x0805B860u, object_appears);
    msa::replace("view_box_outside", 0x08008D98u, box_outside_view);
    msa::replace("view_far_away", 0x0805C1ACu, actor_far_away);
    msa::replace("view_shot_inside", 0x0802A75Cu, shot_inside_view);
    msa::replace("view_shot_outside", 0x0802A708u, shot_outside_view);
    msa::replace("view_move_inside", 0x0800E7F4u, move_inside_view);
}

}  // namespace

MSA_FEATURE(view, "view", configure, install, frame);
