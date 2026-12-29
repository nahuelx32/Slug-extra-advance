// Three features. no_cards: the game's cards give nothing, as the arcade has none: not the ammo, the power, the armor nor the other vehicles. And soldier_abilities, for the game
// mode MS6-MS7: what Walter and Tyra each do better, as each soldier of Metal Slug 6 has something of its own. What each has is the player's, of 2026-12-15, and not final.
//   Walter: takes one hit each life, which puts the pistol in his hand; 5 grenades, of twice the damage, or fire bombs once he takes FIRE.
//   Tyra: 10 fire bombs, until she takes grenades; her knife hurts vehicles; her pistol, close, and her knife do half as much again; a tank she leaves to blow up, twice; she runs faster; and a kill with
//   the knife fills the gauge of points as a grenade does (rush_blaster.cpp).
// And open_paths: the other ways that the game opens with six of its cards are open without them, the player's word of 2026-12-23. In Mission 1 part 1 a door to the training camp, in Mission 3
// the ruins' steps, a door to the hidden stage in them, the poison gas and two doors in the cave, and in Base Camp the Dungeon, after Mission 5 as always.
// And the bombs under water, which are others: see "Under water", below.
// See CLAUDE.md, "Cards and abilities".
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "runtime_bus_bridge.h"

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kFlags = 0xBCu, kIsDead = 0x80u, kIsSafe = 0x40u, kData = 0xCCu;
constexpr std::uint32_t kBombType = 0x5Eu, kBombs = 0x5Fu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kFreeState = 0x080040A9u, kManagerPlays = 0x08009319u;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu, kNewMission = 0x080125B8u, kMakeHit = 0x0805D948u, kDamage = 0x0805DB08u, kWalkScript = 0x030019B8u;

// 0x08007BB4(card) says the player has one and 0x08007BD8(card) that it is on, two bits for each from 0x0200CD70. All the game's code that a card changes asks one of them, read
// from the ROM: 0 to 0x2A do something in a level, and from there on they are trophies, which the levels' scripts and Base Camp ask for.
constexpr std::uint32_t kCardOwned = 0x08007BB4u, kCardOn = 0x08007BD8u, kCards = 0x0200CD70u, kLastThatHelps = 0x2Au, kSword = 2u;

// The bombs of each, at a life's start and for each box of them, and which: 1 the grenade, 2 the fire bomb.
constexpr int kWalterBombs = 5, kTyraBombs = 10, kMostBombs = 99;
constexpr std::uint32_t kGrenade = 1u, kFireBomb = 2u, kStone = 3u;

// What gives an item, with its kind in r1. BOMB, kind 16, and FIRE, 17, make what one carries of their own type, as many as there were and theirs. The crate, 21, adds to whatever type
// that is, and for Tyra it is hers, fire bombs: so only BOMB leaves her with grenades, until FIRE, a crate or her next life. Walter has fire bombs from FIRE, until BOMB or his next life.
constexpr std::uint32_t kItemGiven = 0x080592CCu, kCrateOfBombs = 21u;

// Records of a hit, by whose it is: the grenade's, the pistol's with and without its card, the knife's, and those of a tank left alone (0x0801E694, 0x0801E7A8).
constexpr std::uint32_t kRecordDamage = 0xCu;
constexpr std::uint32_t kGrenadeHit = 0x0807F360u, kGrenadeHitCard = 0x0807F3A8u;
constexpr std::uint32_t kPistolFirst = 0x0807F420u, kPistolLast = 0x0807F4C8u, kKnifeFirst = 0x0807F1B0u, kKnifeLast = 0x0807F2D0u;
constexpr std::uint32_t kLeftTank[] = {0x08080028u, 0x08080040u, 0x08080070u};
constexpr int kClose = 56;  // In pixels, from the soldier to where the bullet hits.

// How fast a soldier goes: 0x08013614(soldier, buttons, speed) keeps the speed along a floor, of its table's (0x080134F0) for walking, ducking and others, and 0x0801353C has in r2,
// at 0x08013584, what it goes up to in the air, with the soldier in r5.
constexpr std::uint32_t kGoesOnFloor = 0x08013614u, kGoesInAir = 0x08013584u;
constexpr int kTyraSpeed = 115;  // In percent.


// Kept in memory that a saved state brings, 4 bytes a player: the hit used, the bombs at the last step, if those are known, and if they start anew.
constexpr std::uint32_t kKept = 0x0200FB80u, kUsed = 0u, kLastBombs = 1u, kKnown = 2u, kAnew = 3u;

