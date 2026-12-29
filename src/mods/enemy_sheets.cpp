// See enemy_sheets.h, and CLAUDE.md, "The Japanese soldiers" and "The natives".
#include "enemy_sheets.h"

#include "gba_ppu.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <unordered_map>
#include <utility>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kManagerState = 0x02000108u, kPartComesIn = 0x08009281u;
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u, kSpritesBeingBuilt = 0x03000C88u, kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;
constexpr std::uint32_t kStartSong = 0x08071FA8u, kAfterAnimationSound = 0x08011A6Bu, kPalettes = 0x083CD108u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kHitCount = 0x29u, kBlinkPalette = 0x039u;  // Odd while it blinks, and the palette it blinks in.
constexpr std::uint32_t kState = 8u, kFlip = 0x27u, kPriority = 0x2Fu, kDepth = 0x34u, kAnimation = 0x78u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kDead = 0xBCu;
// The code of the game's explosions, and in an explosion's data, from +0x70 on free, that another takes its place.
constexpr std::uint32_t kExplosionFirst = 0x0802C600u, kExplosionEnd = 0x0802CC00u, kData = 0xCCu, kDataMark = 0x70u, kNotDrawn = 0xA5C9u, kExplosionDepth = 0x1001u;
constexpr std::uint32_t kRecordStart = 8u, kRecordLeft = 0x18u, kIsDead = 0x80u, kOnGround = 0x80u, kLooksRight = 1u;

// A death, in 16ths of a pixel a step with Y up, as soldier_deaths.cpp has them.
constexpr int kUnit = 16, kGravity = 9, kFallMost = -6 * kUnit, kThrownSide = 34, kThrownUp = 72, kBurnSpeed = 20, kBurnSteps = 40;
constexpr int kFeetCanClimb = 6, kFeetCanDrop = 10, kHoldSteps = 20, kBlinkSteps = 12, kStepsAFrame = 2;
constexpr int kMostDeaths = 256, kMostEffects = 208;  // Of all of them, how many there may be for smoke to add one more.

struct Death {
    std::uint32_t actor = 0u;  // While the game's is still there.
    const msa::Sheet* sheet = nullptr;
    const std::vector<std::uint32_t>* set = nullptr;
    const std::vector<std::uint32_t>* then = nullptr;
    const std::vector<std::uint32_t>* after = nullptr;
    int body = 0, shakes = 0, after_from = 0;
    int frame = 0, steps = 0, held = 0, lies = 0, pace = kStepsAFrame, x = 0, y = 0, vx = 0, vy = 0;
    bool mirrored = false, airborne = false, runs = false, stays = true, smoke = false, silent = false, shades = true, floats = false, done = false;
    int priority = 1;
    std::uint32_t depth = 0u, follows = 0u;  // Follows: whose place an effect stays on.
};
std::vector<Death> g_deaths;
std::vector<std::uint32_t> g_over;  // Actors of the game whose death here is over, while they are still there.

struct Shown {
    const msa::SheetCel* cel;
    int left, top, key;
    bool mirrored;
};
Shown g_built[kMostDeaths], g_shown[kMostDeaths];
int g_built_count = 0, g_shown_count = 0;

bool g_installed = false, g_faded = false;
std::uint16_t g_levels[3][32];
std::uint32_t g_last_step = 0xFFFFFFFFu, g_manager = 0u;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

// An animation that has ended, command 04, plays its last wait again and again until what its actor does changes, as one in the air until he lands. The
// game has one picture for it, and with several of the arcade's in that wait they went round for as long as that took: it stays on the last of them.
// By the animation's record, the place it was at, on which step, and whether it has been through it. An animation starts at 0x080115DC.
constexpr std::uint32_t kAnimationStarts = 0x080115DCu;
struct Played {
    std::uint32_t place = 0u, step = 0u;
    bool through = false;
};
std::unordered_map<std::uint32_t, Played> g_played;

void animation_starts(std::uint32_t) { g_played.erase(g_cpu.R[0]); }

// How long the command at a place is. A call, 0A, has none after its number but for these: what Rumi weighs, and a soldier's steps, shots and grenades.
std::uint32_t length_at(std::uint32_t at) {
    switch (msa::read8(at)) {
        case 0x01u: return 8u;
        case 0x0Au: {
            const std::uint32_t called = msa::read8(at + 1u);
            return called == 0x2Eu ? 3u : called == 2u ? 4u : called >= 3u && called <= 5u ? 8u : 2u;
        }
        case 0x0Bu: return 3u;
        case 0x0Cu: return 4u;
        case 0x0Du: return 6u;
        default: return 2u;
    }
}

