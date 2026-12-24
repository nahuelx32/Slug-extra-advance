// The two roads under water that the game has whole and closed: feature water_paths, a rule of the game's modes.
//
// Mission 3: from the end of the low cave of part 1 to part 7, a shore, then into its water, part 6, then part 8, over the water, and the train, beside the
// usual road by part 9. Mission 4: from a ledge of part 1 to part 4, a pier, into its water, part 5, and out by the pool of part 2, beside the usual way in.
// Read from the ROM: every one of those parts is there, with its ways in, and the ways out of all but two. What nobody leads to are the shore, the pier and the
// two under water. Parts 1 have the place to come back at from the shore and from the pier, each past a wall that closes what was the passage: so that is where these
// put the ways in. The way out of Mission 4's water says the usual way in of part 2, and not its second one, a leap out of the pool, that nothing else asks for:
// here it is that one. See CLAUDE.md, "The levels under water".
//
// The way outs are the game's own actors, type 0x70, so two players, the walk and the fade are as always. In the water they take the soldier at once, with no pit.
#include <cstdio>
#include <cstdlib>
#include <iterator>

#include "gba_bus.h"
#include "mods.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kFirst = 0x020048A0u, kType = 4u, kState = 8u, kBody = 0xA4u, kData = 0xCCu, kPlaceX = 0x16u, kPlaceY = 0x1Au, kFree = 0x080040A9u;
constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelRegions = 0xCu, kLayers = 0x03002BB0u, kLayerRegions = 0x10u, kRomBase = 0x08000000u;
constexpr std::uint32_t kManagerState = 0x02000108u, kManagerPlays = 0x08009319u, kStep = 0x03002B00u, kUpdateButtons = 0x0800315Cu;
constexpr std::uint32_t kWayOut = 0x70u, kWayOutStep = 0x0805AEACu, kWayOutLeaves = 0x0805AF61u, kPitHeight = 0x08008C48u;
constexpr std::uint32_t kToLevel = 0u, kToWay = 2u, kLeaveTimer = 0x1Au;  // A way out's data. The way is counted from 1.
constexpr int kNear = 200, kNoPit = -2000;

// A way out to add: where it is, its box from there, and for one with no water the arrow that the game puts by it, from there too.
struct Way {
    std::uint32_t level, to, way;
    int x, y, left, bottom, width, height;
    bool water;
    int surface;
    bool painted = false;  // In place of the one before, with the player's picture of that level.
};
constexpr Way kWays[] = {
    {11u, 17u, 1u, 1128, 40, -16, -8, 60, 60, false, 0},
    {11u, 17u, 1u, 1368, 24, -40, -8, 120, 100, false, 0, true},
    {21u, 24u, 1u, 1252, 288, -14, -8, 60, 80, false, 0},
    {17u, 16u, 1u, 200, 10, -44, -600, 160, 604, true, 24},
    {24u, 25u, 1u, 200, 2, -38, -600, 160, 604, true, 16},
};

// The places to come back at, in the ROM's lists of ways in: 16 bytes each, x, y, the kind and how far back to walk from.
struct Entry {
    std::uint32_t level, index;
    std::int32_t game[4], ours[4], painted[4];
};
constexpr Entry kEntries[] = {
    {11u, 3u, {1177, 80, 2, 50}, {1100, 34, 0, 0}, {1300, 34, 2, 60}},
    {21u, 1u, {1248, 310, 2, 79}, {1232, 290, 0, 0}, {1232, 290, 0, 0}},
};
constexpr std::uint32_t kWaysIn = 0x14u, kUnderWater = 25u, kPoolLevel = 22u, kPoolWay = 2u, kStepsToTheTop = 12u;

bool g_on = true, g_changed = true, g_log = false;
bool g_open = false;  // The cave of Mission 3 part 1 has no wall at its end: see "The cave's end".
std::uint32_t g_wet_step[2] = {0u, 0u};

