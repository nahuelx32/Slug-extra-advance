// What is under water, in the levels that Mission 3 and Mission 4 have there, with the arcade's pictures, which tools/sea.py cuts from the player's sheets.
//
// Feature sea_enemies: the squid (type 0xCC) with the pictures between the GBA's, and the mine with an eye (0xCD) in its colors. Feature sea_back: behind the level,
// Metal Slug 5's sea, eight pictures with the light of the surface moving, in place of the GBA's, and the rocks in the colors of that sea. Only pictures: nothing
// feeds the game. See CLAUDE.md, "The levels under water".
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kFrames = 0x3Cu, kStep = 0x03002B00u;

struct Enemy {
    const char* file;
    std::uint32_t frames, palette;
    msa::Sheet sheet;
    bool loaded;
};
Enemy g_enemies[] = {{"squid.bin", 0x087C0738u, 0x1B5u, {}, false}, {"mine.bin", 0x087C1548u, 0x1B7u, {}, false}};
bool g_enemies_on = true;

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_enemies_on || msa::actor_number(actor) < 0) return false;
    for (Enemy& enemy : g_enemies) {
        if (!enemy.loaded || msa::read32(actor + kFrames) != enemy.frames) continue;
        const msa::SheetCel* const cel = msa::sheet_cel(enemy.sheet, actor);
        if (cel == nullptr) return false;
        *picture = msa::sheet_picture(*msa::sheet_lit(enemy.sheet, actor, cel), flipped);
        return true;
    }
    return false;
}

void enemies_changed(bool on) { g_enemies_on = on; }

void install_enemies() {
    bool any = false;
    for (Enemy& enemy : g_enemies) any = (enemy.loaded = msa::load_sheet(enemy.file, enemy.palette, {}, &enemy.sheet)) || any;
    if (!any) return;
    msa::install_sheets();
    msa::actor_art(art);
}

// The sea. The far layer of each of the two levels, which the game has 256 rows tall, and how tall the level is. The arcade's is 384, and all of it goes by from the
// surface to the bottom, by where the view is in the level.
struct Sea {
    std::uint32_t level, regions;
    int height;
};
constexpr Sea kSeas[] = {{16u, 0x08098A44u, 496}, {25u, 0x080990E0u, 816}};
constexpr int kCanvasHeight = 224, kStepsAPicture = 4;  // The light goes round in about a second, by eye.
constexpr std::uint32_t kLayers = 0x03002BB0u, kLayerId = 0xCu, kRomBase = 0x08000000u;

// The rocks' colors, of palette 0 of both levels, and the arcade's for each, from dark to light. The first two are the inside, where the arcade's is flat.
constexpr std::uint32_t kRocks[][2] = {{0x00396Bu, 0x001830u}, {0x00427Bu, 0x001830u}, {0x00527Bu, 0x003048u}, {0x005A8Cu, 0x004060u}, {0x006B8Cu, 0x005870u},
                                       {0x007B9Cu, 0x006080u}, {0x00849Cu, 0x006888u}, {0x0094A5u, 0x107898u}, {0x009CB5u, 0x2088A8u}, {0x00A5BDu, 0x30A0C0u}};

// The rock that breaks, palette 1A0: the same, all of its colors apart.
constexpr std::uint32_t kLooseRock = 0x083CD108u, kLooseRockPlace = 0x1A0u * 32u;
constexpr std::uint32_t kLoose[][2] = {{0x002850u, 0x003048u}, {0x003860u, 0x004060u}, {0x005070u, 0x005870u}, {0x006880u, 0x006888u}, {0x008098u, 0x2088A8u},
                                       {0x003060u, 0x003850u}, {0x004070u, 0x004868u}, {0x006080u, 0x006080u}, {0x007888u, 0x107898u}, {0x0088A0u, 0x30A0C0u}};

std::vector<std::uint16_t> g_back;
int g_width = 0, g_height = 0, g_pictures = 0;
bool g_back_on = false, g_changed = true;
int (*g_next)(int, int, gba::WsBgPaintRow*) = nullptr;

