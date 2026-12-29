// Enemies of the player's own, on top of those of the levels: who, where, how they come in and how many times again. The editor (editor.cmd,
// tools/editor.py) writes them in spawns.txt, tools/spawns.py turns that into build/spawns.txt, which has only numbers, and this reads it, again each time
// it changes, so what is moved in the editor moves in the game. Part of the modes' rule "Arcade enemies" (msa::arcade_enemies, from shields.cpp), or on
// in any case with MSA_EDITOR=1, as the editor starts the game. See CLAUDE.md, "The editor".
//
// The game's own ones are not touched, but for what comes further down. Each of these is in no group, so no fight waits for it, but for those put in a fight (tools/fights.py): those come with
// one of its waves and count in the group it waits for. The script of a fight stays at its opcode 5 until that count is down (0x0802EC9C), and the game
// counts all anew at each step, by the group that each actor has (0x0802E81C), so while there are more of one to come, one more is added right after that.
//
// Prisoners, hidden places and crates of the player's own go by the same list, once each: they are over once freed or broken. And what the game's own ones
// give can be another thing: their record in the level's script is not touched, but the word of it that the actor just made has got (0x0802EF26).
//
// Fights of the player's own, and the game's with something changed in them, are scripts of ours in memory where the ROM has nothing, in the ROM's own
// orders: what is not changed is copied from the game's. One of ours is a lock of the game's (type 0x6B) made as the view gets near, so the camera, the
// zones and the time go as in any other, and the script it is given is changed for ours (0x0802EA64). Their waits do not go by the game's counts, which
// some levels have all in use, but by those of the player's in that wave: it is an order to wait some steps that is not let end (0x0802ECDC).
//
// The game's own mines, squids and loose rocks of the two waters, where no fight waits for anyone, can be somewhere else or not at all: for those the place in
// their record is changed, in the copy of the ROM in memory, so all that goes by it, as when one is near enough to appear, goes by the new one.
//
// MSA_SPAWNS=path reads another file, for tests, and MSA_SPAWNS_LOG=1 prints each one made and gone.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

#include "gba_bus.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kUpdateButtons = 0x0800315Cu, kLevelLoads = 0x08009090u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
// The level manager's state as a part comes out of the dark, 20 steps, with the game's own enemies already there (0x0800925C), and as it plays.
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerFadesIn = 0x08009281u, kManagerPlays = 0x08009319u, kReturnsHere = 0xF0000001u, kRemoveActor = 0x08004334u, kActorLeaves = 0x080040C0u, kFreeActor = 0x080040A9u;
// A script's actor and its place in it, what makes one wait for a count, the counts themselves and where they have just been made, and the call that moves
// an actor to another group.
constexpr std::uint32_t kScripts = 0x0802EA71u, kScriptsEnd = 0x0802EC31u, kScriptAt = 0xCu, kScriptWaits = 0x0802EC9Cu, kCounts = 0x030047D0u, kCounted = 0x0802E6CCu, kToGroup = 0x0802E638u, kPlaceBody = 0x08009F20u, kOnTheMap = 0x03004530u;
constexpr std::uint32_t kGroup = 0xC5u, kGroups = 12u, kSummed = 8u, kNoGroup = 0xFFu;  // After the counts comes the sum of the first 8 (0x0802EA34).
constexpr std::uint32_t kType = 4u, kState = 8u, kFlip = 0x27u, kBody = 0xA4u, kDeadByte = 0xBCu, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kIsDead = 0x80u, kLooksRight = 1u;
constexpr std::uint32_t kPlayer = 0x020048A0u, kWorldWidth = 0x03002BB0u + 0x81Au;
constexpr std::uint32_t kDataColor = 0x7Cu, kColorMark = 0xA5D0u, kFirstDressed = 0x16u, kLastDressed = 0x31u;  // As in soldier_colors.cpp.

// Kept in memory that states bring. A word for each place of this part: how many it has made, its actor's number and one, and the steps to wait, or for
// one in a fight, with its actor there, the steps it has been out of the view. And for a fight whether that actor is in its group by now, or for one
// that gives something, whether it still has it, as its actor says nothing any more by the time it leaves.
constexpr std::uint32_t kKept = 0x0200FD40u, kMost = 128u;
// What the editor asks for, through the debug port: kGo and then where, for the game to go there, with its record of a way in made here.
constexpr std::uint32_t kAsked = 0x0200FF40u, kAskedPart = kAsked + 4u, kAskedX = kAsked + 8u, kAskedY = kAsked + 0xCu, kWayMade = 0x0200FF50u, kSinceLoad = 0x0200FF60u;
constexpr std::uint32_t kGo = 0x4F474445u, kGoing = 0x474E4F47u;
// Which fights of ours have their lock there, a word each: its actor's number and one, and whether it has started, which it does once. And what the editor
// writes to have a fight end by itself, as it tries whether it does.
constexpr std::uint32_t kFightsKept = 0x0200FF70u, kHasStarted = 0x8000u, kTry = 0x0200FF80u, kTrying = 0x21595254u;
// How many of a part's fights are over is a count too, as each leaves one actor in a group (type 0xCF), and the next one only comes with it. So for one who
// starts past some, the group and how many: as asked, and then for the part.
constexpr std::uint32_t kAskedDone = kAskedPart + 2u, kDone = 0x0200FF64u;
// In the load of a level, once its list of ways in is known (0x08009A90): the list, and which one. A way in of kind 0 is in place, with no walk.
constexpr std::uint32_t kWaysKnown = 0x080091F2u, kWays = 0x030022A8u, kWayWord = 0x030022A4u;

constexpr int kNearX = 216, kNearY = 190, kShownX = 176, kShownY = 120, kInsideX = 120, kInsideY = 100;  // From the middle of the GBA's picture.
// The squid, the mine and the rock of the waters go away as soon as they are 208 by 160 from there, so they come from nearer.
constexpr int kWaterNearX = 200, kWaterNearY = 150, kSquid = 0xCC, kSeaMine = 0xCD, kLooseRock = 0xB7;
constexpr int kPastTheSide = 14, kOverTheTop = 216, kFloorReach = 56, kNarrow = 320, kRoomSide = 4;
constexpr int kStepsOfASecond = 30, kFirstSteps = 12;
constexpr int kStepUp = 24;  // The most that who walks goes up between two tiles.
constexpr std::uint32_t kWalls = 0xC8u;  // The first of four shapes of the map that only hold sideways.
constexpr int kLostSteps = 180, kGivenUpSteps = 420;  // Out of the view in a fight: put where the player has it, and then not waited for any more.

// The scripts of fights, one for each number of a fight of the part, the game's first. The first order of a lock and of a script, and what gives a script
// to its actor. A lock's data has its place, how near it the camera has to be, and past what the game uses, that it is one of ours.
constexpr std::uint32_t kOurScripts = 0x087C8000u, kOneScript = 0x600u, kFightsOfTheGame = 9u, kMostFights = kFightsOfTheGame + 8u;
constexpr std::uint32_t kLock = 0x6Bu, kLockStarts = 0x0802F6C4u, kScriptGiven = 0x0802EA64u, kScriptRuns = 0x0802EB10u, kWaitsSteps = 0x0802ECDCu, kParent = 0x14u, kLockMark = 0x40u, kIsOurLock = 0xF160u;
constexpr std::uint32_t kZonesNow = 0x03004434u, kZonesOfALock = 0x03002648u, kStepsToWait = 8u, kHit = 0x0805D948u, kGrenadeHits = 0x0807F360u, kLife = 0xA8u, kCanBeHit = 0xACu;
constexpr int kLockReach = 120, kTryAfter = 30, kTryEvery = 10;