// The bombs put aside under water, the same way: whether they are in the water and whether the water's number is known, the kind and the number put aside, and the water's.
constexpr std::uint32_t kAside = 0x0200FBCCu, kIsIn = 1u, kWaterKnown = 2u, kManagerBegins = 0x08009281u, kGivesBombs = 0x080591F4u;
constexpr int kLifeBombs = 10;  // The game's, and the arcade's rules' after dying.

bool g_no_cards = false, g_abilities = false, g_log = false, g_adjusted = false;

std::uint32_t at(int who, std::uint32_t what) { return kKept + static_cast<std::uint32_t>(who) * 4u + what; }

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

std::uint32_t soldier_of(int who) { return who == 0 ? kPlayer : msa::second_soldier(); }
bool is_tyra(std::uint32_t soldier) { return msa::read8(msa::read32(soldier + kData)) == 1u; }
bool in_level() { return msa::read32(kLevelManager + kState) != kFreeState; }

// ----- The cards.

// The shells of a tank. The game has two items for them that no level has, kinds 18 and 19, which give ten and say which ones are in (0x0801C134), 4 the ones that a tank comes with
// and 5 for the A.P. ones, and then nothing goes by that: what makes a shell go straight and not fall is this card, asked as each one is fired. So here the A.P. ones are as the
// arcade's, straight, and the others fall. It is in the record of what one rides, which goes on to the next part with it.
constexpr std::uint32_t kFlatShell = 0x27u, kRides = 0x03004730u, kSecondRides = 0x0203E040u, kShellsIn = 0x2Bu, kArmorPiercer = 5u;
bool armor_piercer_in() {
    const std::uint32_t rides = msa::second_is_the_player() ? kSecondRides : kRides;
    return msa::read16(rides) != 0u && msa::read8(rides + kShellsIn) == kArmorPiercer;
}

// 1 or 0 for one that does not go by what the player has, or -1.
int card_answer(std::uint32_t card) {
    if (card > kLastThatHelps || !in_level()) return -1;
    const int tank = msa::tank_card(card);
    if (tank >= 0) return tank;
    if (msa::room_now() != 0 && card >= 4u && card <= 6u) return -1;  // Each tank of the test room has its own.
    if (g_abilities && card == kSword) {
        const std::uint32_t soldier = soldier_of(msa::second_is_the_player() ? 1 : 0);
        if (soldier != 0u && is_tyra(soldier)) return 1;
    }
    if (card == kFlatShell && armor_piercer_in()) return 1;
    return g_no_cards ? 0 : -1;
}

// What the levels' scripts ask goes by the cards: 0x080300BC, for them alone.
constexpr std::uint32_t kAfterScriptAsks = 0x080300C7u;

// Where those that keep a way closed get their answer, each about its own card, 0x31 to 0x36: the steps, the gas, the camp's door, the cave's two, the ruins' and the Dungeon in the
// list of missions. By the place and not by the card, so that the list of cards still says which ones the player has.
constexpr std::uint32_t kAfterPathAsks[] = {0x08030387u, 0x08071057u, 0x080300F5u, 0x0803019Du, 0x08030241u, 0x080302E3u, 0x08007D15u};
bool g_open_paths = false;

bool card_asked(std::uint32_t, ArmCpuState* cpu) {
    if (cpu->R[14] == kAfterScriptAsks) return false;
    const bool path = g_open_paths && std::find(std::begin(kAfterPathAsks), std::end(kAfterPathAsks), cpu->R[14]) != std::end(kAfterPathAsks);
    const int answer = path ? 1 : card_answer(cpu->R[0] & 0xFFFFu);
    if (answer < 0) return false;
    cpu->R[0] = static_cast<std::uint32_t>(answer);
    msa::guest_return(cpu);
    return true;
}

// ----- The soldiers.

void mission_starts(std::uint32_t) {
    if (g_cpu.R[0] != kPlayer) return;
    for (int who = 0; who < 2; ++who) {
        msa::write32(at(who, 0u), 1u << 24u);
        msa::write32(kAside + static_cast<std::uint32_t>(who) * 4u, 0u);
    }
}

