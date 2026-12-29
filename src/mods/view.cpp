// The arcade camera: a 320x224 canvas, the resolution of the Neo Geo Metal Slug games, around the
// game's 240x160 picture. The game moves its camera as always; the canvas is placed around it.
//
// Background layers outside the original picture are read straight from the level data, the same
// way the game's own drawing routine at 0x08000CF8 does it for each map cell. The canvas stays
// inside the level sideways, so near the level's ends the original picture slides inside the canvas.
// Sprites past the original edges are drawn too, and the game's generic tests for what is on screen
// follow the canvas. Each enemy's own tests are left alone: they still act by the original screen.
#include "mods.h"

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <vector>

// From patches/0020-frames-between-steps.patch: asked at each present for the IO page to draw that frame with, null for the game's own picture.
extern "C" const std::uint8_t* (*g_runtime_between_begin)(const std::uint8_t* io);
extern "C" void (*g_runtime_between_end)(void);
// From patches/0023-presents-at-the-screens-rate.patch: the most pictures a second, to be asked for pictures between two frames of the game
// too, on a screen faster than it, and, while asked, how far the picture shows from the last frame of the game to the next, in 65536ths, 0 for a
// frame of the game.
extern "C" std::uint32_t g_runtime_extra_presents;
extern "C" std::uint32_t g_runtime_present_sub;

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
constexpr std::uint32_t kBoatSceneRegions = 0x08098124u, kBoatSceneBackRegions = 0x0809813Cu;
constexpr std::uint32_t kFinalBattleRegions = 0x080998F0u;
constexpr std::uint32_t kFinalBattleBackRegions = 0x08099908u;
constexpr std::uint32_t kWellRegions = 0x080990B0u;
// The bridge of Mission 5 part 17: the fight that holds the camera at 734 has its bazooka soldiers come in by the right, 7 pixels past the GBA's picture. There is no bridge there from
// 992 to 1048, so with the canvas centered they came in walking on the air (the player's mark of 2026-12-27). There it goes no further than the bridge does.
constexpr std::uint32_t kLongBridgeRegions = 0x08099A70u;
constexpr int kBridgeFight = 734, kBridgeEnds = 992;
constexpr int kPoolRight = 232, kWellLeft = 720, kWellRock = 656, kWellBottom = 504;
constexpr std::uint32_t kForestRegions = 0x080983E8u;  // Mission 2 part 1.
constexpr int kForestAheadBottom = 176;
constexpr std::uint32_t kLayerWorldWidth = 0x81Au;
constexpr std::uint32_t kLayerWorldHeight = 0x81Cu;
constexpr std::uint32_t kLayerRatioX = 0x81Eu;  // Parallax, where 0x100 moves with the camera.
constexpr std::uint32_t kLayerRatioY = 0x820u;
constexpr std::uint32_t kLayerOffsetX = 0x822u;  // What the game adds to the position on its own.

// A region: x0, y0, x1, y1 in 16x16 cells (s16), then a pointer to its chunk.
constexpr std::uint32_t kRegionSize = 12u;
constexpr std::uint32_t kRegionChunk = 8u;
// A chunk: width in cells, a table of four tile entries per cell, and the cells.
constexpr std::uint32_t kChunkWidth = 4u;
constexpr std::uint32_t kChunkCellTiles = 8u;
constexpr std::uint32_t kChunkCells = 12u;
constexpr std::uint32_t kChunkMapFlags = 16u;

// The camera for the game's logic, and the position it last checked map objects against.
constexpr std::uint32_t kCameraX = 0x0300443Au;
constexpr std::uint32_t kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLastCameraX = 0x03002BA2u;
constexpr std::uint32_t kLastCameraY = 0x03002BA6u;
constexpr std::uint32_t kFirstObjectPass = 0x03004838u;
// Actors and the bodies they point to.
constexpr std::uint32_t kActorType = 0x04u;
constexpr std::uint32_t kActorState = 0x08u;
constexpr std::uint32_t kFreeActorState = 0x080040A9u;
constexpr std::uint32_t kActorForced = 0x51u;  // Set on those a script places with no test of the screen.
constexpr std::uint32_t kActorFlip = 0x27u;
constexpr std::uint32_t kActorBody = 0xA4u;
// The game's fights wait for groups of actors to die: 0x0802EE08 counts them in one of 12 counters at 0x030047D0,
// from byte 2 of the object's record, and keeps the group here. Others have 0xFF.
constexpr std::uint32_t kActorGroup = 0xC5u;
constexpr std::uint8_t kLastGroup = 0x0Bu;
constexpr std::uint32_t kBodyLocalX = 0x00u;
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
constexpr std::uint32_t kMoveArea = 0x03004590u, kMoveActor = 0x28u;
constexpr std::uint32_t kMoveBox = 0x03004500u;        // Pointer to x, y, width, height, from the camera.
constexpr std::uint32_t kPlayerMoveBox = 0x083CDB48u;  // 16, -16, 208, 168: the only box in use.
constexpr std::uint32_t kMoveFreeX = 0x03004508u;
constexpr std::uint32_t kMoveFreeY = 0x030044E0u;
constexpr std::uint32_t kCameraFixedX = 0x03004438u;  // 16.16; kCameraX and kCameraY are whole parts.
constexpr std::uint32_t kCameraFixedY = 0x0300443Cu;

// Animated areas of the map: a rectangle of cells and a script of frames, each naming other cells of
// the same chunk. Layer index, x0, y0, x1, y1 as s16, and at +0x10 a pointer to the current frame's
// source x and y, as big-endian u16.
constexpr std::uint32_t kAnimatedAreas = 0x03000860u;
constexpr std::uint32_t kAnimatedCount = 0x03000A60u;
constexpr std::uint32_t kAnimatedSize = 0x20u;
constexpr std::uint32_t kAnimatedFrame = 0x10u;
constexpr int kAnimatedMax = 16;

// How the canvas moves vertically, in sixteenths of a pixel and steps of the game.
constexpr int kTopUnit = 16;
constexpr int kTopEaseSteps = 2;      // It tries to cover this fraction of the distance each step.
constexpr int kTopAcceleration = 32;  // Two pixels per step, per step.
// How fast the picture can slide sideways inside the canvas, in pixels per step of the game. More than the
// camera moves, so that the canvas can stand still at a limit.
constexpr int kLeftStep = 6;

struct Layer {
    bool active = false;
    bool parallax = false;
    bool far_up_and_down = false;  // Moves with the camera sideways, but slower up and down.
    bool moved_by_game = false;    // The game adds to its place on its own (+0x822 to +0x828), as a boss's or an airship's.
    std::uint32_t regions = 0;
    int index = 0;  // In the game's array of layers.
    int x = 0, y = 0;
    int cell_x0 = 0, cell_y0 = 0, cell_x1 = 0, cell_y1 = 0;
    int shift_x = 0, shift_y = 0;  // From the hardware's position to the canvas's, for far layers.
};

Layer g_layers[4];  // By hardware background number.
// The HUD on the canvas, in pixels, from settings.ini: below its top, and off its left, and how much lower its panel goes than the soldier's picture.
int g_hud_down = 7, g_hud_left = 7, g_hud_panel_down = 4;
bool g_hud_panel_on = false, g_hud_panel_gone = false, g_game_hud_hidden = false;
unsigned g_hud_settings_seen = ~0u;
bool g_canvas_open = false;
// The panel starts at column 3 of the HUD's map, with this tile at the corner, and has its first 3 rows: 0x08029558 writes it from the map at 0x0808569D to the buffer at 0x0200B3B0.
constexpr std::uint32_t kHudPanelCorner = 0x0200B3B6u, kHudPanelCornerTile = 0x064u;
constexpr int kHudPanelLeft = 24, kHudPanelRight = 144, kHudPanelBottom = 24;
int g_native_left = kCenteredLeft;
int g_native_top = kCenteredTop;
int g_canvas_top = 0;
int g_canvas_left = 0;
int g_level_x = 0, g_level_y = 0;  // Where the level's layer is, as the game has it now.
int g_left_offset = -kCenteredLeft;  // Where the canvas starts sideways, from the camera.
int g_top_position = 0;  // The same, with its fraction: see kTopUnit.
int g_top_speed = 0;
bool g_new_step = false;  // This frame shows a new step of the game: see next_canvas_top.
std::uint32_t g_animated_frames[kAnimatedMax];  // Each animated area's frame, as this frame shows it.
int g_ground_top = 0;  // Where the canvas wants to be for the ground the player last stood on.
// What next_canvas_top went by, for smooth motion to make its next step: where it glides to (in kTopUnit), the ground it would want for the camera's
// middle at a row c, min(max(a, c), b), and the limits of that, in rows. And sideways, the picture's place.
constexpr int kNoLimit = 1 << 28;
int g_top_wanted = 0, g_top_next_a = 0, g_top_next_b = kNoLimit, g_top_min = 0, g_top_max = 0, g_picture_x = 0;
constexpr int kUpperFeetRow = 48;  // With two soldiers in view, how far down the canvas the feet of the higher one are at least, so that it is seen.
int g_world_width = 0;
int g_world_height = 0;
bool g_scrolling_world = false;
const std::uint8_t* g_io = nullptr;  // The live hardware registers.
std::uint64_t g_frame_count = 0;

// How far down each map column of the level has art, once known. See column_art_bottom().
constexpr int kMapColumns = 512;
constexpr int kCellSize = 16;
// Atomic, as the host draws a picture between two frames with a few threads, which may find the same column at once.
std::atomic<std::int16_t> g_column_art[kMapColumns];
std::uint32_t g_column_art_regions = 0;

int s16(std::uint32_t addr) {
    return static_cast<std::int16_t>(msa::read16(addr));
}

int wrap(int value, int size) {
    const int rest = value % size;
    return rest < 0 ? rest + size : rest;
}