// Fades, as scenery.cpp has them.
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;
std::uint16_t g_levels[3][32];
bool g_faded = false;

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int bg, int y, gba::WsBgPaintRow* row) {
    msa::ViewLayerRow layer, level;
    const int first = static_cast<std::int16_t>(msa::read16(kLayers + kLayerId)) + 1;  // The level itself, which goes with the camera.
    const std::uint16_t* pixels = nullptr;
    if (g_back_on && bg != first && msa::view_layer_row(bg, y, &layer) && msa::view_layer_row(first, y, &level)) {
        if (msa::layer_painted(layer.regions)) return g_next != nullptr ? g_next(bg, y, row) : 0;  // The player's own, in art/scenery.
        const int line = y + gba::g_ws_native_view_top;
        pixels = msa::sea_row(layer.regions, level.world_y - line, line);
    }
    if (pixels == nullptr) return g_next != nullptr ? g_next(bg, y, row) : 0;
    row->pixels = pixels;
    row->width = g_width;
    row->x_at_zero = layer.x_at_zero;
    row->repeats = 1;
    row->levels = g_faded ? g_levels : nullptr;
    return 1;
}

std::uint16_t bgr555(std::uint32_t rgb) { return static_cast<std::uint16_t>((rgb >> 19 & 31u) | (rgb >> 11 & 31u) << 5 | (rgb >> 3 & 31u) << 10); }

// In the ROM's copy in memory, a color for the other: those that palettes.txt changed stay as they are.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_changed || g_back.empty()) return;
    g_changed = false;
    std::uint8_t* const rom = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr());
    const int from = g_back_on ? 0 : 1;
    const auto change = [rom, from](std::uint32_t at, const std::uint32_t (&colors)[10][2], bool inside) {
        for (std::uint32_t entry = 1u; entry < 16u; ++entry) {
            std::uint8_t* const color = rom + (at - kRomBase) + entry * 2u;
            const std::uint16_t is = static_cast<std::uint16_t>(color[0] | color[1] << 8);
            for (std::size_t i = 0; i < std::size(colors); ++i) {
                // The two of the inside are one color here: back by the entry, as the second is in the last group of five.
                if (is != bgr555(colors[i][from]) || (inside && from == 1 && i < 2u && (entry >= 11u) != (i == 1u))) continue;
                const std::uint16_t to = bgr555(colors[i][1 - from]);
                color[0] = static_cast<std::uint8_t>(to);
                color[1] = static_cast<std::uint8_t>(to >> 8);
                break;
            }
        }
    };
    std::uint32_t done = 0u;
    for (const Sea& sea : kSeas) {
        const std::uint32_t at = msa::level_palette(sea.level, 0u);
        if (at != 0u && at != done) change(at, kRocks, true);
        done = at;
    }
    change(msa::read32(kLooseRock) + kLooseRockPlace, kLoose, false);
}

void back_changed(bool on) {
    g_back_on = on;
    g_changed = true;
}

void install_back() {
    std::ifstream file(msa::next_to_exe("sea_back.bin"), std::ios::binary);
    char magic[4];
    std::uint16_t sizes[3];
    if (!file.read(magic, 4) || std::string(magic, 4) != "MSAB" || !file.read(reinterpret_cast<char*>(sizes), sizeof(sizes))) return;
    g_back.resize(static_cast<std::size_t>(sizes[0]) * sizes[1] * sizes[2]);
    if (!file.read(reinterpret_cast<char*>(g_back.data()), static_cast<std::streamsize>(g_back.size() * 2u))) {
        g_back.clear();
        return;
    }
    g_width = sizes[0];
    g_height = sizes[1];
    g_pictures = sizes[2];
    g_next = gba::g_ws_bg_paint_row;
    gba::g_ws_bg_paint_row = paint_row;
    msa::before(kSendPalettes, palettes_sent);
}

}  // namespace

const std::uint16_t* msa::sea_row(std::uint32_t regions, int canvas_top, int line) {
    if (!g_back_on || g_back.empty()) return nullptr;
    for (const Sea& sea : kSeas) {
        if (regions != sea.regions) continue;
        const int down = std::clamp(canvas_top, 0, sea.height - kCanvasHeight) * (g_height - kCanvasHeight) / (sea.height - kCanvasHeight);
        const std::size_t picture = read32(kStep) / kStepsAPicture % static_cast<std::uint32_t>(g_pictures);
        return g_back.data() + (picture * static_cast<std::size_t>(g_height) + static_cast<std::size_t>(std::clamp(down + line, 0, g_height - 1))) * static_cast<std::size_t>(g_width);
    }
    return nullptr;
}

int msa::sea_width() { return g_width; }

MSA_LIVE_FEATURE(sea_enemies, "sea_enemies", nullptr, install_enemies, nullptr, enemies_changed);
MSA_LIVE_FEATURE(sea_back, "sea_back", nullptr, install_back, frame, back_changed);
