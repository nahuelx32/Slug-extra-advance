// The hidden count of what each soldier has eaten, and what comes of it: past some of it they get fat, as in Metal Slug 2 to 5. Feature fat_mode, a rule of the game's modes.
//
// Every food adds the same to the count, and it only goes down once they are fat. Nothing on the screen shows it. At the limit the soldier swells, on the ground: 18
// steps in which their buttons do nothing, and nothing can hurt them then or for three seconds after. Fat, they are slower and wider to be hit, have a fork and a belt for a
// knife, one gun for every weapon, burp when they eat, and any death is the same one. More food only makes it last, and with the count at nothing they are thin again.
// Whoever gets on a slug fat rides it thin, with the count standing still, and swells again as soon as they are out of it and on a floor: the player's word of 2026-12-23.
// The numbers are Metal Slug X's, measured in it by the player's other project on 2026-12-23: see ARCADE_NOTES.md, which has Metal Slug 3's too.
//
// The pictures are tools/fat.py's, one file for each soldier, by the same animations as the GBA's own. The GBA's frames are of other bodies, so nothing here goes by their
// places: each picture goes where the soldier stands. See CLAUDE.md, "The fat soldiers".
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

#include "enemy_sheets.h"
#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kFirst = 0x020048A0u, kState = 8u, kFacing = 0x27u, kFramesTable = 0x3Cu, kRecord = 0x78u, kBody = 0xA4u, kBox = 0xACu, kFlags = 0xBCu, kData = 0xCCu;
constexpr std::uint32_t kArms = 0x1Cu, kArmsAhead = 2u, kArmsUp = 3u, kBlink = 0x18u, kBlinkOn = 0x4Au, kAngle = 0x1Fu, kPlace = 0x16u;  // In the soldier's data, but for the last two: a record's and a body's.
constexpr std::uint32_t kStep = 0x03002B00u, kManagerState = 0x02000108u, kManagerPlays = 0x08009319u, kWalkScript = 0x030019B8u, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kButtons = 0x030019B0u, kSecondButtons = 0x0203E00Cu, kRidden = 0x03004730u;
constexpr std::uint32_t kStands = 0x080142F5u, kSalutes = 0x080140B9u, kDyingFirst = 0x08016C05u, kDyingOnGround = 0x08016D55u, kDyingInAir = 0x08016D89u, kDyingStates = 0x08016BB8u, kDyingStatesEnd = 0x08016F00u;
constexpr std::uint32_t kIsDead = 0x80u, kIsSafe = 0x40u, kOnTheGround = 0x80u, kLooksRight = 1u, kUpsideDown = 2u;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu, kReadButtons = 0x08013390u, kItemGiven = 0x080592CCu, kNewMission = 0x080125B8u, kSpeeds = 0x080134F0u, kIsTarget = 0x0805E654u;
constexpr std::uint32_t kWalterFrames = 0x0842F458u, kTyraFrames = 0x08456C64u;

// Kept in memory that a saved state brings, 12 bytes for each player.
constexpr std::uint32_t kKept = 0x0200FBB0u, kKeptSize = 12u, kEaten = 0u, kForm = 2u, kSince = 3u, kBurps = 4u, kWaits = 5u, kDiedAt = 6u, kWasFat = 8u;
enum Form : std::uint32_t { kThin, kFattens, kFat, kThins, kBursts };

// A step is one of the arcade's ticks, two pictures. The eighth food in a life makes them fat, however long that takes, and with no more they are so for 2048 steps, 69 seconds.
// Each food then gives 8.5 seconds more, with no end to it. What has gone bad adds nothing, which is this port's: it was not measured.
constexpr std::uint32_t kMeal = 0x100u, kLimit = 0x780u, kMostEaten = 0xFF00u;
constexpr std::uint32_t kFoodFirst = 24u, kFoodLast = 28u, kSpoiledFirst = 135u, kSpoiledLast = 136u;
constexpr const char* kSwells = "swells";  // Of sounds.ini.
constexpr int kChangeSteps = 18, kSafeAfter = 90, kWaitsAtMost = 45;

