// Bazooka, shield, mortar and rifle soldiers in yellow, blue and red, with the colors of the player's art/sprites/paletas.png. The game has them only in
// green, so it goes with the modes' rule "Arcade enemies" (msa::arcade_enemies). See CLAUDE.md, "Soldiers of other colors". Only colors: each is the one
// the game puts there and does the same.
//
// A soldier's color is in his data, where nothing of the game's is, from when the level's script makes him. As he asks for his green palette, or what he
// makes does, it gets one of nine that this file adds to the ROM's copy in memory: so the game's frames, the sheets, the deaths, the fades and the
// flashes have it too.
//
// MSA_SOLDIER_COLOR=n gives every one of them color n, 1 yellow, 2 blue or 3 red, for tests.
#include "mods.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kAskForPalette = 0x08003DBCu, kRecordCopied = 0x0802EF26u, kRomBase = 0x08000000u;
constexpr std::uint32_t kType = 4u, kParent = 0x14u, kSlotNow = 0x26u, kData = 0xCCu, kManagerRecord = 0xCu;
constexpr std::uint32_t kDataColor = 0x7Cu, kMark = 0xA5D0u;  // With the color in the low two bits.
constexpr std::uint32_t kFirstType = 0x16u, kLastType = 0x31u;
constexpr int kGenerations = 3;  // From what he makes up to him.

// The table of palettes has 14 groups by an id's top 7 bits, and the second is the first again. It goes to a copy of its 445 palettes where the ROM has
// nothing (past what shields.cpp writes), with these after them: for each kind, its green one with the uniform and the skin of the common soldier's.
constexpr std::uint32_t kTable = 0x083CD108u, kOurs = 0x087E0000u, kGroup = 0x200u, kCopied = 0x1BDu, kFirst = kGroup + 0x1F0u, kPaletteSize = 32u, kColors = 3u;
constexpr std::uint32_t kPlain = 0x006u, kShield = 0x00Du, kRifle = 0x015u, kUniformEnd = 11u, kEntries = 16u;
constexpr std::uint32_t kBazookaCode = 0x08040200u, kBazookaCodeEnd = 0x08044280u;  // They ask for the common soldier's.
enum Kind : std::uint32_t { kOfShields, kOfBazookas, kOfRifles, kKinds };
constexpr std::uint32_t kGreenOf[kKinds] = {kShield, kPlain, kRifle};

constexpr std::uint16_t rgb(std::uint32_t color) { return static_cast<std::uint16_t>((color >> 19 & 31u) | (color >> 11 & 31u) << 5 | (color >> 3 & 31u) << 10); }
// Steel, from entry 11 on: the yellow one's shield, and the bazookas and rifles in the game's own frames.
constexpr std::uint16_t kSand[] = {rgb(0xE0D8B0u), rgb(0xB0A880u), rgb(0x888058u), rgb(0x585028u), rgb(0x302800u)};
constexpr std::uint16_t kSteel[] = {rgb(0x98A090u), rgb(0x707058u)};

// Which ones, by their record in the levels' scripts. Each has the color of the common soldiers next to him, so they are where the game has that color
// already. One more is one more line here.
enum Color : std::uint32_t { kYellow = 1u, kBlue, kRed };
struct Dressed {
    std::uint32_t record;
    Color color;
};
constexpr Dressed kDressed[] = {
    // Mission 3 part 9, the waterfall: shields and mortars.
    {0x083D6806u, kBlue}, {0x083D6846u, kBlue}, {0x083D6860u, kBlue}, {0x083D687Au, kBlue}, {0x083D68BAu, kBlue}, {0x083D6912u, kRed}, {0x083D694Cu, kYellow}, {0x083D69B4u, kYellow},
    {0x083D6D5Eu, kBlue},
    // Mission 4 part 2, a shield.
    {0x083D8146u, kYellow},
    // Mission 5: the windows of part 4, all of part 5, the shields of part 9.
    {0x083D90FCu, kBlue}, {0x083D910Au, kBlue}, {0x083D912Au, kRed}, {0x083D9144u, kRed}, {0x083D91CEu, kRed}, {0x083D91E8u, kRed}, {0x083D9200u, kRed}, {0x083D96D8u, kBlue}, {0x083D96EEu, kBlue},
    // The Dungeon: the bazookas of part 10, the shield of part 11, a bazooka of part 16.
    {0x083DC0CCu, kYellow}, {0x083DC0E4u, kYellow}, {0x083DC0FCu, kYellow}, {0x083DC222u, kBlue}, {0x083DC622u, kYellow}};

std::uint32_t g_forced = 0u;

void mark(std::uint32_t actor, std::uint32_t color) {
    const std::uint32_t at = msa::read32(actor + kData) + kDataColor;
    msa::write32(at, (msa::read32(at) & 0xFFFF0000u) | kMark | color);
}