// The way in by the pool, of a kind that the game leaves out: nothing takes the soldier over the water, and it falls in it. So whoever comes in there waits under it for the
// part to start and leaps to the quay, whose edge is at x 146 and top at 40.
constexpr std::uint32_t kWayInUsed = 0x0300228Fu, kPartStarts = 0x08009281u, kFalls = 0x08014E11u, kSpeedX = 8u, kSpeedY = 0xCu;
constexpr int kPoolX = 124, kPoolEdge = 146, kPoolWaits = -12, kPoolSurface = 12, kLandsAt = 212, kApart = 22, kLeapSteps = 36;
constexpr double kLeapSpeed = 15.0;
int g_leap[2] = {0, 0};  // Steps left of it, or -1 waiting for the part to start.

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, int value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | static_cast<std::uint32_t>(value & 0xFFFF) << shift);
}

bool is_level(std::uint32_t level) { return msa::read32(msa::read32(kLevels + level * kLevelSize) + kLevelRegions) == msa::read32(kLayers + kLayerRegions); }

const Way* way_here() {
    static std::uint32_t s_regions = 0u;
    static bool s_open = false;
    static const Way* s_way = nullptr;
    const std::uint32_t regions = msa::read32(kLayers + kLayerRegions);
    if (regions == s_regions && s_open == g_open) return s_way;
    s_regions = regions;
    s_open = g_open;
    s_way = nullptr;
    for (const Way& way : kWays) {
        if (is_level(way.level) && (!way.painted || g_open)) s_way = &way;
    }
    return s_way;
}

bool leads_there(std::uint32_t actor, const Way& way) {
    if (msa::read16(actor + kType) != kWayOut || msa::read32(actor + kState) == kFree) return false;
    return msa::read16(msa::read32(actor + kData) + kToLevel) == way.to;
}

bool is_near(std::uint32_t soldier, const Way& way) {
    if (soldier == 0u) return false;
    const std::uint32_t body = msa::read32(soldier + kBody);
    const int dx = s16(body + kPlaceX) - way.x, dy = s16(body + kPlaceY) - way.y;
    return dx > -kNear && dx < kNear && dy > -kNear * 4 && dy < kNear;
}

// The game takes a way out away once it is far, so it is made again as someone gets near.
void add_way(const Way& way) {
    if (!is_near(kFirst, way) && !is_near(msa::second_soldier(), way)) return;
    for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
        if (leads_there(msa::actor_at(i), way)) return;
    }
    const std::uint32_t actor = msa::spawn_enemy(kWayOut, way.x, way.y);
    if (actor == 0u) return;
    const std::uint32_t data = msa::read32(actor + kData);
    const int words[] = {static_cast<int>(way.to), static_cast<int>(way.way), way.left, way.bottom, way.width, way.height, way.water ? 0 : 1, -50, 60, 0};
    for (std::size_t i = 0; i < std::size(words); ++i) write16(data + static_cast<std::uint32_t>(i) * 2u, words[i]);
    if (g_log) std::fprintf(stderr, "[water] step %u: the way to level %u, %08X\n", msa::read16(kStep), way.to, actor);
}

void gets_wet(int who, std::uint32_t soldier, const Way& way) {
    if (soldier == 0u) return;
    const std::uint32_t body = msa::read32(soldier + kBody), now = msa::read32(kStep);
    const int x = s16(body + kPlaceX), y = s16(body + kPlaceY);
    if (x < way.x + way.left || y >= way.surface) return;
    if (now - g_wet_step[who] > 30u) msa::water_splash(soldier, way.surface);
    g_wet_step[who] = now;
}

void put(std::uint32_t body, int x, int y) {
    for (const std::uint32_t at : {0u, 0x14u, 0x1Cu}) msa::write32(body + at, static_cast<std::uint32_t>(x) << 16);
    for (const std::uint32_t at : {4u, 0x18u, 0x20u}) msa::write32(body + at, static_cast<std::uint32_t>(y) << 16);
}