// The game copies animated areas into its map only where the original picture can show them.
void animated_cell_shift(const Layer& layer, int cell_x, int cell_y, int* shift_x, int* shift_y) {
    const int count = std::min<int>(msa::read16(kAnimatedCount), kAnimatedMax);
    for (int i = 0; i < count; ++i) {
        const std::uint32_t area = kAnimatedAreas + static_cast<std::uint32_t>(i) * kAnimatedSize;
        if (s16(area) != layer.index) continue;
        const int x0 = s16(area + 2u), y0 = s16(area + 4u);
        if (cell_x < x0 || cell_x > s16(area + 6u) || cell_y < y0 || cell_y > s16(area + 8u)) continue;
        // No break: later areas win, as the game copies them later.
        const std::uint32_t frame = g_animated_frames[i];
        *shift_x = ((msa::read8(frame) << 8) | msa::read8(frame + 1u)) - x0;
        *shift_y = ((msa::read8(frame + 2u) << 8) | msa::read8(frame + 3u)) - y0;
    }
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
    int shift_x = 0, shift_y = 0;
    animated_cell_shift(layer, cell_x, cell_y, &shift_x, &shift_y);
    for (std::uint32_t region = layer.regions;; region += kRegionSize) {
        const std::uint32_t chunk = msa::read32(region + kRegionChunk);
        if (chunk == 0u) return 0u;
        const int x0 = s16(region), y0 = s16(region + 2u), x1 = s16(region + 4u), y1 = s16(region + 6u);
        if (cell_x < x0 || cell_x > x1 || cell_y < y0 || cell_y > y1) continue;
        const std::uint32_t index = static_cast<std::uint32_t>(cell_y - y0 + shift_y) * msa::read16(chunk + kChunkWidth) +
                                    static_cast<std::uint32_t>(cell_x - x0 + shift_x);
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
        for (std::atomic<std::int16_t>& art : g_column_art) art.store(-1, std::memory_order_relaxed);
    }
    if (column < 0 || column >= kMapColumns) return 0;
    const std::int16_t known = g_column_art[column].load(std::memory_order_relaxed);
    if (known >= 0) return known;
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
    bottom = std::max(bottom, msa::painted_bottom(level.regions, column));
    g_column_art[column].store(static_cast<std::int16_t>(bottom), std::memory_order_relaxed);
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

// What a layer has at a place of its own, with picture_top the row where the original picture starts. False if it has nothing.
bool layer_entry(int bg, const Layer& layer, int world_x, int world_y, int picture_top, std::uint16_t* out_entry) {
    // A room narrower than the canvas reflects past its sides, as far layers do past their top and bottom.
    // A layer can be narrower than the room too.
    std::uint16_t flip = 0u;
    if (!layer.parallax && g_scrolling_world && g_world_width < kWidth) {
        const int size = std::min(g_world_width, (layer.cell_x1 + 1) * kCellSize);
        const int place = wrap(world_x, 2 * size);
        world_x = place < size ? place : 2 * size - 1 - place;
        if (place >= size) flip = 0x0400u;
    }
    // The well of Mission 4's part under water is by the world's right side, with nothing in the map to its left, which this view gets to: its rock goes on, reflected.
    if (layer.regions == kWellRegions && world_x >= kPoolRight && world_x < kWellLeft && world_y < kWellBottom) {
        world_x = world_x < kWellRock ? kWellLeft + (world_x & (kCellSize - 1)) : 2 * kWellLeft - 1 - world_x;
        flip = 0x0400u;
    }
    if (!layer.parallax) {
        if (world_x < 0 || world_x >= g_world_width) return false;
        // Past the art of this column, what the edge of the map cut goes on: its last row of cells
        // repeats. Above the world, anything that touches the edge, such as tree trunks. Below the art,
        // only solid ground, as a net or some logs would look wrong repeated, and only if the original
        // picture did not already show where it ends. A region's map can hold more than the world
        // shows, such as another part of a scene, so the world ends the art too.
        const int column = world_x / kCellSize;
        const int art_bottom = std::min(column_art_bottom(layer, column), g_world_height);
        const bool above = world_y < 0;
        const bool below = !above && art_bottom != 0 && world_y >= art_bottom && art_bottom >= picture_top + kNativeHeight;
        // Not above a layer the game moves on its own, as Mission 2's boss: when it falls the game moves it down, and its turret, on its top row, went on up
        // in a column over it.
        if (above && layer.moved_by_game) return false;
        if (above || below) {
            const int row = above ? 0 : art_bottom / kCellSize - 1;
            const int solid = cell_edge_pixels(bg, layer, column, row, below);
            if (above ? solid == 0 : solid < 16) return false;
            *out_entry = level_tile(layer, world_x >> 3, row * 2 + wrap(world_y >> 3, 2)) ^ flip;
            return true;
        }
        if (world_y >= g_world_height) return false;
    }
    *out_entry = level_tile(layer, world_x >> 3, world_y >> 3) ^ flip;
    return true;
}

int margin_tile(int bg, int hw_x, int screen_y, std::uint16_t* out_entry) {
    if (bg < 1 || bg > 3 || !g_layers[bg].active) return gba::kWsTilemapUnavailable;
    const Layer& layer = g_layers[bg];
    // The scroll as it is now, as the renderer takes the pixels inside each tile from it.
    const std::uint32_t scroll = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
    const int layer_y = unwrap_scroll(layer.y, g_io[scroll + 2u]);
    const int world_x = unwrap_scroll(layer.x, g_io[scroll]) + hw_x;
    return layer_entry(bg, layer, world_x, layer_y + screen_y, layer_y, out_entry) ? gba::kWsTilemapReplace : gba::kWsTilemapUnavailable;
}

// The box that says which card was found, 18 tiles by 4 of the HUD's layer, which stops the game until a button (0x0802A4A8): in the middle of the canvas, as it was in the middle of
// the GBA's screen, and not where the corner of the canvas leaves it.
constexpr std::uint32_t kCardsToTell = 0x0200CEC4u;
constexpr int kCardBoxLeft = 48, kCardBoxTop = 64, kCardBoxRight = 192, kCardBoxBottom = 96;
bool g_card_told = false;

bool in_card_box(int x, int y) { return x >= kCardBoxLeft && x < kCardBoxRight && y >= kCardBoxTop && y < kCardBoxBottom; }

int map_layer(int bg, int x, int y, int* source_x, int* source_y) {
    if (bg == 0) {
        if (g_card_told) {
            // What comes here is from the GBA's picture, whose place in the canvas goes with the camera.
            *source_x = x + g_native_left - (kWidth - kNativeWidth) / 2;
            *source_y = y + g_native_top - (kHeight - kNativeHeight) / 2;
            if (in_card_box(*source_x, *source_y)) return 1;
        }
        // The HUD keeps to the canvas's corner, whatever the picture's place inside the canvas, a little in from its edges. The rest of this layer, as the pause's window, goes with the soldier's picture.
        *source_x = x + g_native_left - g_hud_left;
        *source_y = y + g_native_top - g_hud_down;
        if (g_hud_panel_on && *source_x >= kHudPanelLeft && *source_y - g_hud_panel_down < kHudPanelBottom) *source_y -= g_hud_panel_down;
        const bool inside = *source_x >= 0 && *source_x < kNativeWidth && *source_y >= 0 && *source_y < kNativeHeight && !(g_card_told && in_card_box(*source_x, *source_y));
        // With the first player out, its sign takes the place of its HUD: see two_players.cpp.
        if ((g_hud_panel_gone || (g_game_hud_hidden && g_hud_panel_on)) && *source_x < kHudPanelRight && *source_y < kHudPanelBottom) return -1;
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

// OAM holds 9 bits of X, so a coordinate past the GBA's screen reads as negative. In the canvas
// those values mean something else: split the range where no sprite part can be.
int sprite_x(int raw_x, int* x) {
    if (!g_scrolling_world) return 0;
    *x = raw_x < 344 ? raw_x : raw_x - 512;
    return 1;
}

// OAM holds only 8 bits of Y, and the canvas with what can stick out of it is taller than 256 rows: a part just above
// the view reads the same as one at its bottom. So each part's whole Y is kept aside on the way to OAM, where the two
// frame-drawing functions work it out, through the game's list of sprites and its sort. Nothing here changes the game.
constexpr std::uint32_t kFrameParts = 0x03000C90u;  // The parts of the frame being drawn, 8 bytes each.
constexpr std::uint32_t kSpriteList = 0x03000D90u;  // All the parts of this step, 12 bytes each.
constexpr std::uint32_t kSpriteListSize = 12u;
constexpr std::uint32_t kSpriteListPlace = 10u;  // Place in the sorted order.
constexpr std::uint32_t kSpriteCount = 0x03000C80u;
constexpr std::uint32_t kSpritesBeingBuilt = 0x03000C88u;  // Says not to copy them to OAM yet.
constexpr std::uint32_t kAfterFirstDrawerLists = 0x080022A5u;

int g_part_y[32];
int g_listed_y[128];
int g_built_y[128];
int g_shown_y[128];

void keep_part_y(std::uint32_t part) {
    const std::uint32_t index = (part - kFrameParts) / 8u;
    if (index < std::size(g_part_y)) g_part_y[index] = static_cast<std::int16_t>(g_cpu.R[4]);
}

// All the parts of a step, past OAM's 128, with their whole tile and palette. The game's own list goes on for the first ones, and the renderer gets this one.
constexpr int kMostObjs = 1024;
constexpr std::uint32_t kLastInList = 126u;
struct ListedObj {
    std::uint32_t word0, word1;
    int y;
    std::uint16_t tile, palette, depth;
};
ListedObj g_listed_objs[kMostObjs];
int g_listed_count = 0;
gba::WsObj g_built_objs[kMostObjs], g_shown_objs[kMostObjs];
int g_built_count = 0, g_shown_count = 0;
std::uint32_t g_objs_left_out = 0u;
std::uint32_t g_draw_tile = 0u, g_draw_palette = 0u;
// For smooth motion (below): which actor drew each part, the actor being drawn just now, and each actor's first place of the step.
std::uint32_t g_listed_actor[kMostObjs], g_built_actor[kMostObjs], g_shown_actor[kMostObjs];
std::uint32_t g_drawing_actor = 0u;
struct Anchor {
    std::uint32_t actor;
    int x, y;
    int own_x = 0, own_y = 0;  // Its last move in the world, for the frames between two steps.
    int moved = 0;             // By how much its picture is to a side of that place, which x has, for one that goes by leaps: see picture_moved.
    bool leaps = false;
    std::uint32_t with = 0u;   // The actor it goes with, 0 for none: see picture_goes_with.
};
std::vector<Anchor> g_building_anchors, g_built_anchors, g_shown_anchors;
unsigned g_shown_generation = 0u;  // One more each time a step's sprites are shown.
int g_level_bg = 1;                // The background layer that is the level.

// Tiles and palettes past what OAM can say go aside, and the drawers go on as with tile and palette 0, so that what they add is what goes with this.
void frame_being_drawn(std::uint32_t) {
    const std::uint32_t sp = g_cpu.R[13];
    g_draw_palette = msa::read8(sp + 4u);
    g_draw_tile = msa::read16(sp + 8u);
    if (g_draw_palette >= 16u) msa::write32(sp + 4u, 0u);
    if (g_draw_tile >= 1024u) msa::write32(sp + 8u, 0u);
}

void step_starts_listing(std::uint32_t) {
    g_listed_count = 0;
    g_building_anchors.clear();
}

void first_drawer_placed(std::uint32_t) { keep_part_y(g_cpu.R[8]); }
void second_drawer_placed(std::uint32_t) { keep_part_y(g_cpu.R[12]); }

// 0x08002A80(the part's first and second word, ...): adds a part to the list, at the end.
void part_listed(std::uint32_t) {
    const std::uint32_t part = g_cpu.R[14] == kAfterFirstDrawerLists ? g_cpu.R[9] : msa::read32(g_cpu.R[13] + 0x40u);
    const std::uint32_t entry = msa::read8(kSpriteCount);
    if (part < std::size(g_part_y) && entry < std::size(g_listed_y)) g_listed_y[entry] = g_part_y[part];
    // The game's list says no at 128, and the drawer gives up the rest of its frame, so it never gets there.
    if (entry > kLastInList) msa::write32(kSpriteCount & ~3u, (msa::read32(kSpriteCount & ~3u) & ~0xFFu) | kLastInList);
    if (g_listed_count >= kMostObjs) {
        ++g_objs_left_out;
        return;
    }
    g_listed_actor[g_listed_count] = g_drawing_actor;
    ListedObj& listed = g_listed_objs[g_listed_count++];
    listed.word0 = g_cpu.R[0];
    listed.word1 = g_cpu.R[1];
    listed.y = part < std::size(g_part_y) ? g_part_y[part] : static_cast<int>(g_cpu.R[0] & 0xFFu);
    const std::uint32_t attr2 = g_cpu.R[1] & 0xFFFFu;
    listed.tile = static_cast<std::uint16_t>(g_draw_tile >= 1024u ? g_draw_tile + (attr2 & 0x3FFu) : attr2 & 0x3FFu);
    listed.palette = static_cast<std::uint16_t>(msa::lit_palette(g_drawing_actor, msa::tinted_palette(g_drawing_actor, g_draw_palette >= 16u ? g_draw_palette : attr2 >> 12)));
    listed.depth = static_cast<std::uint16_t>(g_cpu.R[3]);
}

// 0x080028E4: copies the sorted list to the buffer for OAM. Each entry goes where this says.
void list_sorted(std::uint32_t) {
    const int count = msa::read8(kSpriteCount);
    for (int entry = 0; entry < count && entry < static_cast<int>(std::size(g_listed_y)); ++entry) {
        const int place = static_cast<std::int8_t>(msa::read8(kSpriteList + entry * kSpriteListSize + kSpriteListPlace));
        const int slot = count - 1 - place;
        if (slot >= 0 && slot < static_cast<int>(std::size(g_built_y))) g_built_y[slot] = g_listed_y[entry];
    }
    // As the game sorts: by depth, the greatest in front, and of the same depth the last one in front.
    static int order[kMostObjs];
    for (int index = 0; index < g_listed_count; ++index) order[index] = index;
    std::stable_sort(order, order + g_listed_count, [](int a, int b) { return g_listed_objs[a].depth < g_listed_objs[b].depth; });
    for (int index = 0; index < g_listed_count; ++index) {
        const ListedObj& listed = g_listed_objs[order[g_listed_count - 1 - index]];
        g_built_objs[index] = {static_cast<std::uint16_t>(listed.word0), static_cast<std::uint16_t>(listed.word0 >> 16), static_cast<std::uint16_t>(listed.word1),
                               static_cast<std::int16_t>(listed.y), listed.tile, listed.palette};
        g_built_actor[index] = g_listed_actor[order[g_listed_count - 1 - index]];
    }
    g_built_count = g_listed_count;
    g_built_anchors = g_building_anchors;
}

// 0x08002B00: copies that buffer to OAM.
void sprites_shown(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(std::begin(g_built_y), std::end(g_built_y), std::begin(g_shown_y));
    std::copy(g_built_objs, g_built_objs + g_built_count, g_shown_objs);
    std::copy(g_built_actor, g_built_actor + g_built_count, g_shown_actor);
    g_shown_anchors = g_built_anchors;
    ++g_shown_generation;
    g_shown_count = g_built_count;
    // On a screen that does not scroll, as the boat's, OAM says it all unless the second one is there.
    bool past_oam = g_scrolling_world;
    for (int index = 0; index < g_shown_count && !past_oam; ++index) past_oam = g_shown_objs[index].tile >= 1024u || g_shown_objs[index].palette >= 16u;
    gba::g_ws_objs = past_oam ? g_shown_objs : nullptr;
    gba::g_ws_obj_count = g_shown_count;
}

int sprite_y(int index, std::uint16_t attr0, std::uint16_t, std::uint16_t, int* y) {
    if (!g_scrolling_world) return 0;
    const int raw_y = attr0 & 0xFFu;
    // The table only disagrees right after loading a saved state, until the next step.
    if ((g_shown_y[index] & 0xFF) == raw_y) *y = g_shown_y[index];
    else *y = raw_y < kHeight - g_native_top ? raw_y : raw_y - 256;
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

// What the game's camera can show now, with Y growing down. Each level has zones in the ROM (see tools/zones.py),
// and this points to x, y, width and height of the box the camera stays in, in the current one. Y grows up there,
// and the box goes down from y. Some boxes have a negative size.
constexpr std::uint32_t kCameraZone = 0x03002274u;

struct Seen {
    int left, right, top, bottom;
};

Seen seen_in_zone(int world_width, int world_height) {
    const std::uint32_t zone = msa::read32(kCameraZone);
    if (zone == 0u) return {0, world_width, 0, world_height};
    const int x = s16(zone), y = s16(zone + 2u);
    return {x, x + std::max(s16(zone + 4u), 0) + kNativeWidth, world_height - y - kNativeHeight,
            world_height - y + std::max(s16(zone + 6u), 0)};
}

// One room's zone shows more than its world says. The rest of what its map holds stays hidden.
int shown_width(int world_width, int world_height) {
    return world_width <= kNativeWidth ? world_width : std::max(world_width, seen_in_zone(world_width, world_height).right);
}

// Where the canvas goes sideways. It stays in the world, and shows no more than the camera's zone if that is
// wider than the canvas: worlds are as wide as their widest part, and past a zone there is often nothing.
int canvas_left_for(int camera_x, int world_width, int world_height) {
    if (world_width <= kWidth) return (world_width - kWidth) / 2;
    const Seen seen = seen_in_zone(world_width, world_height);
    if (seen.left == kBridgeFight && seen.right == kBridgeFight + kNativeWidth && msa::read32(kLayers + kLayerRegions) == kLongBridgeRegions) return kBridgeEnds - kWidth;
    const int low = std::min(seen.left, seen.right - kWidth), high = std::max(seen.left, seen.right - kWidth);
    return std::clamp(std::clamp(camera_x - kCenteredLeft, low, high), 0, world_width - kWidth);
}

// What the game's logic counts as on screen follows the canvas too: objects appear past its edges
// and bullets fly up to them. This is computed from the game's memory at each use, unlike what
// frame() keeps for drawing, so the game's behavior depends only on the game's own state. The canvas
// can be anywhere around the original picture vertically, so all of that counts as on screen.
// The boat at the start of the game is a scene, and its open landscape shows the reflection at the sides, so it stays as it was, with black around it. Art drawn on it takes that away.
bool stays_as_it_was(std::uint32_t regions) {
    return regions == kBoatSceneRegions && !msa::layer_painted(kBoatSceneRegions) && !msa::layer_painted(kBoatSceneBackRegions);
}

// World coordinates for logic have Y growing up from the bottom of the world.
struct LogicCanvas {
    int left, right, bottom, top;
};

bool logic_canvas(int camera_x, int camera_y, LogicCanvas* canvas) {
    for (std::uint32_t i = 0; i < 3u; ++i) {
        const std::uint32_t base = kLayers + i * kLayerSize;
        const int id = s16(base + kLayerId);
        if (id < 0 || id > 2 || msa::read16(base + kLayerRatioX) != 0x100u) continue;
        const int height = msa::read16(base + kLayerWorldHeight);
        const int width = shown_width(msa::read16(base + kLayerWorldWidth), height);
        if (width <= kNativeWidth || stays_as_it_was(msa::read32(base + kLayerRegions))) return false;
        canvas->left = canvas_left_for(camera_x, width, height);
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

// 0x0805B860(record): whether a map object appears now. It appears when its spot enters a box around the middle of the screen, 48 pixels past each side of the GBA's, unless
// the spot is already inside a smaller box, which is what keeps objects from appearing in view. On the game's first pass anything in the box appears.
//
// All that the levels' scripts place on the map, 1,076 records, counts in a group, mostly for the script to ask if it is still there. The box went by the GBA's
// screen for those, as one that appears earlier can be past where the camera stops for a fight that waits for its group, and out of reach that fight never ends.
// So they came out of nowhere, 8 pixels from the canvas's side, or inside of it where the canvas is held by a side of its zone, as on the way back. Going over
// every fight (logs/pop/danger2.py), only one of them can be left out of reach: a mortar soldier of Mission 3 part 9, 1920, that waits for the fight at 1604.
//
// The canvas can go to another place at once, as a fight ends and gives the camera's zone back, though what is drawn eases there. So where it was at the step
// before is kept, in memory that a state brings, and not worked out from the camera: what lies between the two would never have entered.
constexpr std::uint32_t kOutOfReach = 0x083D69B4u;
constexpr int kAppearsPast = 40, kAppearsOver = 36, kAppearsUnder = 30, kFloorUnder = 52, kMaggotsUnder = 40, kAppearsNear = 24;  // Past the canvas's sides. Further out, some go away by tests of their own as they appear, and do not come back.
constexpr std::uint32_t kKeptCanvas = 0x0203EB20u, kKeptCanvasMark = 0xB0CAu, kStepCounter = 0x03002B00u;  // A mark, the step, then left and bottom of this step's and of the one before.

void write_kept(std::uint32_t at, int value) { gbarecomp::active_bus()->write16(kKeptCanvas + at, static_cast<std::uint16_t>(value)); }

LogicCanvas canvas_at(int left, int bottom) { return {left, left + kWidth, bottom, bottom + kNativeHeight + 2 * kExtraRows}; }

// The canvas of the step before, once a step.
LogicCanvas canvas_before(const LogicCanvas& now) {
    const int step = msa::read16(kStepCounter);
    if (msa::read16(kKeptCanvas) != kKeptCanvasMark) {
        LogicCanvas last = now;
        logic_canvas(s16(kLastCameraX), s16(kLastCameraY), &last);
        write_kept(0u, static_cast<int>(kKeptCanvasMark));
        write_kept(4u, last.left), write_kept(6u, last.bottom);
        write_kept(8u, last.left), write_kept(0xAu, last.bottom);
        write_kept(2u, step - 1);
    }
    if (msa::read16(kKeptCanvas + 2u) != static_cast<std::uint32_t>(step)) {
        write_kept(8u, s16(kKeptCanvas + 4u)), write_kept(0xAu, s16(kKeptCanvas + 6u));
        write_kept(4u, now.left), write_kept(6u, now.bottom);
        write_kept(2u, step);
    }
    return canvas_at(s16(kKeptCanvas + 8u), s16(kKeptCanvas + 0xAu));
}

// Most soldiers have their spot 25 to 80 rows over the floor that they stand on from their first step. With the canvas coming down it is the floor that says if they are near
// enough, or they would be far under it, and gone by their own test with no coming back.
constexpr int kSpotOverFloor = 96, kSpotRow = 8, kLooseRockType = 0xB7, kLooseRockPast = 60;  // The rock is 64 wide from its spot on.

bool stands_on_floor(int type) { return (type >= 0x0B && type <= 0x31) || (type >= 0x36 && type <= 0x3A) || (type >= 0x71 && type <= 0x73) || type == 0xC6 || type == 0xC7; }

int floor_under_spot(int x, int y) {
    for (int down = 0; down <= kSpotOverFloor; down += kSpotRow) {
        if (msa::map_holds(x, y - down)) return y - down;
    }
    return y;
}

// A way out, which nobody sees. It is there from when the GBA had it, as some rooms count on that: one comes into them in the box of a way out that the GBA's picture was too
// far from, and with the canvas it was there by then and took the soldier on to another room, as from the Dungeon's part 32 to 39, which went on to 40 at once.
constexpr int kWayOutType = 0x70;

bool object_appears(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t record = cpu->R[0];
    if (msa::read16(record + 8u) == kWayOutType) return false;
    if (msa::rock_is_broken(record)) {
        cpu->R[0] = 0u;
        msa::guest_return(cpu);
        return true;
    }
    LogicCanvas now;
    if (!current_canvas(&now)) return false;
    const LogicCanvas last = canvas_before(now);
    const int x = s16(record + 4u), y = s16(record + 6u), type = msa::read16(record + 8u);
    const int past = record == kOutOfReach ? kAppearsNear : kAppearsPast, past_left = type == kLooseRockType ? kLooseRockPast : past;
    const auto inside = [x, y, type, past, past_left](const LogicCanvas& canvas) {
        if (x < canvas.left - past_left || x > canvas.right + past || y > canvas.top + kAppearsOver) return false;
        if (!stands_on_floor(type)) return y >= canvas.bottom - kAppearsUnder;
        const int under = canvas.bottom - (type == 0xC6 || type == 0xC7 ? kMaggotsUnder : kFloorUnder);
        return y >= under && (y - kSpotOverFloor >= under || floor_under_spot(x, y) >= under);
    };
    cpu->R[0] = inside(now) && (msa::read8(kFirstObjectPass) != 0u || !inside(last)) ? 1u : 0u;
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
//
// One of the map can appear 40 pixels past the canvas, so it goes by the canvas. One that counts in a group and is a fight's own, or walks out while the camera is
// held, goes where it went on the GBA, 24 past the canvas, or it could keep the fight waiting from out there.
constexpr std::uint32_t kZonesInUse = 0x03004434u, kZonesOfALock = 0x03002648u;
constexpr int kLeavesPast = 64, kOutOfCanvas = 8;

bool actor_far_away(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return false;
    const std::uint32_t actor = cpu->R[0], body = msa::read32(actor + kActorBody);
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    const auto moved = [body](std::uint32_t now, std::uint32_t before) {
        return static_cast<std::int32_t>(msa::read32(body + now)) - static_cast<std::int32_t>(msa::read32(body + before));
    };
    const int moved_x = moved(kBodyFixedX, kBodyLastX), moved_y = moved(kBodyFixedY, kBodyLastY);
    // least is how much it has to be going out, 0 for one that stands there.
    const auto past = [=](const LogicCanvas& limits, int least) -> bool {
        return (x < limits.left && moved_x <= -least) || (x > limits.right && moved_x >= least) || (y < limits.bottom && moved_y <= -least) || (y > limits.top && moved_y >= least);
    };
    bool far = past({canvas.left - kLeavesPast, canvas.right + kLeavesPast, canvas.bottom - kLeavesPast, canvas.top + kLeavesPast}, 0);
    const bool forced = msa::read8(actor + kActorForced) != 0u;
    if (!far && msa::read8(actor + kActorGroup) <= kLastGroup && (forced || msa::read32(kZonesInUse) == kZonesOfALock)) {
        const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
        far = past({std::min(camera_x - kLeavesPast, canvas.left - kOutOfCanvas), std::max(camera_x + kNativeWidth + kLeavesPast, canvas.right + kOutOfCanvas),
                    std::min(camera_y - kLeavesPast, canvas.bottom - kOutOfCanvas), std::max(camera_y + kNativeHeight + kLeavesPast, canvas.top + kOutOfCanvas)}, forced ? 0 : 1);
    }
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

// 0x0805D890(actor, position, size): the game finds what hits what with a grid around the screen, of
// 10 columns and 5 rows, in masks of which boxes touch each. This turns a box, x and y from the camera
// and width and height, into offsets of its first column and row and how many more it touches. Boxes
// outside x -32..287 and y 0..159 are left out of the grid, so nothing there can hit or be hit.
// The grid covers the canvas in any of its places, with 64-pixel cells instead of 32: they only
// choose which boxes to compare exactly, so this just compares a few more.
bool clip_hit_box(std::uint32_t, ArmCpuState* cpu) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return false;
    constexpr int kLeft = -160, kRight = 479, kBottom = -96, kTop = 223, kCell = 64, kOffset = 8;
    const std::uint32_t position = cpu->R[1], size = cpu->R[2];
    const int x = s16(position), y = s16(position + 2u);
    const int right = x + s16(size), top = y + s16(size + 2u);
    if (x > kRight || right < kLeft || y > kTop || top < kBottom) {
        cpu->R[0] = 1u;
    } else {
        const int column = (std::max(x, kLeft) - kLeft) / kCell, row = (std::max(y, kBottom) - kBottom) / kCell;
        const int last_column = (std::min(right, kRight) - kLeft) / kCell;
        const int last_row = (std::min(top, kTop) - kBottom) / kCell;
        msa::write32(position, static_cast<std::uint32_t>((column * kOffset) << 16 | row * kOffset));
        msa::write32(size, static_cast<std::uint32_t>((last_column - column) << 16 | (last_row - row)));
        cpu->R[0] = 0u;
    }
    msa::guest_return(cpu);
    return true;
}

// Past the sides of a room narrower than the canvas, what it shows is its reflection. Things can stand on that too,
// so that they can come in from out of view: 0x08000EC4(?, x, y), which reads the game's map, sees it reflected. The final
// battle of Mission 5 has walls in its outermost columns, which the GBA's screen never got to, so it skips those. Other rooms
// must not: the stairs at the end of Mission 5 part 10, for one, need their last column to get the player to the way out.
constexpr int kMapTile = 8;

int map_x(int x) {
    const int world = msa::read16(kLayers + kLayerWorldWidth);
    if (world >= kWidth || world <= kNativeWidth) return x;
    const int place = wrap(x, 2 * world);
    const int reflected = place < world ? place : 2 * world - 1 - place;
    if (msa::read32(kLayers + kLayerRegions) != kFinalBattleRegions) return reflected;
    return std::clamp(reflected, kMapTile, world - 1 - kMapTile);
}

void map_read(std::uint32_t) {
    g_cpu.R[1] = static_cast<std::uint32_t>(map_x(static_cast<std::int16_t>(g_cpu.R[1])));
}

// What the game's map says about a point, with Y growing up, as 0x08000EC4 reads it: 0 if nothing is there.
// In the first layer's chunks, a table has an entry for each column of 8-pixel tiles, which counts from
// that entry to the flags of the column's first tile.
std::uint16_t map_flags_at(int x, int y) {
    x = map_x(x);
    const int row = msa::read16(kLayers + kLayerWorldHeight) - 1 - y;
    for (std::uint32_t region = msa::read32(kLayers + kLayerRegions);; region += kRegionSize) {
        const std::uint32_t chunk = msa::read32(region + kRegionChunk);
        if (chunk == 0u) return 0u;
        const int x0 = s16(region), y0 = s16(region + 2u);
        if ((x >> 4) < x0 || (x >> 4) > s16(region + 4u) || (row >> 4) < y0 || (row >> 4) > s16(region + 6u)) continue;
        const std::uint32_t map = msa::read32(chunk + kChunkMapFlags);
        if (map == 0u) return 0u;
        const std::uint32_t column = map + static_cast<std::uint32_t>((x >> 3) - x0 * 2) * 2u;
        return msa::read16(column + static_cast<std::uint32_t>((row >> 3) - y0 * 2 + msa::read16(column)) * 2u);
    }
}

// Some enemies drop in: their script places them just over the GBA's screen, which the canvas shows, so they
// appeared in the air. They now start higher and fall from there, as far as the game's map has nothing they would
// land on. This is in the game's spawner (0x0802EE08), where r5 is the new actor, on placing it with
// 0x08009F20(body, parent, x, y). Only types seen falling are here: others, placed just as high, are fixed things.
constexpr std::uint32_t kSpawnerPlacesObject = 0x0802EEFDu;
constexpr int kDropsInFrom = 150;  // From the camera.

bool drops_in(int type) {
    switch (type) {
        case 0x0C: case 0x0F: case 0x10: case 0x11:  // Soldiers.
        case 0x28:             // Parachutists.
        case 0x5C: case 0xBF:
        case 0x72:             // Warriors with feathers, in Mission 3.
            return true;
        default:
            return false;
    }
}

void raise_drop(int x, int y, int height, int most) {
    if (height < kDropsInFrom || height >= kNativeHeight + kExtraRows) return;
    int raise = 0;
    while (raise < kExtraRows && y + raise + 8 <= most && map_flags_at(x, y + raise + 8) == 0u) raise += 8;
    g_cpu.R[3] += static_cast<std::uint32_t>(raise) << 16;
}

// Others walk in: a fight's script places them just past the side of the GBA's screen, which the canvas shows, so
// they appeared out of nowhere. They now start past the side of the canvas, as far as the ground goes on at the same
// height. If one has not come into view after a while, because its own rules wait for something, it goes back to where
// the script put it: see bring_back_walkers().
constexpr int kWalkerHalfWidth = 32;
constexpr int kTankHalfWidth = 56;
constexpr int kStepHeight = 12;
constexpr int kWalkersKept = 16;
constexpr std::uint64_t kWalkerPatience = 180u;  // Frames.

struct Walker {
    std::uint32_t actor;
    std::int32_t from_x;
    std::uint64_t since;
};

Walker g_walkers[kWalkersKept];

int walker_half_width(int type) {
    switch (type) {
        case 0x0C: case 0x10: case 0x11:  // Soldiers.
        case 0x1C: case 0x2D:
        case 0x71: case 0x72:             // Warriors with feathers, in Mission 3.
            return kWalkerHalfWidth;
        case 0x43: case 0x4E: case 0x55:  // Tanks and other machines.
            return kTankHalfWidth;
        default:
            return 0;
    }
}

// How far from x towards `to` the ground goes on, in steps of a map tile, while it stays below y: past that, what is placed
// at y would be under a ramp, and fall out of the world, as in Mission 5 part 11. Y grows up.
int walkable_until(int x, int y, int to) {
    const auto ground_under = [](int column, int from_y) {
        for (int below = 0; below < 64; below += 4) {
            if (map_flags_at(column, from_y - below) != 0u) return from_y - below;
        }
        return -1;
    };
    int ground = ground_under(x, y);
    if (ground < 0) return x;
    const int step = to > x ? kMapTile : -kMapTile;
    int reached = x;
    for (int column = x + step; step > 0 ? column <= to : column >= to; column += step) {
        const int next = ground_under(column, ground + kStepHeight);
        if (next < 0 || next > y || std::abs(next - ground) > kStepHeight) break;
        ground = next;
        reached = column;
    }
    return reached;
}

void move_walker_out(int type, std::uint32_t actor, int x, int y, const LogicCanvas& canvas) {
    const int half_width = walker_half_width(type);
    if (half_width == 0 || msa::read8(actor + kActorForced) == 0u) return;
    const int camera_x = s16(kCameraX);
    int to = x;
    if (x < camera_x && x + half_width > canvas.left) to = canvas.left - half_width;
    else if (x > camera_x + kNativeWidth && x - half_width < canvas.right) to = canvas.right + half_width;
    if (to == x) return;
    const int reached = walkable_until(x, y, to);
    if (reached == x) return;
    // A tank part of the way out still pops in, and Mission 1's stops moving on the ledge that would hold it.
    if (half_width == kTankHalfWidth && std::abs(to - reached) >= kMapTile) return;
    for (Walker& walker : g_walkers) {
        if (walker.actor != 0u) continue;
        walker = {actor, static_cast<std::int32_t>(g_cpu.R[2]), g_frame_count};
        g_cpu.R[2] += static_cast<std::uint32_t>(reached - x) << 16;
        return;
    }
}

void bring_back_walkers() {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) {
        for (Walker& walker : g_walkers) walker.actor = 0u;
        return;
    }
    for (Walker& walker : g_walkers) {
        if (walker.actor == 0u) continue;
        const std::uint32_t body = msa::read32(walker.actor + kActorBody);
        const int x = s16(body + kBodyX);
        if (msa::read32(walker.actor + kActorState) == kFreeActorState || (x >= canvas.left && x < canvas.right)) {
            walker.actor = 0u;
        } else if (g_frame_count - walker.since > kWalkerPatience) {
            msa::write32(body + kBodyLocalX, static_cast<std::uint32_t>(walker.from_x));
            msa::write32(body + kBodyFixedX, static_cast<std::uint32_t>(walker.from_x));
            walker.actor = 0u;
        }
    }
}

void place_object(std::uint32_t) {
    if (g_cpu.R[14] != kSpawnerPlacesObject) return;
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return;
    const std::uint32_t actor = g_cpu.R[5];
    const int type = msa::read16(actor + kActorType);
    const int x = static_cast<std::int32_t>(g_cpu.R[2]) >> 16, y = static_cast<std::int32_t>(g_cpu.R[3]) >> 16;
    const int height = y - s16(kCameraY);
    // Those of the map appear out of the view already. Higher than this, they go away by their own test.
    const bool in_view = msa::read8(actor + kActorForced) != 0u || msa::read8(kFirstObjectPass) != 0u;
    if (drops_in(type) && in_view) raise_drop(x, y, height, canvas.top + kAppearsOver);
    if (height < kDropsInFrom) move_walker_out(type, actor, x, y, canvas);
}

// The final boss's lasers go by fixed places in its room, for the GBA's screen. Those it scatters (0x0806FEA8) bounce at x 16
// and x 232, and those it sweeps to the sides (0x0806FC4C) go away past x -16 and x 256. They now go by the canvas. The game's tests
// are in the middle of a block, out of reach of a hook, so the position reads as a place inside them while they run,
// and goes back right after, in the block each one leads to.
constexpr std::int32_t kInsideLaserTests = 128 << 16;
constexpr int kLaserBounceMargin = 8;
constexpr int kLaserAwayMargin = 16;

std::uint32_t g_tested_laser = 0u;  // Its body, while the game tests it.
std::int32_t g_tested_laser_x = 0;

void laser_bounce_test(std::uint32_t) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return;
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kActorBody);
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(body + kBodyLocalX));
    g_tested_laser = body;
    g_tested_laser_x = std::clamp(x, (canvas.left + kLaserBounceMargin) * 65536, (canvas.right - kLaserBounceMargin) * 65536);
    // Past the limits of the canvas it is past the game's too: the game bounces it and places it at its own limit.
    if (x == g_tested_laser_x) msa::write32(body + kBodyLocalX, kInsideLaserTests);
}

void laser_away_test(std::uint32_t) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return;
    const std::uint32_t body = msa::read32(g_cpu.R[7] + kActorBody);
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(body + kBodyLocalX));
    if (x < (canvas.left - kLaserAwayMargin) * 65536 || x > (canvas.right + kLaserAwayMargin) * 65536) return;
    g_tested_laser = body;
    g_tested_laser_x = x;
    msa::write32(body + kBodyLocalX, kInsideLaserTests);
}

void laser_tested(std::uint32_t) {
    if (g_tested_laser == 0u) return;
    msa::write32(g_tested_laser + kBodyLocalX, static_cast<std::uint32_t>(g_tested_laser_x));
    g_tested_laser = 0u;
}

// The gunner of Mission 5 part 15 (type 0x75) fires bullets in state 0x080553A9, which go away by a test of their own, 0x080553F8: over 255 from the camera
// sideways, 16 past the GBA's screen, read from the body's x in the world. The canvas goes on to 280, so they went away in plain view, and never reached who
// stood at its right edge. They now go away 16 past the canvas. As with the lasers, no hook reaches the test, so the x reads as the camera's from the start of
// the function, and goes back at the start of each of the two blocks it leads to.
constexpr std::uint32_t kGunnerBulletTest = 0x080553F8u, kGunnerBulletGone = 0x08055422u, kGunnerBulletStays = 0x08055438u;
constexpr int kGunnerBulletReach = 255, kGunnerBulletPastView = 16;
std::uint32_t g_tested_bullet = 0u;
std::int32_t g_tested_bullet_x = 0;

void gunner_bullet_test(std::uint32_t) {
    LogicCanvas canvas;
    if (!current_canvas(&canvas)) return;
    const std::uint32_t body = msa::read32(g_cpu.R[0] + kActorBody);
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(body + kBodyFixedX));
    const std::int32_t camera = static_cast<std::int32_t>(msa::read32(kCameraFixedX));
    if (((x - camera) >> 16) <= kGunnerBulletReach || (x >> 16) > canvas.right + kGunnerBulletPastView) return;
    g_tested_bullet = body;
    g_tested_bullet_x = x;
    msa::write32(body + kBodyFixedX, static_cast<std::uint32_t>(camera));
}