// The speeds of a soldier, a table that both go by: along a floor, the same while firing, the most in the air, and how fast the legs go, on a floor and up a slope. In the clip a
// fat one goes at 2.5 pixels a step, 3.75 in the air, with a round of the legs in 12 steps. Crouched, and up in a jump, they go as the thin ones do here.
constexpr std::uint32_t kRomBase = 0x08000000u, kTable = 0x083CE0B8u;
struct Speed {
    std::uint32_t at, thin, fat;
};
constexpr Speed kSpeedsOf[] = {{0u, 0x30000u, 0x28000u}, {4u, 0x30000u, 0x28000u}, {0x10u, 0x40000u, 0x3C000u}, {0x18u, 0x025001C1u, 0x01C30155u}};

// The box to be hit, whose record goes from +0xC on with its left, bottom, width and height: this much more to each side. Copies of the game's, where the ROM has nothing.
constexpr std::uint32_t kOurBoxes = 0x087EA000u, kBoxSize = 0x20u, kUsualBox = 0x083CB404u;
constexpr int kWider = 4;

const std::vector<std::string> kSets = {"legs", "still", "walks", "walklegs", "wipes", "donut", "feast", "burps", "fattens", "thins", "bursts", "roll", "flying", "blank", "lit", "litup", "litdown", "lowlit"};
msa::Sheet g_sheets[2];  // Walter and Tyra.
bool g_loaded[2] = {false, false}, g_on = true, g_log = false, g_always = false;  // The last for tests.
std::uint32_t g_last_step = 0xFFFFFFFFu;

// What they do by themselves standing still, kept here and not in a state: only which picture shows.
struct Rest {
    std::uint32_t step = 0u, x = 0u, y = 0u;
    int still = 0, wait = 0, salutes = 0;
    bool eats = false;
    bool from_plane = false;
};
Rest g_rests[2];

// How they walk, by the clip of 2026-12-23: a picture a step, but for one that lasts two, 13 steps a round, in which they go 32.5 pixels. The game's animation goes at the pace of
// the thin one's legs, 25 steps, with some of its pictures four steps still, and they seemed to slide. So the round is counted here, by how far they go: Tyra is a bit quicker.
constexpr int kRound[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 8, 9, 10, 11};
constexpr double kPixelsAStep = 2.5;
struct Walk {
    std::uint32_t step = 0u;
    std::int32_t x = 0;
    double at = 0.0;
};
Walk g_walks[2];

// What was drawn of each in this step, its two halves as one, for the shadow: a square with the place where they stand in the middle of it.
constexpr int kAround = 80, kSide = kAround * 2;
struct Drawn {
    std::uint32_t step = 0u;
    bool any = false;
    int x = 0, y = 0, priority = 0;
    std::uint32_t depth = 0u;
    std::vector<std::uint16_t> pixels;
};
Drawn g_drawn[2];
constexpr int kRestLeast = 75, kRestMost = 165;

std::uint32_t kept(int who, std::uint32_t what) { return kKept + static_cast<std::uint32_t>(who) * kKeptSize + what; }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

std::uint8_t* rom(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }

void write_rom(std::uint32_t address, std::uint32_t value) {
    std::uint8_t* const at = rom(address);
    for (std::uint32_t byte = 0u; byte < 4u; ++byte) at[byte] = static_cast<std::uint8_t>(value >> byte * 8u);
}

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }
int s8(std::uint32_t address) { return static_cast<std::int8_t>(msa::read8(address)); }

std::uint32_t soldier(int who) { return who == 0 ? kFirst : msa::second_soldier(); }
int who_is(std::uint32_t actor) { return actor == kFirst ? 0 : actor != 0u && actor == msa::second_soldier() ? 1 : -1; }

// Which of the two sheets, by the frames that the soldier has, or -1 with none for it. The pictures go through sprite_art.cpp.
int sheet_of(std::uint32_t actor) {
    const std::uint32_t frames = msa::read32(actor + kFramesTable);
    const int which = frames == kWalterFrames ? 0 : frames == kTyraFrames ? 1 : -1;
    return which >= 0 && g_loaded[which] && msa::feature_on("sprite_art") ? which : -1;
}