bool has_colors(std::uint32_t actor) {
    const std::uint32_t type = msa::read16(actor + kType);
    return msa::actor_number(actor) >= 0 && type >= kFirstType && type <= kLastType;
}

// The script has just put a record's words in a new actor, in r5, with the script's own data in r7.
void made_by_script(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[5], record = msa::script_record(msa::read32(g_cpu.R[7] + kManagerRecord));
    if (!msa::arcade_enemies() || !has_colors(actor)) return;
    const auto found = std::find_if(std::begin(kDressed), std::end(kDressed), [record](const Dressed& one) { return one.record == record; });
    if (found != std::end(kDressed)) mark(actor, found->color);
}

std::uint32_t color_of(std::uint32_t actor) {
    for (int generation = 0; generation < kGenerations && msa::actor_number(actor) >= 0; ++generation, actor = msa::read32(actor + kParent)) {
        const std::uint32_t word = msa::read16(msa::read32(actor + kData) + kDataColor);
        if ((word & 0xFFFCu) == kMark) return word & 3u;
        if (!has_colors(actor) || !msa::arcade_enemies()) continue;
        // In the test rooms there is one of each in turn, to look at them.
        if (g_forced == 0u && msa::room_now() == 0) continue;
        static std::uint32_t next = 0u;
        next = g_forced != 0u ? g_forced : (next + 1u) & 3u;
        mark(actor, next);
        return next;
    }
    return 0u;
}

void palette_asked(std::uint32_t) {
    const std::uint32_t id = g_cpu.R[1] & 0xFFFFu;
    if (id != kPlain && id != kShield && id != kRifle) return;
    const std::uint32_t color = color_of(g_cpu.R[0]);
    if (color == 0u) return;
    const bool bazooka = g_cpu.R[14] >= kBazookaCode && g_cpu.R[14] < kBazookaCodeEnd;
    if (id == kPlain && !bazooka) g_cpu.R[1] = kPlain + color;  // One who goes on as a common soldier.
    else g_cpu.R[1] = kFirst + (id == kShield ? kOfShields : id == kRifle ? kOfRifles : kOfBazookas) * kColors + color - 1u;
}

void install() {
    const char* const forced = std::getenv("MSA_SOLDIER_COLOR");
    g_forced = forced != nullptr ? static_cast<std::uint32_t>(std::atoi(forced)) & 3u : 0u;
    msa::before(kRecordCopied, made_by_script);
    msa::before(kAskForPalette, palette_asked);
}

// On the second frame, as palettes.cpp changes the ROM's on the first, and these are made from them.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    static int frames = 0;
    if (frames > 1 || ++frames != 2) return;
    const gba::GbaBus* const bus = gbarecomp::active_bus();
    if (kOurs - kRomBase + kGroup * kPaletteSize > bus->rom_size()) return;
    std::uint8_t* const rom = const_cast<std::uint8_t*>(bus->rom_ptr());
    const std::uint8_t* const first = rom + (msa::read32(kTable) - kRomBase);
    std::uint8_t* const ours = rom + (kOurs - kRomBase);
    std::memcpy(ours, first, kCopied * kPaletteSize);
    for (std::uint32_t kind = 0u; kind < kKinds; ++kind) {
        for (std::uint32_t color = kYellow; color <= kRed; ++color) {
            std::uint16_t entries[kEntries];
            std::memcpy(entries, first + kGreenOf[kind] * kPaletteSize, sizeof(entries));
            std::memcpy(entries + 1, first + (kPlain + color) * kPaletteSize + 2u, (kUniformEnd - 1u) * 2u);
            if (kind != kOfShields) std::copy(std::begin(kSteel), std::end(kSteel), entries + kUniformEnd);
            else if (color == kYellow) std::copy(std::begin(kSand), std::end(kSand), entries + kUniformEnd);
            std::memcpy(ours + ((kFirst + kind * kColors + color - 1u) & (kGroup - 1u)) * kPaletteSize, entries, sizeof(entries));
        }
    }
    const std::uint32_t group = kOurs;
    std::memcpy(rom + (kTable + 4u - kRomBase), &group, sizeof(group));
}

}  // namespace

std::uint32_t msa::soldier_color(std::uint32_t palette) {
    if (palette > kPlain && palette <= kPlain + kColors) return palette - kPlain;
    return palette >= kFirst && palette < kFirst + kKinds * kColors ? (palette - kFirst) % kColors + 1u : 0u;
}

std::uint32_t msa::uniform_of(std::uint32_t actor, std::uint32_t green) {
    const std::uint32_t palette = palette_id(read8(actor + kSlotNow));
    return soldier_color(palette) != 0u ? palette : green;
}

MSA_FEATURE(soldier_colors, "soldier_colors", nullptr, install, frame);