// ----- Under water. The bombs there are the water's, the player's wish of 2026-12-28: whatever one carries is put aside on going in, kind and number, and is there again on coming out,
// and the water's have a number of their own, a life's start's the first time and from then on what was left. Any bombs found there are more of them. A life lost there is one's anew,
// in both. They are the grenade's kind for the game, and scuba.cpp flies them as what they are.
void under_water_step() {
    const std::uint32_t manager = msa::read32(kLevelManager + kState);
    if (manager != kManagerPlays && manager != kManagerBegins) return;
    const bool wet = msa::is_under_water();
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = soldier_of(who), where = kAside + static_cast<std::uint32_t>(who) * 4u, kept = msa::read32(where);
        // The dead bit is also on as a part changes.
        const bool gone = soldier == 0u ? who == 1 && !msa::second_in_game() : manager == kManagerPlays && (msa::read8(soldier + kFlags) & kIsDead) != 0u;
        if (gone && kept != 0u) msa::write32(where, 0u);
        if (gone || soldier == 0u || msa::soldier_playing(who) == 0u) continue;
        if (g_abilities && msa::read8(at(who, kAnew)) != 0u) continue;  // Its own bombs come first, once the level plays.
        const std::uint32_t data = msa::read32(soldier + kData), kind = msa::read8(data + kBombType), bombs = msa::read8(data + kBombs);
        const bool was_in = (kept & kIsIn) != 0u;
        if (wet == was_in) {
            if (wet && (kind == kFireBomb || kind == kStone)) write8(data + kBombType, kGrenade);
            continue;
        }
        std::uint32_t now_kind = kGrenade, now = kept >> 24u;
        if (wet) {
            if ((kept & kWaterKnown) == 0u) now = static_cast<std::uint32_t>(!g_abilities ? kLifeBombs : is_tyra(soldier) ? kTyraBombs : kWalterBombs);
            msa::write32(where, kIsIn | kWaterKnown | kind << 8u | bombs << 16u | now << 24u);
        } else {
            now_kind = kept >> 8u & 0xFFu;
            now = kept >> 16u & 0xFFu;
            msa::write32(where, kWaterKnown | bombs << 24u);
        }
        write8(data + kBombType, now_kind);
        write8(data + kBombs, now);
        write8(at(who, kLastBombs), now);  // No box of them.
        if (g_log) std::fprintf(stderr, "[abilities] player %d %s the water: %u bombs of kind %u, and now %u of kind %u\n", who + 1, wet ? "in" : "out of", bombs, kind, now, now_kind);
    }
}

// 0x080591F4(player, kind) gives bombs of a kind: in the water, the water's, with the grenades' voice. Riding, they are the vehicle's.
void bombs_given(std::uint32_t) {
    if (msa::is_under_water() && msa::soldier_vehicle(msa::second_is_the_player() ? 1 : 0) == 0u) g_cpu.R[1] = kGrenade;
}

// Each step of the level: a life's start gives each one's own bombs, and more of any kind are of its own, as many as a box of them has.
void soldiers_step() {
    if (!g_abilities || msa::read32(kLevelManager + kState) != kManagerPlays) return;
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = soldier_of(who);
        if (soldier == 0u) {
            if (!msa::second_in_game() && msa::read32(at(who, 0u)) != 1u << 24u) msa::write32(at(who, 0u), 1u << 24u);
            continue;
        }
        if ((msa::read8(soldier + kFlags) & kIsDead) != 0u) {
            if (msa::read32(at(who, 0u)) != 1u << 24u) msa::write32(at(who, 0u), 1u << 24u);
            continue;
        }
        if (msa::soldier_playing(who) == 0u) continue;
        const std::uint32_t data = msa::read32(soldier + kData);
        const bool tyra = is_tyra(soldier);
        const int each = tyra ? kTyraBombs : kWalterBombs, last = msa::read8(at(who, kLastBombs));
        int bombs = static_cast<std::int8_t>(msa::read8(data + kBombs));
        if (msa::read8(at(who, kAnew)) != 0u) bombs = each;
        else if (msa::read8(at(who, kKnown)) != 0u && bombs > last) bombs = std::min(last + each, kMostBombs);
        if (bombs != static_cast<std::int8_t>(msa::read8(data + kBombs))) write8(data + kBombs, static_cast<std::uint32_t>(bombs));
        // A life starts with one's own type, and from there on it is what the items make it.
        const std::uint32_t type = msa::read8(data + kBombType), own = tyra ? kFireBomb : kGrenade;
        const bool by_items = msa::read8(at(who, kAnew)) == 0u && msa::read8(at(who, kKnown)) != 0u && (type == kGrenade || type == kFireBomb || type == kStone);
        if (!by_items && type != own) write8(data + kBombType, own);
        msa::write32(at(who, 0u), msa::read8(at(who, kUsed)) | static_cast<std::uint32_t>(bombs & 0xFF) << 8u | 1u << 16u);
    }
}

void step(std::uint32_t) {
    soldiers_step();
    under_water_step();
}

