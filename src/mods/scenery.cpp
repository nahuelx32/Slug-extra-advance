// Art drawn by hand over the levels, for what never existed for the wider view, or to change what did. tools/scenery.py makes these files, in
// scenery/ next to the exe, from pictures of each layer in art/scenery. A file holds where a layer differs from the game's, in the coordinates of the world.
// What it draws goes at that layer's place among the others, so far layers stay behind it and sprites go by the layer's priority, and it fades with the
// layer. What it erases shows what is behind the layer. It is only a picture: what the game's walls and floors are does not change.
//
// The view shows more rows than a level has: above the world, and under what a column of it has, it goes on with the row of cells that the edge cut
// (margin_tile in view.cpp). Those are the game's tiles, in the game's colors, so a layer painted in others changed color there. So the art goes on
// the same way: where the picture has nothing of its own, it has what it has at the row the view repeats.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "gba_ppu.h"

namespace {

constexpr int kCellSize = 16;

struct Paint {
    int width = 0, height = 0;
    int left = 0, top = 0;              // The world's column and row of its first ones, which can be past the world's side or above it.
    std::vector<std::uint16_t> pixels;  // By rows: 0x8000 and a color where it draws, 1 where it erases.
    std::vector<std::int16_t> bottoms;  // How far down it draws, for each column of cells of the world.
};

std::map<std::uint32_t, Paint> g_paints;  // By the layer's regions.

// The game fades by adding to the red, green and blue of each color as it copies the palettes (0x08003630), and sends them to the screen at 0x08003B64.
constexpr std::uint32_t kFade = 0x030020B0u;  // s16 for red, green and blue, in 256ths of a level.
constexpr std::uint32_t kSendPalettes = 0x08003B64u;
std::uint16_t g_levels[3][32];
bool g_faded = false;

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level)
            g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

struct Header {
    char magic[4];
    std::uint32_t regions;
    std::uint16_t width, height;
    std::int16_t left, top;
};

void load(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    Header header{};
    if (!file.read(reinterpret_cast<char*>(&header), sizeof(header)) || std::string(header.magic, 4) != "MSAS") {
        std::fprintf(stderr, "[msa] scenery: %s is not one of its files\n", path.string().c_str());
        return;
    }
    Paint& paint = g_paints[header.regions];
    paint.width = header.width;
    paint.height = header.height;
    paint.left = header.left;
    paint.top = header.top;
    paint.pixels.resize(static_cast<std::size_t>(paint.width) * paint.height);
    file.read(reinterpret_cast<char*>(paint.pixels.data()), static_cast<std::streamsize>(paint.pixels.size() * 2u));
    paint.bottoms.assign(static_cast<std::size_t>(std::max(paint.left + paint.width, 0) / kCellSize + 1), 0);
    for (int y = 0; y < paint.height; ++y) {
        for (int x = std::max(-paint.left, 0); x < paint.width; ++x) {
            if ((paint.pixels[static_cast<std::size_t>(y) * paint.width + x] & 0x8000u) != 0u)
                paint.bottoms[static_cast<std::size_t>((paint.left + x) / kCellSize)] = static_cast<std::int16_t>(paint.top + y + 1);
        }
    }
}

bool g_on = false;
int (*g_next)(int, int, gba::WsBgPaintRow*) = nullptr;  // sea_art.cpp's, if it came first.

// A row of a layer that does not repeat sideways, made for the columns the view can show: from kRowPad before the original picture's first one.
constexpr int kRowPad = 96, kRowWidth = kRowPad + 240 + kRowPad;
// A row each, per thread: the host draws a picture between two frames with a few threads, each with rows of its own.
thread_local std::uint16_t g_rows[4][kRowWidth];