void gunner_bullet_tested(std::uint32_t) {
    if (g_tested_bullet == 0u) return;
    msa::write32(g_tested_bullet + kBodyFixedX, static_cast<std::uint32_t>(g_tested_bullet_x));
    g_tested_bullet = 0u;
}

// The game's logic adds one to this counter each time it runs, every other frame. Then 0x0800092C writes
// the scroll registers, right after the sprites, so the next frame shows that step. While the game is
// paused it writes them every frame, with nothing new.
constexpr std::uint32_t kLogicSteps = 0x03002B00u;
constexpr std::uint32_t kAfterScrollWritten = 0x08000442u;  // The return from it, in 0x080003F8.
constexpr std::uint32_t kAfterScrollXWritten = 0x08000974u;  // Inside it, for each layer.
constexpr std::uint32_t kAfterScrollYWritten = 0x0800099Au;

void place_view();

// 0x0800092C, on entering it. The logic moved on before this, and the map on screen only now has what it did.
void map_updated(std::uint32_t) {
    for (int i = 0; i < kAnimatedMax; ++i) {
        g_animated_frames[i] = msa::read32(kAnimatedAreas + static_cast<std::uint32_t>(i) * kAnimatedSize + kAnimatedFrame);
    }
}

int scan_line() {
    return gbarecomp::active_bus()->io().read8(gba::IoReg::VCOUNT);
}

