// Two weapons carried at once besides the pistol, as Metal Slug 6 and 7 have it: a button goes from one to the other and to the pistol, the box at the bottom shows both, and a
// weapon can be thrown, which makes it an item again that falls in an arc with the ammo it had left. Asked for by the player on 2026-12-15 with a video of Metal Slug XX, which
// the box and its rules are measured on. See CLAUDE.md, "Weapon slots". The pictures need view and the player's sheet; the rest works without them.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "gba_bus.h"
#include "gba_io.h"
#include "gba_ppu.h"
#include "runtime_bus_bridge.h"

// From patches/0024-a-button-more.patch: the button of keybinds.ini's "switch", which the first player's KEYINPUT has as both directions of an axis.
extern "C" { extern int g_host_switch_on, g_host_switch2; }

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kState = 8u, kFlip = 0x27u, kMirrored = 1u, kBody = 0xA4u, kFlags = 0xBCu, kIsDead = 0x80u, kData = 0xCCu;
constexpr std::uint32_t kBodySpeedX = 8u, kBodySpeedY = 0xCu, kBodyParent = 0x10u, kBodyX = 0x14u, kBodyY = 0x18u, kInTheAir = 0x03004460u, kBodyPlaced = 0x08009F4Cu;
constexpr std::uint32_t kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kPaused = 0x0300220Eu, kWalkScript = 0x030019B8u;
constexpr std::uint32_t kUpdateButtons = 0x0800315Cu, kNewButtons = 0x03004448u, kHeldButtons = 0x0300444Cu, kL = 0x200u, kR = 0x100u;

// A soldier's data, and what 0x08012BD8(index, weapon) does to give a weapon, read from the ROM: it writes the weapon, the most of its shots in the air and none of them there, the
// ammo, sets the frames that go with it, plays its voice, loads its bullets and writes the soldier's depth. put_in_hand does that with no voice. It is all the game has of a
// weapon, so the one in hand is the only one it knows, and the other is kept here.
constexpr std::uint32_t kWeapon = 0x5Du, kAmmo = 0x62u, kShotsMost = 0x5Cu, kShotsNow = 0x5Bu, kShotsOther = 0x46u;
constexpr std::uint32_t kSetForm = 0x08012B84u, kLoadBullets = 0x08012B2Cu, kDepth = 0x32u, kDepth2 = 0x34u, kSoldierDepth = 0x8834u;
constexpr std::uint32_t kWeapons = 0x0807ED5Cu, kWeaponSize = 0x10u, kFamily = 1u, kMostShots = 2u, kMore = 6u, kMoreWithCard = 0xCu, kCard = 0xEu, kNoCard = 0xFFFFu;
// The game's sound as a soldier goes back to the pistol, in the animation for that (measured: the only change that has one), here for every change.
constexpr std::uint32_t kPlaySong = 0x08071FA8u, kChangeSong = 38u;
constexpr int kMostAmmo = 999, kWeaponCount = 19;

// A soldier's common step, which each of its states ends with, in a vehicle too, with the soldier in r0. And the first one's new mission, 0x080125B8(soldier).
constexpr std::uint32_t kSoldierStep = 0x08015358u, kNewMission = 0x080125B8u;
// What the throw's animation calls for the grenade to leave the hand: the soldier and the place in the animation's commands, 6 bytes with its x and y, and it gives the next one.
constexpr std::uint32_t kGrenadeLeaves = 0x080168DCu, kCommandSize = 6u;

