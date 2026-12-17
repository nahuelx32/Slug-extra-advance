// Enemies of the player's own, on top of those of the levels: who, where, how they come in and how many times again. The editor (editor.cmd,
// tools/editor.py) writes them in spawns.txt, tools/spawns.py turns that into build/spawns.txt, which has only numbers, and this reads it, again each time
// it changes, so what is moved in the editor moves in the game. Part of the modes' rule "Arcade enemies" (msa::arcade_enemies, from shields.cpp), or on
// in any case with MSA_EDITOR=1, as the editor starts the game. See CLAUDE.md, "The editor".
//
// The game's own ones are not touched. Each of these is in no group, so no fight waits for it.
//
// MSA_SPAWNS=path reads another file, for tests, and MSA_SPAWNS_LOG=1 prints each one made and gone.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "gba_ppu.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kUpdateButtons = 0x0800315Cu, kLevelLoads = 0x08009090u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kReturnsHere = 0xF0000001u, kRemoveActor = 0x08004334u, kActorLeaves = 0x080040C0u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kState = 8u, kFlip = 0x27u, kBody = 0xA4u, kDeadByte = 0xBCu, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kIsDead = 0x80u, kLooksRight = 1u;
constexpr std::uint32_t kWorldWidth = 0x03002BB0u + 0x81Au;
constexpr std::uint32_t kDataColor = 0x7Cu, kColorMark = 0xA5D0u, kFirstDressed = 0x16u, kLastDressed = 0x31u;  // As in soldier_colors.cpp.

// Kept in memory that states bring. A word for each place of this part: how many it has made, its actor's number and one, and the steps to wait.
constexpr std::uint32_t kKept = 0x0200FD40u, kMost = 128u;
// What the editor asks for, through the debug port: kGo and then where, for the game to go there, with its record of a way in made here.
constexpr std::uint32_t kAsked = 0x0200FF40u, kAskedPart = kAsked + 4u, kAskedX = kAsked + 8u, kAskedY = kAsked + 0xCu, kWayMade = 0x0200FF50u, kSinceLoad = 0x0200FF60u;
constexpr std::uint32_t kGo = 0x4F474445u, kGoing = 0x474E4F47u;
// In the load of a level, once its list of ways in is known (0x08009A90): the list, and which one. A way in of kind 0 is in place, with no walk.
constexpr std::uint32_t kWaysKnown = 0x080091F2u, kWays = 0x030022A8u, kWayWord = 0x030022A4u;

constexpr int kNearX = 216, kNearY = 190, kShownX = 176, kShownY = 120, kInsideX = 120, kInsideY = 100;  // From the middle of the GBA's picture.
constexpr int kPastTheSide = 14, kOverTheTop = 216, kFloorReach = 56, kNarrow = 320, kRoomSide = 4;
constexpr int kStepsOfASecond = 30, kFirstSteps = 12;

enum From { kFromPlace, kFromLeft, kFromRight, kFromSky };
enum Start { kAsItIs, kLooksOut, kTakesCover };
enum Flags { kMoves = 1, kFlies = 2, kFalls = 4, kRolls = 8 };  // It can come in by a side, it needs no floor, it always comes from the sky, and it never does.

struct Place {
    int id, mission, part, x, y, type, flags, from, start, times, wait, after, right, color;
    std::vector<int> words;
    bool operator==(const Place& o) const {
        return mission == o.mission && part == o.part && x == o.x && y == o.y && type == o.type && from == o.from && start == o.start && times == o.times && wait == o.wait && after == o.after &&
               right == o.right && color == o.color && words == o.words;
    }
};

std::vector<Place> g_places, g_here;  // All of them, and those of the part being played, in the order of their words.
std::vector<bool> g_new;              // Just put there in the editor: it shows at once.
std::vector<std::uint32_t> g_take_away;
int g_mission = -1, g_part = -1;
std::string g_file;
std::filesystem::file_time_type g_file_time;
bool g_log = false, g_editor = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void guest_call(std::uint32_t target, std::uint32_t r0) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