void scroll_written(std::uint32_t) {
    static std::uint16_t last_step = 0u;
    const std::uint16_t step = msa::read16(kLogicSteps);
    g_new_step = step != last_step;
    last_step = step;
    // Past the first line, the rows around the picture are drawn: the canvas moves on the next frame instead.
    if (g_io != nullptr && scan_line() == 0) place_view();
}

// The game writes the scroll in the vertical blank, before frame(). When it has a lot to do, as when a camera move
// brings in new rows of the map, it writes it after frame(), with the frame being drawn. The picture has to be placed
// for each new value at once, or all of it jumps for a frame by what the camera moved. Between writes the canvas
// stays where it is, which keeps the world in the same place wherever the first lines are in that.
void scroll_part_written(std::uint32_t) {
    if (g_io == nullptr || scan_line() >= kNativeHeight) return;
    const bool new_step = g_new_step;
    g_new_step = false;
    place_view();
    g_new_step = new_step;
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
    // Who the view has left out has no walls: it has to be able to get back, or go elsewhere.
    if (msa::read8(kMoveFreeX) == 0u && !msa::left_out_moves(msa::read32(kMoveArea + kMoveActor))) {
        // A room narrower than the canvas goes on past its sides as a reflection, for the game's map too (map_x).
        limited |= limit_move(x, moved_x, static_cast<std::int32_t>(msa::read32(kCameraFixedX)),
                              canvas.left + s16(kPlayerMoveBox) - s16(kCameraX), kWidth - 2 * s16(kPlayerMoveBox));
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
            if (sprite_clip(pc, original, value)) return 1;
            return msa::other_immediate(pc, original, value);
    }
}