std::uint32_t form(int who) { return g_on ? msa::read8(kept(who, kForm)) : static_cast<std::uint32_t>(kThin); }

void set_form(int who, std::uint32_t to) {
    write8(kept(who, kForm), to);
    write8(kept(who, kSince), 0u);
    write8(kept(who, kWaits), 0u);
    if (g_log) std::fprintf(stderr, "[fat] step %u: player %d is %s, count %u\n", msa::read16(kStep), who + 1, to == kThin ? "thin" : to == kFattens ? "swelling" : to == kFat ? "fat" : to == kThins ? "thinning" : "bursting",
                            msa::read16(kept(who, kEaten)));
}

void anew(int who) {
    write16(kept(who, kEaten), 0u);
    write8(kept(who, kBurps), 0u);
    write8(kept(who, kWasFat), 0u);
    if (msa::read8(kept(who, kForm)) != kThin) set_form(who, kThin);
}

bool rides(int who) { return who == 0 ? msa::read16(kRidden) != 0u : msa::second_vehicle() != 0u; }

// Food: the game's, by its kind, or one of foods.cpp's, which has points.
void item_given(std::uint32_t) {
    const std::uint32_t kind = g_cpu.R[1] & 0xFFFFu, item = g_cpu.R[4];
    if (!g_on || msa::actor_number(item) < 0) return;
    if ((kind >= kSpoiledFirst && kind <= kSpoiledLast) || msa::is_no_food(item)) return;
    if (msa::food_points(item) == 0u && (kind < kFoodFirst || kind > kFoodLast)) return;
    const int who = msa::second_is_the_player() ? 1 : 0;
    // The jar of diet pills makes the count nothing at once, also riding, so that they get off thin. Who is thin already loses what they had eaten.
    if (msa::are_diet_pills(item)) {
        write16(kept(who, kEaten), 0u);
        write8(kept(who, kWasFat), 0u);
        if (g_log) std::fprintf(stderr, "[fat] step %u: player %d takes diet pills\n", msa::read16(kStep), who + 1);
        return;
    }
    write16(kept(who, kEaten), std::min(msa::read16(kept(who, kEaten)) + kMeal, kMostEaten));
    if (form(who) == kFat) write8(kept(who, kBurps), 22u);
    if (g_log) std::fprintf(stderr, "[fat] step %u: player %d eats, count %u\n", msa::read16(kStep), who + 1, msa::read16(kept(who, kEaten)));
}

// Whether they can change now: on foot, on a floor and with nothing else walking them.
bool can_change(int who, std::uint32_t actor) {
    return !rides(who) && !msa::swims(actor) && (msa::read8(actor + kFacing) & kOnTheGround) != 0u && (msa::read8(actor + kFlags) & kIsDead) == 0u && msa::read32(kWalkScript) == 0u &&
           msa::read32(actor + kState) >= 0x08014000u && msa::read32(actor + kState) < 0x08015300u;
}