// Whether the wait at a place is an animation's last one, and it does not go round by itself.
bool is_the_last(std::uint32_t at) {
    for (int i = 0; i < 64; ++i) {
        const std::uint32_t command = msa::read8(at);
        if (command == 0u) return msa::read8(at + 2u) == 4u;
        if (command == 2u || command == 3u || command == 4u) return false;
        at += length_at(at);
    }
    return false;
}

bool been_through(std::uint32_t record, std::uint32_t place, int left) {
    Played& played = g_played[record];
    const std::uint32_t step = msa::read16(kSteps);
    if (played.step == step && played.place == place) return played.through;
    // It starts its wait again, with nothing left of the one before, at the same place and a step or two on.
    const bool again = played.place == place && ((step - played.step) & 0xFFFFu) <= 2u && (played.through || left <= 0);
    played = {place, step, again && is_the_last(place)};
    return played.through;
}

// The entries get their colors from the ROM's palette as it is in memory on first use, so with what palettes.txt changes.
void color(msa::Sheet& sheet) {
    if (sheet.colored) return;
    sheet.colored = true;
    const std::uint32_t colors = msa::read32(kPalettes + (sheet.palette >> 9) * 4u) + (sheet.palette & 0x1FFu) * 32u;
    for (msa::SheetCel& cel : sheet.cels) {
        for (auto& pixels : cel.pixels) {
            for (std::uint16_t& pixel : pixels) {
                if ((pixel & 0xC000u) == 0x4000u) pixel = static_cast<std::uint16_t>(0x8000u | (msa::read16(colors + (pixel & 15u) * 2u) & 0x7FFFu));
            }
        }
    }
}

bool floor_under(int x, int y) { return msa::map_solid(x, y - 1); }

bool walk(Death& death, int way) {
    const int x = death.x / kUnit, y = death.y / kUnit, next = x + way;
    if (msa::map_solid(next, y + kFeetCanClimb)) return false;
    int floor = y + kFeetCanClimb;
    while (floor > y - kFeetCanDrop && !floor_under(next, floor)) --floor;
    if (floor <= y - kFeetCanDrop) return false;
    death.x += way * kUnit;
    death.y = floor * kUnit;
    return true;
}

void fly(Death& death) {
    const int y = death.y / kUnit;
    death.vy = std::max(death.vy - kGravity, kFallMost);
    if (death.vx != 0 && !msa::map_solid((death.x + death.vx) / kUnit, y + kFeetCanClimb)) death.x += death.vx;
    const int next_y = (death.y + death.vy) / kUnit;
    for (int row = y; death.vy < 0 && row >= next_y; --row) {
        if (!floor_under(death.x / kUnit, row)) continue;
        death.y = row * kUnit;
        death.vx = death.vy = 0;
        death.airborne = false;
        return;
    }
    death.y += death.vy;
}

void step(Death& death) {
    if (death.body != 0) {
        const int leans = msa::body_step(death.body);
        if (leans >= 0) {
            death.frame = leans % death.shakes;
            return;
        }
        death.body = 0;
        death.frame = death.shakes;
        if (death.after != nullptr && leans != msa::kBodyThrown) death.set = death.after, death.frame = death.after_from, death.lies = 0;
        return;
    }
    const bool turn = ++death.steps % death.pace == 0;
    const int last = static_cast<int>(death.set->size()) - 1;
    if (death.airborne && !death.floats) fly(death);
    if (death.then != nullptr) {
        // On fire, around and around for a while.
        if (turn) death.frame = (death.frame + 1) % (last + 1);
        if (death.runs && !death.airborne) {
            for (int moved = (death.steps - 1) * kBurnSpeed / kUnit; moved < death.steps * kBurnSpeed / kUnit; ++moved) walk(death, death.mirrored ? 1 : -1);
        }
        if (death.steps >= kBurnSteps && !death.airborne) death.set = death.then, death.then = nullptr, death.frame = 0;
        return;
    }
    if (death.airborne && death.lies != 0 && death.frame >= death.lies - 1) {
        death.frame = death.lies - 1;
    } else if (death.frame < last) {
        death.frame += turn ? 1 : 0;
    } else if (turn || death.held > 0) {
        if (!death.stays || ++death.held > kHoldSteps + kBlinkSteps) death.done = true;
    }
}