// Where the canvas goes vertically. A jump moves the game's camera, but the canvas has rows to spare
// for that: it stays still and the original picture moves inside it. It follows the ground the player
// stands on and goes down with a fall, speeding up and slowing down on its own instead of taking
// the game's camera's steps, so a long fall does not start with a jerk. It only moves with the camera
// outright when the picture would otherwise leave it.
//
// It moves only on frames that show a new step of the game. Sprites move then, so moving the canvas in
// between would shake them against it by as much as it moved.
//
// A world is as tall as its tallest part, so often nothing was drawn below the columns in view. The
// canvas then rises until its bottom edge meets the art: above the world there is still the far layer.
int next_canvas_top(int camera_y, int canvas_left, int world_height, const Layer& level, bool has_far_layer,
                    bool new_world, bool new_step) {
    int art_bottom = 0;
    for (int x = canvas_left; x < canvas_left + kWidth + kCellSize; x += kCellSize)
        art_bottom = std::max(art_bottom, column_art_bottom(level, std::min(x, canvas_left + kWidth - 1) / kCellSize));
    if (art_bottom == 0 || art_bottom > world_height) art_bottom = world_height;
    const Seen seen = seen_in_zone(g_world_width, world_height);
    // Past the deep part of Mission 2 part 1, the art ahead ends where the game's camera stops. With the deep columns
    // still in view, the canvas would go on below that and leave the platforms ahead hanging over nothing.
    if (level.regions == kForestRegions && seen.bottom == kForestAheadBottom) art_bottom = seen.bottom;
    int max_top = art_bottom - kHeight;
    if (max_top < 0 && !has_far_layer) max_top = std::min(0, (world_height - kHeight) / 2);
    int min_top = std::min(0, max_top);
    // As sideways: no more than the camera's zone shows, if that is taller than the canvas.
    if (seen.bottom - seen.top >= kHeight) {
        max_top = std::min(max_top, seen.bottom - kHeight);
        min_top = std::min(std::max(min_top, seen.top), max_top);
    }
    g_top_min = min_top;
    g_top_max = max_top;

    const int centered = camera_y - kCenteredTop;
    std::uint32_t followed = 0u, also = 0u;
    msa::followed_soldiers(&followed, &also);
    g_top_next_b = kNoLimit;
    if (new_world) {
        g_ground_top = centered;
        g_top_next_a = g_ground_top;
    } else if (msa::is_under_water()) {
        // Nobody stands there: up and down with the game's camera, which goes with whoever swims.
        g_ground_top = centered;
        g_top_next_a = -kNoLimit;
    } else if (also != 0u) {
        // Two: by the ground of the lower one, as for one, and higher if the other one would not be seen.
        const int one = world_height - msa::soldier_ground(0), other = world_height - msa::soldier_ground(1);
        g_top_next_a = std::max(one, other) - kPlayerRow;
        g_top_next_b = std::min(one, other) - kUpperFeetRow;
        g_ground_top = std::min(std::max(g_top_next_a, centered), g_top_next_b);
    } else if (followed != 0u && (msa::read8(followed + kActorFlip) & kOnGround) != 0u) {
        const int feet = world_height - s16(msa::read32(followed + kActorBody) + kBodyY);
        g_top_next_a = feet - kPlayerRow;
        g_ground_top = std::max(g_top_next_a, centered);
    } else {
        g_ground_top = std::max(g_ground_top, centered);  // Down with a fall, but not up with a jump.
        g_top_next_a = g_ground_top;
    }
    const int wanted = std::clamp(g_ground_top, min_top, max_top) * kTopUnit;
    g_top_wanted = wanted;

    if (new_world) {
        g_top_position = wanted;
        g_top_speed = 0;
    } else if (new_step) {
        // Only starting is limited: slowing down follows the distance left, so it ends softly.
        const int distance = wanted - g_top_position;
        const int speed = distance / kTopEaseSteps;
        const bool slowing = (speed >= 0) == (g_top_speed >= 0) && std::abs(speed) < std::abs(g_top_speed);
        g_top_speed = slowing ? speed : g_top_speed + std::clamp(speed - g_top_speed, -kTopAcceleration, kTopAcceleration);
        g_top_position += g_top_speed;
        if ((distance >= 0) != (wanted - g_top_position >= 0)) {  // Went past it.
            g_top_position = wanted;
            g_top_speed = 0;
        }
    }
    const int highest = (camera_y - kExtraRows) * kTopUnit, lowest = camera_y * kTopUnit;
    if (g_top_position < highest) {
        g_top_position = highest;
        g_top_speed = std::max(g_top_speed, 0);
    } else if (g_top_position > lowest) {
        g_top_position = lowest;
        g_top_speed = std::min(g_top_speed, 0);
    }
    return (g_top_position + kTopUnit / 2) >> 4;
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

// Where a far layer starts up and down for a canvas at some row of the world.
int far_layer_start_y(const Layer& layer, std::uint32_t base, int canvas_top) {
    const int layer_height = msa::read16(base + kLayerWorldHeight);
    // The back of the final battle of Mission 5 stays still, at the player's request.
    if (layer.regions == kFinalBattleBackRegions) return (layer_height - kHeight) / 2;
    return far_layer_start(canvas_top, kHeight, g_world_height, layer_height, msa::read16(base + kLayerRatioY), kCenteredTop);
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
        if (!layer.active || (!layer.parallax && !layer.far_up_and_down)) continue;
        const int ratio_x = msa::read16(base + kLayerRatioX), ratio_y = msa::read16(base + kLayerRatioY);
        layer.shift_x = g_native_left - ((camera_x * ratio_x) >> 8) +
                        far_layer_start(camera_x - g_native_left, kWidth, g_world_width,
                                        msa::read16(base + kLayerWorldWidth), ratio_x, kCenteredLeft);
        layer.shift_y = g_native_top - ((camera_y * ratio_y) >> 8) + far_layer_start_y(layer, base, g_canvas_top);
        if (layer.shift_x != 0 || layer.shift_y != 0) mapped |= 1u << (id + 1);
    }
    gba::g_ws_bg_xy_provider_layers = mapped;
}

void place_view() {
    const auto io16 = [](std::uint32_t offset) {
        return static_cast<std::uint16_t>(g_io[offset] | (g_io[offset + 1u] << 8));
    };
    const std::uint16_t dispcnt = io16(0x00u);
    bool has_world = false, has_far_layer = false;
    const Layer* level = nullptr;
    int camera_x = 0, camera_y = 0, picture_x = 0, world_width = 0, world_height = 0;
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
        const bool follows_camera = msa::read16(base + kLayerRatioX) == 0x100u;
        // The game can also move a layer on its own. If its map is wider than the world, it loops, as the
        // sky of the air battle does, so past the map it goes on as a far layer does. Others, such as an
        // airship in the background or a boss, end where they end.
        const bool loops = s16(base + kLayerOffsetX) != 0 &&
                           (layer.cell_x1 + 1) * kCellSize > msa::read16(base + kLayerWorldWidth);
        layer.parallax = !follows_camera || loops;
        layer.far_up_and_down = follows_camera && msa::read16(base + kLayerRatioY) != 0x100u;
        layer.moved_by_game = msa::read32(base + kLayerOffsetX) != 0u || msa::read32(base + kLayerOffsetX + 4u) != 0u;
        layer.index = static_cast<int>(i);
        const std::uint32_t scroll = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
        layer.x = unwrap_scroll(s16(base + kLayerX), io16(scroll) & 0xFFu);
        layer.y = unwrap_scroll(s16(base + kLayerY), io16(scroll + 2u) & 0xFFu);
        has_far_layer = has_far_layer || !follows_camera;
        if (!has_world && follows_camera) {
            has_world = true;
            level = &layer;
            g_level_bg = bg;
            camera_x = layer.x;
            camera_y = layer.y;
            // The picture does not move with a layer that the game moves on its own: sprites go by the camera.
            picture_x = loops ? s16(kCameraX) : camera_x;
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
                     static_cast<unsigned long long>(g_frame_count), world_width, world_height, camera_x, camera_y);
        for (int bg = 1; bg < 4; ++bg) {
            const Layer& layer = g_layers[bg];
            if (layer.active)
                std::fprintf(stderr, "[view]   BG%d cells x %d..%d y %d..%d parallax=%d regions=%08X\n", bg, layer.cell_x0,
                             layer.cell_x1, layer.cell_y0, layer.cell_y1, layer.parallax ? 1 : 0, layer.regions);
        }
    }
    world_width = shown_width(world_width, world_height);
    g_world_width = world_width;
    g_world_height = world_height;
    // Menus have nothing to show around the original picture: black around them.
    g_scrolling_world = has_world && world_width > kNativeWidth && !stays_as_it_was(level->regions);
    gba::g_ws_pillarbox = g_scrolling_world || g_canvas_open ? 0 : 1;
    gba::g_ws_bg_xy_provider = g_scrolling_world ? map_layer : nullptr;
    if (g_scrolling_world) {
        // The picture stays inside the canvas, also when an earthquake takes it out of the world. A new
        // zone can change where the canvas goes at once, so it glides there.
        const int wanted = std::clamp(canvas_left_for(picture_x, world_width, world_height) - picture_x, kNativeWidth - kWidth, 0);
        g_picture_x = picture_x;
        if (new_world) g_left_offset = wanted;
        else if (g_new_step) g_left_offset += std::clamp(wanted - g_left_offset, -kLeftStep, kLeftStep);
        const int canvas_left = camera_x + g_left_offset;
        g_canvas_left = canvas_left;
        g_level_x = camera_x;
        g_level_y = camera_y;
        // The boat's scene only gets here with art, whose sky goes on above the world: the canvas shows that, and ends where the sea ends, rather than repeat its last row.
        g_canvas_top = next_canvas_top(camera_y, canvas_left, world_height, *level, has_far_layer || level->regions == kBoatSceneRegions, new_world, g_new_step);
        g_native_left = camera_x - canvas_left;
        g_native_top = camera_y - g_canvas_top;
        place_far_layers(camera_x, camera_y);
    } else {
        g_native_left = kCenteredLeft;
        g_native_top = kCenteredTop;
    }
    gba::g_ws_native_view_left = g_native_left;
    gba::g_ws_native_view_top = g_native_top;
    g_new_step = false;
}