void leaps_out_of_the_pool() {
    const std::uint32_t manager = msa::read32(kManagerState);
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = who == 0 ? kFirst : msa::second_soldier();
        if (soldier == 0u || msa::mariner_rises(who) || msa::read32(soldier + kState) != kFalls) {
            if (manager == kManagerPlays) g_leap[who] = 0;
            continue;
        }
        const std::uint32_t body = msa::read32(soldier + kBody);
        if (manager == kPartStarts && msa::read8(kWayInUsed) + 1u == kPoolWay) {
            g_leap[who] = -1;
            put(body, kPoolX - who * kApart, kPoolWaits);
            msa::write32(body + kSpeedX, 0u);
            msa::write32(body + kSpeedY, 0u);
        } else if (manager == kManagerPlays && g_leap[who] != 0) {
            if (g_leap[who] < 0) {
                g_leap[who] = kLeapSteps;
                msa::write32(body + kSpeedY, static_cast<std::uint32_t>(kLeapSpeed * 65536.0));
                msa::water_splash(soldier, kPoolSurface);
            }
            --g_leap[who];
            msa::write32(body + kSpeedX, static_cast<std::uint32_t>((kLandsAt - kPoolX) * 65536 / kLeapSteps));
        }
    }
}

// The cave's end. The low cave of Mission 3 part 1 ended in a wall, with the way out in front of it. The player's picture of the level, in art/scenery, takes the wall away and
// goes on with the cave to x 1372, past the end of the level's own art there. So with that picture the map does too: the floor and both ceilings, the soldier's and the one for
// shots, go on from x 1128 to the world's end, and the camera goes to the end of the picture. It is written in the ROM's copy in memory, so whatever reads the map sees it: a
// map of its own for the level's second and third regions, the third one also down to the world's last row, as it ended over the cave, and a list of zones with one more.
constexpr std::uint32_t kCaveRegions = 0x080986F0u, kSecondMap = 0x080986B8u, kThirdRegionEnd = 0x0809870Eu, kThirdChunk = 0x080986BCu, kZonesOfLevel = 0x0809CC9Cu;
constexpr std::uint32_t kGameMaps[2] = {0x0839FE90u, 0x083BE504u}, kGameCells = 0x08264D10u, kGameZones = 0x083DF31Cu, kZoneList = 0x03004434u;
constexpr std::uint32_t kOurMaps[2] = {0x087F0000u, 0x087F6000u}, kOurCells = 0x087F8000u, kOurZones = 0x087F9000u;  // The ROM has nothing there.
constexpr int kCaveRows = 84, kCaveColumns[2] = {126, 32}, kFirstColumns[2] = {28, 154}, kGameRows[2] = {84, 62};  // In tiles of 8, from the world's top.
constexpr int kLikeColumn = 140, kFromColumn = 141, kFromRow = 70, kCellsAcross = 16, kGameCellRows = 31, kCellRows = 42, kGameZoneCount = 9;
constexpr int kCaveZone[] = {960, 144, 528, 144, 24, 504, 1108, 496};  // Where one is, from its top left, then the camera's box. The view ends at x 1372.
constexpr int kWallX = 1160, kWallRow = 611, kPaintedFrom = 1096, kPaintedRow = 496;

void rom16(std::uint32_t address, std::uint32_t value) {
    std::uint8_t* const rom = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase);
    rom[0] = static_cast<std::uint8_t>(value);
    rom[1] = static_cast<std::uint8_t>(value >> 8);
}

void rom32(std::uint32_t address, std::uint32_t value) {
    rom16(address, value);
    rom16(address + 2u, value >> 16);
}

// A tile of one of the game's maps: each column starts by how far its tiles are.
std::uint32_t tile_of(std::uint32_t map, int column, int row) {
    const std::uint32_t at = map + static_cast<std::uint32_t>(column) * 2u;
    return msa::read16(at + (msa::read16(at) + static_cast<std::uint32_t>(row)) * 2u);
}

bool wall_painted_over() {
    msa::PaintedLayer art;
    if (!msa::painted_layer(kCaveRegions, &art)) return false;
    const int x = kWallX - art.left, y = kWallRow - art.top;
    return x >= 0 && y >= 0 && x < art.width && y < art.height && (art.pixels[static_cast<std::size_t>(y) * art.width + x] & 0x8000u) != 0u;
}