// An item, as arcade.cpp's drop_gun makes one: the first words of its data say its kind, for how long, its flags and how it moves, 0 being to fall, which keeps the speed its body
// has. Its state 0x0805878D reads them once. data+0x1F bit 4 says that data+0x1E, the steps until anyone can take it, is written already. The kinds 1 to 14 of 0x083E0B1C are weapons, the last five the big ones (big_weapons.cpp).
constexpr std::uint32_t kNewActor = 0x080041E0u, kItemsParent = 0x020001D0u, kItemStarts = 0x0805878Du, kNoActor = 0x020004E0u, kItemGiven = 0x080592CCu;
constexpr std::uint32_t kItemWait = 0x1Eu, kItemFlags = 0x1Fu, kItemWaitWritten = 4u;
constexpr std::uint8_t kWeaponOfKind[] = {0, 5, 2, 3, 4, 6, 13, 12, 15, 14, 10, 7, 8, 9, 11};
// The ammo of one thrown, in its data past what an item uses (up to +0x36 read), which goes with the actor: cleared when it leaves.
constexpr std::uint32_t kThrownMark = 0x78u, kThrownAmmo = 0x7Au, kThrown = 0xA5C6u;
// The arc: from the hand, this fast forward and up, in pixels a step, falling by the item's own 0.75 more each step (0x083E13AC). And nobody takes it until it is well away.
constexpr std::uint32_t kThrowAcross = 0x48000u, kThrowUp = 0x78000u, kThrowWait = 18u;
// One lying or in the air steps here. Past this far inside the view's sides it goes no further and falls there, as the player's own walls are 16 from them: in a fight with
// the camera held, one thrown out of the view would lie out of reach.
constexpr std::uint32_t kItemSteps = 0x0805A500u, kCameraX = 0x0300443Au;
constexpr int kThrownInside = 20;
// Each move of an item starts by 0x0800F920, which says that what is only for others counts for it too, the map's 0x81 in the high byte, as the tanks' floor in the room of
// Mission 2's boss, 32 over the soldiers' own: one thrown lay there, over their heads. A soldier's says it does not (0x0800F9E6), and so do these, right after, with the
// item in r4: in the air and on a floor.
constexpr std::uint32_t kItemMovesInAir = 0x0800FBA0u, kItemMovesOnFloor = 0x0800FE48u, kOthersFloorsLeftOut = 0x030044F8u;

// Kept in memory that a saved state brings, 0x20 bytes for each player: the weapons of the two slots, 0 for none, the newest first, which one is in hand, 0 for the pistol, if the
// switch button was held, their ammo, the steps the box is still lit for, those left to ask for a throw, the steps on foot, if a switch is asked, and the ammo of a thrown one
// just taken, plus one.
constexpr std::uint32_t kKept = 0x0200F900u, kKeptSize = 0x20u;
constexpr std::uint32_t kSlotWeapon = 0u, kInHand = 2u, kHeld = 3u, kSlotAmmo = 4u, kLit = 8u, kThrowing = 9u, kOnFoot = 0xAu, kAsked = 0xBu, kTaken = 0xCu;
// Measured in the video: the box is solid for 1.6 seconds after a change, then over half a second goes to about half see-through.
constexpr int kLitSteps = 63, kFadeSteps = 15, kRestGlass = 128;
constexpr std::uint32_t kAskedAway = 2u;  // Of kAsked: the pistol, and not the next one.
constexpr int kThrowSteps = 13, kAskEvery = 6, kStepsOnFoot = 10;

bool g_on = false;
bool g_log = false;