// They can change as the game runs, in the options menu.
void read_hud_settings() {
    const auto hud_setting = [](const char* key, int* value, int most) {
        const std::string text = msa::setting(key);
        if (!text.empty()) *value = std::clamp(std::atoi(text.c_str()), 0, most);
    };
    hud_setting("hud.down", &g_hud_down, kExtraRows);
    hud_setting("hud.panel_down", &g_hud_panel_down, kExtraRows);
    hud_setting("hud.left", &g_hud_left, kWidth - kNativeWidth);
    g_hud_settings_seen = msa::settings_version();
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    if (g_hud_settings_seen != msa::settings_version()) read_hud_settings();
    g_io = info.io;
    g_frame_count = info.frame_count;
    place_view();
    g_hud_panel_on = (msa::read16(kHudPanelCorner) & 0x3FFu) == kHudPanelCornerTile;
    g_card_told = msa::read16(kCardsToTell) != 0u;
    g_hud_panel_gone = g_hud_panel_on && (msa::first_is_out() || msa::pick_on(0));
    bring_back_walkers();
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

// ----- Smooth motion (feature smooth_motion, live, off as it comes). The game's logic makes a step every two frames, and the second frame shows
// the same picture again. With this on, that second frame is drawn anew with everything half a step further on, and on a screen faster than the
// game each refresh between two frames gets a picture of its own, a part of the step further on by when it shows: 1/6, 2/6 and on at 180 Hz
// (patches/0023-presents-at-the-screens-rate.patch). Each goes by the motion of the last step:
// each actor's sprites by how far that actor moved on the canvas, the layers by how far they moved, and what has no actor, as effects drawn in the
// world, with the level. Nothing of the game changes: only that picture. The same pictures of the game, at whole pixels, as 3 pixels a step make 2
// and then 1. Something that stops or turns in that step shows half a step past where it stops, for that one frame. A move of more than
// kMostMove pixels is a jump, as a new part or a soldier coming back, and is left where it is; the HUD and what is drawn on the canvas stay.
// The host asks at each present (g_runtime_between_begin, patches/0020-frames-between-steps.patch) for the IO page to draw that frame with: the
// game's with the layers' scroll moved, which the renderer adds to the far layers' places too, while the sprites' list is moved here, and put back
// when it is drawn.
constexpr int kMostMove = 24;
constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
bool g_smooth_on = false;

// Each actor's first place it draws at in a step, from the camera, as 0x080026DC gets it (r1, r2), with the actor in r8 when an actor draws.
bool note_drawer(std::uint32_t, ArmCpuState* cpu) {
    const bool by_actor = cpu->R[14] == kAfterActorDrawn || cpu->R[14] == kAfterActorDrawnFromSet;
    g_drawing_actor = by_actor ? cpu->R[8] : 0u;
    if (by_actor && std::none_of(g_building_anchors.begin(), g_building_anchors.end(), [&](const Anchor& anchor) { return anchor.actor == cpu->R[8]; }))
        g_building_anchors.push_back({cpu->R[8], static_cast<int>(static_cast<std::int32_t>(cpu->R[1])), static_cast<int>(static_cast<std::int32_t>(cpu->R[2]))});
    return false;
}

// What the picture of a step had, kept at the present that first shows it.
struct Moment {
    unsigned generation = ~0u, frame = 0u;  // frame: the frame of the game that first showed it, by g_frames_shown.
    std::uint16_t step = 0u;
    int native_left = 0, native_top = 0, level_bg = 1;
    int canvas_top = 0, left_offset = 0, picture_x = 0;  // The canvas's own glide, which view.cpp knows the next step of.
    // The game's camera in 16.16, Y up, in this step and the ones before it, of which camera_known are known, and its row as the view has it.
    std::int32_t camera_x[4] = {}, camera_y[4] = {};
    int camera_known = 0, camera_top = 0;
    int scroll_x[4] = {}, scroll_y[4] = {}, shift_x[4] = {}, shift_y[4] = {};
    int far_x[4] = {}, far_y[4] = {};  // Where a far layer starts for this step's canvas.
    std::vector<Anchor> anchors;
};
Moment g_now, g_before;
unsigned g_presents = 0u, g_frames_shown = 0u;  // Pictures asked for, and of those the frames of the game.
std::uint8_t g_between_io[0x400];
gba::WsObj g_between_objs[kMostObjs];
const gba::WsObj* g_kept_objs = nullptr;
const std::uint8_t* g_kept_io = nullptr;
int g_between_dx = 0, g_between_dy = 0;
bool g_between_drawn = false;
std::uint32_t g_between_part = 0u;
std::vector<Anchor> g_between_moves;  // Of each actor, for pictures drawn by rows in place of its frames.

std::uint16_t io16_of(const std::uint8_t* io, std::uint32_t offset) { return static_cast<std::uint16_t>(io[offset] | (io[offset + 1u] << 8)); }

// Where a far layer starts for a canvas at some place, as place_far_layers has it.
bool is_far(int bg) { return g_layers[bg].active && (g_layers[bg].parallax || g_layers[bg].far_up_and_down); }

void far_place(int bg, int canvas_left, int canvas_top, int* x, int* y) {
    const Layer& layer = g_layers[bg];
    const std::uint32_t base = kLayers + static_cast<std::uint32_t>(layer.index) * kLayerSize;
    *x = far_layer_start(canvas_left, kWidth, g_world_width, msa::read16(base + kLayerWorldWidth), msa::read16(base + kLayerRatioX), kCenteredLeft);
    *y = far_layer_start_y(layer, base, canvas_top);
}

const Anchor* anchor_of(const std::vector<Anchor>& anchors, std::uint32_t actor) {
    for (const Anchor& anchor : anchors)
        if (anchor.actor == actor) return &anchor;
    return nullptr;
}

// What hovers, or goes slower than a pixel a step, moves one pixel and stands still for some steps, or goes back: taken as going on, it went two and came back, and shook
// (the player's bug mark of 2026-12-24, a helicopter over them).
bool goes_by_pixels(int last, int before) { return std::abs(last) == 1 && last * before <= 0; }

void keep_moment(Moment& moment, const std::uint8_t* io) {
    moment.generation = g_shown_generation;
    moment.frame = g_frames_shown;
    moment.step = msa::read16(kLogicSteps);
    moment.native_left = g_native_left;
    moment.native_top = g_native_top;
    moment.level_bg = g_level_bg;
    moment.canvas_top = g_canvas_top;
    moment.left_offset = g_left_offset;
    moment.picture_x = g_picture_x;
    moment.camera_x[0] = static_cast<std::int32_t>(msa::read32(kCameraFixedX));
    moment.camera_y[0] = static_cast<std::int32_t>(msa::read32(kCameraFixedY));
    moment.camera_top = g_level_y;
    for (int bg = 1; bg < 4; ++bg) {
        moment.scroll_x[bg] = io16_of(io, 0x10u + static_cast<std::uint32_t>(bg) * 4u) & 0x1FF;
        moment.scroll_y[bg] = io16_of(io, 0x12u + static_cast<std::uint32_t>(bg) * 4u) & 0x1FF;
        moment.shift_x[bg] = g_layers[bg].shift_x;
        moment.shift_y[bg] = g_layers[bg].shift_y;
        if (is_far(bg)) far_place(bg, g_canvas_left, g_canvas_top, &moment.far_x[bg], &moment.far_y[bg]);
    }
    moment.anchors = g_shown_anchors;
}

// A move of a layer's scroll, which goes round its map of 256.
int wrapped(int difference) {
    difference &= 0xFF;
    return difference >= 0x80 ? difference - 0x100 : difference;
}

// The game's camera up and down, 0x0800879C, moves half of how far its points are past where it wants them, in 16.16, each step (read from the
// ROM): so with the points going on as they went, its next move is (3 * its last - the one before) / 2, which is exact for points that stand
// still (it slows down by halves) or move steadily. Its place, Y up, is at kCameraFixedY.

int next_camera_top() {
    const int last_top_move = g_now.camera_top - g_before.camera_top;
    const std::int64_t now = g_now.camera_y[0], before = g_now.camera_y[1];
    // The view's row goes down as the camera goes up. If it did not go by the camera (an earthquake moves the layer), the last move goes on.
    if (last_top_move != -static_cast<int>((now >> 16) - (before >> 16))) return g_now.camera_top + last_top_move;
    const std::int64_t last = now - before, one_before = g_now.camera_known >= 3 ? before - g_now.camera_y[2] : last;
    const std::int64_t next = now + (3 * last - one_before) / 2;
    return g_now.camera_top - static_cast<int>((next >> 16) - (now >> 16));
}

// Sideways, 0x080086B0 (read from the ROM) goes by a speed that each step goes half the way to an eighth of how far the points are past where it
// wants them (kept at 0x0300223C, and no more than 0x03002244). From the last three speeds, how far the points were in the last two steps, and
// with them going on as they went, the next speed. Exact for points that move steadily, and near it as the camera stops. The picture's next move.
int next_camera_x_move(int last_picture_move) {
    const std::int64_t now = g_now.camera_x[0];
    if (g_now.camera_known < 4 || last_picture_move != static_cast<int>((now >> 16) - (std::int64_t(g_now.camera_x[1]) >> 16)))
        return last_picture_move;
    const std::int64_t v0 = now - g_now.camera_x[1], v1 = std::int64_t(g_now.camera_x[1]) - g_now.camera_x[2],
                       v2 = std::int64_t(g_now.camera_x[2]) - g_now.camera_x[3];
    // An eighth of how far, in this step and the one before: speed = (speed before + eighth) / 2. The camera had moved by the speed of its step.
    const std::int64_t eighth = 2 * v0 - v1, eighth_before = 2 * v1 - v2;
    std::int64_t eighth_next = 2 * eighth - eighth_before + (v1 - v0) / 8;
    const std::int64_t most = static_cast<std::int32_t>(msa::read32(0x03002244u));
    if (most > 0) eighth_next = std::clamp(eighth_next, -most, most);
    const std::int64_t next = now + (v0 + eighth_next) / 2;
    return static_cast<int>((next >> 16) - (now >> 16));
}

// The canvas's next step, by its own rules, as next_canvas_top will make it with the camera at that row: where it glides to, how fast, and where
// the picture holds it. So a glide that slows down to stop is not taken on past its end.
int next_canvas_top_move(int camera_top) {
    const int ground = std::min(std::max(g_top_next_a, camera_top - kCenteredTop), g_top_next_b);
    const int wanted = std::clamp(ground, g_top_min, g_top_max) * kTopUnit;
    const int distance = wanted - g_top_position;
    const int speed = distance / kTopEaseSteps;
    const bool slowing = (speed >= 0) == (g_top_speed >= 0) && std::abs(speed) < std::abs(g_top_speed);
    const int next_speed = slowing ? speed : g_top_speed + std::clamp(speed - g_top_speed, -kTopAcceleration, kTopAcceleration);
    int next = g_top_position + next_speed;
    if ((distance >= 0) != (wanted - next >= 0)) next = wanted;
    next = std::clamp(next, (camera_top - kExtraRows) * kTopUnit, camera_top * kTopUnit);
    return ((next + kTopUnit / 2) >> 4) - g_canvas_top;
}

// Sideways the canvas goes from the picture by an offset, which glides to where canvas_left_for wants the canvas for the picture's place: so for the
// next step, the picture's next place.
int next_left_offset_move(int picture_dx) {
    const int picture_x = g_picture_x + picture_dx;
    const int wanted = std::clamp(canvas_left_for(picture_x, g_world_width, g_world_height) - picture_x, kNativeWidth - kWidth, 0);
    return std::clamp(wanted - g_left_offset, -kLeftStep, kLeftStep);
}

// A part of a move, in 65536ths, the same for all that moved as much, so that what moves together keeps together. Sideways a half rounds away
// from 0, 3 is 2 and -3 is -2: the camera goes 3 and 4 by turns as a soldier walks, and that keeps its frames even. Up and down towards 0, 3 is 1:
// a move of 1 is often the last of one (the camera stopping, the top of a jump), and shown a frame early it would go back at the next.
int part_of(int move, std::uint32_t part) {
    const std::int64_t whole = (static_cast<std::int64_t>(std::abs(move)) * part + 32768) >> 16;
    return move >= 0 ? static_cast<int>(whole) : -static_cast<int>(whole);
}

int part_up_and_down(int move, std::uint32_t part) {
    const std::int64_t whole = (static_cast<std::int64_t>(std::abs(move)) * part) >> 16;
    return move >= 0 ? static_cast<int>(whole) : -static_cast<int>(whole);
}

// MSA_SMOOTH_LOG=1 writes each present in a level: what it was, how far into the step in thousandths, the step, the picture's place, each layer's
// scroll, the camera, and the level's move, and then where each far layer starts, less than 256.
void log_present(const char* what, const std::uint8_t* io, int dx, int dy, std::uint32_t part = 0u) {
    static const bool on = std::getenv("MSA_SMOOTH_LOG") != nullptr;
    if (!on || !g_scrolling_world) return;
    std::fprintf(stderr, "[smooth] %u %-8s %3u step %u gen %u native %d,%d scroll1 %d,%d scroll2 %d,%d camera %d,%d level %d,%d\n", g_presents, what,
                 static_cast<unsigned>((part * 1000u + 32768u) >> 16),
                 msa::read16(kLogicSteps), g_shown_generation, g_native_left, g_native_top, io16_of(io, 0x14u) & 0x1FF, io16_of(io, 0x16u) & 0x1FF,
                 io16_of(io, 0x18u) & 0x1FF, io16_of(io, 0x1Au) & 0x1FF, static_cast<std::int16_t>(msa::read16(0x0300443Au)), static_cast<std::int16_t>(msa::read16(0x0300443Eu)), dx, dy);
    for (int bg = 1; bg < 4; ++bg) {  // Where each far layer starts on the canvas.
        const std::uint32_t at = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
        if (is_far(bg))
            std::fprintf(stderr, "[smooth]   far %d at %d,%d\n", bg, ((io16_of(io, at) & 0xFF) - g_native_left + g_layers[bg].shift_x) & 0xFF,
                         ((io16_of(io, at + 2u) & 0xFF) - g_native_top + g_layers[bg].shift_y) & 0xFF);
    }
}

// How many pictures a second, `frame_rate` in [window], the options' Frame rate (interface.cpp), whose ORIGINAL is this feature off. With no
// line, one each refresh of the screen.
constexpr std::uint32_t kEveryRefresh = 100000u;
std::uint32_t g_frame_rate = 0u;
unsigned g_frame_rate_seen = ~0u;

void ask_pictures() {
    g_runtime_extra_presents = g_smooth_on ? (g_frame_rate != 0u ? g_frame_rate : kEveryRefresh) : 0u;
}

void read_frame_rate() {
    g_frame_rate_seen = msa::settings_version();
    const std::string text = msa::setting("window.frame_rate");
    g_frame_rate = text.empty() ? 0u : static_cast<std::uint32_t>(std::max(0, std::atoi(text.c_str())));
    ask_pictures();
}

const std::uint8_t* between_begin(const std::uint8_t* io) {
    if (g_frame_rate_seen != msa::settings_version()) read_frame_rate();
    const std::uint32_t sub = g_runtime_present_sub;
    const bool game_frame = sub == 0u;
    ++g_presents;
    if (game_frame) ++g_frames_shown;
    if (!g_smooth_on || !g_scrolling_world || gba::g_ws_objs != g_shown_objs) {
        if (game_frame) g_now.generation = ~0u;
        return nullptr;
    }
    // A new step's picture: kept, and shown as the game drew it.
    if (g_shown_generation != g_now.generation) {
        if (!game_frame) return nullptr;
        g_before = std::move(g_now);
        g_now = Moment{};
        keep_moment(g_now, io);
        const bool follows = g_before.generation != ~0u && static_cast<std::uint16_t>(g_now.step - g_before.step) == 1u;
        for (Anchor& now : g_now.anchors) {
            const Anchor* const before = follows ? anchor_of(g_before.anchors, now.actor) : nullptr;
            if (before == nullptr) continue;
            now.own_x = now.x - before->x + wrapped(g_now.scroll_x[g_now.level_bg] - g_before.scroll_x[g_now.level_bg]);
            now.own_y = now.y - before->y + wrapped(g_now.scroll_y[g_now.level_bg] - g_before.scroll_y[g_now.level_bg]);
        }
        g_now.camera_known = follows ? std::min(g_before.camera_known + 1, 4) : 1;
        for (int i = 1; i < 4; ++i) {
            g_now.camera_x[i] = g_before.camera_x[i - 1];
            g_now.camera_y[i] = g_before.camera_y[i - 1];
        }
        log_present("new", io, 0, 0);
        return nullptr;
    }
    // The same step again, in the frame that showed it or the next one, with the last two steps a step apart and two frames apart, as the
    // game goes. How far on: half a step for the frame the game repeats, and for a picture between two frames what it adds.
    const unsigned frames_on = g_frames_shown - g_now.frame;
    if (g_before.generation == ~0u || frames_on > 1u || g_before.frame + 2u != g_now.frame ||
        static_cast<std::uint16_t>(g_now.step - g_before.step) != 1u || g_before.level_bg != g_now.level_bg)
        return nullptr;
    // Rounded up, as a sixth is not a whole number of 65536ths: a hair under, 3 pixels by a sixth rounded to 0 and by a half to 2.
    const std::uint32_t part = (frames_on * 65536u + sub + 1u) / 2u;
    if (part == 0u || part >= 65536u) return nullptr;
    const int native_dx = g_now.native_left - g_before.native_left, native_dy = g_now.native_top - g_before.native_top;
    // Everything moved on the canvas less the canvas's own move: that part goes by its next move, which is known, and not by its last.
    const int canvas_dy_last = g_now.canvas_top - g_before.canvas_top, camera_top_next = next_camera_top(),
              canvas_dy_next = next_canvas_top_move(camera_top_next);
    const int picture_dx_last = g_now.picture_x - g_before.picture_x, picture_dx_next = next_camera_x_move(picture_dx_last);
    const int offset_dx_last = g_now.left_offset - g_before.left_offset, offset_dx_next = next_left_offset_move(picture_dx_next);
    const int fix_x = picture_dx_last + offset_dx_last - picture_dx_next - offset_dx_next, fix_y = canvas_dy_last - canvas_dy_next;
    static const bool log = std::getenv("MSA_SMOOTH_LOG") != nullptr;
    if (log)
        std::fprintf(stderr, "[smooth] canvas dy %d next %d top %d wanted %d speed %d camera %d next %d, offset dx %d next %d, picture dx %d next %d\n",
                     canvas_dy_last, canvas_dy_next, g_top_position, g_top_wanted, g_top_speed, g_now.camera_top, camera_top_next, offset_dx_last,
                     offset_dx_next, picture_dx_last, picture_dx_next);
    std::memcpy(g_between_io, io, sizeof(g_between_io));
    int level_dx = 0, level_dy = 0;
    // How far each layer's scroll moves: the game's map has what it wrote that much further on, and the renderer asks margin_tile past that, as the
    // game had not written there (a row of the ground showed on the picture's top row, the player's bug mark of 2026-12-09).
    int shift_x[4] = {}, shift_y[4] = {};
    for (int turn = 0; turn < 4; ++turn) {
        const int bg = turn == 0 ? g_now.level_bg : turn;  // The level first, as the far layers go by it.
        if (turn != 0 && bg == g_now.level_bg) continue;
        // How far the layer's art moved on the canvas in the last step, by its scroll.
        int dx = native_dx - wrapped(g_now.scroll_x[bg] - g_before.scroll_x[bg]);
        int dy = native_dy - wrapped(g_now.scroll_y[bg] - g_before.scroll_y[bg]);
        if (bg == g_now.level_bg || !is_far(bg)) {
            dx += fix_x;
            dy += fix_y;
            if (std::abs(dx) > kMostMove || std::abs(dy) > kMostMove) {
                if (bg == g_now.level_bg) return nullptr;  // The level jumped: nothing in between.
                dx = dy = 0;
            }
            dx = part_of(dx, part);
            dy = part_up_and_down(dy, part);
            if (bg == g_now.level_bg) level_dx = dx, level_dy = dy;
        } else {
            // A far layer goes where the canvas of this picture says, by the same sums as in a step (place_far_layers), so it never goes past where
            // the next step has it. By a part of its last move it did: it moves a pixel only every few steps, and went ahead of it and back
            // again as the camera moved (the player's bug mark of 2026-12-15). What the game adds to it, as the sky that loops, goes on by its part.
            int far_x = 0, far_y = 0;
            far_place(bg, g_canvas_left - level_dx, g_canvas_top - level_dy, &far_x, &far_y);
            dx += g_now.far_x[bg] - g_before.far_x[bg] - (g_now.shift_x[bg] - g_before.shift_x[bg]);
            dy += g_now.far_y[bg] - g_before.far_y[bg] - (g_now.shift_y[bg] - g_before.shift_y[bg]);
            if (std::abs(dx) > kMostMove || std::abs(dy) > kMostMove) dx = dy = 0;
            dx = part_of(dx, part) + g_now.far_x[bg] - far_x;
            dy = part_up_and_down(dy, part) + g_now.far_y[bg] - far_y;
        }
        shift_x[bg] = dx;
        shift_y[bg] = dy;
        // The renderer adds the scroll to a far layer's place too, so the scroll moves every layer.
        const std::uint32_t at = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
        const int x = (io16_of(io, at) - dx) & 0x1FF, y = (io16_of(io, at + 2u) - dy) & 0x1FF;
        g_between_io[at] = static_cast<std::uint8_t>(x);
        g_between_io[at + 1u] = static_cast<std::uint8_t>(x >> 8);
        g_between_io[at + 2u] = static_cast<std::uint8_t>(y);
        g_between_io[at + 3u] = static_cast<std::uint8_t>(y >> 8);
    }
    // Each sprite by its actor's move, or what has no actor in the world with the level. What is in front of the world, as the HUD, stays.
    g_between_moves.clear();
    for (const Anchor& own : g_now.anchors) {
        const Anchor* const other = own.with != 0u ? anchor_of(g_now.anchors, own.with) : nullptr;
        const Anchor& now = other != nullptr ? *other : own;
        const Anchor* const before = anchor_of(g_before.anchors, now.actor);
        if (before == nullptr) continue;
        int dx = now.x - before->x + native_dx + fix_x, dy = now.y - before->y + native_dy + fix_y;
        if (now.leaps || goes_by_pixels(now.own_x, before->own_x)) dx -= now.own_x;
        if (goes_by_pixels(now.own_y, before->own_y)) dy -= now.own_y;
        if (std::abs(dx) > kMostMove || std::abs(dy) > kMostMove) dx = dy = 0;
        g_between_moves.push_back({own.actor, part_of(dx, part), part_up_and_down(dy, part)});
    }
    for (int index = 0; index < g_shown_count; ++index) {
        gba::WsObj obj = g_shown_objs[index];
        const std::uint32_t actor = g_shown_actor[index];
        int dx = 0, dy = 0;
        const Anchor* const move = actor != 0u ? anchor_of(g_between_moves, actor) : nullptr;
        if (move != nullptr) {
            dx = move->x;
            dy = move->y;
        } else if ((obj.attr2 >> 10 & 3u) != 0u) {
            dx = level_dx;
            dy = level_dy;
        }
        obj.attr1 = static_cast<std::uint16_t>((obj.attr1 & ~0x1FFu) | ((obj.attr1 + dx) & 0x1FFu));
        obj.y = static_cast<std::int16_t>(obj.y + dy);
        g_between_objs[index] = obj;
    }
    g_kept_objs = gba::g_ws_objs;
    gba::g_ws_objs = g_between_objs;
    g_kept_io = g_io;
    g_io = g_between_io;
    g_between_dx = level_dx;
    g_between_dy = level_dy;
    g_between_part = part;
    for (int bg = 0; bg < 4; ++bg) {
        gba::g_ws_native_shift_x[bg] = shift_x[bg];
        gba::g_ws_native_shift_y[bg] = shift_y[bg];
    }
    g_between_drawn = true;
    log_present("between", io, level_dx, level_dy, part);
    return g_between_io;
}

void between_end() {
    if (!g_between_drawn) return;
    g_between_drawn = false;
    gba::g_ws_objs = g_kept_objs;
    g_io = g_kept_io;
    g_between_dx = g_between_dy = 0;
    g_between_part = 0u;
    for (int bg = 0; bg < 4; ++bg) gba::g_ws_native_shift_x[bg] = gba::g_ws_native_shift_y[bg] = 0;
}

void smooth_changed(bool on) {
    g_smooth_on = on;
    ask_pictures();
}

void smooth_install() {
    msa::replace("view_drawer_actor", kDrawFrame, note_drawer, true);
    g_runtime_between_begin = between_begin;
    g_runtime_between_end = between_end;
}

void install() {
    // Where the view has got to on its way, for a rewind to find it there.
    msa::keep("native_left", g_native_left);
    msa::keep("native_top", g_native_top);
    msa::keep("canvas_top", g_canvas_top);
    msa::keep("canvas_left", g_canvas_left);
    msa::keep("level_x", g_level_x);
    msa::keep("level_y", g_level_y);
    msa::keep("left_offset", g_left_offset);
    msa::keep("top_position", g_top_position);
    msa::keep("top_speed", g_top_speed);
    msa::keep("ground_top", g_ground_top);
    msa::keep("top_wanted", g_top_wanted);
    msa::keep("top_next_a", g_top_next_a);
    msa::keep("top_next_b", g_top_next_b);
    msa::keep("top_min", g_top_min);
    msa::keep("top_max", g_top_max);
    msa::keep("picture_x", g_picture_x);
    gba::g_ws_tilemap_provider = margin_tile;
    // margin_tile answers by the tile of the world under a place, and the world's tiles line up with the map's, as the scroll is the layer's
    // place: so the renderer asks it once a tile. Reflected rooms reflect at a whole tile, and a repeated row goes by whole cells.
    gba::g_ws_tilemap_tile_invariant = 1;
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
    msa::replace("view_hit_box", 0x0805D890u, clip_hit_box);
    msa::before(0x0800222Au, first_drawer_placed);
    msa::before(0x08002630u, second_drawer_placed);
    msa::before(0x08002A80u, part_listed);
    msa::before(0x080029B4u, step_starts_listing);
    msa::before(0x08001DD0u, frame_being_drawn);
    msa::before(0x080022CCu, frame_being_drawn);
    msa::before(0x080028E4u, list_sorted);
    msa::before(0x08002B00u, sprites_shown);
    msa::before(0x08009F20u, place_object);
    msa::before(0x08000EC4u, map_read);
    msa::before(0x0806FEA8u, laser_bounce_test);
    msa::before(0x0806FEE0u, laser_tested);  // It bounced.
    msa::before(0x0806FF98u, laser_tested);  // It did not.
    msa::before(0x0806FCC8u, laser_away_test);
    msa::before(0x0806FCECu, laser_tested);  // It goes away.
    msa::before(0x0806FCF8u, laser_tested);  // It goes on.
    msa::before(kGunnerBulletTest, gunner_bullet_test);
    msa::before(kGunnerBulletGone, gunner_bullet_tested);
    msa::before(kGunnerBulletStays, gunner_bullet_tested);
    msa::before(0x0800092Cu, map_updated);
    msa::before(kAfterScrollWritten, scroll_written);
    msa::before(kAfterScrollXWritten, scroll_part_written);
    msa::before(kAfterScrollYWritten, scroll_part_written);
}

}  // namespace