// With as many as fit nothing is given, and riding it is for the vehicle.
void item_given(std::uint32_t) {
    if (!g_abilities || (g_cpu.R[1] & 0xFFFFu) != kCrateOfBombs) return;
    const int who = msa::second_is_the_player() ? 1 : 0;
    const std::uint32_t soldier = soldier_of(who);
    if (soldier == 0u || !is_tyra(soldier) || msa::soldier_vehicle(who) != 0u) return;
    const std::uint32_t data = msa::read32(soldier + kData);
    if (static_cast<std::int8_t>(msa::read8(data + kBombs)) < kMostBombs) write8(data + kBombType, kFireBomb);
}

void hit_made(std::uint32_t) { g_adjusted = false; }

// In no script's hands, as walking in or out of a part, which have to get to a place.
std::uint32_t faster(std::uint32_t soldier, std::uint32_t speed) {
    if (!g_abilities || (soldier != kPlayer && soldier != msa::second_soldier()) || !is_tyra(soldier) || msa::read32(kWalkScript) != 0u) return speed;
    return static_cast<std::uint32_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(speed)) * kTyraSpeed / 100);
}

void goes_on_floor(std::uint32_t) { g_cpu.R[2] = faster(g_cpu.R[0], g_cpu.R[2]); }
void goes_in_air(std::uint32_t) { g_cpu.R[2] = faster(g_cpu.R[5], g_cpu.R[2]); }

void damage(std::uint32_t) { msa::adjust_hit(); }

// The game's own food gives a card, each kind the first time it is eaten, by a list at 0x080A1670 that goes by the item's kind, as 0x08059EB4 takes the item away. Without cards it
// gives none: a kind that is not in that list. An item that is a card, or a prisoner's, stays as it is.
constexpr std::uint32_t kItemTaken = 0x08059EB4u, kItemKind = 0x14u, kFirstFood = 24u, kLastFood = 28u;

void item_leaves(std::uint32_t) {
    const std::uint32_t kind = msa::read32(g_cpu.R[0] + kData) + kItemKind;
    if (g_no_cards && msa::read16(kind) >= kFirstFood && msa::read16(kind) <= kLastFood) write16(kind, 0xFFFFu);
}

// And no other card is given either. 0x08007B78(card) says it is not in the file yet, and what goes by it leaves its card out by itself once it is: a hidden place, crate or trunk with
// it is not made (0x0805B378), a prisoner gives nothing (0x0804FD36) and nor does Allen (0x0805442A). 0x08007BFC(card) gives one, and 0x08007C30 those of what has been done, after a
// mission and the ending. In the Dungeon taking the card is what wins, so there it lies as always, and only the win is left of it.
constexpr std::uint32_t kCardMissing = 0x08007B78u, kGiveCard = 0x08007BFCu, kGiveTrophy = 0x08007C30u, kWinsMission = 0x08009A50u;
constexpr std::uint32_t kAfterPlaceAsks = 0x0805B397u;  // For a record of the level's script, in r4.
constexpr std::uint32_t kFileMission = 0x0200CDECu, kDungeon = 5u, kCardCount = 100u, kFirstPathCard = 0x31u, kLastPathCard = 0x36u;

// With the ways closed, those that open them are still needed.
bool no_such_card(std::uint32_t card) { return g_no_cards && card < kCardCount && (g_open_paths || card < kFirstPathCard || card > kLastPathCard); }

void guest_call(std::uint32_t target) {
    constexpr std::uint32_t kReturnsHere = 0xF0000001u;
    const ArmCpuState saved = g_cpu;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

bool card_missing(std::uint32_t, ArmCpuState* cpu) {
    const bool other_thing = cpu->R[14] == kAfterPlaceAsks && msa::contents_changed(cpu->R[4]);  // The player's own in place of the card.
    if (!other_thing && (!no_such_card(cpu->R[0] & 0xFFFFu) || msa::read8(kFileMission) == kDungeon)) return false;
    cpu->R[0] = other_thing ? 1u : 0u;
    msa::guest_return(cpu);
    return true;
}

bool card_given(std::uint32_t, ArmCpuState* cpu) {
    if (!no_such_card(cpu->R[0] & 0xFFFFu)) return false;
    if (msa::read8(kFileMission) == kDungeon) guest_call(kWinsMission);
    msa::guest_return(cpu);
    return true;
}

bool trophy_given(std::uint32_t, ArmCpuState* cpu) {
    if (!no_such_card(cpu->R[0] & 0xFFFFu)) return false;
    msa::guest_return(cpu);
    return true;
}

void cards_changed(bool on) { g_no_cards = on; }

void paths_changed(bool on) { g_open_paths = on; }

// It answers from the hook that no_cards puts.
void paths_install() {}

void cards_install() {
    msa::replace("card_owned", kCardOwned, card_asked);
    msa::replace("card_on", kCardOn, card_asked);
    msa::before(kItemTaken, item_leaves);
    msa::replace("card_missing", kCardMissing, card_missing);
    msa::replace("card_given", kGiveCard, card_given);
    msa::replace("trophy_given", kGiveTrophy, trophy_given);
}

void changed(bool on) { g_abilities = on; }

void install() {
    g_log = std::getenv("MSA_ABILITY_LOG") != nullptr;
    msa::before(kMakeHit, hit_made);
    msa::before(kDamage, damage);
    msa::before(kUpdateButtons, step);
    msa::before(kNewMission, mission_starts);
    msa::before(kItemGiven, item_given);
    msa::before(kGivesBombs, bombs_given);
    msa::before(kGoesOnFloor, goes_on_floor);
    msa::before(kGoesInAir, goes_in_air);
}

}  // namespace