void soldier_step(int who, std::uint32_t actor) {
    const std::uint32_t now = form(who), since = msa::read8(kept(who, kSince)), eaten = msa::read16(kept(who, kEaten));
    // Between two parts the same bit is on, with nobody dying.
    const std::uint32_t state = msa::read32(actor + kState);
    const bool dead = (msa::read8(actor + kFlags) & kIsDead) != 0u;
    if (dead && state >= kDyingStates && state < kDyingStatesEnd) {
        // Any death ends it. The pictures of a fat one go on as they burst.
        if (now == kFattens || now == kFat || now == kThins) {
            anew(who);
            set_form(who, kBursts);
            write16(kept(who, kDiedAt), msa::read16(kStep));
        } else if (now == kThin && eaten != 0u) {
            anew(who);
        }
        return;
    }
    if (now == kBursts) set_form(who, kThin);
    if (dead) return;
    if (msa::read32(kManagerState) != kManagerPlays) return;
    if (rides(who)) {
        if (now == kThin) return;
        write8(kept(who, kWasFat), now == kThins ? 0u : 1u);
        set_form(who, kThin);
        return;
    }
    if (g_always) write16(kept(who, kEaten), kMostEaten);
    if (now == kFat && eaten != 0u) write16(kept(who, kEaten), eaten - 1u);
    if (const std::uint32_t burps = msa::read8(kept(who, kBurps))) write8(kept(who, kBurps), burps - 1u);
    if (now == kThin && (eaten >= kLimit || msa::read8(kept(who, kWasFat)) != 0u) && can_change(who, actor)) set_form(who, kFattens);
    if (now == kFat && eaten == 0u && can_change(who, actor)) set_form(who, kThins);
    if (now != kFattens && now != kThins) return;
    const std::uint32_t data = msa::read32(actor + kData);
    // They let go of the buttons and stand still first, for a moment at most.
    if (since == 0u && msa::read32(actor + kState) != kStands) {
        const std::uint32_t waits = msa::read8(kept(who, kWaits)) + 1u;
        write8(kept(who, kWaits), waits);
        if (waits > static_cast<std::uint32_t>(kWaitsAtMost) || !can_change(who, actor)) set_form(who, now == kFattens ? kThin : kFat);
        return;
    }
    if (since == 0u && now == kFattens) msa::play_sound(kSwells, true);  // On its first picture, as in the clip. Going back has none.
    write16(data + kBlink, kSafeAfter);
    write8(data + kBlinkOn, msa::read8(data + kBlinkOn) | 4u);
    write8(actor + kFlags, msa::read8(actor + kFlags) | kIsSafe);
    if (now == kFattens) write8(kept(who, kWasFat), 0u);
    if (since + 1u >= static_cast<std::uint32_t>(kChangeSteps)) set_form(who, now == kFattens ? kFat : kThin);
    else write8(kept(who, kSince), since + 1u);
}

void step(std::uint32_t) {
    const std::uint32_t now = msa::read32(kStep);
    if (now == g_last_step) return;
    g_last_step = now;
    if (!g_on) return;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t actor = soldier(who);
        if (actor == 0u) continue;
        if (sheet_of(actor) < 0) anew(who);
        else soldier_step(who, actor);
    }
}

// Their buttons as they swell, or go back: none.
void reads_buttons(std::uint32_t) {
    const int who = who_is(g_cpu.R[0]);
    if (who < 0) return;
    const std::uint32_t now = form(who);
    if (now == kFattens || now == kThins) msa::write32(who == 0 ? kButtons : kSecondButtons, 0u);
}

void mission_starts(std::uint32_t) {
    if (!g_on || msa::second_is_the_player()) return;
    anew(0);
    anew(1);
}

// The table is written for whoever is about to read it.
void speeds_asked(std::uint32_t) {
    const int who = who_is(g_cpu.R[0]);
    const bool fat = who >= 0 && form(who) == kFat;
    if ((msa::read32(kTable) == kSpeedsOf[0].fat) == fat) return;
    for (const Speed& speed : kSpeedsOf) write_rom(kTable + speed.at, fat ? speed.fat : speed.thin);
}

void write_box(std::uint32_t ours, std::uint32_t from) {
    std::uint8_t* const to = rom(ours);
    std::copy(rom(from), rom(from) + 0x1Cu, to);
    const auto put = [to](std::uint32_t at, int value) {
        to[at] = static_cast<std::uint8_t>(value);
        to[at + 1u] = static_cast<std::uint8_t>(value >> 8);
    };
    put(0xCu, s16(from + 0xCu) - kWider);
    put(0x10u, s16(from + 0x10u) + kWider * 2);
    write_rom(ours + 0x1Cu, from);
}

// As a soldier goes among what can be hit: the box of a fat one, whichever the animation gave, and the game's again once thin.
void can_be_hit(std::uint32_t) {
    const std::uint32_t actor = g_cpu.R[0];
    const int who = who_is(actor);
    if (who < 0 || msa::is_under_water()) return;
    const std::uint32_t box = msa::read32(actor + kBox), ours = kOurBoxes + static_cast<std::uint32_t>(who) * kBoxSize;
    const bool is_ours = box >= kOurBoxes && box < kOurBoxes + 2u * kBoxSize;
    std::uint32_t from = box;
    if (is_ours) {
        from = msa::read32(box + 0x1Cu);
        if (from < kRomBase || from >= kOurBoxes) from = kUsualBox;
    }
    if (form(who) == kFat) {
        if (from < kRomBase || from >= kOurBoxes || (is_ours && box == ours && msa::read32(ours + 0x1Cu) == from)) return;
        write_box(ours, from);
        msa::write32(actor + kBox, ours);
    } else if (is_ours) {
        msa::write32(actor + kBox, from);
    }
}