void open_cave(bool open) {
    if (open) {
        for (int region = 0; region < 2; ++region) {
            const std::uint32_t map = kOurMaps[region];
            for (int column = 0; column < kCaveColumns[region]; ++column) {
                const int first = kCaveColumns[region] - column + column * kCaveRows;
                rom16(map + static_cast<std::uint32_t>(column) * 2u, static_cast<std::uint32_t>(first));
                for (int row = 0; row < kCaveRows; ++row) {
                    const bool cave = kFirstColumns[region] + column >= kFromColumn && row >= kFromRow;
                    const std::uint32_t word = cave ? tile_of(kGameMaps[0], kLikeColumn - kFirstColumns[0], row) : row < kGameRows[region] ? tile_of(kGameMaps[region], column, row) : 0u;
                    rom16(map + static_cast<std::uint32_t>(column + first + row) * 2u, word);
                }
            }
        }
        for (int i = 0; i < kCellsAcross * kCellRows; ++i) rom16(kOurCells + static_cast<std::uint32_t>(i) * 2u, i < kCellsAcross * kGameCellRows ? msa::read16(kGameCells + static_cast<std::uint32_t>(i) * 2u) : 0u);
        for (int i = 0; i < 8; ++i) rom16(kOurZones + static_cast<std::uint32_t>(i) * 2u, static_cast<std::uint32_t>(kCaveZone[i]));
        for (int i = 0; i < (kGameZoneCount + 1) * 8; ++i) rom16(kOurZones + 16u + static_cast<std::uint32_t>(i) * 2u, msa::read16(kGameZones + static_cast<std::uint32_t>(i) * 2u));
    }
    rom32(kSecondMap, open ? kOurMaps[0] : kGameMaps[0]);
    rom16(kThirdRegionEnd, static_cast<std::uint32_t>(open ? kCellRows : kGameCellRows) - 1u);
    rom16(kThirdChunk + 2u, static_cast<std::uint32_t>(open ? kCellRows : kGameCellRows) * 16u);
    rom16(kThirdChunk + 6u, static_cast<std::uint32_t>(open ? kCellRows : kGameCellRows));
    rom32(kThirdChunk + 0xCu, open ? kOurCells : kGameCells);
    rom32(kThirdChunk + 0x10u, open ? kOurMaps[1] : kGameMaps[1]);
    rom32(kZonesOfLevel, open ? kOurZones : kGameZones);
}

void step(std::uint32_t) {
    // A state from before the change has the other list of zones.
    if (msa::read32(kZoneList) == (g_open ? kGameZones : kOurZones)) msa::write32(kZoneList, g_open ? kOurZones : kGameZones);
    if (g_on && is_level(kPoolLevel)) leaps_out_of_the_pool();
    if (!g_on || msa::read32(kManagerState) != kManagerPlays) return;
    if (is_level(kUnderWater)) {
        // Out by the top of the well: gone from the view in these steps, and not in the game's 60.
        for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
            const std::uint32_t actor = msa::actor_at(i);
            if (msa::read16(actor + kType) != kWayOut || msa::read32(actor + kState) != kWayOutLeaves) continue;
            const std::uint32_t timer = msa::read32(actor + kData) + kLeaveTimer;
            if (msa::read16(timer) > kStepsToTheTop && msa::read16(timer) < 0x8000u) write16(timer, kStepsToTheTop);
        }
    }
    const Way* const way = way_here();
    if (way == nullptr || msa::mariner_scene()) return;  // There mariner.cpp's submarines take them.
    add_way(*way);
    if (!way->water) return;
    gets_wet(0, kFirst, *way);
    gets_wet(1, msa::second_soldier(), *way);
    for (int i = 0; i < static_cast<int>(msa::kMostActors); ++i) {
        const std::uint32_t actor = msa::actor_at(i);
        if (!leads_there(actor, *way) || msa::read32(actor + kState) != kWayOutLeaves) continue;
        const std::uint32_t timer = msa::read32(actor + kData) + kLeaveTimer;
        if (msa::read16(timer) > 1u && msa::read16(timer) < 0x8000u) write16(timer, 1);
    }
}