bool msa::card_helps(std::uint32_t card, bool owned) {
    const int answer = card_answer(card);
    if (answer >= 0) return answer != 0;
    return (msa::read16(kCards + (card >> 3u) * 2u) >> ((card & 7u) * 2u + (owned ? 1u : 0u)) & 1u) != 0u;
}

// Once for each hit, whoever asks first: 0x0805DB08 is about to take what its stack has at +4.
void msa::adjust_hit() {
    if (g_adjusted) return;
    g_adjusted = true;
    if (!g_abilities) return;
    const std::uint32_t attacker = g_cpu.R[0], target = g_cpu.R[1], record = g_cpu.R[2], where = g_cpu.R[13] + 4u;
    const int hurts = msa::read16(where);
    if (hurts == 0 || msa::actor_number(target) < 0 || target == kPlayer || target == msa::second_soldier()) return;
    const std::uint32_t soldier = soldier_of(msa::is_seconds(attacker) ? 1 : 0);
    if (soldier == 0u) return;
    int now = hurts;
    if (!is_tyra(soldier)) {
        if (record == kGrenadeHit || record == kGrenadeHitCard || msa::of_a_blast(record)) now = hurts * 2;
    } else if (record >= kKnifeFirst && record <= kKnifeLast) {
        now = hurts * 3 / 2;
    } else if (record >= kPistolFirst && record <= kPistolLast) {
        if (std::abs(s16(msa::read32(attacker + kBody) + kBodyX) - s16(msa::read32(soldier + kBody) + kBodyX)) <= kClose &&
            std::abs(s16(msa::read32(attacker + kBody) + kBodyY) - s16(msa::read32(soldier + kBody) + kBodyY)) <= kClose)
            now = hurts * 3 / 2;
    } else if (std::find(std::begin(kLeftTank), std::end(kLeftTank), record) != std::end(kLeftTank)) {
        now = hurts * 2;
    }
    if (now == hurts) return;
    write16(where, static_cast<std::uint32_t>(now));
    if (g_log) std::fprintf(stderr, "[abilities] record %08X does %d for %d\n", record, now, hurts);
}

// Walter's one hit of each life, on foot: the game's own, with its animation and the moment he is safe after it, and his weapon goes away.
bool msa::takes_the_hit(std::uint32_t soldier) {
    const int who = soldier == kPlayer ? 0 : 1;
    if (!msa::hit_to_spare(who) || msa::soldier_vehicle(who) != 0u) return false;
    write8(at(who, kUsed), 1u);
    msa::weapon_put_away(who);
    if (g_log) std::fprintf(stderr, "[abilities] player %d takes the hit\n", who + 1);
    return true;
}

bool msa::kills_up_close(int who) {
    const std::uint32_t soldier = soldier_of(who);
    return g_abilities && soldier != 0u && is_tyra(soldier);
}

bool msa::hit_to_spare(int who) {
    const std::uint32_t soldier = soldier_of(who);
    return g_abilities && soldier != 0u && !is_tyra(soldier) && (msa::read8(soldier + kFlags) & kIsDead) == 0u && msa::read8(at(who, kUsed)) == 0u;
}

MSA_LIVE_FEATURE(no_cards, "no_cards", nullptr, cards_install, nullptr, cards_changed);
MSA_LIVE_FEATURE(open_paths, "open_paths", nullptr, paths_install, nullptr, paths_changed);
MSA_LIVE_FEATURE(soldier_abilities, "soldier_abilities", nullptr, install, nullptr, changed);