enum From { kFromPlace, kFromLeft, kFromRight, kFromSky };
enum Start { kAsItIs, kLooksOut, kTakesCover };
// It can come in by a side, it needs no floor, it always comes from the sky, and it never does. And in a fight, it is at its place from before.
// And it gives something, once: a prisoner, a hidden place or a crate. And one of those that comes as a fight ends.
enum Flags { kMoves = 1, kFlies = 2, kFalls = 4, kRolls = 8, kStays = 16, kGives = 32, kPrize = 64 };

// What gives something, by its type: the word of its record with the kind of item (the table at 0x083E0B1C), and the one with how long it lies there.
struct Giver {
    std::uint32_t type, item, time;
};
constexpr Giver kGivers[] = {{0x5Cu, 3u, 4u}, {0x5Du, 3u, 4u}, {0x5Eu, 3u, 4u}, {0xBFu, 3u, 4u}, {0xC0u, 3u, 4u}, {0xC1u, 3u, 4u}, {0x62u, 3u, 4u}, {0x64u, 3u, 4u}, {0x66u, 3u, 4u}, {0x69u, 0u, 1u}, {0x6Au, 0u, 1u}};
// A hidden place gives one a step for as many steps as its second word says. For the rest, how many more go with the item's kind, in its top bits (foods.cpp).
constexpr std::uint32_t kHidden[] = {0x62u, 0x64u, 0x66u}, kHiddenMany = 2u;
constexpr int kMoreShift = 12;
constexpr std::uint32_t kRecordCopied = 0x0802EF26u, kManagerRecord = 0xCu, kRecordType = 8u, kLiesFor = 900u;
constexpr std::uint32_t kRecordWords = 10u, kFirstCardItem = 34u, kLastCardItem = 133u;
constexpr int kFirstBigItem = 10, kLastBigItem = 14, kSmallerItem = 9;  // The big weapons' items, and how far before them their normal ones are.
// Tied, on the floor, hanging and at a post, a hidden place, and a crate: as long as it is in one of these it has given nothing.
constexpr std::uint32_t kNotYet[] = {0x0804F641u, 0x0804F749u, 0x0804F859u, 0x0805AB25u, 0x0805A711u};
// A prisoner thanks: it sets bit n, its number, in a map of this part's, clears the one of its place in the list of those shown (data + 0x10, 0 to 31), and
// sets bit n - 1 of the file's prisoners by the last call. One of the player's has no number, so none of the 100 has to count for it.
// Rumi. The game has six lists of what she gives, and one of hers takes one of the list in her second word at random (0x08052010, with her data in r7 and the kind in r5 by the next
// block): the one of the levels has canned food, bread and bananas. One of the player's has a list of her own, up to 16, that her place says, kept past what the game uses of her data with
// a bit for each one gone and the last one. She lets go of all of them before one comes again, as in the arcade each one is another. She has given nothing while she walks with all she carries.
constexpr std::uint32_t kRumi = 0x60u, kRumiGives = 0x08052044u, kRumiMark = 0x70u, kRumiGone = 0x72u, kRumiLast = 0x74u, kRumiItems = 0x40u, kIsOurRumi = 0xA5E2u, kIsOurMadoka = 0xA5E3u, kRumiWalks[] = {0x08051A59u, 0x08051AE5u};
constexpr std::size_t kRumiWords = 7u, kMostRumiItems = 16u;  // The words of her record that the game has. After them, if she is Madoka and what she carries.
// And one more by hand, by the player's clip of Metal Slug X: as she gets up from being touched, or after her salute if it was shots that emptied her. The ROM has 0x08051FBC for it, which nothing calls.
constexpr std::uint32_t kRumiTouched = 0x08051F5Cu, kRumiIsUp = 0x08051C3Cu, kRumiRunsOff = 0x08051D2Cu, kRumiArrives = 0x08051C5Cu, kRumiLetsGo = 0x08052010u, kRumiLeft = 4u, kRumiHeight = 0x14u, kRumiIsLight = 0x17u;
constexpr std::uint32_t kRumiHand = 0x76u, kWasTouched = 1u, kHasGivenLast = 2u, kFromTheGround = 24u, kFromHerHead = 40u;
constexpr std::uint32_t kNextNoise = 0x03002B14u;  // Where the game's next random number is, by 0x08000708.
constexpr std::uint32_t kPrisonerThanks = 0x0804FBF4u, kPrisonerNumber = 0xEu, kPrisonerShown = 0x10u, kShownMap = 0x03004960u, kMostShown = 32u, kPrisonerSaved = 0x08007CD8u;

struct Wave {
    std::uint32_t starts = 0u, waits = 0u, ends = 0u, group = 0u;  // The first three in its fight's script. All 0 for one in no fight.
    bool operator==(const Wave& o) const { return starts == o.starts && waits == o.waits && group == o.group; }
};

struct Place {
    int id, mission, part, x, y, type, flags, from, start, times, wait, after, right, color;
    std::vector<int> words;
    Wave wave;
    bool in_fight() const { return wave.waits != 0u; }
    bool operator==(const Place& o) const {
        return mission == o.mission && part == o.part && x == o.x && y == o.y && type == o.type && from == o.from && start == o.start && times == o.times && wait == o.wait && after == o.after &&
               right == o.right && color == o.color && words == o.words && wave == o.wave;
    }
};

// A fight's script, as tools/spawns.py writes it: copies of the game's orders, some with another place, waits of so many steps, waits for a wave of the
// player's, and its end.
struct Order {
    char what;  // c, m, p, w or e.
    std::uint32_t from;
    int x, y;
    bool operator==(const Order& o) const { return what == o.what && from == o.from && x == o.x && y == o.y; }
};
struct Fight {
    int mission = 0, part = 0;
    std::uint32_t number = 0u, script = 0u;  // The script of the game's in whose place it is, or 0.
    int x = 0, y = 0, reach_x = 0, reach_y = 0;
    std::vector<Order> orders;
    bool ours() const { return script == 0u; }
    bool operator==(const Fight& o) const { return mission == o.mission && part == o.part && number == o.number && script == o.script && x == o.x && y == o.y && orders == o.orders; }
};
struct Written {
    std::uint32_t at;
    Order order;
};

struct Change {
    std::uint32_t record;
    int item, many;  // How many of it, 0 for as many as it had.
};

struct Move {
    std::uint32_t record;
    int x, y;
    bool operator==(const Move& o) const { return record == o.record && x == o.x && y == o.y; }
};
// The scripts of the levels, and what of theirs can be moved.
constexpr std::uint32_t kScriptsFirst = 0x083D3000u, kScriptsLast = 0x083E1000u, kRecordX = 4u, kRecordY = 6u, kRomBase = 0x08000000u;
constexpr int kGone = -0x4000;  // Its x, for one that is not to be there.
constexpr std::uint32_t kInTheAir = 0x03004460u;  // What the script gives those it makes as the parent of their place.

std::vector<Move> g_moves, g_moved;   // Where the game's own are to be, and where those moved by now were.
bool g_moves_new = false, g_moves_on = false;
std::vector<std::uint32_t> g_made;    // The record that each actor was made from, 0 for none, for the editor.
std::vector<std::pair<std::uint32_t, std::uint32_t>> g_to_new_place;  // An actor's number and its record, moved while it was there.
std::vector<Change> g_changes;        // What the game's own give in place of theirs.
std::vector<Place> g_places, g_here;  // All of them, and those of the part being played, in the order of their words.
std::vector<bool> g_new;              // Just put there in the editor: it shows at once.
std::vector<std::uint32_t> g_take_away;
std::vector<Fight> g_fights, g_fights_here;  // All of them, and those of the part being played.
std::vector<Written> g_written;              // The orders now in memory, by their place.
int g_mission = -1, g_part = -1;
std::string g_file, g_text;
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

void guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u, std::uint32_t r3 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0, g_cpu.R[1] = r1, g_cpu.R[2] = r2, g_cpu.R[3] = r3;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

