// New colors for the game's palettes, from palettes.txt, next to the exe. A sprite takes its palette from the table at 0x083CD108 when it needs it: the top 7 bits of
// the palette's id choose a pointer there, and the low 9 its place, 32 bytes each. A level takes its own from its tile sets as it loads (0x08000C98), and the game copies them
// from there at each fade. So changing them in the copy of the ROM in memory reaches everything that uses them, with its fades and flashes. The file on disk is not touched.
#include "mods.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kPaletteTable = 0x083CD108u, kPaletteSize = 32u, kRomBase = 0x08000000u;
constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelTileSets = 4u, kLevelCount = 102u;
constexpr std::uint32_t kTileSetSize = 0x10u, kTileSetFirstPalette = 8u, kTileSetPaletteBytes = 0xAu, kTileSetPalettes = 0xCu;

// The top 5 bits of each channel. Pictures of the game write them with zeros below, as rips do, or with their own top bits repeated, as tools/levels.py does: this gets both back.
std::uint16_t bgr555(unsigned rgb) {
    return static_cast<std::uint16_t>(((rgb >> 19) & 31u) | ((rgb >> 11) & 31u) << 5 | ((rgb >> 3) & 31u) << 10);
}

// Where a palette of a level is, or 0. What a tile set loads goes over what the ones before it loaded.
std::uint32_t level_palette(unsigned level, unsigned palette) {
    if (level >= kLevelCount) return 0u;
    std::uint32_t found = 0u;
    for (std::uint32_t set = msa::read32(kLevels + level * kLevelSize + kLevelTileSets); msa::read16(set) != 0xFFFFu; set += kTileSetSize) {
        const unsigned first = msa::read16(set + kTileSetFirstPalette), count = msa::read16(set + kTileSetPaletteBytes) / kPaletteSize;
        if (palette >= first && palette < first + count) found = msa::read32(set + kTileSetPalettes) + (palette - first) * kPaletteSize;
    }
    return found;
}

// A line: which palette, then a color in RRGGBB for each of its 16 entries, or - to keep one. # starts a comment. The palette is a sprite's id in hexadecimal, or
// L, a level's number, a colon and the number of its palette, as tools/levels.py lists them.
// On the first frame, as there is no machine yet when features install, and the game has loaded nothing.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static bool done = false;
    if (done) return;
    done = true;
    const gba::GbaBus* bus = gbarecomp::active_bus();
    // The ROM is the runtime's own copy in memory, and only reads of it go on from here.
    std::uint8_t* rom = const_cast<std::uint8_t*>(bus->rom_ptr());
    std::ifstream file(msa::next_to_exe("palettes.txt"));
    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream words(line.substr(0, line.find('#')));
        std::string word;
        if (!(words >> word)) continue;
        std::uint32_t start = 0u;
        if (word[0] == 'L') {
            char* rest = nullptr;
            const unsigned level = static_cast<unsigned>(std::strtoul(word.c_str() + 1, &rest, 10));
            start = *rest == ':' ? level_palette(level, static_cast<unsigned>(std::strtoul(rest + 1, nullptr, 10))) : 0u;
        } else {
            const unsigned id = static_cast<unsigned>(std::strtoul(word.c_str(), nullptr, 16));
            start = msa::read32(kPaletteTable + (id >> 9) * 4u) + (id & 0x1FFu) * kPaletteSize;
        }
        if (start < kRomBase || start - kRomBase + kPaletteSize > bus->rom_size()) {
            std::fprintf(stderr, "[msa] palettes: no palette %s\n", word.c_str());
            continue;
        }
        std::uint8_t* out = rom + (start - kRomBase);
        for (int entry = 0; entry < 16 && (words >> word); ++entry) {
            if (word == "-") continue;
            const std::uint16_t color = bgr555(static_cast<unsigned>(std::strtoul(word.c_str(), nullptr, 16)));
            out[entry * 2] = static_cast<std::uint8_t>(color);
            out[entry * 2 + 1] = static_cast<std::uint8_t>(color >> 8);
        }
        ++count;
    }
    std::fprintf(stderr, "[msa] palettes: %d changed\n", count);
}

}  // namespace

MSA_FEATURE(palettes, "palettes", nullptr, nullptr, frame);