namespace msa {

bool view_layer_row(int bg, int y, ViewLayerRow* row) {
    if (bg < 1 || bg > 3 || !g_layers[bg].active || !g_scrolling_world || g_io == nullptr) return false;
    const Layer& layer = g_layers[bg];
    const bool placed = (gba::g_ws_bg_xy_provider_layers & (1u << bg)) != 0u;  // See place_far_layers.
    const std::uint32_t scroll = 0x10u + static_cast<std::uint32_t>(bg) * 4u;
    row->regions = layer.regions;
    row->x_at_zero = unwrap_scroll(layer.x, g_io[scroll]) + (placed ? layer.shift_x : 0);
    row->world_y = unwrap_scroll(layer.y, g_io[scroll + 2u]) + y + (placed ? layer.shift_y : 0);
    row->wrap_left = layer.cell_x0 * kCellSize;
    row->wrap_width = layer.parallax ? (layer.cell_x1 - layer.cell_x0 + 1) * kCellSize : 0;
    row->picture_top = unwrap_scroll(layer.y, g_io[scroll + 2u]);
    return true;
}

// The same questions as layer_entry asks, for the same answer.
bool view_repeated_row(int bg, int world_x, int world_y, int picture_top, int* source_y) {
    if (bg < 1 || bg > 3 || !g_layers[bg].active || g_io == nullptr) return false;
    const Layer& layer = g_layers[bg];
    if (layer.parallax) return false;
    if (g_scrolling_world && g_world_width < kWidth) {
        const int size = std::min(g_world_width, (layer.cell_x1 + 1) * kCellSize);
        const int place = wrap(world_x, 2 * size);
        world_x = place < size ? place : 2 * size - 1 - place;
    }
    if (world_x < 0 || world_x >= g_world_width) return false;
    const int column = world_x / kCellSize;
    const int art_bottom = std::min(column_art_bottom(layer, column), g_world_height);
    const bool above = world_y < 0;
    const bool below = !above && art_bottom != 0 && world_y >= art_bottom && art_bottom >= picture_top + kNativeHeight;
    if ((above && layer.moved_by_game) || (!above && !below)) return false;
    const int row = above ? 0 : art_bottom / kCellSize - 1;
    const int solid = cell_edge_pixels(bg, layer, column, row, below);
    if (above ? solid == 0 : solid < 16) return false;
    *source_y = row * kCellSize + wrap(world_y, kCellSize);
    return true;
}

std::uint16_t map_flags_at(int x, int y) {
    return ::map_flags_at(x, y);
}

// The shape 0x02 is a ceiling, solid only for what goes up or to the right (0x0800A750, the only shape with it): the sky of Mission 5's air battle has
// nothing else, a row of them over the whole level that keeps the plane from going higher, and the planes above it laid their shadows on the air (the
// player's bug mark of 2026-12-15). In other levels a row of them lies right over a floor. Of the slopes, 0xDC on, those with that same bit are
// ceilings too: they go on from 0x02 tiles, and over a slope they hid it from the shadows in the caves of Mission 3 (the mark of 2026-12-16).
// And the walls that only hold enemies, 0xC8 to 0xCB with 0x81 in the high byte, which nearly all levels have, up to the ceiling: one killed in the air
// against one stayed up there (the player's mark of 2026-12-16, in Mission 3).
bool map_holds(int x, int y) {
    const std::uint32_t flags = map_flags_at(x, y), shape = flags & 0xFFu;
    if ((flags >> 8) == 0x81u && shape >= 0xC8u && shape <= 0xCBu) return false;
    return flags != 0u && shape != 0x02u && !(shape >= 0xDCu && (shape & 0x02u) != 0u);
}

// A slope's ground at its tile's left and right, from the tile's bottom. From the shapes' code (0x0800B664 on), and the same as the feet of a soldier
// standing on them in 28 of 29 places of the player's recordings (tried for E4 to FD; the steep ones, two tiles tall, only read).
int map_ground_in_tile(int x, int y) {
    struct Slope {
        std::uint8_t shape;
        std::int8_t from, to;
    };
    static constexpr Slope kSlopes[] = {{0xE4u, 0, 8}, {0xE5u, 8, 0}, {0xE8u, 0, 4}, {0xECu, 4, 8}, {0xEDu, 8, 4}, {0xE9u, 4, 0}, {0xF0u, 0, 2}, {0xF4u, 2, 4}, {0xF8u, 4, 6},
                                        {0xFCu, 6, 8}, {0xFDu, 8, 6}, {0xF9u, 6, 4}, {0xF5u, 4, 2}, {0xF1u, 2, 0}, {0xE0u, -8, 8}, {0xE1u, 8, -8}, {0xDCu, 0, 16}, {0xDDu, 16, 0}};
    const std::uint32_t shape = map_flags_at(x, y) & 0xFFu;
    for (const Slope& slope : kSlopes) {
        if (slope.shape != shape) continue;
        const int column = (x & 7) + (slope.to < slope.from ? 1 : 0);
        return (slope.from * 8 + (slope.to - slope.from) * column + 64) / 8 - 8;
    }
    return 8;
}

bool map_solid(int x, int y) {
    return map_holds(x, y) && (y & 7) < map_ground_in_tile(x, y);
}

// Reads the level's data, as margin_tile does, and places far layers as for a canvas around this place, so it does not depend on the real one. Sprites are not in it.
void level_window(int left, int y_of_first_row, int width, int height, std::uint16_t* pixels) {
    constexpr std::uint32_t kBackgroundColors = 0x03001EA8u;
    std::fill(pixels, pixels + static_cast<std::ptrdiff_t>(width) * height, static_cast<std::uint16_t>(msa::read16(kBackgroundColors) | 0x8000u));
    if (g_io == nullptr || !g_scrolling_world) return;
    const int top = g_world_height - y_of_first_row;
    const int canvas_left = left + width / 2 - kWidth / 2, canvas_top = top + height / 2 - kHeight / 2;
    for (int priority = 3; priority >= 0; --priority) {
        for (int bg = 3; bg >= 1; --bg) {
            const Layer& layer = g_layers[bg];
            const std::uint32_t control = 0x08u + static_cast<std::uint32_t>(bg) * 2u;
            if (!layer.active || (g_io[control] & 3) != priority) continue;
            const std::uint32_t characters = 0x06000000u + ((g_io[control] >> 2) & 3u) * 0x4000u;
            const bool wide_colors = (g_io[control] & 0x80u) != 0u;
            // A layer the game moves on its own keeps that, and a far one goes by this window as it does by the canvas.
            int first_x = left + layer.x - g_level_x, first_y = top + layer.y - g_level_y;
            if ((gba::g_ws_bg_xy_provider_layers & (1u << bg)) != 0u) {
                const std::uint32_t base = kLayers + static_cast<std::uint32_t>(layer.index) * kLayerSize;
                const int world_width = msa::read16(base + kLayerWorldWidth), ratio_x = msa::read16(base + kLayerRatioX);
                first_x = layer.x - g_native_left + layer.shift_x - far_layer_start(g_canvas_left, kWidth, g_world_width, world_width, ratio_x, kCenteredLeft) +
                          far_layer_start(canvas_left, kWidth, g_world_width, world_width, ratio_x, kCenteredLeft) + left - canvas_left;
                first_y = layer.y - g_native_top + layer.shift_y - far_layer_start_y(layer, base, g_canvas_top) + far_layer_start_y(layer, base, canvas_top) + top - canvas_top;
            }
            PaintedLayer paint;
            const bool painted = painted_layer(layer.regions, &paint);
            const int art_left = layer.cell_x0 * kCellSize, art_width = (layer.cell_x1 - layer.cell_x0 + 1) * kCellSize;
            for (int row = 0; row < height; ++row) {
                const int y = first_y + row;
                if (const std::uint16_t* const sea = painted ? nullptr : sea_row(layer.regions, canvas_top, top - canvas_top + row)) {
                    for (int column = 0; column < width; ++column) pixels[static_cast<std::ptrdiff_t>(row) * width + column] = sea[wrap(first_x + column, sea_width())];
                    continue;
                }
                int tile_x = 0x7FFFFFFF;
                std::uint16_t entry = 0u;
                bool has_entry = false;
                for (int column = 0; column < width; ++column) {
                    std::uint16_t& pixel = pixels[static_cast<std::ptrdiff_t>(row) * width + column];
                    const int x = first_x + column;
                    if (painted) {
                        const int along = (layer.parallax ? art_left + wrap(x - art_left, art_width) : x) - paint.left, line = y - paint.top;
                        const std::uint16_t art = along >= 0 && along < paint.width && line >= 0 && line < paint.height ? paint.pixels[static_cast<std::ptrdiff_t>(line) * paint.width + along] : static_cast<std::uint16_t>(0u);
                        if ((art & 0x8000u) != 0u) pixel = art;
                        if (art != 0u) continue;
                    }
                    if ((x >> 3) != tile_x) {
                        tile_x = x >> 3;
                        // Far enough up that what is under the art goes on, as it does under the picture.
                        has_entry = layer_entry(bg, layer, x, y, -0x4000, &entry);
                    }
                    if (!has_entry) continue;
                    const std::uint32_t tile = entry & 0x3FFu;
                    const std::uint32_t along = static_cast<std::uint32_t>((entry & 0x0400u) != 0u ? 7 - (x & 7) : x & 7), line = static_cast<std::uint32_t>((entry & 0x0800u) != 0u ? 7 - (y & 7) : y & 7);
                    std::uint32_t color = kBackgroundColors;
                    if (wide_colors) {
                        const std::uint32_t value = msa::read8(characters + tile * 64u + line * 8u + along);
                        if (value == 0u) continue;
                        color += value * 2u;
                    } else {
                        const std::uint32_t byte = msa::read8(characters + tile * 32u + line * 4u + along / 2u), value = (along & 1u) != 0u ? byte >> 4 : byte & 15u;
                        if (value == 0u) continue;
                        color += static_cast<std::uint32_t>(entry >> 12) * 32u + value * 2u;
                    }
                    pixel = static_cast<std::uint16_t>(msa::read16(color) | 0x8000u);
                }
            }
        }
    }
}

// The level's own layer has nothing but what its map says for walls, so for who goes by its art: whether it draws at a place, with Y growing up. From the ROM's cells and the
// tiles in video memory, kept in bits by its regions. Past its sides there is nothing, and under it all is rock.
bool rock_at(int x, int y) {
    static std::uint32_t s_regions = 0u;
    static int s_width = 0, s_height = 0;
    static std::vector<bool> s_rock;
    const Layer& layer = g_layers[g_level_bg];
    if (g_io == nullptr || !layer.active || !g_scrolling_world) return false;
    if (s_regions != layer.regions) {
        s_regions = layer.regions;
        s_width = g_world_width;
        s_height = g_world_height;
        s_rock.assign(static_cast<std::size_t>(s_width) * static_cast<std::size_t>(s_height), false);
        const std::uint32_t characters = 0x06000000u + ((g_io[0x08u + static_cast<std::uint32_t>(g_level_bg) * 2u] >> 2) & 3u) * 0x4000u;
        for (int top = 0; top < s_height; top += 8) {
            for (int left = 0; left < s_width; left += 8) {
                std::uint16_t entry = 0u;
                if (!layer_entry(g_level_bg, layer, left, top, -0x4000, &entry)) continue;
                for (int row = 0; row < 8 && top + row < s_height; ++row) {
                    const std::uint32_t line = characters + (entry & 0x3FFu) * 32u + static_cast<std::uint32_t>((entry & 0x0800u) != 0u ? 7 - row : row) * 4u;
                    for (int column = 0; column < 8 && left + column < s_width; ++column) {
                        const std::uint32_t along = static_cast<std::uint32_t>((entry & 0x0400u) != 0u ? 7 - column : column);
                        if ((msa::read8(line + along / 2u) >> (along & 1u) * 4u & 15u) != 0u) s_rock[static_cast<std::size_t>(top + row) * static_cast<std::size_t>(s_width) + static_cast<std::size_t>(left + column)] = true;
                    }
                }
            }
        }
    }
    if (x < 0 || x >= s_width || y >= s_height) return false;
    return y < 0 || s_rock[static_cast<std::size_t>(s_height - 1 - y) * static_cast<std::size_t>(s_width) + static_cast<std::size_t>(x)];
}

// How far a shape goes of a move, by its edge's points from its place: along what stops it, and out of what it is in, if it is.
// The loose rocks of Mission 3's water, type 0xB7, until they are shot: round, 64 across, with their place at the top left. The game stops only who comes at one from a
// side, by the place of the body, which is a swimmer's feet, so they went through it.
std::vector<std::array<int, 2>> loose_rocks() {
    constexpr std::uint32_t kLooseRock = 0xB7u, kIsWhole = 0x0802FF75u;
    std::vector<std::array<int, 2>> rocks;
    for (int number = 0; number < actors_made(); ++number) {
        const std::uint32_t actor = actor_at(number);
        if (read16(actor + 4u) != kLooseRock || read32(actor + 8u) != kIsWhole) continue;
        const std::uint32_t body = read32(actor + 0xA4u);
        rocks.push_back({static_cast<std::int16_t>(read16(body + 0x16u)) + 32, static_cast<std::int16_t>(read16(body + 0x1Au)) - 32});
    }
    return rocks;
}

void moves_by_rock(const std::vector<std::array<int, 2>>& shape, double x, double y, double* vx, double* vy, bool by_subs) {
    constexpr int kRockReach = 28;
    const std::vector<std::array<int, 2>> rocks = loose_rocks();
    const bool subs = by_subs && large_subs();
    const auto clear = [&](double to_x, double to_y) {
        const int px = static_cast<int>(std::floor(to_x)), py = static_cast<int>(std::floor(to_y));
        return std::none_of(shape.begin(), shape.end(), [&](const std::array<int, 2>& point) {
            const int at_x = px + point[0], at_y = py + point[1];
            return rock_at(at_x, at_y) || (subs && in_large_sub(at_x, at_y)) || std::any_of(rocks.begin(), rocks.end(), [&](const std::array<int, 2>& rock) {
                const int across = at_x - rock[0], along = at_y - rock[1];
                return across * across + along * along < kRockReach * kRockReach;
            });
        });
    };
    if (!clear(x, y)) {
        for (int by = 1; by <= 24; ++by) {
            for (const auto& [side, up] : {std::array<int, 2>{0, 1}, {0, -1}, {-1, 0}, {1, 0}, {-1, 1}, {1, 1}, {-1, -1}, {1, -1}}) {
                if (!clear(x + side * by, y + up * by)) continue;
                *vx = side * std::min(by, 4);
                *vy = up * std::min(by, 4);
                return;
            }
        }
        return;
    }
    if (clear(x + *vx, y + *vy)) return;
    const double wide = std::fabs(*vx), tall = std::fabs(*vy);
    // Along a slope or over a step: less of the way it goes the most, and up to 6 up or down from it, the least first, or as much
    // to a side as it goes up or down. What it slides by stays as its speed for the next steps, which is what gets it past a wall that leans over it.
    for (const double part : {1.0, 0.5, 0.25}) {
        for (double by = 0.0; by <= 6.0; by += 1.0) {
            for (const double side : {1.0, -1.0}) {
                if (wide >= tall && wide > 0.0 && clear(x + *vx * part, y + side * by)) {
                    *vx *= part;
                    *vy = side * by;
                    return;
                }
                if (tall > wide && by <= tall * part && clear(x + side * by, y + *vy * part)) {
                    *vx = side * by;
                    *vy *= part;
                    return;
                }
            }
        }
    }
    if (clear(x + *vx, y)) return void(*vy = 0.0);
    if (clear(x, y + *vy)) return void(*vx = 0.0);
    // Pressed against a floor and to a side of it: over what is there, or one resting over the water's limit, that sinks at each step, never left it (the player's mark of 2026-12-24).
    for (double by = 1.0; by <= 6.0 && wide > 0.0 && tall > 0.0; by += 1.0) {
        const double back = *vy < 0.0 ? by : -by, aside = *vx < 0.0 ? by : -by;
        if (clear(x + *vx, y + back)) return void(*vy = back);
        if (clear(x + aside, y + *vy)) return void(*vx = aside);
    }
    double part = 1.0;
    while (part > 0.05 && !clear(x + *vx * part, y + *vy * part)) part *= 0.5;
    *vx = part > 0.05 ? *vx * part : 0.0;
    *vy = part > 0.05 ? *vy * part : 0.0;
}

}  // namespace msa