struct Kept {
    std::uint32_t made = 0u, actor = 0u, wait = 0u;
    bool counted = false;
};
constexpr std::uint32_t kMostMade = 0x7Fu, kMostWait = 0x3FFFu;
Kept kept(std::size_t i) {
    const std::uint32_t word = msa::read32(kKept + static_cast<std::uint32_t>(i) * 4u);
    return {word & kMostMade, word >> 8 & 0x1FFu, word >> 17 & kMostWait, (word & 0x80u) != 0u};
}
void keep(std::size_t i, const Kept& now) {
    msa::write32(kKept + static_cast<std::uint32_t>(i) * 4u, now.made | (now.counted ? 0x80u : 0u) | now.actor << 8 | now.wait << 17);
}

bool on() { return g_editor || msa::arcade_enemies(); }

// More in a group's count, with nobody there for them, until the game counts again.
void count(std::uint32_t group, std::uint32_t more) {
    write8(kCounts + group, msa::read8(kCounts + group) + more);
    write8(kCounts + kGroups, msa::read8(kCounts + kGroups) + (group < kSummed ? more : 0u));
}

std::vector<Place> of_part(int mission, int part) {
    std::vector<Place> found;
    for (const Place& place : g_places)
        if (place.mission == mission && place.part == part && found.size() < kMost) found.push_back(place);
    return found;
}

// ----- The scripts of fights.

std::uint8_t* rom_at(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }

bool in_our_scripts(std::uint32_t at) { return at >= kOurScripts && at < kOurScripts + kMostFights * kOneScript; }

bool is_a_wait(const Order& order) { return order.what == 'w' || (order.what == 'c' && msa::read8(order.from) == 5u); }

std::vector<std::uint32_t> scripts_running() {
    std::vector<std::uint32_t> found;
    for (int i = 0; i < msa::actors_made(); ++i) {
        const std::uint32_t actor = msa::actor_at(i), state = msa::read32(actor + kState);
        if (state >= kScripts && state < kScriptsEnd) found.push_back(actor);
    }
    return found;
}

// Where a script goes on: it keeps it twice, as it is given back at each step.
void go_on_at(std::uint32_t script, std::uint32_t at) {
    const std::uint32_t data = msa::read32(script + kData);
    msa::write32(data, at), msa::write32(data + kScriptAt, at), write16(data + kStepsToWait, 0u);
}

// The scripts of this part's fights, in memory. One that runs by now goes on at the same wait of the new one, or at its end.
void write_fights() {
    if (gbarecomp::active_bus() == nullptr || kOurScripts - kRomBase + kMostFights * kOneScript > gbarecomp::active_bus()->rom_size()) return;
    const std::vector<Written> before = std::move(g_written);
    g_written.clear();
    std::vector<std::uint8_t> bytes(kMostFights * kOneScript, 0xFFu);
    for (std::uint32_t number = 0u; number < kMostFights; ++number) {
        std::uint32_t at = number * kOneScript;
        const auto put = [&bytes, &at](std::initializer_list<std::uint32_t> all) {
            for (const std::uint32_t one : all) bytes[at++] = static_cast<std::uint8_t>(one);
        };
        const auto fight = std::find_if(g_fights_here.begin(), g_fights_here.end(), [number](const Fight& one) { return one.number == number; });
        if (fight != g_fights_here.end()) {
            for (const Order& order : fight->orders) {
                if (at + 0x40u > (number + 1u) * kOneScript) break;
                g_written.push_back({kOurScripts + at, order});
                if (order.what == 'p' || order.what == 'w') put({6u, 4u, order.from & 0xFFu, order.from >> 8 & 0xFFu});
                if (order.what != 'c' && order.what != 'm') continue;
                const std::uint32_t start = at, length = msa::read8(order.from + 1u);
                for (std::uint32_t i = 0u; i < length; ++i) put({msa::read8(order.from + i)});
                if (order.what != 'm') continue;
                bytes[start + kRecordX] = static_cast<std::uint8_t>(order.x), bytes[start + kRecordX + 1u] = static_cast<std::uint8_t>(order.x >> 8);
                bytes[start + kRecordY] = static_cast<std::uint8_t>(order.y), bytes[start + kRecordY + 1u] = static_cast<std::uint8_t>(order.y >> 8);
            }
        } else {
            g_written.push_back({kOurScripts + at, {'e', 0u, 0, 0}});
        }
        put({0xFFu, 0u});
    }
    if (std::equal(bytes.begin(), bytes.end(), rom_at(kOurScripts))) return;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> to;
    for (const std::uint32_t script : scripts_running()) {
        const std::uint32_t at = msa::read32(msa::read32(script + kData) + kScriptAt);
        if (!in_our_scripts(at)) continue;
        const std::uint32_t start = at - (at - kOurScripts) % kOneScript;
        const auto same = [start](std::uint32_t one) { return one >= start && one < start + kOneScript; };
        auto waits = std::count_if(before.begin(), before.end(), [&same, at](const Written& one) { return same(one.at) && one.at < at && is_a_wait(one.order); });
        std::uint32_t next = start;
        for (const Written& one : g_written) {
            if (!same(one.at)) continue;
            next = one.at;
            if (is_a_wait(one.order) && waits-- == 0) break;
        }
        to.emplace_back(script, next);
    }
    std::copy(bytes.begin(), bytes.end(), rom_at(kOurScripts));
    for (const auto& [script, at] : to) go_on_at(script, at);
    if (g_log) std::fprintf(stderr, "[spawns] step %u: %zu fights written, %zu running\n", msa::read16(kSteps), g_fights_here.size(), to.size());
}

void fights_of_part() {
    g_fights_here.clear();
    for (const Fight& fight : g_fights)
        if (fight.mission == g_mission && fight.part == g_part) g_fights_here.push_back(fight);
}

bool take_fight(const std::string& line, Fight* fight) {
    std::istringstream in(line);
    char mark = 0;
    if (!(in >> mark >> fight->mission >> fight->part >> fight->number >> fight->script >> fight->x >> fight->y >> fight->reach_x >> fight->reach_y) || fight->number >= kMostFights) return false;
    for (std::string one; in >> one;) {
        Order order{one[0], 0u, 0, 0};
        char comma = 0;
        std::istringstream rest(one.substr(1));
        rest >> order.from;
        if (order.what == 'm' && !(rest >> comma >> order.x >> comma >> order.y)) return false;
        if ((order.what == 'c' || order.what == 'm') && (order.from < kScriptsFirst || order.from >= kScriptsLast)) return false;
        fight->orders.push_back(order);
    }
    return !fight->orders.empty();
}