// Out of Mission 4's water, by the pool.
void way_out_steps(std::uint32_t) {
    if (!g_on || !is_level(kUnderWater)) return;
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData);
    if (msa::read16(data + kToLevel) == kPoolLevel) write16(data + kToWay, static_cast<int>(kPoolWay));
}

bool pit_height(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const Way* const way = way_here();
    const bool leaps = (g_leap[0] != 0 || g_leap[1] != 0) && static_cast<std::int16_t>(cpu->R[0] & 0xFFFFu) < kPoolEdge && is_level(kPoolLevel);
    if (!leaps && !msa::mariner_rises(0) && !msa::mariner_rises(1) && (way == nullptr || !way->water || static_cast<std::int16_t>(cpu->R[0] & 0xFFFFu) < way->x + way->left)) return false;
    cpu->R[0] = static_cast<std::uint32_t>(kNoPit);
    msa::guest_return(cpu);
    return true;
}

// There is no machine yet when features install, so the ROM's copy in memory is written on a frame.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    const bool open = g_on && wall_painted_over();
    if (!g_changed && open == g_open) return;
    if (open != g_open) open_cave(open);
    g_changed = false;
    g_open = open;
    std::uint8_t* const rom = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr());
    for (const Entry& entry : kEntries) {
        const std::uint32_t at = msa::read32(kLevels + entry.level * kLevelSize + kWaysIn) + entry.index * 16u;
        for (std::uint32_t word = 0u; word < 4u; ++word) {
            const std::uint32_t value = static_cast<std::uint32_t>((g_open ? entry.painted : g_on ? entry.ours : entry.game)[word]);
            for (std::uint32_t byte = 0u; byte < 4u; ++byte) rom[at - kRomBase + word * 4u + byte] = static_cast<std::uint8_t>(value >> byte * 8u);
        }
    }
}

// On foot, the pier's opening is only reached over the hole at the bottom left of Mission 4 part 1, whose steel column is as tall as a jump is high: the game lets one over it
// from the last 3 pixels of the floor alone. So the floor goes on to the end of its art, and the column's corner is a slope. At the end of 0x08000EC4, as in tank_steps.cpp.
constexpr std::uint32_t kHoleLevel = 21u, kFloorWord = 0x0004u, kSteepLow = 0x00DCu, kSteepHigh = 0x00E0u;
constexpr int kHoleWorld = 1024, kFloorRow = 56, kFloorFrom = 480, kFloorTo = 495, kColumn = 536, kCorner = 544, kColumnTop = 104;
void map_word(std::uint32_t) {
    const int x = static_cast<int>(g_cpu.R[12] & 0xFFFFu) & ~7, y = (kHoleWorld - 1 - static_cast<int>(g_cpu.R[5] & 0xFFFFu)) & ~7;
    if (!g_on || x < kFloorFrom || x > kCorner || (y != kFloorRow && y != kColumnTop && y != kColumnTop - 8) || !is_level(kHoleLevel)) return;
    if (y == kFloorRow) {
        if (x <= kFloorTo) g_cpu.R[7] = kFloorWord;
    } else if (x == kColumn) {
        g_cpu.R[7] = 0u;
    } else if (x == kCorner) {
        g_cpu.R[7] = y == kColumnTop ? kSteepHigh : kSteepLow;
    }
}

void changed(bool on) {
    g_on = on;
    g_changed = true;
}

// The loose rocks of Mission 3's water, once broken, stay so while the part lasts. The game puts a whole one again each time its place comes into view, which closed the cave
// behind whoever had opened it. A bit for each, in memory that a state brings, by their record, whose place the editor can change (spawns.cpp).
constexpr std::uint32_t kBrokenRocks = 0x0200FB88u, kLooseRock = 0xB7u, kRockBreaks = 0x0802FF90u, kPartLoads = 0x08009090u;
constexpr std::uint32_t kRockRecords[] = {0x083D63D2u, 0x083D6498u};  // Any other is one of the player's, from the editor, whose file says when it is made.