// Where in a set a picture is, or -1.
int place_in(const msa::Sheet& sheet, const char* set, const msa::SheetCel* cel) {
    const std::vector<std::uint32_t>& list = sheet.sets.at(set);
    const auto found = std::find(list.begin(), list.end(), static_cast<std::uint32_t>(cel - sheet.cels.data()));
    return cel == nullptr || found == list.end() ? -1 : static_cast<int>(found - list.begin());
}

int length(const msa::Sheet& sheet, const char* set) { return static_cast<int>(sheet.sets.at(set).size()); }

// Once a step: how long they have stood still, for the handkerchief and the donut.
void rest_steps(Rest& rest, std::uint32_t actor, bool stands) {
    const std::uint32_t now = msa::read32(kStep);
    if (now == rest.step) return;
    const std::uint32_t body = msa::read32(actor + kBody), x = msa::read16(body + kPlace), y = msa::read16(body + kPlace + 4u);
    const bool same = now == rest.step + 1u && x == rest.x && y == rest.y && stands;
    rest.step = now;
    rest.x = x;
    rest.y = y;
    rest.salutes = msa::read32(actor + kState) == kSalutes ? rest.salutes + 1 : 0;
    if (same) {
        ++rest.still;
        return;
    }
    rest.still = 0;
    rest.wait = kRestLeast + static_cast<int>(msa::sheet_chance(actor) % static_cast<std::uint32_t>(kRestMost - kRestLeast));
}

// Which of the pictures of their walk goes in this step.
std::size_t walking(int who, std::uint32_t actor) {
    Walk& walk = g_walks[who];
    const std::uint32_t now = msa::read32(kStep);
    // The body is moved for the half over the legs, as in art().
    const std::uint32_t data = msa::read32(actor + kData);
    const int moved = g_cpu.R[6] != data + kArms ? 0 : (msa::read8(actor + kFacing) & kLooksRight) != 0u ? s8(data + kArmsAhead) : -s8(data + kArmsAhead);
    const std::int32_t x = static_cast<std::int32_t>(msa::read32(msa::read32(actor + kBody) + kPlace - 2u)) - moved * 65536;
    if (now != walk.step) {
        const double went = std::abs((x - walk.x) / 65536.0) / kPixelsAStep;
        // The first picture lasts two steps too. Against a wall they go on in their place.
        walk.at = now - walk.step > 1u ? -1.0 : walk.at + (went > 0.2 && went < 2.0 ? went : 1.0);
        walk.step = now;
        walk.x = x;
    }
    return static_cast<std::size_t>(kRound[static_cast<int>(std::max(walk.at, 0.0)) % static_cast<int>(std::size(kRound))]);
}