void take(const std::string& text) {
    std::istringstream lines(text);
    std::vector<Place> places;
    std::vector<Fight> fights;
    g_changes.clear();
    const std::vector<Move> moves_before = std::move(g_moves);
    g_moves.clear();
    for (std::string line; std::getline(lines, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        if (line[0] == '=') {
            char mark = 0;
            Change change{};
            if (in >> mark >> change.record >> change.item >> change.many) g_changes.push_back(change);
            continue;
        }
        if (line[0] == '~') {
            char mark = 0;
            Move move{};
            if (in >> mark >> move.record >> move.x >> move.y && move.record >= kScriptsFirst && move.record < kScriptsLast) g_moves.push_back(move);
            continue;
        }
        if (line[0] == '!') {
            if (Fight fight; take_fight(line, &fight)) fights.push_back(std::move(fight));
            continue;
        }
        Place p;
        if (!(in >> p.id >> p.mission >> p.part >> p.x >> p.y >> p.type >> p.flags >> p.from >> p.start >> p.times >> p.wait >> p.after >> p.right >> p.color)) continue;
        for (int word = 0; in >> word;) p.words.push_back(word);
        in.clear();
        char mark = 0;
        if (in >> mark && mark == '@' && !(in >> p.wave.starts >> p.wave.waits >> p.wave.ends >> p.wave.group && p.wave.group < kGroups)) continue;
        places.push_back(std::move(p));
    }
    g_places = std::move(places);
    g_fights = std::move(fights);
    if (!(g_moves == moves_before)) g_moves_new = true;
    if (g_log) std::fprintf(stderr, "[spawns] read: %zu places, %zu changes, %zu moved, %zu fights\n", g_places.size(), g_changes.size(), g_moves.size(), g_fights.size());
    if (g_mission < 0) return;
    // A lock of ours that waits for the camera somewhere else goes, and comes again where it is now.
    const std::vector<Fight> fights_before = g_fights_here;
    fights_of_part();
    for (const Fight& before : fights_before) {
        const std::uint32_t word = before.ours() ? msa::read16(kFightsKept + (before.number - kFightsOfTheGame) * 2u) : 0u;
        const auto now = std::find_if(g_fights_here.begin(), g_fights_here.end(), [&before](const Fight& one) { return one.number == before.number; });
        if (word == 0u || (word & kHasStarted) != 0u || (now != g_fights_here.end() && now->x == before.x && now->y == before.y)) continue;
        g_take_away.push_back(word - 1u);
    }
    write_fights();
    // With the part being played, those that are the same go on as they were, and one that is not there any more goes away.
    const std::vector<Place> before = std::move(g_here);
    std::vector<Kept> were;
    for (std::size_t i = 0; i < before.size(); ++i) were.push_back(kept(i));
    g_here = of_part(g_mission, g_part);
    g_new.assign(g_here.size(), true);
    std::vector<bool> used(before.size(), false);
    for (std::size_t i = 0; i < g_here.size(); ++i) {
        Kept now;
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

// By its time, which only counts seconds, so with the editor, which can write it twice in one, by what it says.
void read_if_changed() {
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(g_file, ec);
    if (ec || (!g_editor && time == g_file_time)) return;
    std::ifstream file(g_file);
    if (!file) return;  // As while it is being written: at the next look.
    std::ostringstream text;
    text << file.rdbuf();
    g_file_time = time;
    if (text.str() == g_text) return;
    g_text = text.str();
    take(g_text);
}

void write_record(std::uint32_t record, int x, int y) {
    std::uint8_t* const at = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (record - kRomBase);
    at[kRecordX] = static_cast<std::uint8_t>(x), at[kRecordX + 1u] = static_cast<std::uint8_t>(x >> 8);
    at[kRecordY] = static_cast<std::uint8_t>(y), at[kRecordY + 1u] = static_cast<std::uint8_t>(y >> 8);
}

// Each of the game's own to where it is to be, or back to where the game has it, and those there by now with them.
void move_records() {
    std::vector<Move> were;
    for (std::size_t number = 0; number < g_made.size(); ++number)
        if (g_made[number] != 0u) were.push_back({g_made[number], s16(g_made[number] + kRecordX), s16(g_made[number] + kRecordY)});
    for (const Move& before : g_moved) write_record(before.record, before.x, before.y);
    g_moved.clear();
    if (g_moves_on) {
        for (const Move& move : g_moves) {
            g_moved.push_back({move.record, s16(move.record + kRecordX), s16(move.record + kRecordY)});
            write_record(move.record, move.x, move.y);
        }
    }
    std::size_t next = 0;
    for (std::size_t number = 0; number < g_made.size(); ++number) {
        if (g_made[number] == 0u) continue;
        const Move& before = were[next++];
        if (before.x != s16(before.record + kRecordX) || before.y != s16(before.record + kRecordY)) g_to_new_place.emplace_back(static_cast<std::uint32_t>(number), before.record);
    }
    if (g_log) std::fprintf(stderr, "[spawns] %zu of the game's own moved\n", g_moved.size());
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

void view_sides(int* left, int* right) {
    const bool wide = msa::feature_on("view");
    *left = s16(kCameraX) - (wide ? gba::g_ws_native_view_left : 0), *right = *left + (wide ? 320 : 240);
}

bool gets_near(const Place& place, int away_x, int away_y) {
    const bool of_the_water = place.type == kSquid || place.type == kSeaMine || place.type == kLooseRock;
    return away_x <= (of_the_water ? kWaterNearX : kNearX) && away_y <= (of_the_water ? kWaterNearY : kNearY);
}

// Past a side of what the view shows, on a floor near that height.
// Whether one can walk from a floor to a place. Mission 3 part 5 has a hole 16 wide between two walls at the edge of the view, and whoever came in by there fell in it: the top of a
// wall holds nobody. In Mission 5 part 2 the floor at the side is 40 rows lower, under the picture, and nobody got up from there.
bool walks_to(int x, int y, int to, int to_y) {
    const int way = to > x ? 8 : -8;
    int missing = 0;
    for (int height = y; (to - x) * way > 0; x += way) {
        int next = height;
        const std::uint32_t shape = floor_near(x, height, &next) ? msa::map_flags_at(x, next - 1) & 0xFFu : kWalls;
        if (shape >= kWalls && shape < kWalls + 4u) {
            if (++missing > 1) return false;
            continue;
        }
        if (next - height > kStepUp) return false;
        missing = 0, height = y = next;
    }
    return std::abs(y - to_y) <= kStepUp;
}

bool at_a_side(const Place& place, bool right_side, int* x, int* y) {
    int left = 0, right = 0;
    view_sides(&left, &right);
    const int room = msa::read16(kWorldWidth);
    *x = right_side ? right + kPastTheSide : left - kPastTheSide;
    if (room > kNarrow) *x = std::clamp(*x, kRoomSide, room - kRoomSide);
    if (*x > left + 24 && *x < right - 24) return false;
    *y = place.y;
    return (place.flags & kFlies) != 0 || (floor_near(*x, place.y, y) && walks_to(*x, *y, place.x, place.y));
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

const Giver* giver_of(std::uint32_t type) {
    const auto found = std::find_if(std::begin(kGivers), std::end(kGivers), [type](const Giver& one) { return one.type == type; });
    return found == std::end(kGivers) ? nullptr : found;
}

int with_big_weapons_off(int item) { return (item & 0xFF) >= kFirstBigItem && (item & 0xFF) <= kLastBigItem && !msa::feature_on("big_weapons") ? item - kSmallerItem : item; }

// With the big weapons off their items give the pistol, so the normal one's comes. The number's high byte is for foods.cpp: which food, and how many more.
void gives(const Giver& giver, std::uint32_t data, int item) {
    write16(data + giver.item * 2u, static_cast<std::uint32_t>(with_big_weapons_off(item)));
    write16(data + giver.time * 2u, kLiesFor);
}

void rumi_gives(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[7];
    if (const std::uint32_t mark = msa::read16(data + kRumiMark); mark != kIsOurRumi && mark != kIsOurMadoka) return;
    std::uint32_t count = 0u;
    while (count < kMostRumiItems && msa::read16(data + kRumiItems + count * 2u) != 0u) ++count;
    if (count == 0u) return;
    std::uint32_t gone = msa::read16(data + kRumiGone);
    if (gone + 1u == 1u << count) gone = count > 1u ? 1u << msa::read16(data + kRumiLast) : 0u;  // All again, but not the same one twice in a row.
    std::vector<std::uint32_t> left;
    for (std::uint32_t i = 0u; i < count; ++i) {
        if ((gone >> i & 1u) == 0u) left.push_back(i);
    }
    const std::uint32_t which = left[msa::read16(msa::read32(kNextNoise)) % left.size()];
    write16(data + kRumiGone, gone | 1u << which), write16(data + kRumiLast, which);
    g_cpu.R[5] = static_cast<std::uint32_t>(with_big_weapons_off(static_cast<int>(msa::read16(data + kRumiItems + which * 2u))));
    if (g_log) std::fprintf(stderr, "[spawns] Rumi at %08X lets go of %u, the %u of %u\n", g_cpu.R[6], g_cpu.R[5] & 0xFFFFu, which + 1u, count);
}

// The game's own too, with the arcade's rules.
void rumi_gives_by_hand(std::uint32_t actor, std::uint32_t height) {
    const std::uint32_t data = msa::read32(actor + kData), hand = msa::read16(data + kRumiHand), before = msa::read16(data + kRumiHeight);
    if (!on() || msa::read8(data + kRumiIsLight) != 0u || (hand & kHasGivenLast) != 0u) return;
    write16(data + kRumiHand, hand | kHasGivenLast), write16(data + kRumiHeight, height);
    guest_call(kRumiLetsGo, actor);
    write16(data + kRumiHeight, before);
    if (g_log) std::fprintf(stderr, "[spawns] step %u: Rumi at %08X, in %08X, gives the last one\n", msa::read16(0x03002B00u), actor, msa::read32(actor + kState));
}
void rumi_touched(std::uint32_t) {
    const std::uint32_t hand = msa::read32(g_cpu.R[0] + kData) + kRumiHand;
    write16(hand, msa::read16(hand) | kWasTouched);
}
void rumi_is_up(std::uint32_t) {
    if ((msa::read16(msa::read32(g_cpu.R[0] + kData) + kRumiHand) & kWasTouched) != 0u) rumi_gives_by_hand(g_cpu.R[0], kFromTheGround);
}
void rumi_runs_off(std::uint32_t) { rumi_gives_by_hand(g_cpu.R[0], kFromHerHead); }
// Where her way ends the game itself has her give one if she has some left.
void rumi_arrives(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData);
    if (msa::read16(data + kRumiLeft) != 0u) write16(data + kRumiHand, msa::read16(data + kRumiHand) | kHasGivenLast);
}

// What one of the game's own gives now, by its record. In place of a card, only where the cards do nothing, and once that one is found: until then it has its card. But in the editor,
// which shows what it says.
constexpr std::uint32_t kCardsOfMission = 0x0200CDB0u;  // The file's, as the mission started, and those found in it: two bits a card, the second one that it is there.

bool card_is_found(std::uint32_t card) { return (msa::read16(kCardsOfMission + (card >> 3u) * 2u) >> ((card & 7u) * 2u + 1u) & 1u) != 0u; }

const Change* change_of(std::uint32_t record) {
    const auto change = std::find_if(g_changes.begin(), g_changes.end(), [record](const Change& one) { return one.record == record; });
    if (change == g_changes.end() || !on()) return nullptr;
    const Giver* const giver = giver_of(msa::read16(record + kRecordType));
    if (giver == nullptr) return nullptr;
    const std::uint32_t had = msa::read16(record + kRecordWords + giver->item * 2u);
    if (had < kFirstCardItem || had > kLastCardItem || g_editor) return &*change;
    return msa::feature_on("no_cards") && card_is_found(had - kFirstCardItem) ? &*change : nullptr;
}

// One of the level's own, just made, with its record's words in its data and none of its steps run.
void made_by_script(std::uint32_t) {
    const std::uint32_t record = msa::script_record(msa::read32(g_cpu.R[7] + kManagerRecord));
    if (const int number = msa::actor_number(g_cpu.R[5]); g_editor && number >= 0) {
        if (g_made.size() <= static_cast<std::size_t>(number)) g_made.resize(static_cast<std::size_t>(number) + 1u, 0u);
        g_made[static_cast<std::size_t>(number)] = record;
    }
    if (g_changes.empty()) return;
    const Change* const change = change_of(record);
    if (change == nullptr) return;
    const Giver& giver = *giver_of(msa::read16(record + kRecordType));
    const std::uint32_t data = msa::read32(g_cpu.R[5] + kData);
    const bool hidden = std::find(std::begin(kHidden), std::end(kHidden), giver.type) != std::end(kHidden);
    gives(giver, data, change->item | (!hidden && change->many > 1 ? (change->many - 1) << kMoreShift : 0));
    if (hidden && change->many > 0) write16(data + kHiddenMany, static_cast<std::uint32_t>(change->many));
    if (g_log) std::fprintf(stderr, "[spawns] step %u: the game's at %08X gives %d, %d of it\n", msa::read16(kSteps), record, change->item, change->many);
}

void prisoner_thanks(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData);
    if (msa::read16(data + kPrisonerNumber) != 0u) return;
    for (std::uint32_t place = 0u; place < kMostShown; ++place) {
        if ((msa::read8(kShownMap + place / 4u) >> (place % 4u) & 1u) != 0u) continue;
        return write16(data + kPrisonerShown, place);  // One that nobody has: clearing it changes nothing.
    }
}

bool prisoner_saved(std::uint32_t, ArmCpuState* cpu) {
    if ((cpu->R[0] & 0xFFFFu) != 0xFFFFu) return false;
    msa::guest_return(cpu);  // No number: the game would set a bit far past its list.
    return true;
}

void make(std::size_t i, int x, int y, Kept now) {
    const Place& place = g_here[i];
    const std::uint32_t actor = msa::spawn_enemy(static_cast<std::uint32_t>(place.type), x, y);
    if (actor == 0u) return;
    const std::uint32_t data = msa::read32(actor + kData);
    const bool rumi = place.type == static_cast<int>(kRumi) && (place.flags & kGives) != 0 && place.words.size() > kRumiWords + 1u;
    for (std::size_t word = 0; word < (rumi ? kRumiWords : place.words.size()); ++word) write16(data + static_cast<std::uint32_t>(word) * 2u, static_cast<std::uint32_t>(place.words[word]));
    if (rumi) {
        write16(data + kRumiMark, place.words[kRumiWords] != 0 ? kIsOurMadoka : kIsOurRumi), write16(data + kRumiGone, 0u), write16(data + kRumiLast, 0u), write16(data + kRumiHand, 0u);
        for (std::size_t i = 0u; i < kMostRumiItems; ++i) {
            const std::size_t word = kRumiWords + 1u + i;
            write16(data + kRumiItems + static_cast<std::uint32_t>(i) * 2u, word < place.words.size() ? static_cast<std::uint32_t>(place.words[word]) : 0u);
        }
    }
    if (const Giver* const giver = (place.flags & kGives) != 0 ? giver_of(static_cast<std::uint32_t>(place.type)) : nullptr; giver != nullptr) gives(*giver, data, place.words[giver->item]);
    const bool right = place.right != 0;
    write8(actor + kFlip, (msa::read8(actor + kFlip) & ~kLooksRight) | (right ? kLooksRight : 0u));
    if (place.color != 0 && place.type >= static_cast<int>(kFirstDressed) && place.type <= static_cast<int>(kLastDressed)) write16(data + kDataColor, kColorMark | static_cast<std::uint32_t>(place.color));
    if (place.start == kLooksOut) msa::look_out(actor, right);
    if (place.start == kTakesCover) msa::take_cover(actor, right);
    now.made = now.made >= kMostMade ? 1u : now.made + 1u;
    now.actor = static_cast<std::uint32_t>(msa::actor_number(actor)) + 1u;
    now.wait = 0u;
    keep(i, now);
    g_new[i] = false;
    if (g_log) std::fprintf(stderr, "[spawns] step %u: %d, type %02X, at %d,%d, %08X\n", msa::read16(kSteps), place.id, static_cast<unsigned>(place.type), x, y, actor);
}

// Into a view that does not wait for it: from the sky, or by a side.
void comes_in(std::size_t i, const Kept& now) {
    const Place& place = g_here[i];
    int x = place.x, y = place.y;
    if ((place.flags & kFalls) != 0 || (place.from == kFromSky && (place.flags & kRolls) == 0)) return make(i, x, in_the_sky(place), now);
    const bool right_side = place.from == kFromRight || (place.from == kFromPlace && place.x > s16(kCameraX) + 120);
    if (at_a_side(place, right_side, &x, &y) || (place.from == kFromPlace && at_a_side(place, !right_side, &x, &y))) return make(i, x, y, now);
    if ((place.flags & kFlies) != 0) return;
    // No floor to come in by. What has wheels is put on the floor under it at once, so it comes by the other side, or else where it is put.
    if ((place.flags & kRolls) == 0) return make(i, place.x, in_the_sky(place), now);
    if (at_a_side(place, !right_side, &x, &y)) return make(i, x, y, now);
    make(i, place.x, place.y, now);
}

// ----- In a fight.

std::vector<std::uint32_t> g_scripts;  // Where each script that runs is.

void look_at_scripts() {
    g_scripts.clear();
    if (std::none_of(g_here.begin(), g_here.end(), [](const Place& place) { return place.in_fight(); })) return;
    for (int i = 0; i < msa::actors_made(); ++i) {
        const std::uint32_t actor = msa::actor_at(i), state = msa::read32(actor + kState);
        if (state >= kScripts && state < kScriptsEnd) g_scripts.push_back(msa::read32(msa::read32(actor + kData) + kScriptAt));
    }
}

bool script_between(std::uint32_t first, std::uint32_t last) {
    return std::any_of(g_scripts.begin(), g_scripts.end(), [first, last](std::uint32_t at) { return at >= first && at <= last; });
}

bool more_to_come(const Place& place, const Kept& now) { return place.times != 0 && now.made < static_cast<std::uint32_t>(place.times); }

// Out of the view for long, as behind something it cannot get past, nobody can beat it, and the fight would never end: it goes where the player has it,
// and if that is no good either, the fight does not wait for it.
void look_for(std::size_t i, Kept now, std::uint32_t actor) {
    const Place& place = g_here[i];
    const std::uint32_t body = msa::read32(actor + kBody);
    int left = 0, right = 0;
    view_sides(&left, &right);
    const int x = s16(body + kBodyX), y = s16(body + kBodyY), bottom = s16(kCameraY) - 48;
    const bool in_a_hole = (x < left + 8 || x >= right - 8) && y + 40 < place.y;  // Right at the edge, and far under where it was to be.
    if (x >= left && x < right && y >= bottom && y < bottom + 272 && !in_a_hole) {
        if (now.wait != 0u) now.wait = 0u, keep(i, now);
        return;
    }
    keep(i, (++now.wait, now));
    if (now.wait == static_cast<std::uint32_t>(kLostSteps) && place.x >= left && place.x < right) {
        guest_call(kPlaceBody, body, kOnTheMap, static_cast<std::uint32_t>(place.x) << 16, static_cast<std::uint32_t>(place.y) << 16);
        if (g_log) std::fprintf(stderr, "[spawns] step %u: %d was lost at %d,%d, and goes to its place\n", msa::read16(kSteps), place.id, x, y);
    } else if (now.wait >= static_cast<std::uint32_t>(kGivenUpSteps)) {
        guest_call(kToGroup, actor, kNoGroup);
        if (g_log) std::fprintf(stderr, "[spawns] step %u: %d is not waited for, at %d,%d\n", msa::read16(kSteps), place.id, x, y);
    }
}

// Whether it still has what it gives, as long as it is there.
void keep_what_it_has(std::size_t i, Kept now) {
    const std::uint32_t state = msa::read32(msa::actor_at(static_cast<int>(now.actor) - 1) + kState);
    const bool not_yet = std::find(std::begin(kNotYet), std::end(kNotYet), state) != std::end(kNotYet) || std::find(std::begin(kRumiWalks), std::end(kRumiWalks), state) != std::end(kRumiWalks);
    if (not_yet != now.counted) now.counted = not_yet, keep(i, now);
}

void consider_in_fight(std::size_t i, bool just_loaded) {
    const Place& place = g_here[i];
    const bool going = script_between(place.wave.starts, place.wave.ends), stays = (place.flags & kStays) != 0;
    Kept now = kept(i);
    if ((place.flags & kPrize) != 0) {
        // As the fight ends, falling to its place, as the game has them. A hidden place is just there, and who hangs stays where it is made, so only its picture comes down.
        if (now.actor != 0u) return keep_what_it_has(i, now);
        if (!going || now.made != 0u) return;
        const bool held = (place.flags & kFlies) != 0;
        make(i, place.x, held ? place.y : in_the_sky(place), now);
        if (const Kept made = kept(i); held && made.actor != 0u) msa::comes_down_to_its_place(msa::actor_at(static_cast<int>(made.actor) - 1));
        return;
    }
    if (now.actor != 0u) {
        const std::uint32_t actor = msa::actor_at(static_cast<int>(now.actor) - 1);
        if (!going || place.times == 0 || (msa::read8(actor + kDeadByte) & kIsDead) != 0u) return;
        if (!now.counted) {
            guest_call(kToGroup, actor, place.wave.group);
            now.counted = true, now.wait = 0u;
            keep(i, now);
        }
        if (msa::read8(actor + kGroup) < kGroups) look_for(i, now, actor);
        return;
    }
    if (place.times == 0 ? !script_between(place.wave.starts, place.wave.waits) : !more_to_come(place, now)) return;
    if (stays) {
        // From before the fight, as one in no fight, and if the view never went away from its place, as it starts.
        const int away_x = std::abs(place.x - s16(kCameraX) - 120), away_y = std::abs(place.y - s16(kCameraY) - 80);
        const bool near = gets_near(place, away_x, away_y), shown = away_x <= kShownX && away_y <= kShownY;
        if (going || (near && (!shown || just_loaded || g_new[i]))) make(i, place.x, place.y, now);
        return;
    }
    if (!going) return;
    if (now.wait != 0u) return --now.wait, keep(i, now);
    comes_in(i, now);
}

std::vector<bool> g_added;  // Whose one more is in this step's counts.

bool waits_by_itself(std::uint32_t at) {
    return in_our_scripts(at) && std::any_of(g_written.begin(), g_written.end(), [at](const Written& one) { return one.at == at && one.order.what == 'w'; });
}

void add_one(std::size_t i) {
    if (g_added[i] || (g_here[i].flags & kPrize) != 0 || waits_by_itself(g_here[i].wave.waits) || !more_to_come(g_here[i], kept(i))) return;
    g_added[i] = true;
    count(g_here[i].wave.group, 1u);
}

// At each step, right after the game has counted who is in each group.
void counted(std::uint32_t) {
    if (const std::uint32_t done = msa::read16(kDone); done != 0u) count((done & 0xFFu) % kGroups, done >> 8);
    g_added.assign(g_here.size(), false);
    if (!on()) return;
    look_at_scripts();
    for (std::size_t i = 0; i < g_here.size(); ++i)
        if (g_here[i].in_fight() && script_between(g_here[i].wave.starts, g_here[i].wave.ends)) add_one(i);
}

// A script asks, before it goes on: it may have got to this wave in this very step.
void script_waits(std::uint32_t) {
    if (!on() || g_added.size() != g_here.size()) return;
    const std::uint32_t at = msa::read32(msa::read32(g_cpu.R[0] + kData) + kScriptAt);
    for (std::size_t i = 0; i < g_here.size(); ++i)
        if (g_here[i].wave.waits == at) add_one(i);
}

// ----- Fights of ours.

// Whether a wave still has someone of the player's to beat: more of one to come, or one there and in its group, which the game takes it out of as it dies.
bool still_waited(std::size_t i) {
    const Place& place = g_here[i];
    const Kept now = kept(i);
    if ((place.flags & kPrize) != 0 || place.times == 0) return false;
    if (more_to_come(place, now)) return true;
    return now.actor != 0u && (!now.counted || msa::read8(msa::actor_at(static_cast<int>(now.actor) - 1) + kGroup) == place.wave.group);
}

// An order to wait some steps: for as long as its wave is not beaten, it has two more.
void waits_steps(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData), at = msa::read32(data + kScriptAt);
    if (!waits_by_itself(at)) return;
    for (std::size_t i = 0; i < g_here.size(); ++i)
        if (g_here[i].wave.waits == at && still_waited(i)) return write16(data + kStepsToWait, 2u);
}

// A script about to run, by a state from before the file changed: only where one of its orders is.
void script_runs(std::uint32_t) {
    const std::uint32_t at = msa::read32(msa::read32(g_cpu.R[0] + kData) + kScriptAt);
    if (!in_our_scripts(at)) return;
    std::uint32_t order = at - (at - kOurScripts) % kOneScript;
    for (const Written& one : g_written)
        if (one.at <= at) order = std::max(order, one.at);
    if (order != at) go_on_at(g_cpu.R[0], order);
}

int our_lock(std::uint32_t actor) {
    if (msa::read16(actor + kType) != kLock) return -1;
    const std::uint32_t mark = msa::read16(msa::read32(actor + kData) + kLockMark);
    return (mark & 0xFFF0u) == kIsOurLock ? static_cast<int>(mark & 0xFu) : -1;
}

// A lock has the camera and gives its script to the one that runs it: ours has none of its own, and one of the game's with something changed, another.
void script_given(std::uint32_t) {
    const std::uint32_t lock = msa::read32(g_cpu.R[0] + kParent);
    if (!on() || msa::read16(lock + kType) != kLock) return;
    const int ours = our_lock(lock);
    const auto fight = std::find_if(g_fights_here.begin(), g_fights_here.end(), [ours](const Fight& one) {
        return ours >= 0 ? one.number == kFightsOfTheGame + static_cast<std::uint32_t>(ours) : !one.ours() && one.script == g_cpu.R[1];
    });
    if (ours >= 0) write16(kFightsKept + static_cast<std::uint32_t>(ours) * 2u, kHasStarted | static_cast<std::uint32_t>(msa::actor_number(lock) + 1));
    if (fight == g_fights_here.end() && ours < 0) return;
    write_fights();  // Again, as what is copied can have changed with the options.
    g_cpu.R[1] = kOurScripts + (ours >= 0 ? kFightsOfTheGame + static_cast<std::uint32_t>(ours) : fight->number) * kOneScript;
    if (g_log) std::fprintf(stderr, "[spawns] step %u: a fight starts, %08X\n", msa::read16(kSteps), g_cpu.R[1]);
}

// A lock goes away for good if another one has the camera. With one of ours, whichever comes second waits.
bool lock_waits(std::uint32_t, ArmCpuState* cpu) {
    if (msa::read32(kZonesNow) != kZonesOfALock) return false;
    bool with_ours = our_lock(cpu->R[0]) >= 0;
    for (std::uint32_t i = 0u; i < kMostFights - kFightsOfTheGame; ++i) {
        // By its state too: it has the camera some steps before its script starts, and the game's went away in them.
        const std::uint32_t word = msa::read16(kFightsKept + i * 2u), number = word & ~kHasStarted;
        if (number != 0u && ((word & kHasStarted) != 0u || msa::read32(msa::actor_at(static_cast<int>(number) - 1) + kState) != (kLockStarts | 1u))) with_ours = true;
    }
    if (!with_ours) return false;
    msa::guest_return(cpu);
    return true;
}

void forget_fights() {
    for (std::uint32_t i = 0u; i < kMostFights - kFightsOfTheGame; i += 2u) msa::write32(kFightsKept + i * 2u, 0u);
}

// The lock of each fight of ours, as the camera gets near its place, once.
void consider_fights() {
    for (const Fight& fight : g_fights_here) {
        if (!fight.ours()) continue;
        const std::uint32_t kept_at = kFightsKept + (fight.number - kFightsOfTheGame) * 2u, word = msa::read16(kept_at);
        if ((word & ~kHasStarted) != 0u) {
            const std::uint32_t actor = msa::actor_at(static_cast<int>(word & ~kHasStarted) - 1);
            if (msa::read32(actor + kState) == kFreeActor || our_lock(actor) != static_cast<int>(fight.number - kFightsOfTheGame)) write16(kept_at, word & kHasStarted);
            continue;
        }
        if (word != 0u || std::abs(s16(kCameraX) - fight.x) > kLockReach || std::abs(s16(kCameraY) - fight.y) > kLockReach) continue;
        const std::uint32_t lock = msa::spawn_enemy(kLock, fight.x + 120, fight.y + 80);
        if (lock == 0u) continue;
        const std::uint32_t data = msa::read32(lock + kData);
        std::uint32_t at = data;
        for (const int one : {fight.x, fight.y, fight.reach_x, fight.reach_y, 0}) write16(at, static_cast<std::uint32_t>(one)), at += 2u;
        write16(data + kLockMark, kIsOurLock | (fight.number - kFightsOfTheGame));
        write16(kept_at, static_cast<std::uint32_t>(msa::actor_number(lock)) + 1u);
    }
}

// The editor tries a fight: whoever it waits for and has been in the view for a while is hit as by a grenade, with its life at its last point. And what those made, if it can be
// hit, as the bats that come out of a place that goes once they are gone.
void try_it() {
    static std::vector<int> seen;
    seen.resize(static_cast<std::size_t>(msa::actors_made()), 0);
    int left = 0, right = 0;
    view_sides(&left, &right);
    std::vector<std::uint32_t> groups;
    for (const std::uint32_t script : scripts_running()) {
        const std::uint32_t at = msa::read32(msa::read32(script + kData) + kScriptAt);
        if (msa::read8(at) == 5u) groups.push_back(msa::read8(at + 4u) & 0x7Fu);
        for (const Place& place : g_here)
            if (place.wave.waits == at) groups.push_back(place.wave.group);
    }
    const int lowest = msa::feature_on("view") ? gba::g_ws_native_view_top - 60 : 0;  // What is seen under the GBA's picture, where one can be shot at too.
    const auto in_a_group = [&groups](std::uint32_t actor) { return std::find(groups.begin(), groups.end(), msa::read8(actor + kGroup)) != groups.end(); };
    for (int i = 0; i < msa::actors_made(); ++i) {
        const std::uint32_t actor = msa::actor_at(i), body = msa::read32(actor + kBody), from = msa::read32(actor + kParent);
        int& steps = seen[static_cast<std::size_t>(i)];
        const bool there = msa::read32(actor + kState) != kFreeActor && (msa::read8(actor + kDeadByte) & kIsDead) == 0u;
        const bool waited = there && (in_a_group(actor) || (msa::actor_number(from) >= 0 && in_a_group(from) && msa::read32(actor + kCanBeHit) != 0u));
        const int x = waited ? s16(body + kBodyX) : 0, y = waited ? s16(body + kBodyY) - s16(kCameraY) : 0;
        if (!waited || x < left || x >= right || y < lowest || y > 200) {
            steps = 0;
            continue;
        }
        if (++steps < kTryAfter || steps % kTryEvery != 0) continue;
        write16(actor + kLife, 1u);
        guest_call(kHit, kPlayer, actor, kGrenadeHits);
    }
}

void consider(std::size_t i, bool just_loaded) {
    const Place& place = g_here[i];
    if (place.in_fight()) return consider_in_fight(i, just_loaded);
    Kept now = kept(i);
    if (now.actor != 0u) {
        if ((place.flags & kGives) != 0) keep_what_it_has(i, now);
        return;
    }
    if (place.times != 0 && now.made >= static_cast<std::uint32_t>(place.times)) return;
    if (place.after != 0) {
        const auto first = std::find_if(g_here.begin(), g_here.end(), [&place](const Place& one) { return one.id == place.after; });
        if (first != g_here.end() && &*first != &place && !over(static_cast<std::size_t>(first - g_here.begin()))) return;
    }
    if (now.wait != 0u) return --now.wait, keep(i, now);
    const int away_x = std::abs(place.x - s16(kCameraX) - 120), away_y = std::abs(place.y - s16(kCameraY) - 80);
    if (!gets_near(place, away_x, away_y)) return;
    const bool shown = away_x <= kShownX && away_y <= kShownY, inside = away_x <= kInsideX && away_y <= kInsideY;
    if ((place.flags & kFalls) != 0 || (place.from == kFromSky && (place.flags & kRolls) == 0)) {
        if (inside || (just_loaded && shown)) comes_in(i, now);
        return;
    }
    if (place.from == kFromPlace && (!shown || just_loaded || g_new[i])) return make(i, place.x, place.y, now);
    if (!inside) return;
    if (place.from == kFromPlace && (place.flags & kMoves) == 0) return;  // It stays where it is put, so it waits for the view to go.
    comes_in(i, now);
}

void step(std::uint32_t) {
    const std::uint32_t manager = msa::read32(kLevelManager + kData);
    const std::uint32_t state = msa::read32(kLevelManager + kState);
    // From the first step of the fade, in the dark: once it was over, the ones in view came out of nowhere (the player's mark of 2026-12-17).
    if (!on() || msa::room_now() != 0 || (state != kManagerPlays && state != kManagerFadesIn)) return;
    const int mission = msa::read8(manager + 6u), part = msa::read8(manager + 7u);
    if (mission != g_mission || part != g_part) {
        g_mission = mission, g_part = part;
        g_here = of_part(mission, part);
        g_new.assign(g_here.size(), false);
        fights_of_part();
        write_fights();
    }
    for (const std::uint32_t number : g_take_away) {
        const std::uint32_t actor = msa::actor_at(static_cast<int>(number));
        if (msa::read32(actor + kState) != kFreeActor) guest_call(kRemoveActor, actor);
    }
    g_take_away.clear();
    for (const auto& [number, record] : g_to_new_place) {
        const std::uint32_t actor = msa::actor_at(static_cast<int>(number));
        if (msa::read32(actor + kState) == kFreeActor || msa::read16(actor + kType) != msa::read16(record + kRecordType) || (msa::read8(actor + kDeadByte) & kIsDead) != 0u) continue;
        const int x = s16(record + kRecordX), y = s16(record + kRecordY);
        if (x == kGone) guest_call(kRemoveActor, actor);
        else guest_call(kPlaceBody, msa::read32(actor + kBody), kInTheAir, static_cast<std::uint32_t>(x) << 16, static_cast<std::uint32_t>(y) << 16);
    }
    g_to_new_place.clear();
    const std::uint32_t since = std::min(msa::read32(kSinceLoad), 0xFFFFu);
    msa::write32(kSinceLoad, since + 1u);
    // Now, and not as the part loads: the old one goes on for the steps of the fade, and a fight of it could start in them.
    if (since == 0u) forget_fights();
    consider_fights();
    look_at_scripts();
    for (std::size_t i = 0; i < g_here.size(); ++i) consider(i, since < static_cast<std::uint32_t>(kFirstSteps));
    if (g_editor && msa::read32(kTry) == kTrying) try_it();
}

// One that goes with the view and alive was not beaten: it can come again.
void actor_leaves(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    const int number = msa::actor_number(actor);
    if (number < 0) return;
    if (static_cast<std::size_t>(number) < g_made.size()) g_made[static_cast<std::size_t>(number)] = 0u;
    for (std::size_t i = 0; i < g_here.size(); ++i) {
        Kept now = kept(i);
        if (now.actor != static_cast<std::uint32_t>(number) + 1u) continue;
        const std::uint32_t body = msa::read32(actor + kBody);
        const bool dead = (msa::read8(actor + kDeadByte) & kIsDead) != 0u;
        const bool away = std::abs(s16(body + kBodyX) - s16(kCameraX) - 120) > kShownX || std::abs(s16(body + kBodyY) - s16(kCameraY) - 80) > kShownY;
        const bool gives_once = (g_here[i].flags & kGives) != 0, not_yet = gives_once && now.counted;
        now.actor = 0u;
        now.counted = false;
        now.wait = std::min(static_cast<std::uint32_t>(std::max(g_here[i].wait, 0) * kStepsOfASecond), kMostWait);
        // In a fight, one that went is done with, as the game's own, also what it leaves.
        if (gives_once ? not_yet && now.made > 0u && !g_here[i].in_fight() : !dead && away && now.made > 0u && !g_here[i].in_fight()) --now.made, now.wait = kStepsOfASecond;
        keep(i, now);
        if (g_log) std::fprintf(stderr, "[spawns] step %u: %d is gone%s\n", msa::read16(kSteps), g_here[i].id, gives_once ? not_yet ? ", with what it had" : ", done with" : dead ? ", beaten" : away ? " with the view" : "");
    }
}

void level_loads(std::uint32_t) {
    for (std::uint32_t i = 0u; i < kMost; ++i) msa::write32(kKept + i * 4u, 0u);
    msa::write32(kSinceLoad, 0u);
    msa::write32(kDone, 0u);
    g_take_away.clear();
    g_mission = g_part = -1;
    g_here.clear();
    g_made.clear();
    g_to_new_place.clear();
}

// The part that the editor asked for has its list of ways in: in its place, one that is where the player's flag is.
void ways_known(std::uint32_t) {
    if (msa::read32(kAsked) != kGoing) return;
    msa::write32(kAsked, 0u);
    msa::write32(kDone, msa::read16(kAskedDone));
    msa::write32(kWayMade, msa::read32(kAskedX));
    msa::write32(kWayMade + 4u, msa::read32(kAskedY));
    msa::write32(kWayMade + 8u, 0u);
    msa::write32(kWayMade + 0xCu, 0u);
    msa::write32(kWays, kWayMade);
    msa::write32(kWayWord, msa::read32(kWayWord) & 0xFF00FFFFu);
    // And the player there by now. Until the way in places it, it would be where it was in the level before, and in a small room that can be on a way out.
    const std::uint32_t body = msa::read32(kPlayer + kBody);
    for (const std::uint32_t at : {0u, 0x14u, 0x1Cu}) {
        msa::write32(body + at, msa::read32(kAskedX) << 16);
        msa::write32(body + at + 4u, msa::read32(kAskedY) << 16);
    }
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    if ((info.frame_count % (g_editor ? 10u : 60u)) == 0u) read_if_changed();
    if (g_moves_new || g_moves_on != on()) g_moves_new = false, g_moves_on = on(), move_records();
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
    msa::before(kRecordCopied, made_by_script);
    msa::before(kPrisonerThanks, prisoner_thanks);
    msa::before(kRumiGives, rumi_gives);
    msa::before(kRumiTouched, rumi_touched);
    msa::before(kRumiIsUp, rumi_is_up);
    msa::before(kRumiRunsOff, rumi_runs_off);
    msa::before(kRumiArrives, rumi_arrives);
    msa::replace("spawns.prisoner_saved", kPrisonerSaved, prisoner_saved);
    msa::before(kCounted, counted);
    msa::before(kScriptWaits, script_waits);
    msa::before(kScriptGiven, script_given);
    msa::before(kScriptRuns, script_runs);
    msa::before(kWaitsSteps, waits_steps);
    msa::replace("spawns.lock_waits", kLockStarts, lock_waits);
    if (g_editor) msa::before(kWaysKnown, ways_known);
}

}  // namespace

bool msa::is_madoka(std::uint32_t actor) {
    return msa::actor_number(actor) >= 0 && (msa::read16(actor + kType) & ~1u) == kRumi && msa::read16(msa::read32(actor + kData) + kRumiMark) == kIsOurMadoka;
}

std::uint32_t msa::script_record(std::uint32_t record) {
    if (!in_our_scripts(record)) return record;
    const auto found = std::find_if(g_written.begin(), g_written.end(), [record](const Written& one) { return one.at == record; });
    return found != g_written.end() && found->order.from != 0u ? found->order.from : record;
}

bool msa::contents_changed(std::uint32_t record) {
    return change_of(record) != nullptr;
}

MSA_FEATURE(spawns, "spawns", nullptr, install, frame);