// The bit of the one that was at a place.
std::uint32_t rock_bit(int x, int y) {
    std::uint32_t bit = 1u;
    for (const std::uint32_t record : kRockRecords) {
        if (static_cast<std::int16_t>(msa::read16(record + 4u)) == x && std::abs(static_cast<std::int16_t>(msa::read16(record + 6u)) - y) <= 2) return bit;
        bit <<= 1;
    }
    return 0u;
}

constexpr std::uint32_t kReturnsHere = 0xF0000001u;
std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[3] = r3;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

// Shot, it blinks in the red of what drives when it is hit: the game counts the hits for the blink of any actor, but this one has no palette for it and lets the count be. And it
// breaks with an explosion, in place of going away at once: the player's word of 2026-12-24.
constexpr std::uint32_t kRockSteps = 0x0802FF74u, kGetPalette = 0x08003DBCu, kLitPalette = 0x039u, kSlotNow = 0x26u, kLitSlot = 0x28u, kBlink = 0x29u, kSlots = 0x2Au, kSlotCount = 0x2Eu;
constexpr std::uint32_t kNew = 0x080041E0u, kPlaced = 0x0800750Cu, kNoActor = 0x020004E0u, kSmallBlast = 0x0802C679u, kBigBlast = 0x0802C6D1u;
constexpr struct {
    std::uint32_t kind;
    int x, up;
} kRockBlasts[] = {{kBigBlast, 32, -56}, {kSmallBlast, 8, -34}, {kSmallBlast, 56, -38}, {kSmallBlast, 18, -62}, {kSmallBlast, 48, -66}};  // From its place, its top left corner.

void rock_steps(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (msa::read16(actor + kType) != kLooseRock) return;
    if (msa::read8(actor + kSlotCount) != 1u) return;
    // The count it has is 0xFF, for never. Asking for a palette makes it the one that the actor is drawn with.
    gba::GbaBus* bus = gbarecomp::active_bus();
    const std::uint8_t own = msa::read8(actor + kSlotNow);
    guest_call(kGetPalette, actor, kLitPalette, 0u);
    bus->write8(actor + kSlotNow, own);
    bus->write8(actor + kBlink, 0u);
    bus->write8(actor + kLitSlot, msa::read8(actor + kSlotCount) == 2u ? msa::read8(actor + kSlots + 1u) : own);
}

void rock_breaks(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    if (msa::read16(actor + 4u) != kLooseRock) return;
    for (const auto& blast : kRockBlasts) {
        const std::uint32_t made = guest_call(kNew, actor, blast.kind, 0x10u);
        if (made != kNoActor) guest_call(kPlaced, actor, made, static_cast<std::uint32_t>(blast.x), static_cast<std::uint32_t>(blast.up));
    }
    const std::uint32_t body = msa::read32(actor + 0xA4u);
    msa::write32(kBrokenRocks, msa::read32(kBrokenRocks) | rock_bit(static_cast<std::int16_t>(msa::read16(body + 0x16u)), static_cast<std::int16_t>(msa::read16(body + 0x1Au))));
}

void part_loads(std::uint32_t) { msa::write32(kBrokenRocks, 0u); }

void install() {
    g_log = std::getenv("MSA_WATER_LOG") != nullptr;
    msa::before(kRockSteps, rock_steps);
    msa::before(kRockBreaks, rock_breaks);
    msa::before(kPartLoads, part_loads);
    msa::before(kUpdateButtons, step);
    msa::before(kWayOutStep, way_out_steps);
    msa::before(0x08000F64u, map_word);
    msa::replace("water_no_pit", kPitHeight, pit_height);
}

}  // namespace

bool msa::hides_painted(std::uint32_t regions, int x, int row) { return !g_on && regions == kCaveRegions && x >= kPaintedFrom && row >= kPaintedRow; }

bool msa::rock_is_broken(std::uint32_t record) {
    return (record == kRockRecords[0] && (read32(kBrokenRocks) & 1u) != 0u) || (record == kRockRecords[1] && (read32(kBrokenRocks) & 2u) != 0u);
}

MSA_LIVE_FEATURE(water_paths, "water_paths", nullptr, install, frame, changed);