const msa::SheetCel* cel_for(msa::Sheet& sheet, int who, std::uint32_t actor, bool* by_the_frame) {
    const std::uint32_t record = g_cpu.R[6], data = msa::read32(actor + kData), legs = msa::read32(actor + kRecord), arms = data + kArms, now = form(who), state = msa::read32(actor + kState);
    const bool whole = record != arms;
    if (now == kBursts) {
        const std::uint32_t steps = (msa::read16(kStep) - msa::read16(kept(who, kDiedAt))) & 0xFFFFu;
        if (!whole || steps >= static_cast<std::uint32_t>(length(sheet, "bursts"))) return msa::sheet_cel(sheet, "blank", 0u);
        return msa::sheet_cel(sheet, "bursts", steps);
    }
    const std::uint32_t since = msa::read8(kept(who, kSince));
    if ((now == kFattens || now == kThins) && since != 0u) return whole ? msa::sheet_cel(sheet, now == kFattens ? "fattens" : "thins", since) : msa::sheet_cel(sheet, "blank", 0u);
    const msa::SheetCel* cel = msa::sheet_cel_of(sheet, record);
    if (cel != nullptr && place_in(sheet, "roll", cel) >= 0) {
        // Thrown out of a slug, as in player_art.cpp: the game takes 13 off the angle each step.
        const std::uint32_t turned = (0u - msa::read8(record + kAngle)) * 197u & 0xFFu, count = static_cast<std::uint32_t>(length(sheet, "roll")), index = turned % count;
        *by_the_frame = true;
        return msa::sheet_cel(sheet, "roll", g_rests[who].from_plane ? index : (count - index) % count);
    }
    const char* set = nullptr;
    if (const int lit = msa::fat_lit(actor, &set); lit >= 0 && record == (set == std::string("lowlit") ? legs : arms)) return msa::sheet_cel(sheet, set, static_cast<std::size_t>(lit));
    Rest& rest = g_rests[who];
    const msa::SheetCel* const under = msa::sheet_cel_of(sheet, legs);
    const msa::SheetCel* const standing = msa::sheet_cel(sheet, "legs", 0u);
    if (record == legs) {
        if (cel == nullptr) cel = standing;
        const msa::SheetCel* const over = msa::sheet_cel_of(sheet, arms);
        rest_steps(rest, actor, state == kStands && cel == standing && place_in(sheet, "still", over) >= 0);
        if (rest.salutes != 0) return msa::sheet_cel(sheet, "feast", static_cast<std::size_t>((rest.salutes - 1) % length(sheet, "feast")));
        return place_in(sheet, "walklegs", cel) >= 0 ? msa::sheet_cel(sheet, "walklegs", walking(who, actor)) : cel;
    }
    if (record != arms) return cel;
    if (rest.salutes != 0) return msa::sheet_cel(sheet, "blank", 0u);
    const bool plain = cel == nullptr || place_in(sheet, "still", cel) >= 0 || place_in(sheet, "walks", cel) >= 0;
    if (!plain) return cel;
    // Walking, the two halves go together, by the legs.
    if (place_in(sheet, "walklegs", under) >= 0) return msa::sheet_cel(sheet, "walks", walking(who, actor));
    if (const std::uint32_t burps = msa::read8(kept(who, kBurps))) return msa::sheet_cel(sheet, "burps", static_cast<std::size_t>(std::max(length(sheet, "burps") - static_cast<int>(burps), 0)));
    if (rest.still > rest.wait && rest.wait != 0) {
        const char* const set = rest.eats ? "donut" : "wipes";
        const int at = rest.still - rest.wait - 1;
        if (at < length(sheet, set)) return msa::sheet_cel(sheet, set, static_cast<std::size_t>(at));
        rest.still = 0;
        rest.eats = !rest.eats;
    }
    return cel != nullptr && place_in(sheet, "walks", cel) < 0 ? cel : msa::sheet_cel(sheet, "still", 0u);
}