std::uint32_t at(int who, std::uint32_t what) {
    return kKept + static_cast<std::uint32_t>(who) * kKeptSize + what;
}

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 3u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t shift = (address & 2u) * 8u;
    msa::write32(address & ~3u, (msa::read32(address & ~3u) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

int s16(std::uint32_t address) {
    return static_cast<std::int16_t>(msa::read16(address));
}

// A call to the game's code that comes back here, with a return address that is nowhere in the game, leaving the registers as they were. It gives what the call returned.
constexpr std::uint32_t kReturnsHere = 0xF0000001u;
std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    const std::uint32_t result = g_cpu.R[0];
    g_cpu = saved;
    return result;
}

// 0 or 1 for a soldier, or -1.
int who_is(std::uint32_t actor) {
    if (actor == kPlayer) return 0;
    const std::uint32_t second = msa::second_soldier();
    return second != 0u && actor == second ? 1 : -1;
}

std::uint32_t soldier_of(int who) {
    return who == 0 ? kPlayer : msa::second_soldier();
}

int family_of(int weapon) {
    return weapon > 0 && weapon < kWeaponCount ? msa::read8(kWeapons + static_cast<std::uint32_t>(weapon) * kWeaponSize + kFamily) : 0;
}

// The card that gives a weapon more ammo, as 0x08007BB4 looks at it.
bool has_card(int weapon) {
    const std::uint32_t card = msa::read16(kWeapons + static_cast<std::uint32_t>(weapon) * kWeaponSize + kCard);
    return card != kNoCard && msa::card_helps(card, true);
}

// What the game adds for one of a kind already in hand.
int more_ammo(int weapon) {
    return msa::read16(kWeapons + static_cast<std::uint32_t>(weapon) * kWeaponSize + (has_card(weapon) ? kMoreWithCard : kMore));
}

std::uint32_t kind_of(int weapon) {
    for (std::uint32_t kind = 1u; kind < std::size(kWeaponOfKind); ++kind)
        if (kWeaponOfKind[kind] == weapon) return kind;
    return 0u;
}

int slot_weapon(int who, int slot) {
    return slot > 0 ? msa::read8(at(who, kSlotWeapon) + static_cast<std::uint32_t>(slot - 1)) : 0;
}

int slot_ammo(int who, int slot) {
    return s16(at(who, kSlotAmmo) + static_cast<std::uint32_t>(slot - 1) * 2u);
}

void set_slot(int who, int slot, int weapon, int ammo) {
    write8(at(who, kSlotWeapon) + static_cast<std::uint32_t>(slot - 1), static_cast<std::uint32_t>(weapon));
    write16(at(who, kSlotAmmo) + static_cast<std::uint32_t>(slot - 1) * 2u, static_cast<std::uint32_t>(ammo));
}

// The one after it takes its place, so that with one weapon it is always in the first.
void empty_slot(int who, int slot) {
    if (slot == 1) set_slot(who, 1, slot_weapon(who, 2), slot_ammo(who, 2));
    set_slot(who, 2, 0, 0);
}

void light(int who) {
    write8(at(who, kLit), static_cast<std::uint32_t>(kLitSteps));
}

void forget(int who) {
    for (std::uint32_t word = 0u; word < kKeptSize; word += 4u) {
        if (msa::read32(at(who, word)) != 0u) msa::write32(at(who, word), 0u);
    }
}

void log_slots(int who, const char* what) {
    if (!g_log) return;
    std::fprintf(stderr, "[weapons] player %d %s: in hand %u, slots %d with %d and %d with %d\n", who + 1, what, msa::read8(at(who, kInHand)), slot_weapon(who, 1), slot_ammo(who, 1),
                 slot_weapon(who, 2), slot_ammo(who, 2));
}

void put_in_hand(std::uint32_t soldier, int weapon, int ammo) {
    const std::uint32_t data = msa::read32(soldier + kData);
    write8(data + kWeapon, static_cast<std::uint32_t>(weapon));
    write8(data + kShotsMost, msa::read8(kWeapons + static_cast<std::uint32_t>(weapon) * kWeaponSize + kMostShots));
    write8(data + kShotsNow, 0u);
    write8(data + kShotsOther, 0u);
    write16(data + kAmmo, static_cast<std::uint32_t>(ammo));
    guest_call(kSetForm, soldier, 0u);
    guest_call(kLoadBullets, soldier);
    write16(soldier + kDepth, kSoldierDepth);
    write16(soldier + kDepth2, kSoldierDepth);
}

// A weapon that came to the hand: from an item, or from the test menu. One of a kind that is in a slot adds to it, as the game does with the one in hand. Any other goes
// first and the one that was first second, as in the video, and with both full it takes the place of the one in hand, or of the oldest with the pistol there.
void new_weapon(int who, std::uint32_t data, int weapon, int ammo, int taken) {
    for (int slot = 1; slot <= 2; ++slot) {
        if (family_of(slot_weapon(who, slot)) != family_of(weapon)) continue;
        const int all = std::min(kMostAmmo, slot_ammo(who, slot) + (taken >= 0 ? taken : more_ammo(weapon)));
        set_slot(who, slot, weapon, all);
        write16(data + kAmmo, static_cast<std::uint32_t>(all));
        write8(at(who, kInHand), static_cast<std::uint32_t>(slot));
        return;
    }
    if (taken >= 0) {
        ammo = taken;
        write16(data + kAmmo, static_cast<std::uint32_t>(ammo));
    }
    const int in_hand = msa::read8(at(who, kInHand));
    if (slot_weapon(who, 2) != 0) empty_slot(who, in_hand != 0 ? in_hand : 2);
    set_slot(who, 2, slot_weapon(who, 1), slot_ammo(who, 1));
    set_slot(who, 1, weapon, ammo);
    write8(at(who, kInHand), 1u);
}

// In a soldier's own step, so that "the player" of the game's code is that one.
void soldier_steps(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t soldier = g_cpu.R[0];
    const int who = who_is(soldier);
    if (who < 0 || (msa::read8(soldier + kFlags) & kIsDead) != 0u) return;
    const std::uint32_t data = msa::read32(soldier + kData);
    const int weapon = msa::read8(data + kWeapon), ammo = s16(data + kAmmo), in_hand = msa::read8(at(who, kInHand));
    const int taken = static_cast<int>(msa::read16(at(who, kTaken))) - 1;
    if (taken >= 0) write16(at(who, kTaken), 0u);
    if (weapon == slot_weapon(who, in_hand)) {
        if (in_hand != 0) {
            int now = ammo;
            if (taken >= 0 && ammo != slot_ammo(who, in_hand)) {
                now = std::min(kMostAmmo, slot_ammo(who, in_hand) + taken);
                write16(data + kAmmo, static_cast<std::uint32_t>(now));
                light(who);
            }
            if (now != slot_ammo(who, in_hand)) set_slot(who, in_hand, weapon, now);
        }
    } else if (weapon == 0) {
        // The game gives the pistol when a weapon has no more.
        empty_slot(who, in_hand);
        write8(at(who, kInHand), 0u);
        light(who);
        log_slots(who, "ran out");
    } else {
        new_weapon(who, data, weapon, ammo, taken);
        light(who);
        log_slots(who, "took one");
    }
    if (msa::read8(at(who, kAsked)) == 0u) return;
    const int hand = msa::read8(at(who, kInHand));
    // One with no more is the game's to take away, this step.
    if (hand != 0 && slot_ammo(who, hand) == 0) return;
    const bool away = msa::read8(at(who, kAsked)) == kAskedAway;
    write8(at(who, kAsked), 0u);
    const int next = away ? 0 : hand < 2 && slot_weapon(who, hand + 1) != 0 ? hand + 1 : 0;
    light(who);
    if (next == hand) return;
    put_in_hand(soldier, slot_weapon(who, next), next != 0 ? slot_ammo(who, next) : -1);
    if (next != 0) guest_call(kPlaySong, kChangeSong);
    write8(at(who, kInHand), static_cast<std::uint32_t>(next));
    log_slots(who, "switched");
}

// Each of the game's steps, before a soldier's buttons become its actions, which is in the level and not in the pause. The grenade's button starts the throw, so that the game's own
// animation plays, with no bombs left too, and it is asked again if the soldier could not, as with two grenades in the air.
void buttons_step(int who, bool pressed, std::uint32_t* held, std::uint32_t* fresh) {
    const std::uint32_t soldier = soldier_of(who);
    if (soldier == 0u) return;
    const bool in_play = msa::read32(kLevelManager + kState) == kManagerPlays;
    if ((msa::read8(soldier + kFlags) & kIsDead) != 0u) {
        // A death, which costs them. While a part loads the game has that bit on too, and they go to the next part.
        if (in_play) forget(who);
        return;
    }
    const std::uint32_t lit = msa::read8(at(who, kLit));
    if (lit != 0u) write8(at(who, kLit), lit - 1u);
    const bool plays = in_play && msa::read32(kWalkScript) == 0u && msa::soldier_playing(who) != 0u;
    if (!plays || msa::soldier_vehicle(who) != 0u) {
        write8(at(who, kOnFoot), 0u);
        write8(at(who, kThrowing), 0u);
        write8(at(who, kAsked), 0u);
        return;
    }
    const std::uint32_t on_foot = msa::read8(at(who, kOnFoot));
    if (on_foot < static_cast<std::uint32_t>(kStepsOnFoot)) write8(at(who, kOnFoot), on_foot + 1u);
    if (pressed) write8(at(who, kAsked), 1u);
    // L does nothing on foot: in a vehicle it is the way out that leaves it to blow up, so not right after one.
    std::uint32_t throwing = msa::read8(at(who, kThrowing));
    if ((*fresh & kL) != 0u && throwing == 0u && on_foot >= static_cast<std::uint32_t>(kStepsOnFoot) && kind_of(slot_weapon(who, msa::read8(at(who, kInHand)))) != 0u) throwing = kThrowSteps;
    if (throwing == 0u) return;
    if (throwing % static_cast<std::uint32_t>(kAskEvery) == 1u) {
        *held |= kR;
        *fresh |= kR;
    }
    write8(at(who, kThrowing), throwing - 1u);
}

// If the button is down, and it was not in the step before.
bool switch_pressed(int who, bool down) {
    const bool was = msa::read8(at(who, kHeld)) != 0u;
    if (down != was) write8(at(who, kHeld), down ? 1u : 0u);
    return down && !was;
}

void first_buttons(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t keys = gbarecomp::active_bus()->io().host_keyinput();
    const bool pressed = switch_pressed(0, (keys & 0x30u) == 0u || (keys & 0xC0u) == 0u);
    const std::uint32_t was_held = msa::read16(kHeldButtons), was_new = msa::read16(kNewButtons);
    std::uint32_t held = was_held, fresh = was_new;
    buttons_step(0, pressed, &held, &fresh);
    if (held != was_held) write16(kHeldButtons, held);
    if (fresh != was_new) write16(kNewButtons, fresh);
}

// In place of the grenade leaving the hand, at the place and the moment of the game's animation.
bool grenade_leaves(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const std::uint32_t soldier = cpu->R[0], command = cpu->R[1];
    const int who = who_is(soldier);
    if (who < 0 || msa::read8(at(who, kThrowing)) == 0u) return false;
    const int in_hand = msa::read8(at(who, kInHand));
    const std::uint32_t data = msa::read32(soldier + kData), kind = kind_of(slot_weapon(who, in_hand));
    if (kind == 0u || msa::read8(data + kWeapon) != slot_weapon(who, in_hand)) return false;
    const std::uint32_t item = guest_call(kNewActor, kItemsParent, kItemStarts, 0x10u);
    if (item == kNoActor) return false;
    const auto offset = [command](std::uint32_t place) { return static_cast<std::int16_t>(msa::read8(command + place) << 8 | msa::read8(command + place + 1u)); };
    const bool mirrored = (msa::read8(soldier + kFlip) & kMirrored) != 0u;
    const int x = mirrored ? -offset(2u) : offset(2u), y = offset(4u);
    const std::uint32_t body = msa::read32(soldier + kBody), item_data = msa::read32(item + kData), item_body = msa::read32(item + kBody);
    write16(item_data + 0u, kind);
    write16(item_data + 2u, 0u);
    write16(item_data + 4u, 0u);
    write16(item_data + 6u, 0u);
    write16(item_data + 8u, 0u);
    write16(item_data + 0xCu, 0xFFFFu);
    write8(item_data + kItemWait, kThrowWait);
    write8(item_data + kItemFlags, kItemWaitWritten);
    write16(item_data + kThrownMark, kThrown);
    write16(item_data + kThrownAmmo, static_cast<std::uint32_t>(s16(data + kAmmo)));
    msa::write32(item_body + 0u, msa::read32(body + kBodyX) + (static_cast<std::uint32_t>(x) << 16) - msa::read32(kInTheAir + kBodyX));
    msa::write32(item_body + 4u, msa::read32(body + kBodyY) + (static_cast<std::uint32_t>(y) << 16) - msa::read32(kInTheAir + kBodyY));
    msa::write32(item_body + kBodySpeedX, mirrored ? 0u - kThrowAcross : kThrowAcross);
    msa::write32(item_body + kBodySpeedY, kThrowUp);
    msa::write32(item_body + kBodyParent, kInTheAir);
    guest_call(kBodyPlaced, item_body);
    if (g_log) std::fprintf(stderr, "[weapons] player %d throws %u with %d from %d,%d, the hand at %d,%d, actor %08X\n", who + 1, kind, s16(data + kAmmo), s16(body + kBodyX + 2u), s16(body + kBodyY + 2u), x, y, item);
    empty_slot(who, in_hand);
    write8(at(who, kInHand), 0u);
    write8(at(who, kThrowing), 0u);
    light(who);
    put_in_hand(soldier, 0, -1);
    log_slots(who, "threw one");
    cpu->R[0] = command + kCommandSize;
    msa::guest_return(cpu);
    return true;
}

// Whoever takes a thrown one gets the ammo it had. The game is about to give a new one's, in this call, and the soldier's next step puts it right.
void item_given(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t item = g_cpu.R[4];
    if (msa::actor_number(item) < 0) return;
    const std::uint32_t item_data = msa::read32(item + kData);
    const int who = msa::second_is_the_player() ? 1 : 0, in_hand = msa::read8(at(who, kInHand));
    const std::uint32_t soldier = soldier_of(who);
    if (soldier == 0u) return;
    // What was fired since its last step counts.
    const std::uint32_t data = msa::read32(soldier + kData);
    if (in_hand != 0 && msa::read8(data + kWeapon) == slot_weapon(who, in_hand)) set_slot(who, in_hand, slot_weapon(who, in_hand), s16(data + kAmmo));
    if (msa::read16(item_data + kThrownMark) != kThrown) return;
    write16(at(who, kTaken), static_cast<std::uint32_t>(msa::read16(item_data + kThrownAmmo)) + 1u);
}

bool is_thrown(std::uint32_t item) {
    return msa::actor_number(item) >= 0 && msa::read32(item + kState) == (kItemSteps | 1u) && msa::read16(msa::read32(item + kData) + kThrownMark) == kThrown;
}

void item_moves(std::uint32_t) {
    if (g_on && is_thrown(g_cpu.R[4])) write8(kOthersFloorsLeftOut, 0xFFu);
}

void item_steps(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t item = g_cpu.R[0];
    if (!is_thrown(item)) return;
    const std::uint32_t body = msa::read32(item + kBody);
    const auto speed = static_cast<std::int32_t>(msa::read32(body + kBodySpeedX));
    if (speed == 0) return;
    const bool wide = gba::g_ws_obj_attr_y_provider != nullptr;
    const int column = s16(body + kBodyX + 2u) - (s16(kCameraX) - (wide ? gba::g_ws_native_view_left : 0));
    if (speed > 0 ? column >= (wide ? 320 : 240) - kThrownInside : column <= kThrownInside) msa::write32(body + kBodySpeedX, 0u);
}

void mission_starts(std::uint32_t) {
    if (!g_on || g_cpu.R[0] != kPlayer) return;
    forget(0);
    forget(1);
}

// ----- The box, from the player's sheet "cajas sistema de armas.png": the frame with both slots empty, and the letters of each weapon, lit for the one in hand and dark for the
// rest, each a cell of 24 by 30 with its part of the frame. The same size as in the video.

constexpr int kWidth = 320, kHeight = 224, kBoxWidth = 56, kBoxHeight = 30, kCellWidth = 24, kFirstCell = 4;
// As in the video: beside the corner with the gauge and the prisoners, which score.cpp draws, down to the last row.
constexpr int kBesideCorner = 62;
// In front of the world and of the HUD's layer, and behind what goes over all, with key 0: the pause, the continue and the tally.
constexpr int kBoxKey = 1;
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;

struct Box {
    bool shown;
    int left, top, glass;
    std::uint16_t pixels[kBoxHeight][kBoxWidth];
};
Box g_boxes[2];
int g_hud_left = 7, g_hud_down = 7;
unsigned g_settings_seen = ~0u;
std::uint16_t g_fade_levels[3][32];
bool g_faded = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;

// The cells in the sheet: H R F L S C I D G, then 2H, Z and T, which this game has nothing for, then the large H R F L S, here for the big weapons, and for a weapon with the card that gives it twice the ammo.
int cell_of(int weapon) {
    constexpr int kLarge = 12;
    const bool large = has_card(weapon) || (weapon >= 7 && weapon <= 11);
    switch (family_of(weapon)) {
        case 5: return large ? kLarge : 0;
        case 3: return large ? kLarge + 1 : 1;
        case 4: return large ? kLarge + 2 : 2;
        case 6: return large ? kLarge + 3 : 3;
        case 2: return large ? kLarge + 4 : 4;
        case 12: return 5;
        case 13: return 6;
        case 14: return 7;
        case 15: return 8;
        default: return -1;
    }
}

void put_cell(Box* box, const msa::ArtPicture& picture, int left) {
    for (int y = 0; y < std::min(picture.height, kBoxHeight); ++y) {
        for (int x = 0; x < picture.width && left + x < kBoxWidth; ++x) {
            const std::uint16_t color = picture.pixels[y * picture.width + x];
            if ((color & 0x8000u) != 0u) box->pixels[y][left + x] = color;
        }
    }
}

void build_box(int who) {
    Box& box = g_boxes[who];
    box.shown = false;
    const std::uint32_t soldier = soldier_of(who);
    if (soldier == 0u || (who == 0 && msa::first_is_out())) return;
    msa::ArtPicture frame{}, cell{};
    if (!msa::art_picture("armfrm", 0, &frame)) return;
    std::fill(&box.pixels[0][0], &box.pixels[0][0] + kBoxWidth * kBoxHeight, static_cast<std::uint16_t>(0u));
    put_cell(&box, frame, 0);
    // In a vehicle neither is in use.
    const int in_hand = msa::soldier_vehicle(who) != 0u ? 0 : msa::read8(at(who, kInHand));
    for (int slot = 1; slot <= 2; ++slot) {
        const int weapon = slot_weapon(who, slot), index = weapon != 0 ? cell_of(weapon) : -1;
        if (index >= 0 && msa::art_picture(slot == in_hand ? "armlit" : "armdark", index, &cell)) put_cell(&box, cell, kFirstCell + (slot - 1) * kCellWidth);
    }
    box.left = who == 0 ? g_hud_left + kBesideCorner : kWidth - g_hud_left - kBesideCorner - kBoxWidth;
    box.top = kHeight - kBoxHeight;
    const int lit = msa::read8(at(who, kLit));
    box.glass = lit >= kFadeSteps ? 0 : kRestGlass + (256 - kRestGlass) * lit / kFadeSteps;
    box.shown = true;
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = s16(kFade + channel * 2u) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_fade_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > 1) return g_next_painter ? g_next_painter(index - 2, y, span) : 0;
    const Box& box = g_boxes[index];
    const int line = y + gba::g_ws_native_view_top - box.top;
    if (!box.shown || line < 0 || line >= kBoxHeight) return 1;
    span->pixels = box.pixels[line];
    span->x = box.left - gba::g_ws_native_view_left;
    span->width = kBoxWidth;
    span->key = kBoxKey;
    span->levels = g_faded ? g_fade_levels : nullptr;
    span->glass = box.glass;
    return 1;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    const bool playing = g_on && msa::read32(kLevelManager + kState) == kManagerPlays;
    g_host_switch_on = playing && msa::read8(kPaused) == 0u ? 1 : 0;
    g_boxes[0].shown = g_boxes[1].shown = false;
    if (!playing || !gba::g_ws_obj_attr_y_provider) return;
    if (g_settings_seen != msa::settings_version()) {
        g_settings_seen = msa::settings_version();
        const auto hud = [](const char* key, int* value) {
            const std::string words = msa::setting(key);
            if (!words.empty()) *value = std::clamp(std::atoi(words.c_str()), 0, 64);
        };
        hud("hud.left", &g_hud_left);
        hud("hud.down", &g_hud_down);
    }
    if (msa::continue_on_screen()) return;
    build_box(0);
    build_box(1);
}

void changed(bool on) {
    g_on = on;
}

void install() {
    g_log = std::getenv("MSA_WEAPON_LOG") != nullptr;
    msa::before(kUpdateButtons, first_buttons);
    msa::before(kSoldierStep, soldier_steps);
    msa::before(kItemGiven, item_given);
    msa::before(kItemSteps, item_steps);
    msa::before(kItemMovesInAir, item_moves);
    msa::before(kItemMovesOnFloor, item_moves);
    msa::before(kNewMission, mission_starts);
    msa::before(kSendPalettes, palettes_sent);
    msa::replace("weapon_thrown", kGrenadeLeaves, grenade_leaves);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

void msa::second_weapon_buttons(std::uint32_t* held, std::uint32_t* fresh, bool switch_down) {
    if (g_on) buttons_step(1, switch_pressed(1, switch_down), held, fresh);
}

void msa::weapon_put_away(int who) {
    if (g_on && msa::read8(at(who, kInHand)) != 0u) write8(at(who, kAsked), kAskedAway);
}

bool msa::weapon_slots_on() {
    return g_on;
}

MSA_LIVE_FEATURE(weapon_slots, "weapon_slots", nullptr, install, frame, changed);
