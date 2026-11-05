// Art drawn by hand over the levels, for what never existed for the wider view, or to change what did. tools/scenery.py makes these files, in
// scenery/ next to the exe, from pictures of each layer in art/scenery. A file holds where a layer differs from the game's, in the coordinates of the world.
// What it draws goes at that layer's place among the others, so far layers stay behind it and sprites go by the layer's priority, and it fades with the
// layer. What it erases shows what is behind the layer. It is only a picture: what the game's walls and floors are does not change.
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

int paint_row(int bg, int y, gba::WsBgPaintRow* row) {
    if (!g_on) return 0;
    msa::ViewLayerRow layer;
    if (!msa::view_layer_row(bg, y, &layer)) return 0;
    const auto found = g_paints.find(layer.regions);
    if (found == g_paints.end()) return 0;
    const Paint& paint = found->second;
    const int line = layer.world_y - paint.top;
    if (line < 0 || line >= paint.height) return 0;
    row->pixels = paint.pixels.data() + static_cast<std::size_t>(line) * paint.width;
    row->width = paint.width;
    row->x_at_zero = layer.x_at_zero - paint.left;
    row->repeats = 0;
    row->levels = g_faded ? g_levels : nullptr;
    const int first = layer.wrap_left - paint.left;
    if (layer.wrap_width > 0 && first >= 0 && first + layer.wrap_width <= paint.width) {
        row->pixels += first;
        row->width = layer.wrap_width;
        row->x_at_zero = layer.x_at_zero - layer.wrap_left;
        row->repeats = 1;
    }
    return 1;
}

void install() {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(msa::next_to_exe("scenery"), error)) {
        if (entry.path().extension() == ".bin") load(entry.path());
    }
    if (g_paints.empty()) return;
    std::fprintf(stderr, "[msa] scenery: %u layers with art\n", static_cast<unsigned>(g_paints.size()));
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