// The picture is from the point at r1, r2, as drawn.
void keep_drawn(Drawn& drawn, const msa::Picture& picture, int x, int y) {
    const std::uint32_t now = msa::read32(kStep);
    if (!drawn.any || drawn.step != now) {
        drawn.pixels.assign(static_cast<std::size_t>(kSide) * kSide, 0u);
        drawn.step = now;
        drawn.any = true;
        drawn.x = x - kAround;
        drawn.y = y - kAround;
        drawn.priority = static_cast<int>(msa::read32(g_cpu.R[13] + 0x20u) & 3u);
        drawn.depth = msa::read32(g_cpu.R[13] + 0x28u) & 0xFFFFu;
    }
    const int left = static_cast<std::int16_t>(g_cpu.R[1]) + picture.left - drawn.x, top = static_cast<std::int16_t>(g_cpu.R[2]) + picture.top - drawn.y;
    for (int row = 0; row < picture.height; ++row) {
        for (int column = 0; column < picture.width; ++column) {
            const std::uint16_t color = picture.pixels[row * picture.width + column];
            if (color != 0u && top + row >= 0 && top + row < kSide && left + column >= 0 && left + column < kSide) drawn.pixels[static_cast<std::size_t>((top + row) * kSide + left + column)] = color;
        }
    }
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!msa::drawn_fat(actor)) return false;
    msa::Sheet& sheet = msa::soldier_worn(g_sheets[sheet_of(actor)], actor);
    bool by_the_frame = false;
    const msa::SheetCel* const cel = cel_for(sheet, who_is(actor), actor, &by_the_frame);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    picture->in_order = picture->each = true;
    // From where the soldier stands, and not from the point of the frame. The body is moved for the half over the legs.
    const std::uint32_t body = msa::read32(actor + kBody), data = msa::read32(actor + kData), looks = msa::read8(actor + kFacing);
    int x = s16(body + kPlace) - s16(kCameraX), y = 160 - (s16(body + kPlace + 4u) - s16(kCameraY));
    if (g_cpu.R[6] == data + kArms) {
        x -= (looks & kLooksRight) != 0u ? -s8(data + kArmsAhead) : s8(data + kArmsAhead);
        y += (looks & kUpsideDown) != 0u ? -s8(data + kArmsUp) : s8(data + kArmsUp);
    }
    if (!by_the_frame) {
        picture->left += x - static_cast<std::int16_t>(g_cpu.R[1]);
        picture->top += y - static_cast<std::int16_t>(g_cpu.R[2]);
    }
    keep_drawn(g_drawn[who_is(actor)], *picture, x, y);
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t low = who == 0 ? msa::read16(kRidden) : msa::second_vehicle();
        if (low == 0u) continue;
        const std::uint32_t state = msa::read32((0x02000000u | (low & 0xFFFFu)) + kState);
        if (state >= 0x0801BC00u && state < 0x08024000u) g_rests[who].from_plane = state >= 0x0801F000u && state < 0x08020980u;
    }
}

void changed(bool on) { g_on = on; }

void install() {
    msa::keep_here("fat_rests", g_rests);
    msa::keep_here("fat_walks", g_walks);
    msa::keep_here("fat_step", g_last_step);
    g_log = std::getenv("MSA_FAT_LOG") != nullptr;
    g_always = std::getenv("MSA_FAT") != nullptr;
    g_loaded[0] = msa::load_sheet("walter_fat.bin", 0x000u, kSets, &g_sheets[0]);
    g_loaded[1] = msa::load_sheet("tyra_fat.bin", 0x003u, kSets, &g_sheets[1]);
    if (!g_loaded[0] && !g_loaded[1]) return;
    msa::install_sheets();
    msa::actor_art(art);
    msa::before(kUpdateButtons, step);
    msa::before(kReadButtons, reads_buttons);
    msa::before(kItemGiven, item_given);
    msa::before(kNewMission, mission_starts);
    msa::before(kSpeeds, speeds_asked);
    msa::before(kIsTarget, can_be_hit);
}

}  // namespace

bool msa::drawn_fat(std::uint32_t actor) {
    const int who = who_is(actor);
    if (who < 0 || swims(actor)) return false;
    const std::uint32_t now = form(who);
    if (now == kThin || sheet_of(actor) < 0) return false;
    if (now != kBursts) return now == kFat || read8(kept(who, kSince)) != 0u || now == kThins;
    const std::uint32_t state = read32(actor + kState);
    return (read8(actor + kFlags) & kIsDead) != 0u && (state == kDyingFirst || state == kDyingOnGround || state == kDyingInAir);
}

void msa::fat_anew(int who) { anew(who); }

int msa::fat_pictures(DeathPicture* pictures, int most) {
    int count = 0;
    for (Drawn& drawn : g_drawn) {
        if (drawn.any && drawn.step == read32(kStep) && count < most) {
            // Down to their feet and no more: the ground is looked for from the picture's last row.
            const auto last = std::find_if(drawn.pixels.rbegin(), drawn.pixels.rend(), [](std::uint16_t color) { return color != 0u; });
            const int rows = (static_cast<int>(drawn.pixels.rend() - last) + kSide - 1) / kSide;
            if (rows > 0) pictures[count++] = {drawn.pixels.data(), drawn.x, drawn.y, kSide, rows, false, drawn.priority, drawn.depth};
        }
        drawn.any = false;
    }
    return count;
}

MSA_LIVE_FEATURE(fat_mode, "fat_mode", nullptr, install, frame, changed);