const msa::SheetCel& cel_of(const Death& death) { return death.sheet->cels[(*death.set)[static_cast<std::size_t>(death.frame)]]; }
bool seen(const Death& death) { return death.held <= kHoldSteps || (death.held & 1) == 0; }
// The first frames of a fall have the feet up to 3 over the ground, as it is thrown: while it shakes on them they are on it.
int top_of(const Death& death, const msa::SheetCel& cel) { return death.body != 0 ? -static_cast<int>(cel.height) : cel.top; }
int left_of(const msa::SheetCel& cel, bool mirrored) { return mirrored ? -(cel.left + cel.width) : cel.left; }

void part_comes_in();

void sorted_to_oam_buffer(std::uint32_t) {
    g_built_count = 0;
    const std::uint32_t now = msa::read16(kSteps);
    const bool new_step = now != g_last_step;
    // A new part, by the level manager: the game asks for the load (0x08009090) as the picture starts to go dark, 16 steps before the part changes, and what
    // died in those steps went on into the next part.
    const std::uint32_t manager = msa::read32(kManagerState);
    if (manager != g_manager && (manager == kPartComesIn || manager == kFreeActor)) part_comes_in();
    g_manager = manager;
    if (g_last_step != 0xFFFFFFFFu && static_cast<std::int16_t>(static_cast<std::uint16_t>(now - g_last_step)) < 0) msa::clear_sheet_deaths();
    g_last_step = now;
    const auto gone = [](std::uint32_t actor) { return msa::read32(actor + kState) == kFreeActor || (msa::read8(actor + kDead) & kIsDead) == 0u; };
    g_over.erase(std::remove_if(g_over.begin(), g_over.end(), gone), g_over.end());
    for (Death& death : g_deaths) {
        if (death.actor != 0u && gone(death.actor)) death.actor = 0u;
        if (new_step) step(death);
        if (death.follows != 0u && msa::read32(death.follows + kState) == kFreeActor) death.follows = 0u;
        if (death.follows != 0u) {
            const std::uint32_t body = msa::read32(death.follows + kBody);
            death.x = s16(body + kBodyX) * kUnit;
            death.y = s16(body + kBodyY) * kUnit;
        }
        if (death.done && death.actor != 0u) g_over.push_back(death.actor);
    }
    g_deaths.erase(std::remove_if(g_deaths.begin(), g_deaths.end(), [](const Death& death) { return death.done; }), g_deaths.end());
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    for (const Death& death : g_deaths) {
        if (!seen(death)) continue;
        const msa::SheetCel& cel = cel_of(death);
        g_built[g_built_count++] = {&cel, death.x / kUnit - camera_x + left_of(cel, death.mirrored), 160 - (death.y / kUnit - camera_y) + top_of(death, cel),
                                    death.priority * 256 + std::min(msa::sprites_in_front(static_cast<int>(death.depth)), 127) + (death.smoke ? 1 : 0), death.mirrored};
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
    const int line = y - shown.top - dy;
    if (line < 0 || line >= shown.cel->height) return 1;
    span->pixels = shown.cel->pixels[shown.mirrored ? 1 : 0].data() + static_cast<std::size_t>(line) * shown.cel->width;
    span->x = shown.left + dx;
    span->width = shown.cel->width;
    span->key = shown.key;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

// A scream in place of the game's cry, which is in the animation it goes on with.
bool song_asked(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[14] != kAfterAnimationSound) return false;
    for (const Death& death : g_deaths) {
        if (death.actor != cpu->R[8] || !death.silent) continue;
        msa::guest_return(cpu);
        return true;
    }
    return false;
}

// An explosion that a sheet's takes the place of draws nothing.
bool explosion_art(std::uint32_t actor, bool, msa::Picture*) {
    if (msa::actor_number(actor) < 0) return false;
    const std::uint32_t state = msa::read32(actor + kState);
    return state >= kExplosionFirst && state < kExplosionEnd && (msa::read32(msa::read32(actor + kData) + kDataMark) & 0xFFFFu) == kNotDrawn;
}

void part_comes_in() {
    msa::clear_sheet_deaths();
    g_played.clear();
}

std::uint32_t read_u32(std::ifstream& file) {
    std::uint32_t value = 0u;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

bool read_list(std::ifstream& file, std::size_t cels, std::vector<std::uint32_t>* list) {
    list->resize(std::min(read_u32(file), 4096u));
    file.read(reinterpret_cast<char*>(list->data()), static_cast<std::streamsize>(list->size() * 4u));
    return file && !list->empty() && std::all_of(list->begin(), list->end(), [cels](std::uint32_t cel) { return cel < cels; });
}

// "MSAJ", u32 cels, slots and sets. A cel: s16 left and top, u16 width and height, its pixels. A slot: u32 place, length and a list. A set: 8 bytes of
// name and a list. A list: u32 how many, and so many u32.
bool read_sheet(std::ifstream& file, msa::Sheet* sheet) {
    char magic[4] = {};
    if (!file.read(magic, 4) || std::memcmp(magic, "MSAJ", 4) != 0) return false;
    sheet->cels.resize(std::min(read_u32(file), 4096u));
    const std::uint32_t slots = read_u32(file), sets = read_u32(file);
    for (msa::SheetCel& cel : sheet->cels) {
        std::int16_t place[2] = {};
        std::uint16_t size[2] = {};
        file.read(reinterpret_cast<char*>(place), sizeof(place));
        file.read(reinterpret_cast<char*>(size), sizeof(size));
        cel.left = place[0], cel.top = place[1], cel.width = size[0], cel.height = size[1];
        cel.pixels[0].resize(static_cast<std::size_t>(cel.width) * cel.height);
        file.read(reinterpret_cast<char*>(cel.pixels[0].data()), static_cast<std::streamsize>(cel.pixels[0].size() * 2u));
        cel.pixels[1] = cel.pixels[0];
        for (int row = 0; row < cel.height; ++row) {
            const auto start = cel.pixels[1].begin() + static_cast<std::ptrdiff_t>(row) * cel.width;
            std::reverse(start, start + cel.width);
        }
    }
    for (std::uint32_t i = 0u; i < slots && file; ++i) {
        const std::uint32_t at = read_u32(file);
        msa::SheetSlot slot;
        slot.length = std::max(read_u32(file), 1u);
        if (!read_list(file, sheet->cels.size(), &slot.cels)) return false;
        sheet->slots[at] = slot;
    }
    for (std::uint32_t i = 0u; i < sets && file; ++i) {
        char name[9] = {};
        file.read(name, 8);
        if (!read_list(file, sheet->cels.size(), &sheet->sets[name])) return false;
    }
    return static_cast<bool>(file);
}

// An animation's commands: a wait, a frame to show, where a loop starts, its end and the end of it all. And how long each is: a frame's 8, three that set a
// word of the game's 3, 4 and 6, and the rest 2.
constexpr std::uint32_t kRomFirst = 0x08000000u, kRomEnd = 0x08800000u, kCommandFrame = 2u;
constexpr std::uint32_t kWaits = 0u, kShows = 1u, kLoopsFrom = 2u, kLoops = 3u, kEnds = 4u;
}  // namespace

bool msa::load_sheet(const char* name, std::uint32_t palette, const std::vector<std::string>& sets, Sheet* sheet) {
    std::ifstream file(next_to_exe(name), std::ios::binary);
    sheet->palette = palette;
    if (read_sheet(file, sheet) && std::all_of(sets.begin(), sets.end(), [sheet](const std::string& set) { return sheet->sets.count(set) != 0u; })) {
        std::fprintf(stderr, "[msa] %s: %d frames\n", name, static_cast<int>(sheet->cels.size()));
        return true;
    }
    *sheet = Sheet{};
    return false;
}

msa::Sheet& msa::sheet_worn(const Sheet& sheet, std::uint32_t palette, void (*made)(Sheet&)) {
    static std::map<std::pair<const Sheet*, std::uint32_t>, Sheet> copies;
    const auto [found, is_new] = copies.try_emplace({&sheet, palette}, sheet);
    if (is_new) {
        found->second.palette = palette;
        if (made != nullptr) made(found->second);
    }
    return found->second;
}

const msa::SheetCel* msa::sheet_lit(Sheet& sheet, std::uint32_t actor, const SheetCel* cel) {
    const int count = static_cast<std::int8_t>(read8(actor + kHitCount));
    if (cel == nullptr || count < 0 || (count & 1) == 0) return cel;
    const auto all_alike = [](Sheet& copy) {
        copy.colored = false;  // It is a copy of one that has its colors by now.
        for (SheetCel& one : copy.cels)
            for (auto& pixels : one.pixels)
                for (std::uint16_t& pixel : pixels)
                    if (pixel != 0u) pixel = 0x4001u;
    };
    Sheet& blinking = sheet_worn(sheet, kBlinkPalette, all_alike);
    color(blinking);
    return &blinking.cels[static_cast<std::size_t>(cel - sheet.cels.data())];
}

const msa::SheetCel* msa::sheet_cel(Sheet& sheet, std::uint32_t actor) { return sheet_cel_of(sheet, read32(actor + kAnimation)); }

const msa::SheetCel* msa::sheet_cel_of(Sheet& sheet, std::uint32_t record) {
    const auto found = sheet.slots.find(read32(record));
    if (found == sheet.slots.end()) return nullptr;
    color(sheet);
    // How far the game's wait has gone, in 256ths of a half step.
    const SheetSlot& slot = found->second;
    const int left = s16(record + kRecordLeft), all = static_cast<int>(slot.length) << 8;
    const int gone = left <= 0 ? 0 : std::clamp(all - left, 0, all - 1);
    if (slot.cels.size() > 1u && been_through(record, read32(record), left)) return &sheet.cels[slot.cels.back()];
    return &sheet.cels[slot.cels[static_cast<std::size_t>(gone) * slot.cels.size() / static_cast<std::size_t>(all)]];
}

const msa::SheetCel* msa::sheet_cel(Sheet& sheet, const char* set, std::size_t index) {
    const auto found = sheet.sets.find(set);
    if (found == sheet.sets.end() || index >= found->second.size()) return nullptr;
    color(sheet);
    return &sheet.cels[found->second[index]];
}

msa::Picture msa::sheet_picture(const SheetCel& cel, bool flipped) {
    return {left_of(cel, flipped), cel.top, cel.width, cel.height, cel.pixels[flipped ? 1 : 0].data()};
}

int msa::sheet_frame(std::uint32_t actor) {
    const std::uint32_t record = read32(actor + kAnimation), start = read32(record + kRecordStart);
    std::uint32_t at = read32(record);
    for (int tries = 0; tries < 8; ++tries) {
        if (at < kRomFirst || at >= kRomEnd) return -1;
        const std::uint32_t command = read8(at);
        if (command == kShows) return static_cast<std::int16_t>(read8(at + kCommandFrame) << 8 | read8(at + kCommandFrame + 1u));
        if (command == kWaits || command == kEnds) return -1;
        if (command == kLoops) {
            // Back to after the last 02 before it, or to the start, which the game makes the loop's start once it has been around.
            std::uint32_t back = start;
            for (std::uint32_t walk = start; walk >= kRomFirst && walk < at;) {
                const std::uint32_t passed = read8(walk);
                walk += length_at(walk);
                if (passed == kLoopsFrom) back = walk;
            }
            if (back == at) return -1;
            at = back;
        } else {
            at += length_at(at);
        }
    }
    return -1;
}

std::uint32_t msa::sheet_chance(std::uint32_t actor) {
    std::uint32_t value = actor ^ static_cast<std::uint32_t>(read16(kSteps)) << 16;
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    return value ^ (value >> 16);
}

void msa::sheet_death(Sheet& sheet, std::uint32_t actor, const SheetDeath& how) {
    if (static_cast<int>(g_deaths.size()) >= kMostDeaths || sheet_death_of(actor)) return;
    color(sheet);
    const std::uint32_t body = read32(actor + kBody);
    Death death;
    death.actor = actor;
    death.sheet = &sheet;
    death.set = &sheet.sets.at(how.set);
    death.then = how.then != nullptr ? &sheet.sets.at(how.then) : nullptr;
    death.x = s16(body + kBodyX) * kUnit;
    death.y = s16(body + kBodyY) * kUnit;
    death.mirrored = (read8(actor + kFlip) & kLooksRight) != 0u;
    death.airborne = (read8(actor + kFlip) & kOnGround) == 0u && !floor_under(death.x / kUnit, death.y / kUnit);
    death.priority = read8(actor + kPriority) & 3;
    death.depth = read16(actor + kDepth);
    death.runs = how.runs;
    death.lies = how.lies;
    death.frame = std::clamp(how.from, 0, static_cast<int>(death.set->size()) - 1);
    death.floats = how.floats;
    death.stays = how.stays;
    death.shades = how.shadow && how.then == nullptr && how.stays;  // Fire and what comes apart in the air give no shadow.
    if (how.thrown) {
        death.vx = death.mirrored ? -kThrownSide : kThrownSide;
        death.vy = kThrownUp;
        death.airborne = true;
    }
    if (how.shakes > 0 && !death.airborne) {
        death.body = body_stands(actor);
        death.shakes = how.shakes;
        death.after = how.after != nullptr ? &sheet.sets.at(how.after) : nullptr;
        death.after_from = how.after_from;
    }
    death.silent = scream(how.scream);
    g_deaths.push_back(death);
}

void msa::sheet_effect(Sheet& sheet, const char* set, int x, int y, int priority, std::uint32_t depth, int steps_a_frame, bool over, bool flipped, std::uint32_t follows) {
    if (static_cast<int>(g_deaths.size()) >= kMostEffects) return;
    color(sheet);
    Death effect;
    effect.sheet = &sheet;
    effect.set = &sheet.sets.at(set);
    effect.x = x * kUnit;
    effect.y = y * kUnit;
    effect.priority = priority;
    effect.depth = depth;
    effect.pace = steps_a_frame;
    effect.mirrored = flipped;
    effect.follows = follows;
    effect.smoke = !over;  // Behind what else is drawn from pictures with as many sprites in front.
    effect.stays = effect.shades = false;
    g_deaths.push_back(effect);
}

void msa::sheet_explosion(Sheet& sheet, const char* set, std::uint32_t explosion, std::uint32_t from, int steps_a_frame) {
    if (actor_number(explosion) < 0 || !feature_on("sprite_art")) return;
    const std::uint32_t mark = read32(explosion + kData) + kDataMark, body = read32(from + kBody);
    write32(mark, (read32(mark) & 0xFFFF0000u) | kNotDrawn);
    sheet_effect(sheet, set, s16(body + kBodyX), s16(body + kBodyY), 1, kExplosionDepth, steps_a_frame);
}

bool msa::sheet_death_of(std::uint32_t actor) {
    return std::any_of(g_deaths.begin(), g_deaths.end(), [actor](const Death& death) { return death.actor == actor; }) ||
           std::find(g_over.begin(), g_over.end(), actor) != g_over.end();
}

bool msa::nobody_stands() {
    constexpr std::uint32_t kPlayer = 0x020048A0u;
    const std::uint32_t second = second_soldier();
    return (read8(kPlayer + kDead) & kIsDead) != 0u && (second == 0u || (read8(second + kDead) & kIsDead) != 0u);
}

void msa::clear_sheet_deaths() {
    g_deaths.clear();
    g_over.clear();
}

void msa::install_sheets() {
    if (g_installed) return;
    g_installed = true;
    msa::keep_here("sheet_deaths", g_deaths);
    msa::keep_here("sheet_deaths_over", g_over);
    msa::keep_here("sheet_deaths_step", g_last_step);
    msa::keep_here("sheet_deaths_manager", g_manager);
    replace("sheets_voice", kStartSong, song_asked, true);  // Ahead of game_sounds.cpp's.
    before(kSortedToOamBuffer, sorted_to_oam_buffer);
    before(kBufferToOam, buffer_to_oam);
    before(kSendPalettes, palettes_sent);
    before(kAnimationStarts, animation_starts);
    msa::actor_art(explosion_art);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

int msa::sheet_death_pictures(DeathPicture* pictures, int most) {
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    int count = 0;
    for (const Death& death : g_deaths) {
        if (count == most) break;
        if (!seen(death) || !death.shades) continue;
        const SheetCel& cel = cel_of(death);
        pictures[count++] = {cel.pixels[death.mirrored ? 1 : 0].data(), death.x / kUnit - camera_x + left_of(cel, death.mirrored),
                             160 - (death.y / kUnit - camera_y) + top_of(death, cel), cel.width, cel.height, false, death.priority, death.depth};
    }
    return count;
}