int painted_row(int bg, int y, gba::WsBgPaintRow* row) {
    if (!g_on) return 0;
    msa::ViewLayerRow layer;
    if (!msa::view_layer_row(bg, y, &layer)) return 0;
    const auto found = g_paints.find(layer.regions);
    if (found == g_paints.end()) return 0;
    const Paint& paint = found->second;
    const int line = layer.world_y - paint.top;
    const bool has_line = line >= 0 && line < paint.height;
    row->repeats = 0;
    row->levels = g_faded ? g_levels : nullptr;
    const int first = layer.wrap_left - paint.left;
    if (layer.wrap_width > 0) {
        // A far layer: the view repeats it sideways, and so does its art.
        if (!has_line) return 0;
        row->pixels = paint.pixels.data() + static_cast<std::size_t>(line) * paint.width;
        row->width = paint.width;
        row->x_at_zero = layer.x_at_zero - paint.left;
        if (first >= 0 && first + layer.wrap_width <= paint.width) {
            row->pixels += first;
            row->width = layer.wrap_width;
            row->x_at_zero = layer.x_at_zero - layer.wrap_left;
            row->repeats = 1;
        }
        return 1;
    }
    if (bg < 0 || bg >= 4) return 0;
    std::uint16_t* out = g_rows[bg];
    const std::uint16_t* own = has_line ? paint.pixels.data() + static_cast<std::size_t>(line) * paint.width : nullptr;
    bool any = false;
    // The view asks the same of all the pixels of a column of cells, so one answer serves 16 of them.
    int answered_column = INT32_MIN;
    const std::uint16_t* repeated = nullptr;
    for (int i = 0; i < kRowWidth; ++i) {
        const int world_x = layer.x_at_zero + i - kRowPad, at = world_x - paint.left;
        std::uint16_t pixel = own != nullptr && at >= 0 && at < paint.width ? own[at] : 0u;
        if (msa::hides_painted(layer.regions, world_x, layer.world_y)) {
            out[i] = 0u;
            continue;
        }
        if (pixel == 0u && at >= 0 && at < paint.width) {
            const int column = world_x >= 0 ? world_x / kCellSize : -((-world_x + kCellSize - 1) / kCellSize);
            if (column != answered_column) {
                answered_column = column;
                int source_y = 0;
                repeated = nullptr;
                if (msa::view_repeated_row(bg, world_x, layer.world_y, layer.picture_top, &source_y)) {
                    const int source_line = source_y - paint.top;
                    if (source_line >= 0 && source_line < paint.height) repeated = paint.pixels.data() + static_cast<std::size_t>(source_line) * paint.width;
                }
            }
            if (repeated != nullptr) pixel = repeated[at];
        }
        out[i] = pixel;
        any = any || pixel != 0u;
    }
    if (!any) return 0;
    row->pixels = out;
    row->width = kRowWidth;
    row->x_at_zero = kRowPad;
    return 1;
}

int paint_row(int bg, int y, gba::WsBgPaintRow* row) {
    const int painted = painted_row(bg, y, row);
    return painted != 0 || g_next == nullptr ? painted : g_next(bg, y, row);
}

void install() {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(msa::next_to_exe("scenery"), error)) {
        if (entry.path().extension() == ".bin") load(entry.path());
    }
    if (g_paints.empty()) return;
    std::fprintf(stderr, "[msa] scenery: %u layers with art\n", static_cast<unsigned>(g_paints.size()));
    g_next = gba::g_ws_bg_paint_row;
    gba::g_ws_bg_paint_row = paint_row;
    msa::before(kSendPalettes, palettes_sent);
}

void changed(bool on) {
    g_on = on;
}

}  // namespace

namespace msa {

int painted_bottom(std::uint32_t regions, int column) {
    if (!g_on) return 0;
    const auto found = g_paints.find(regions);
    if (found == g_paints.end() || column < 0 || column >= static_cast<int>(found->second.bottoms.size())) return 0;
    return found->second.bottoms[static_cast<std::size_t>(column)];
}

bool layer_painted(std::uint32_t regions) {
    return g_on && g_paints.count(regions) != 0u;
}

bool painted_layer(std::uint32_t regions, PaintedLayer* layer) {
    if (!g_on) return false;
    const auto found = g_paints.find(regions);
    if (found == g_paints.end()) return false;
    *layer = {found->second.pixels.data(), found->second.width, found->second.height, found->second.left, found->second.top};
    return true;
}

}  // namespace msa

MSA_LIVE_FEATURE(scenery, "scenery", nullptr, install, nullptr, changed);