struct Kept {
    std::uint32_t made, actor, wait;
};
Kept kept(std::size_t i) {
    const std::uint32_t word = msa::read32(kKept + static_cast<std::uint32_t>(i) * 4u);
    return {word & 0xFFu, word >> 8 & 0xFFu, word >> 16};
}
void keep(std::size_t i, const Kept& now) { msa::write32(kKept + static_cast<std::uint32_t>(i) * 4u, now.made | now.actor << 8 | now.wait << 16); }

bool on() { return g_editor || msa::arcade_enemies(); }

std::vector<Place> of_part(int mission, int part) {
    std::vector<Place> found;
    for (const Place& place : g_places)
        if (place.mission == mission && place.part == part && found.size() < kMost) found.push_back(place);
    return found;
}

void read_file() {
    std::ifstream file(g_file);
    std::vector<Place> places;
    for (std::string line; std::getline(file, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        Place p;
        if (!(in >> p.id >> p.mission >> p.part >> p.x >> p.y >> p.type >> p.flags >> p.from >> p.start >> p.times >> p.wait >> p.after >> p.right >> p.color)) continue;
        for (int word = 0; in >> word;) p.words.push_back(word);
        places.push_back(std::move(p));
    }
    g_places = std::move(places);
    if (g_mission < 0) return;
    // With the part being played, those that are the same go on as they were, and one that is not there any more goes away.
    const std::vector<Place> before = std::move(g_here);
    std::vector<Kept> were;
    for (std::size_t i = 0; i < before.size(); ++i) were.push_back(kept(i));
    g_here = of_part(g_mission, g_part);
    g_new.assign(g_here.size(), true);
    std::vector<bool> used(before.size(), false);
    for (std::size_t i = 0; i < g_here.size(); ++i) {
        Kept now{0u, 0u, 0u};
        for (std::size_t k = 0; k < before.size(); ++k) {
            if (used[k] || !(before[k] == g_here[i])) continue;
            used[k] = true, g_new[i] = false, now = were[k];
            break;
        }
        keep(i, now);
    }
    for (std::size_t k = 0; k < before.size(); ++k)
        if (!used[k] && were[k].actor != 0u) g_take_away.push_back(were[k].actor - 1u);
    std::fprintf(stderr, "[spawns] %zu places, %zu in this part\n", g_places.size(), g_here.size());
}

void read_if_changed() {
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(g_file, ec);
    if (ec || time == g_file_time) return;
    g_file_time = time;
    read_file();
}

// The floor nearest to a height at a column, by how far up or down. False with none near.
bool floor_near(int x, int y, int* floor) {
    for (int away = 0; away <= kFloorReach; ++away) {
        for (const int at : {y + away, y - away}) {
            if (!msa::map_solid(x, at) && msa::map_solid(x, at - 1)) return *floor = at, true;
        }
    }
    return false;
}

// Past a side of what the view shows, on a floor near that height.
bool at_a_side(const Place& place, bool right_side, int* x, int* y) {
    const bool wide = msa::feature_on("view");
    const int left = s16(kCameraX) - (wide ? gba::g_ws_native_view_left : 0), right = left + (wide ? 320 : 240), room = msa::read16(kWorldWidth);
    *x = right_side ? right + kPastTheSide : left - kPastTheSide;
    if (room > kNarrow) *x = std::clamp(*x, kRoomSide, room - kRoomSide);
    if (*x > left + 24 && *x < right - 24) return false;
    *y = place.y;
    return (place.flags & kFlies) != 0 || floor_near(*x, place.y, y);
}

// Over the view, or as high as it can go without something of the map in the way.
int in_the_sky(const Place& place) {
    const int top = s16(kCameraY) + kOverTheTop;
    int y = place.y;
    while (y + 8 <= top && !msa::map_holds(place.x, y + 40)) y += 8;
    return std::max(y, place.y);
}

bool over(std::size_t i) {
    const Kept now = kept(i);
    return now.made > 0u && now.actor == 0u && (g_here[i].times == 0 || now.made >= static_cast<std::uint32_t>(g_here[i].times));
}

void make(std::size_t i, int x, int y, Kept now) {
    const Place& place = g_here[i];
    const std::uint32_t actor = msa::spawn_enemy(static_cast<std::uint32_t>(place.type), x, y);
    if (actor == 0u) return;
    const std::uint32_t data = msa::read32(actor + kData);
    for (std::size_t word = 0; word < place.words.size(); ++word) write16(data + static_cast<std::uint32_t>(word) * 2u, static_cast<std::uint32_t>(place.words[word]));
    const bool right = place.right != 0;
    write8(actor + kFlip, (msa::read8(actor + kFlip) & ~kLooksRight) | (right ? kLooksRight : 0u));
    if (place.color != 0 && place.type >= static_cast<int>(kFirstDressed) && place.type <= static_cast<int>(kLastDressed)) write16(data + kDataColor, kColorMark | static_cast<std::uint32_t>(place.color));
    if (place.start == kLooksOut) msa::look_out(actor, right);
    if (place.start == kTakesCover) msa::take_cover(actor, right);
    now.made = now.made >= 254u ? 1u : now.made + 1u;
    now.actor = static_cast<std::uint32_t>(msa::actor_number(actor)) + 1u;
    now.wait = 0u;
    keep(i, now);
    g_new[i] = false;
    if (g_log) std::fprintf(stderr, "[spawns] step %u: %d, type %02X, at %d,%d, %08X\n", msa::read16(kSteps), place.id, static_cast<unsigned>(place.type), x, y, actor);
}

void consider(std::size_t i, bool just_loaded) {
    const Place& place = g_here[i];
    Kept now = kept(i);
    if (now.actor != 0u) return;
    if (place.times != 0 && now.made >= static_cast<std::uint32_t>(place.times)) return;
    if (place.after != 0) {
        const auto first = std::find_if(g_here.begin(), g_here.end(), [&place](const Place& one) { return one.id == place.after; });
        if (first != g_here.end() && &*first != &place && !over(static_cast<std::size_t>(first - g_here.begin()))) return;
    }
    if (now.wait != 0u) return --now.wait, keep(i, now);
    const int away_x = std::abs(place.x - s16(kCameraX) - 120), away_y = std::abs(place.y - s16(kCameraY) - 80);
    if (away_x > kNearX || away_y > kNearY) return;
    const bool shown = away_x <= kShownX && away_y <= kShownY, inside = away_x <= kInsideX && away_y <= kInsideY;
    int x = place.x, y = place.y;
    if ((place.flags & kFalls) != 0 || (place.from == kFromSky && (place.flags & kRolls) == 0)) {
        if (inside || (just_loaded && shown)) make(i, x, in_the_sky(place), now);
        return;
    }
    if (place.from == kFromPlace && (!shown || just_loaded || g_new[i])) return make(i, x, y, now);
    if (!inside) return;
    if (place.from == kFromPlace && (place.flags & kMoves) == 0) return;  // It stays where it is put, so it waits for the view to go.
    const bool right_side = place.from == kFromRight || (place.from == kFromPlace && place.x > s16(kCameraX) + 120);
    if (at_a_side(place, right_side, &x, &y) || (place.from == kFromPlace && at_a_side(place, !right_side, &x, &y))) return make(i, x, y, now);
    if ((place.flags & kFlies) != 0) return;
    // No floor to come in by. What has wheels is put on the floor under it at once, so it comes by the other side, or else where it is put.
    if ((place.flags & kRolls) == 0) return make(i, place.x, in_the_sky(place), now);
    if (at_a_side(place, !right_side, &x, &y)) return make(i, x, y, now);
    make(i, place.x, place.y, now);
}

void step(std::uint32_t) {
    const std::uint32_t manager = msa::read32(kLevelManager + kData);
    if (!on() || msa::room_now() != 0 || msa::read32(kLevelManager + kState) != kManagerPlays) return;
    const int mission = msa::read8(manager + 6u), part = msa::read8(manager + 7u);
    if (mission != g_mission || part != g_part) {
        g_mission = mission, g_part = part;
        g_here = of_part(mission, part);
        g_new.assign(g_here.size(), false);
    }
    for (const std::uint32_t number : g_take_away) {
        const std::uint32_t actor = msa::actor_at(static_cast<int>(number));
        if (msa::read32(actor + kState) != kFreeActor) guest_call(kRemoveActor, actor);
    }
    g_take_away.clear();
    const std::uint32_t since = std::min(msa::read32(kSinceLoad), 0xFFFFu);
    msa::write32(kSinceLoad, since + 1u);
    for (std::size_t i = 0; i < g_here.size(); ++i) consider(i, since < static_cast<std::uint32_t>(kFirstSteps));
}

// One that goes with the view and alive was not beaten: it can come again.
void actor_leaves(std::uint32_t) {
    if (g_here.empty()) return;
    const std::uint32_t actor = g_cpu.R[0];
    const int number = msa::actor_number(actor);
    if (number < 0) return;
    for (std::size_t i = 0; i < g_here.size(); ++i) {
        Kept now = kept(i);
        if (now.actor != static_cast<std::uint32_t>(number) + 1u) continue;
        const std::uint32_t body = msa::read32(actor + kBody);
        const bool dead = (msa::read8(actor + kDeadByte) & kIsDead) != 0u;
        const bool away = std::abs(s16(body + kBodyX) - s16(kCameraX) - 120) > kShownX || std::abs(s16(body + kBodyY) - s16(kCameraY) - 80) > kShownY;
        now.actor = 0u;
        now.wait = static_cast<std::uint32_t>(std::clamp(g_here[i].wait * kStepsOfASecond, 0, 0xFFFF));
        if (!dead && away && now.made > 0u) --now.made, now.wait = kStepsOfASecond;
        keep(i, now);
        if (g_log) std::fprintf(stderr, "[spawns] step %u: %d is gone%s\n", msa::read16(kSteps), g_here[i].id, dead ? ", beaten" : away ? " with the view" : "");
    }
}

void level_loads(std::uint32_t) {
    for (std::uint32_t i = 0u; i < kMost; ++i) msa::write32(kKept + i * 4u, 0u);
    msa::write32(kSinceLoad, 0u);
    g_take_away.clear();
    g_mission = g_part = -1;
    g_here.clear();
}

// The part that the editor asked for has its list of ways in: in its place, one that is where the player's flag is.
void ways_known(std::uint32_t) {
    if (msa::read32(kAsked) != kGoing) return;
    msa::write32(kAsked, 0u);
    msa::write32(kWayMade, msa::read32(kAskedX));
    msa::write32(kWayMade + 4u, msa::read32(kAskedY));
    msa::write32(kWayMade + 8u, 0u);
    msa::write32(kWayMade + 0xCu, 0u);
    msa::write32(kWays, kWayMade);
    msa::write32(kWayWord, msa::read32(kWayWord) & 0xFF00FFFFu);
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    if ((info.frame_count % (g_editor ? 10u : 60u)) == 0u) read_if_changed();
    if (!g_editor || msa::read32(kAsked) != kGo || msa::read32(kLevelManager + kState) != kManagerPlays) return;
    msa::write32(kAsked, kGoing);
    msa::go_to_part(msa::read8(kAskedPart), msa::read8(kAskedPart + 1u));
}

void install() {
    g_log = std::getenv("MSA_SPAWNS_LOG") != nullptr;
    g_editor = std::getenv("MSA_EDITOR") != nullptr;
    const char* const named = std::getenv("MSA_SPAWNS");
    g_file = named != nullptr ? named : msa::next_to_exe("spawns.txt");
    read_if_changed();
    msa::before(kUpdateButtons, step);
    msa::before(kLevelLoads, level_loads);
    msa::before(kActorLeaves, actor_leaves);
    if (g_editor) msa::before(kWaysKnown, ways_known);
}

}  // namespace

MSA_FEATURE(spawns, "spawns", nullptr, install, frame);
