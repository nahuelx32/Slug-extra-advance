// Rooms for testing what the game can take, in levels of the game with no script, so nothing of its own comes. Go to in the test menu takes you there, or
// MSA_WARP=room:N. A line on the screen says what is in use.
//   1: every weapon, every vehicle but the submarine, and food, which come back after a while, in Mission 1 part 1, 1536 wide and flat. The weapons hang at the height of a jump, so
//      that one takes only the one jumped at.
//   2: enemies of all the kinds at once, for the palettes, in the room of Mission 1's boss.
//   3: soldiers by the crowd, and a machine gun for the player, for how many sprites and shots fit, in that one too.
//   4: the submarine and every weapon under water, in Mission 3 part 6.
// In 1, 2 and 3 the test menu's ENEMIES line says how many at once, none in 1 to begin with, and A takes them away. See "Test rooms" in CLAUDE.md.
#include "mods.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

namespace {

constexpr std::uint32_t kRoomNow = 0x0203FC00u, kRoomWanted = kRoomNow + 4u, kLastStep = kRoomNow + 8u, kHowMany = kRoomNow + 0xCu, kNextKind = kRoomNow + 0x10u;
constexpr std::uint32_t kClearAsked = kRoomNow + 0x14u, kPrepared = kRoomNow + 0x18u, kVariants = 0x0203FF80u, kOldest = kRoomNow + 0x1Cu, kZones = kRoomNow + 0x20u, kActors = kRoomNow + 0x40u, kActorSlots = 200u;  // Up to kVariants.

constexpr std::uint32_t kLevelStarts = 0x0802E508u, kUpdateButtons = 0x0800315Cu, kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kManagerFadesIn = 0x08009281u, kPlayer = 0x020048A0u;
constexpr std::uint32_t kSteps = 0x03002B00u, kDebugOptions = 0x03002AF8u, kFreeActor = 0x080040A9u;
constexpr std::uint32_t kPaletteSlots = 0x030019C0u, kSlotSize = 0x14u, kSlotCount = 16u, kSlotUsers = 0xAu, kSlotId = 0xCu;
constexpr std::uint32_t kZoneList = 0x03004434u, kZonesLooked = 0x08008BC0u;
constexpr std::uint32_t kRemoveActor = 0x08004334u, kNewActor = 0x080041E0u, kNoActor = 0x020004E0u, kObjectsParent = 0x020001D0u, kOnTheMap = 0x03004460u, kInTheAir = 0x03004460u;
constexpr std::uint32_t kTypeSet = 0x0805BBC4u, kTypeSettled = 0x0805B5F8u, kPlaceBody = 0x08009F20u, kBodyPlaced = 0x08009F4Cu, kTypeStates = 0x083D39C4u;
constexpr std::uint32_t kItemStarts = 0x0805878Du, kItemCodeFirst = 0x08058000u, kItemCodeEnd = 0x0805B000u, kVehicleCodeFirst = 0x0801BC00u, kVehicleCodeEnd = 0x08024000u;
constexpr std::uint32_t kLevels = 0x0809CB04u, kLevelSize = 0x24u, kLevelCount = 102u;
constexpr std::uint32_t kType = 4u, kState = 8u, kForced = 0x51u, kGroupKept = 0xC5u, kBody = 0xA4u, kData = 0xCCu;
constexpr std::uint32_t kBodyLocalX = 0u, kBodyLocalY = 4u, kBodySpeedX = 8u, kBodySpeedY = 0xCu, kBodyParent = 0x10u, kBodyX = 0x14u, kBodyY = 0x18u, kBodyYBefore = 0x20u;
constexpr std::uint32_t kReturnsHere = 0xF0000001u;
constexpr std::uint32_t kInvincible = 1u << 7, kInfiniteGrenades = 1u << 10, kInfiniteAmmo = 1u << 11;

constexpr int kFloorY = 48, kItemDrop = 40;
constexpr int kSpawnEvery = 8, kCrowdEvery = 2, kBackAfter = 150;
constexpr std::uint32_t kItemTaken = 0x0805A59Du, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kLiesFor = 30000u;
constexpr int kDeeperY = 405;
// Where each room is, and how wide.
constexpr msa::RoomPlace kRooms[] = {{0, 2, 496}, {0, 1, 1536}, {0, 2, 496}, {0, 2, 496}, {2, 6, 1472}};
constexpr std::uint32_t kWeakest = 0x0Cu, kPlaneType = 6u;  // The plain soldier, the most used of them.
constexpr std::uint32_t kGiveWeapon = 0x08012BD8u, kMachineGun = 5u;

// Vehicles, by their type, and items, by their kind in 0x083E0B1C, with the food's as foods.cpp has it, which of its own in the high byte.
struct Thing {
    enum Way { Vehicle, Lies, Hangs } way;
    std::uint32_t kind;
    int x, y;
    int card;  // That turns a tank into something else when it is born, for this one only.
};
constexpr std::uint32_t kTankCameOnce = 0x03002294u;
constexpr int kNoCard = -1, kTankRed = 4, kTankBlue = 5, kThirdVehicle = 6, kCopter = 7;
constexpr std::uint32_t kAskIfCard = 0x08007BD8u, kAfterCard4 = 0x0801CB33u, kAfterCard5 = 0x0801CB3Fu, kAfterCard6 = 0x0801CC0Bu;
// How high something hangs over the floor for a soldier to go under it, and to reach it with a jump.
constexpr int kReach = 44, kWeaponsY = kFloorY + kReach, kTerraceY = 104 + kReach;  // The terrace's floor is at 104.
constexpr std::uint32_t kGrenades = 16u, kFireBombs = 17u, kStones = 23u, kBanana = 24u, kTurkey = 25u, kFish = 28u, kDietPills = 11u, kNormalShells = 18u, kPiercers = 19u, kGoldCoin = 29u, kGems = 30u, kChest = 33u;
constexpr std::uint32_t food(std::uint32_t which) { return kTurkey | which << 8; }
constexpr std::uint32_t treasure(std::uint32_t which) { return kChest | which << 8; }
// The stairs at the end of the room go up a row every two columns. Coins and gems bounce and roll down them by the game's own moves, so those are held over them.
constexpr int stairs_at(int x) { return 56 + (x - 1248) / 2; }
constexpr Thing on_the_stairs(std::uint32_t kind, int x) { return {Thing::Lies, kind, x, stairs_at(x), kNoCard}; }
constexpr Thing over_the_stairs(std::uint32_t kind, int x) { return {Thing::Hangs, kind, x, stairs_at(x) + 24, kNoCard}; }
// The vehicles go first: their tanks' cards have room for 32. From where one comes in: the nine weapons and the three bombs; nothing under the stairs, where a jump ends on a step; over
// them, on the terrace, the big weapons and the jar of diet pills; the vehicles from under it on, with the two shells for their cannon after them; and at the end, where nobody has to
// go by, the eight foods that it takes to get fat, and on the stairs over them what is only for points.
constexpr Thing kOnLand[] = {
    {Thing::Vehicle, 0u, 600, kFloorY, kNoCard}, {Thing::Vehicle, 0u, 702, kFloorY, kTankRed}, {Thing::Vehicle, 0u, 815, kFloorY, kTankBlue}, {Thing::Vehicle, 0u, 925, kFloorY, kThirdVehicle},
    {Thing::Vehicle, kPlaneType, 1040, kFloorY, kNoCard}, {Thing::Vehicle, kPlaneType, 1165, kFloorY, kCopter},
    {Thing::Hangs, 1u, 76, kWeaponsY}, {Thing::Hangs, 2u, 105, kWeaponsY}, {Thing::Hangs, 3u, 134, kWeaponsY}, {Thing::Hangs, 4u, 163, kWeaponsY}, {Thing::Hangs, 5u, 192, kWeaponsY},
    {Thing::Hangs, 6u, 221, kWeaponsY}, {Thing::Hangs, 7u, 250, kWeaponsY}, {Thing::Hangs, 8u, 279, kWeaponsY}, {Thing::Hangs, 9u, 308, kWeaponsY},
    {Thing::Hangs, kGrenades, 341, kWeaponsY}, {Thing::Hangs, kFireBombs, 370, kWeaponsY}, {Thing::Hangs, kStones, 399, kWeaponsY},
    {Thing::Hangs, 10u, 572, kTerraceY}, {Thing::Hangs, 11u, 606, kTerraceY}, {Thing::Hangs, 12u, 640, kTerraceY}, {Thing::Hangs, 13u, 674, kTerraceY}, {Thing::Hangs, 14u, 708, kTerraceY},
    {Thing::Lies, kBanana, 1290, kFloorY}, {Thing::Lies, kTurkey, 1313, kFloorY}, {Thing::Lies, kFish, 1336, kFloorY}, {Thing::Lies, food(1u), 1359, kFloorY}, {Thing::Lies, food(2u), 1380, kFloorY},
    {Thing::Lies, food(4u), 1401, kFloorY}, {Thing::Lies, food(6u), 1422, kFloorY}, {Thing::Lies, food(7u), 1445, kFloorY}, {Thing::Hangs, food(kDietPills), 740, kTerraceY},
    {Thing::Lies, kPiercers, 1215, kFloorY}, {Thing::Lies, kNormalShells, 1241, kFloorY},
    over_the_stairs(kGoldCoin, 1264), over_the_stairs(kGoldCoin, 1278), over_the_stairs(kGoldCoin, 1292), over_the_stairs(kGoldCoin, 1306), over_the_stairs(kGems, 1322), over_the_stairs(kGems + 1u, 1336),
    over_the_stairs(kGems + 2u, 1350), on_the_stairs(kChest, 1374), on_the_stairs(treasure(1u), 1398), on_the_stairs(treasure(2u), 1418), on_the_stairs(treasure(3u), 1438),
    on_the_stairs(treasure(4u), 1458), on_the_stairs(treasure(5u), 1478), on_the_stairs(treasure(6u), 1500),
};
constexpr Thing kUnderWater[] = {
    {Thing::Vehicle, kPlaneType, 205, 385, kNoCard}, {Thing::Vehicle, kPlaneType, 640, 262, kNoCard},  // The second one is for the second player.
    // In the cave after the first one, with room for a swimmer between them, and the bombs, which are all the water's there, in the passage that it goes on by.
    {Thing::Hangs, 1u, 302, 425}, {Thing::Hangs, 2u, 352, 425}, {Thing::Hangs, 3u, 402, 425}, {Thing::Hangs, 4u, 302, 378}, {Thing::Hangs, 5u, 352, 378}, {Thing::Hangs, 6u, 402, 378},
    {Thing::Hangs, 7u, 302, 331}, {Thing::Hangs, 8u, 352, 331}, {Thing::Hangs, 9u, 402, 331}, {Thing::Hangs, 10u, 302, 284}, {Thing::Hangs, 11u, 352, 284}, {Thing::Hangs, 12u, 402, 284},
    {Thing::Hangs, 13u, 312, 237}, {Thing::Hangs, 14u, 402, 237}, {Thing::Hangs, kGrenades, 490, 232},
};
constexpr std::uint32_t kThingSlots = 48u;  // Of kActors, in the rooms that have things, and the crowd's go after.
static_assert(std::size(kOnLand) <= kThingSlots && std::size(kUnderWater) <= kThingSlots);

struct Things {
    const Thing* first;
    std::uint32_t count;
};
Things things_here() {
    const std::uint32_t room = msa::read32(kRoomNow);
    if (room == 1u) return {kOnLand, static_cast<std::uint32_t>(std::size(kOnLand))};
    if (room == 4u) return {kUnderWater, static_cast<std::uint32_t>(std::size(kUnderWater))};
    return {nullptr, 0u};
}
std::uint32_t crowd_from() { return things_here().count != 0u ? kThingSlots : 0u; }

// Kinds of enemies, without bosses, which need their scripts, nor what is not an enemy. For each one the first record of its kind in the level scripts gives the rest.
constexpr std::uint8_t kEnemyKinds[] = {0x0C, 0x0E, 0x0F, 0x10, 0x11, 0x16, 0x17, 0x1B, 0x1C, 0x29, 0x2C, 0x2D, 0x2F, 0x33, 0x36, 0x37, 0x3B, 0x40, 0x43, 0x44, 0x45, 0x4E, 0x4F, 0x51, 0x57, 0x59, 0x5C, 0x5D, 0x5E, 0x71, 0x72, 0x73, 0x74, 0xC7, 0xCD};
constexpr std::uint32_t kEnemyKindCount = sizeof(kEnemyKinds);
// Those that no script has, with their words here: the row of Marksnells and the R-Shobu with missiles (helicopters.cpp).
struct OwnWords {
    std::uint8_t type;
    std::uint16_t words[10];
};
constexpr OwnWords kOwnWords[] = {{0x57, {134, 1, 5}}, {0x59, {0, 1, 140, 0, 0, 3, 0, 0, 0x100, 140}}, {0x59, {0, 1, 140, 0, 0, 3, 0, 0, 0xA5EC}}};
std::uint32_t g_own_way = 0u;
std::uint32_t g_records[256];
bool g_records_read = false;

// A tank asks if a card is on when it starts, so here each one has its own answer, in the room of vehicles.
bool card_asked(std::uint32_t, ArmCpuState* cpu) {
    const Things things = things_here();
    if (things.count == 0u) return false;
    const std::uint32_t from = cpu->R[14];
    std::uint32_t actor = 0u;
    if (from == kAfterCard4 || from == kAfterCard5) actor = cpu->R[5];
    else if (from == kAfterCard6) actor = cpu->R[4];
    else return false;
    int card = kNoCard;
    for (std::uint32_t index = 0u; index < things.count; ++index) {
        if (things.first[index].way == Thing::Vehicle && msa::read32(kVariants + index * 4u) == actor) card = things.first[index].card;
    }
    cpu->R[0] = static_cast<std::uint32_t>(card) == cpu->R[0] ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

char g_status[64];
std::uint32_t g_status_count = 0u, g_refused = 0u;
std::uint32_t g_born[kActorSlots];  // Only for the line: what is gone by the next step was not let be born, as there were no blocks for it.
int g_steps_a_second = 0;

void write16(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void write8(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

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

// Sections of a script: 8 bytes, with their size at +6, then records of an opcode and a length.
void read_records() {
    if (g_records_read) return;
    g_records_read = true;
    for (std::uint32_t level = 0u; level < kLevelCount; ++level) {
        std::uint32_t section = msa::read32(kLevels + level * kLevelSize + 8u);
        if (section < 0x08000000u || section >= 0x08800000u) continue;
        for (int count = 0; count < 200; ++count) {
            const std::uint32_t size = msa::read16(section + 6u);
            if (msa::read8(section) >= 0x80u || size == 0u || size > 0x4000u) break;
            std::uint32_t record = section + 8u;
            const std::uint32_t end = record + size;
            while (record < end) {
                const std::uint32_t opcode = msa::read8(record), length = msa::read8(record + 1u);
                if (opcode >= 0x80u || length == 0u) break;
                if (opcode == 8u && g_records[msa::read8(record + 8u)] == 0u) g_records[msa::read8(record + 8u)] = record;
                record += length;
            }
            section = end;
        }
    }
}

// As 0x0802EE08 does for a record of a script, with the place given.
std::uint32_t spawn(std::uint32_t type, int x, int y) {
    const std::uint32_t actor = guest_call(kNewActor, kObjectsParent, msa::read32(kTypeStates + type * 4u), 0u);
    if (actor == kNoActor) return 0u;
    write16(actor + kType, type);
    guest_call(kTypeSet, actor);
    write8(actor + kForced, 1u);
    guest_call(kTypeSettled, actor, type);
    write8(actor + kGroupKept, 0xFFu);
    guest_call(kPlaceBody, msa::read32(actor + kBody), kOnTheMap, static_cast<std::uint32_t>(x) << 16, static_cast<std::uint32_t>(y) << 16);
    const std::uint32_t record = g_records[type], data = msa::read32(actor + kData);
    if (record != 0u) {
        const std::uint32_t length = msa::read8(record + 1u);
        for (std::uint32_t at = 10u; at + 1u < length; at += 2u) write16(data + at - 10u, msa::read16(record + at));
    }
    // MSA_ROOM_WORDS=a,b,... in place of the first words of its record, for a kind that does other things by them.
    static const char* const words = std::getenv("MSA_ROOM_WORDS");
    const char* next = words;
    for (std::uint32_t at = 0u; next != nullptr && *next != '\0' && at < 20u; at += 2u) {
        write16(data + at, static_cast<std::uint32_t>(std::strtoul(next, nullptr, 0)));
        next = std::strchr(next, ',');
        if (next != nullptr) ++next;
    }
    return actor;
}

// As the game leaves an item, as 0x08050E94 does.
std::uint32_t drop_item(std::uint32_t kind, int x, int y) {
    const std::uint32_t item = guest_call(kNewActor, kObjectsParent, kItemStarts, 0x10u);
    if (item == kNoActor) return 0u;
    const std::uint32_t data = msa::read32(item + kData), body = msa::read32(item + kBody);
    write16(data + 0u, kind);
    write16(data + 2u, kLiesFor);
    write16(data + 4u, 0u);
    write16(data + 6u, 0u);
    write16(data + 8u, 0u);
    write16(data + 0xCu, 0xFFFFu);
    msa::write32(body + kBodyLocalX, (static_cast<std::uint32_t>(x) << 16) - msa::read32(kInTheAir + kBodyX));
    msa::write32(body + kBodyLocalY, (static_cast<std::uint32_t>(y) << 16) - msa::read32(kInTheAir + kBodyY));
    msa::write32(body + kBodySpeedX, 0u);
    msa::write32(body + kBodySpeedY, 0u);
    msa::write32(body + kBodyParent, kInTheAir);
    guest_call(kBodyPlaced, body);
    return item;
}

bool is_actor(std::uint32_t word) {
    return msa::actor_number(word) >= 0;
}

// Whether that place is near enough to the view for something to be there: past its sides, where nobody sees it come.
bool near_view(int x, int y, int past = 56) {
    const int dx = x - static_cast<std::int16_t>(msa::read16(kCameraX)) - 120, dy = y - static_cast<std::int16_t>(msa::read16(kCameraY)) - 80;
    return dx > -160 - past && dx < 160 + past && dy > -120 - past && dy < 120 + past;
}

void hold(std::uint32_t item, int x, int y) {
    const std::uint32_t body = msa::read32(item + kBody);
    msa::write32(body + kBodyLocalX, (static_cast<std::uint32_t>(x) << 16) - msa::read32(kInTheAir + kBodyX));
    msa::write32(body + kBodyLocalY, (static_cast<std::uint32_t>(y) << 16) - msa::read32(kInTheAir + kBodyY));
    msa::write32(body + kBodySpeedX, 0u);
    msa::write32(body + kBodySpeedY, 0u);
}

// A slot says an actor, or below that the step it can come back at.
void keep_things(std::uint32_t step) {
    msa::write32(kTankCameOnce, 0u);  // The game lets one tank start in a mission, and this has them all.
    const Things things = things_here();
    for (std::uint32_t index = 0u; index < things.count; ++index) {
        const Thing& thing = things.first[index];
        const bool vehicle = thing.way == Thing::Vehicle;
        const std::uint32_t where = kActors + index * 4u, word = msa::read32(where), later = (step + kBackAfter) & 0xFFFFu | 0x10000u;
        if (is_actor(word)) {
            const std::uint32_t state = msa::read32(word + kState);
            const bool there = vehicle ? state >= kVehicleCodeFirst && state < kVehicleCodeEnd : state >= kItemCodeFirst && state < kItemCodeEnd;
            // Food goes at once as it is eaten, with none of the 3 steps of a weapon. An item gone with its place out of the view was too far for the game,
            // as some are as they are made, and is there again as soon as one is near.
            if (!there) msa::write32(where, vehicle || near_view(thing.x, thing.y, 8) ? later : 0u);
            else if (!vehicle && state == kItemTaken) msa::write32(where, later);
            else if (thing.way == Thing::Hangs) hold(word, thing.x, thing.y);
            continue;
        }
        if (word != 0u && static_cast<std::int16_t>(static_cast<std::uint16_t>(step - (word & 0xFFFFu))) < 0) continue;
        // MSA_ROOM_ITEM=n drops items of kind n of 0x083E0B1C in place of the weapons, 24 to 28 being the food, or with n+ the kinds from n on, or with n,n,... those, 30 apart from the left.
        static const char* const asked = std::getenv("MSA_ROOM_ITEM");
        std::uint32_t kind = thing.kind;
        int x = thing.x, y = thing.way == Thing::Hangs ? thing.y : thing.y + kItemDrop;
        if (asked != nullptr && !vehicle) {
            if (thing.way != Thing::Hangs) continue;
            std::uint32_t turn = 0u;
            for (std::uint32_t before = 0u; before < index; ++before) turn += things.first[before].way == Thing::Hangs ? 1u : 0u;
            const char* one = asked;
            const bool listed = std::strchr(asked, ',') != nullptr;
            for (std::uint32_t past = 0u; past < turn && one != nullptr && listed; ++past) one = std::strchr(one, ',') != nullptr ? std::strchr(one, ',') + 1 : nullptr;
            if (one == nullptr) continue;
            if (listed) x = 76 + 30 * static_cast<int>(turn);
            kind = static_cast<std::uint32_t>(std::atoi(one)) + (asked[std::strlen(asked) - 1u] == '+' ? turn : 0u);
        }
        if (!near_view(x, y)) continue;
        const std::uint32_t actor = vehicle ? spawn(thing.kind, thing.x, thing.y) : drop_item(kind, x, y);
        if (actor == 0u) continue;
        msa::write32(where, actor);
        if (!vehicle) continue;
        msa::write32(kVariants + index * 4u, actor);
        if (thing.card == kCopter) msa::make_copter(actor);
    }
}

// Who is still there, and one more if there is room for it.
void keep_crowd(std::uint32_t step, bool all_kinds) {
    const std::uint32_t wanted = msa::read32(kHowMany);
    const std::uint32_t first = crowd_from();
    const int width = kRooms[msa::read32(kRoomNow) % std::size(kRooms)].width;
    std::uint32_t alive = 0u, room = kActorSlots;
    bool refused = false;
    for (std::uint32_t index = first; index < kActorSlots; ++index) {
        const std::uint32_t where = kActors + index * 4u, actor = msa::read32(where);
        if (actor == 0u) {
            if (room == kActorSlots) room = index;
            continue;
        }
        const std::uint32_t state = msa::read32(actor + kState);
        if (state == kFreeActor) {
            if (step - g_born[index] <= 2u) {
                ++g_refused;
                refused = true;
            }
            msa::write32(where, 0u);
            if (room == kActorSlots) room = index;
        } else {
            ++alive;
        }
    }
    // Those that stay would hold the blocks for good, and the next kinds would never come, so the oldest makes room.
    if (refused && all_kinds) {
        for (std::uint32_t turn = 0u; turn < kActorSlots; ++turn) {
            const std::uint32_t index = (msa::read32(kOldest) + turn) % kActorSlots, actor = msa::read32(kActors + index * 4u);
            if (actor == 0u) continue;
            guest_call(kRemoveActor, actor);
            msa::write32(kActors + index * 4u, 0u);
            msa::write32(kOldest, index + 1u);
            break;
        }
    }
    if (alive >= wanted || room == kActorSlots || step % (all_kinds ? kSpawnEvery : kCrowdEvery) != 0u) return;
    const std::uint32_t next = msa::read32(kNextKind);
    msa::write32(kNextKind, next + 1u);
    // MSA_ROOM_ENEMY=type[:height] for room 3, to try one enemy against each weapon: it comes at that height over the floor.
    static const char* const asked = std::getenv("MSA_ROOM_ENEMY");
    const char* const height = asked != nullptr ? std::strchr(asked, ':') : nullptr;
    const std::uint32_t type = all_kinds ? kEnemyKinds[next % kEnemyKindCount] : asked != nullptr ? static_cast<std::uint32_t>(std::strtoul(asked, nullptr, 0)) : kWeakest;
    const std::uint32_t body = msa::read32(kPlayer + kBody);
    const int player_x = static_cast<int>(msa::read32(body + kBodyX)) >> 16;
    const int side = (next & 1u) != 0u ? 1 : -1, off = 50 + static_cast<int>(next * 37u % 110u);
    int x = player_x + side * off;
    if (x < 24) x = player_x + off;
    if (x > width - 24) x = player_x - off;
    const std::uint32_t actor = spawn(type, x, kFloorY + (height != nullptr && !all_kinds ? std::atoi(height + 1) : 0));
    if (actor != 0u) {
        // Of a type with two, one or the other by turns.
        std::uint32_t ways = 0u, way = 0u;
        for (const OwnWords& own : kOwnWords) ways += own.type == type ? 1u : 0u;
        for (const OwnWords& own : kOwnWords) {
            if (own.type != type || way++ != g_own_way % ways || std::getenv("MSA_ROOM_WORDS") != nullptr) continue;
            for (std::uint32_t index = 0u; index < std::size(own.words); ++index) write16(msa::read32(actor + kData) + index * 2u, own.words[index]);
        }
        if (ways != 0u) ++g_own_way;
        msa::write32(kActors + room * 4u, actor);
        g_born[room] = step;
    }
}

void clear_crowd() {
    for (std::uint32_t index = crowd_from(); index < kActorSlots; ++index) {
        const std::uint32_t actor = msa::read32(kActors + index * 4u);
        if (actor != 0u && msa::read32(actor + kState) != kFreeActor) guest_call(kRemoveActor, actor);
        msa::write32(kActors + index * 4u, 0u);
    }
}

void make_status() {
    std::uint32_t used = 0u, leaving = 0u, actors = 0u;
    const int actors_made = msa::actors_made();
    for (std::uint32_t index = 0u; index < kSlotCount; ++index) {
        const std::uint32_t slot = kPaletteSlots + index * kSlotSize;
        if (msa::read16(slot + kSlotId) == 0xFFFFu) continue;
        if (msa::read16(slot + kSlotUsers) != 0u) ++used;
        else ++leaving;
    }
    for (int index = 0; index < actors_made; ++index) {
        if (msa::read32(msa::actor_at(index) + kState) != kFreeActor) ++actors;
    }
    int length = std::snprintf(g_status, sizeof(g_status), "%d/S PAL %u+%u VRAM %u ACT %u SPR %d", g_steps_a_second, used + leaving, msa::extra_palettes_in_use(), msa::blocks_in_use(), actors, msa::sprites_in_step());
    if (msa::palette_failures() != 0u) length += std::snprintf(g_status + length, sizeof(g_status) - static_cast<std::size_t>(length), " FAIL %u", msa::palette_failures());
    if (g_refused != 0u) length += std::snprintf(g_status + length, sizeof(g_status) - static_cast<std::size_t>(length), " NO %u", g_refused);
    if (msa::sprites_left_out() != 0u) std::snprintf(g_status + length, sizeof(g_status) - static_cast<std::size_t>(length), " LOST %u", msa::sprites_left_out());
}

// The camera can go all over the boss's room, which the boss kept it from: the game has one zone there, with a box of 64 wide. The others have their level's own.
void zones_looked(std::uint32_t) {
    const std::uint32_t room = msa::read32(kRoomNow);
    if (room == 0u || room >= std::size(kRooms) || kRooms[room].part != kRooms[0].part) return;
    constexpr std::uint32_t kZone[] = {0x00B00000u, 0x00B001F0u, 0x00080028u, 0x000000D8u, 0xFFFFFFFFu};
    for (std::uint32_t index = 0u; index < 5u; ++index) msa::write32(kZones + index * 4u, kZone[index]);
    msa::write32(kZoneList, kZones);
}

void level_starts(std::uint32_t) {
    const std::uint32_t wanted = msa::read32(kRoomWanted);
    msa::write32(kRoomNow, wanted);
    msa::write32(kRoomWanted, 0u);
    msa::write32(kPrepared, 0u);
    if (wanted == 0u) return;
    for (std::uint32_t index = 0u; index < kActorSlots; ++index) msa::write32(kActors + index * 4u, 0u);
    g_cpu.R[0] = 0u;  // A null script is what the game has for no script.
    std::fprintf(stderr, "[msa] test room %u\n", wanted);
}

// The level's own way in leaves one at the very top of the view, as who has just jumped in.
void starts_deeper() {
    for (const std::uint32_t soldier : {kPlayer, msa::second_soldier()}) {
        if (soldier == 0u) continue;
        const std::uint32_t body = msa::read32(soldier + kBody);
        for (const std::uint32_t at : {kBodyLocalY, kBodyY, kBodyYBefore}) msa::write32(body + at, static_cast<std::uint32_t>(kDeeperY) << 16);
    }
}

void room_step(std::uint32_t) {
    const std::uint32_t room = msa::read32(kRoomNow);
    if (room == 0u) return;
    if (room == 4u && msa::read32(kLevelManager + kState) == kManagerFadesIn) starts_deeper();
    if (msa::read32(kLevelManager + kState) != kManagerPlays) return;
    const std::uint32_t step = msa::read16(kSteps);
    if (step == msa::read32(kLastStep)) return;
    msa::write32(kLastStep, step);
    ++g_status_count;
    if (msa::read32(kPrepared) == 0u) {
        msa::write32(kPrepared, 1u);
        msa::write32(kDebugOptions, msa::read32(kDebugOptions) | kInvincible | kInfiniteGrenades | kInfiniteAmmo);
        msa::write32(kHowMany, room == 3u ? 40u : room == 2u ? 8u : 0u);
        // MSA_ROOM_CROWD=n: how many soldiers room 3 keeps, to see a few of them die.
        if (room == 3u && std::getenv("MSA_ROOM_CROWD") != nullptr) msa::write32(kHowMany, static_cast<std::uint32_t>(std::atoi(std::getenv("MSA_ROOM_CROWD"))));
        g_refused = 0u;
        msa::write32(kNextKind, 0u);
        read_records();
        // MSA_ROOM_SOLDIERS=1 brings soldiers to the room of vehicles from the start, to see how vehicles kill.
        if (room == 1u && std::getenv("MSA_ROOM_SOLDIERS") != nullptr) msa::write32(kHowMany, 8u);
        // MSA_ROOM_WEAPON=n gives weapon n of 0x0807ED5C instead, to see how each one kills.
        const char* weapon = std::getenv("MSA_ROOM_WEAPON");
        if (room == 3u) guest_call(kGiveWeapon, kPlayer, weapon != nullptr ? static_cast<std::uint32_t>(std::atoi(weapon)) : kMachineGun);
    }
    if (msa::read32(kClearAsked) != 0u) {
        msa::write32(kClearAsked, 0u);
        clear_crowd();
    }
    keep_things(step);
    if (room != 4u) keep_crowd(step, room == 2u);
    make_status();
}

void frame(const gbarecomp::ExtendedViewFrameInfo& info) {
    if ((info.frame_count % 60u) == 0u) {
        g_steps_a_second = static_cast<int>(g_status_count);
        g_status_count = 0u;
    }
}

void install() {
    msa::before(kLevelStarts, level_starts);
    msa::before(kUpdateButtons, room_step);
    msa::before(kZonesLooked, zones_looked);
    msa::replace("rooms_cards", kAskIfCard, card_asked);
}

}  // namespace

void msa::room_wanted(int room) {
    msa::write32(kRoomWanted, static_cast<std::uint32_t>(room));
}

msa::RoomPlace msa::room_place(int room) { return kRooms[room > 0 && room < static_cast<int>(std::size(kRooms)) ? room : 0]; }

int msa::room_now() {
    return static_cast<int>(msa::read32(kRoomNow));
}

const char* msa::room_status() {
    return msa::read32(kRoomNow) != 0u && msa::read32(kPrepared) != 0u ? g_status : nullptr;
}

int msa::room_how_many() {
    return static_cast<int>(msa::read32(kHowMany));
}

std::uint32_t msa::spawn_enemy(std::uint32_t type, int x, int y) {
    read_records();
    return spawn(type, x, y);
}

void msa::room_change_how_many(int change) {
    const int now = static_cast<int>(msa::read32(kHowMany)) + change;
    msa::write32(kHowMany, static_cast<std::uint32_t>(now < 0 ? 0 : now > static_cast<int>(kActorSlots) ? static_cast<int>(kActorSlots) : now));
}

void msa::room_clear() {
    msa::write32(kHowMany, 0u);
    msa::write32(kClearAsked, 1u);
}

MSA_FEATURE(test_rooms, "test_rooms", nullptr, install, frame);