namespace msa {

void hide_game_hud(bool hidden) {
    g_game_hud_hidden = hidden;
}

bool game_hud_hidden() {
    return g_game_hud_hidden && g_hud_panel_on;
}

void set_canvas_open(bool open) {
    g_canvas_open = open;
}

}  // namespace msa

void msa::view_sides(int* left, int* right) {
    LogicCanvas canvas{};
    *left = s16(kCameraX);
    *right = *left + 240;
    if (current_canvas(&canvas)) *left = canvas.left, *right = canvas.right;
}

int msa::sprites_listed() { return g_listed_count; }

void msa::list_unseen_part(std::uint32_t depth, std::uint32_t kind) {
    // As 0x08002A80 does, with a part turned off (bit 9 of its first word) and off the picture besides.
    constexpr std::uint32_t kUnseen = 0x01F002A0u, kFirstKind = 0x03001510u, kFirstKindCount = 0x03000C81u, kOtherKind = 0x03001490u, kOtherKindCount = 0x03000C83u;
    constexpr int kUnseenY = -200;
    const std::uint32_t entry = msa::read8(kSpriteCount), at = kSpriteList + entry * kSpriteListSize;
    if (g_listed_count >= kMostObjs) return;
    g_listed_actor[g_listed_count] = 0u;
    ListedObj& listed = g_listed_objs[g_listed_count++];
    listed = {};
    listed.word0 = kUnseen;
    listed.y = kUnseenY;
    listed.depth = static_cast<std::uint16_t>(depth);
    if (entry > kLastInList) return;
    const auto byte_written = [](std::uint32_t address, std::uint32_t value) {
        const std::uint32_t shift = (address & 3u) * 8u;
        msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
    };
    g_listed_y[entry] = kUnseenY;
    msa::write32(at, kUnseen);
    msa::write32(at + 4u, 0u);
    msa::write32(at + 8u, (msa::read32(at + 8u) & 0xFFFF0000u) | (depth & 0xFFFFu));
    const std::uint32_t order = (kind & 0xFFu) == 0u ? kFirstKind : kOtherKind, count = (kind & 0xFFu) == 0u ? kFirstKindCount : kOtherKindCount;
    byte_written(order + msa::read8(count), entry);
    byte_written(count, msa::read8(count) + 1u);
    byte_written(kSpriteCount, entry + 1u);
}

int msa::sprites_in_front(int depth, int listed) {
    int in_front = 0;
    for (int index = 0; index < g_listed_count; ++index) {
        if (g_listed_objs[index].depth > depth || (listed >= 0 && index >= listed && g_listed_objs[index].depth == depth)) ++in_front;
    }
    // In keys, as the renderer has them.
    return g_listed_count > 128 ? in_front * 128 / g_listed_count : in_front;
}

int msa::sprites_in_step() {
    return g_shown_count;
}

std::uint32_t msa::sprites_left_out() {
    return g_objs_left_out;
}

void msa::between_shift(int* dx, int* dy) {
    *dx = g_between_dx;
    *dy = g_between_dy;
}

void msa::between_actor(std::uint32_t actor, int* dx, int* dy) {
    msa::between_shift(dx, dy);
    if (g_between_part == 0u || actor == 0u) return;
    for (const Anchor& move : g_between_moves) {
        if (move.actor != actor) continue;
        *dx = move.x;
        *dy = move.y;
        return;
    }
}

std::uint32_t msa::between_part() { return g_between_part; }

void msa::picture_moved(std::uint32_t actor, int pixels) {
    for (Anchor& anchor : g_building_anchors)
        if (anchor.actor == actor && !anchor.leaps) anchor.x += pixels, anchor.moved = pixels, anchor.leaps = true;
}

void msa::picture_goes_with(std::uint32_t actor, std::uint32_t other) {
    for (Anchor& anchor : g_building_anchors)
        if (anchor.actor == actor) anchor.with = other;
}

int msa::picture_moved_by(std::uint32_t actor) {
    const Anchor* const anchor = anchor_of(g_building_anchors, actor);
    return anchor == nullptr ? 0 : anchor->moved;
}

MSA_FEATURE(view, "view", configure, install, frame);
MSA_LIVE_FEATURE(smooth_motion, "smooth_motion", nullptr, smooth_install, nullptr, smooth_changed);

unsigned msa::steps_shown() { return g_shown_generation; }
