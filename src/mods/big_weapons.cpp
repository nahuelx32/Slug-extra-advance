// The arcade's big weapons, feature big_weapons: the heavy machine gun, the shotgun, the rocket launcher, the flame shot and the laser of the large
// letters. The game has them half made: weapons 10, 7, 8, 9 and 11 of its table, with their ammo and voices, their items, kinds 10 to 14, whose
// functions give the pistol, and hits of their own for three of them that nothing ever makes. See CLAUDE.md, "The big weapons".
//
// Here each fires what its normal one does, with those hits and their range, and its damage, as in the arcade until Metal Slug 5. With big_damage, a feature
// of its own that the mode MS6-MS7 has and ARCADE has not, it is half as much again, as in Metal Slug 6 and after, but for the flame shot, which never
// changed and only reaches further (the Namu wiki's pages on each, the player's reference). Six places of the missions give one, in place of
// the item they had, while the feature is on. One already in hand stays what it is. The pictures are weapon_fx.cpp's and flame_shot.cpp's.
#include "mods.h"

#include <cstdint>
#include <iterator>

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

constexpr int kShotgun = 7, kRocket = 8, kFlame = 9, kMachineGun = 10, kLaser = 11;
constexpr std::uint32_t kRomBase = 0x08000000u, kData = 0xCCu;

// What each weapon fires, by its number, and what loads its bullets' tiles. The game has the pistol's in the first for 7 to 10, and nothing in the second.
constexpr std::uint32_t kFires = 0x0807EFE0u, kLoads = 0x0807F2E8u;
constexpr int kNormalOf[][2] = {{kShotgun, 2}, {kRocket, 3}, {kFlame, 4}, {kMachineGun, 5}, {kLaser, 6}};

// The shotgun's animations by which it is, to a side and up: a u16 every 4 bytes. The big one's say 0, which is the pistol's bullet and never ends.
constexpr std::uint32_t kBlasts[] = {0x0807FAA0u, 0x0807FAB0u};

// The hits, 0x18 bytes each: a box as four s16, its class and its kind, flags and the damage at +0xC. The game's own for these weapons, with its normal
// ones' damage, which goes up by half with big_damage.
constexpr std::uint32_t kRecordSize = 0x18u, kRecordBox = 0u, kRecordDamage = 0xCu;
constexpr std::uint32_t kShotgunHits[] = {0x0807F9C8u, 0x0807F9E0u, 0x0807F9F8u}, kRocketHits[] = {0x0807F7C8u, 0x0807F7E0u}, kLaserHits[] = {0x0807FCD4u, 0x0807FD04u};
constexpr int kShotgunDamage = 200, kRocketDamage = 30, kLaserDamage = 8, kBulletDamage = 10;
// The machine gun's and the flame shot's have none, so theirs are the normal ones' made larger, where the ROM has nothing: 16 for a bullet, by the way
// it goes, with their table, and the flame shot's two.
constexpr std::uint32_t kOurs = 0x087E8000u, kOurTable = kOurs, kOurBullets = kOurs + 0x40u, kOurFlame = kOurBullets + 16u * kRecordSize, kOurCloud = kOurFlame + kRecordSize;
constexpr std::uint32_t kOursEnd = kOurCloud + kRecordSize, kBulletTable = 0x083CE26Cu, kFlameHit = 0x0807FD3Cu, kCloudHit = 0x0807FD6Cu;
constexpr int kBulletWider = 3, kFlameWider = 4, kCloudWider = 3;

// A bullet once its data is written, 0x080185B0(bullet): the weapon at +0xE and the place of its table of hits at +0x10. A rocket's last block of its start,
// with its data in r6: the weapon at +0x28, and at +0x25 the one it is counted as, and its two hits at +0x10 and +0x14, to a side and up. The shotgun's blast, with its data in r5, right before what
// starts its animation: the weapon at +4, and at +2 which of the game's shotguns it is, 1 for the one of these hits. The flame shot, with its data in r4: the
// weapon at +3, the steps it goes for at +4, 12, and at +0xE not 0 for the big one, which its clouds get too: it is as weapon 9 that it then takes itself off
// those in the air (0x0801B2A0). And 0x0805E018(actor, record), which tests a hit, from the flame's two places.
constexpr std::uint32_t kBulletMade = 0x080185B0u, kBulletWeapon = 0xEu, kBulletHits = 0x10u, kRocketMade = 0x08018C4Eu, kRocketWeapon = 0x28u, kRocketCounts = 0x25u;
constexpr std::uint32_t kShotgunMade = 0x08019B28u, kShotgunWeapon = 4u, kShotgunWhich = 2u, kFlameMade = 0x0801B138u, kFlameWeapon = 3u, kFlameSteps = 4u, kFlameBig = 0xEu;
constexpr std::uint32_t kTestsHit = 0x0805E018u, kFlameTests = 0x0801B178u, kCloudTests = 0x0801B5B2u;
constexpr int kBigFlameSteps = 14;

// The items' functions all go to 0x080591A0(weapon), each from a call of its own, with 0 for these: by where they return to.
constexpr std::uint32_t kItemGives = 0x080591A0u;
struct Giver {
    std::uint32_t returns;
    int weapon;
};
constexpr Giver kGivers[] = {{0x0805916Cu, kMachineGun}, {0x08059178u, kShotgun}, {0x08059184u, kRocket}, {0x08059190u, kFlame}, {0x0805919Cu, kLaser}};

// Where they are: the word of a record of the levels' scripts that says which kind of item it gives, what it is in the game and what it is here. The letter is
// the same but for one, as no item of the five missions is a flame shot: that of the crate of Mission 3 part 1, by the natives.
struct Place {
    std::uint32_t word;
    std::uint16_t game, here;
};
constexpr Place kPlaces[] = {
    {0x083D490Au + 10u, 1, 10},  // Mission 1 part 5, the crate near the top of the climb.
    {0x083D4BC0u + 16u, 3, 12},  // Mission 2 part 0, a prisoner's.
    {0x083D5AEAu + 10u, 9, 13},  // Mission 3 part 1, a crate.
    {0x083D75CAu + 10u, 2, 11},  // Mission 4 part 1, a crate.
    {0x083D7856u + 16u, 5, 14},  // Mission 4 part 1, a prisoner's.
    {0x083D97AEu + 10u, 1, 10},  // Mission 5 part 11, a crate.
};

bool g_on = true, g_harder = true, g_changed = true, g_written = false;

std::uint8_t* rom_at(std::uint32_t address) { return const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - kRomBase); }

void put16(std::uint32_t address, int value) {
    rom_at(address)[0] = static_cast<std::uint8_t>(value);
    rom_at(address)[1] = static_cast<std::uint8_t>(value >> 8);
}

void put32(std::uint32_t address, std::uint32_t value) {
    put16(address, static_cast<int>(value & 0xFFFFu));
    put16(address + 2u, static_cast<int>(value >> 16));
}

int with_mode(int damage) { return g_harder ? damage * 3 / 2 : damage; }

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void copy_wider(std::uint32_t from, std::uint32_t to, int by) {
    for (std::uint32_t at = 0u; at < kRecordSize; at += 2u) put16(to + at, msa::read16(from + at));
    for (std::uint32_t axis = 0u; axis < 2u; ++axis) {
        put16(to + kRecordBox + axis * 2u, s16(from + kRecordBox + axis * 2u) - by);
        put16(to + kRecordBox + 4u + axis * 2u, s16(from + kRecordBox + 4u + axis * 2u) + 2 * by);
    }
}

// In the runtime's copy of the ROM in memory, on the first frame and at each change. The weapons are made whole with the feature off too, as one may be in
// hand, or in a state.
void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (!g_changed) return;
    g_changed = false;
    if (!g_written) {
        g_written = true;
        for (const auto& [big, normal] : kNormalOf) {
            const std::uint32_t at = static_cast<std::uint32_t>(big) * 4u, from = static_cast<std::uint32_t>(normal) * 4u;
            if (big != kLaser) put32(kFires + at, msa::read32(kFires + from));
            put32(kLoads + at, msa::read32(kLoads + from));
        }
        for (const std::uint32_t blast : kBlasts) put16(blast + 4u, msa::read16(blast));
        for (std::uint32_t way = 0u; way < 16u; ++way) {
            copy_wider(msa::read32(kBulletTable + way * 4u), kOurBullets + way * kRecordSize, kBulletWider);
            put32(kOurTable + way * 4u, kOurBullets + way * kRecordSize);
        }
        copy_wider(kFlameHit, kOurFlame, kFlameWider);
        copy_wider(kCloudHit, kOurCloud, kCloudWider);
    }
    for (const std::uint32_t record : kShotgunHits) put16(record + kRecordDamage, with_mode(kShotgunDamage));
    for (const std::uint32_t record : kRocketHits) put16(record + kRecordDamage, with_mode(kRocketDamage));
    for (const std::uint32_t record : kLaserHits) put16(record + kRecordDamage, with_mode(kLaserDamage));
    for (std::uint32_t way = 0u; way < 16u; ++way) put16(kOurBullets + way * kRecordSize + kRecordDamage, with_mode(kBulletDamage));
    for (const Place& place : kPlaces) put16(place.word, g_on ? place.here : place.game);
}

void bullet_made(std::uint32_t) {
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kData);
    if (msa::read8(data + kBulletWeapon) == kMachineGun) msa::write32(data + kBulletHits, kOurTable);
}

void rocket_made(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[6];
    if (msa::read8(data + kRocketWeapon) != kRocket) return;
    msa::write32(data + kBulletHits, kRocketHits[0]);
    msa::write32(data + kBulletHits + 4u, kRocketHits[1]);
    // The game always writes 3 here, the normal one, and it is as that one that it takes itself off those in the air: with this one in hand, none ever came
    // off, and after two rockets the launcher fired no more.
    const std::uint32_t word = (data + kRocketCounts) & ~3u, shift = ((data + kRocketCounts) & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | static_cast<std::uint32_t>(kRocket) << shift);
}

void shotgun_made(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[5];
    if (msa::read8(data + kShotgunWeapon) == kShotgun) msa::write32(data, (msa::read32(data) & ~(0xFFu << (kShotgunWhich * 8u))) | 1u << (kShotgunWhich * 8u));
}

void flame_made(std::uint32_t) {
    const std::uint32_t data = g_cpu.R[4];
    if (msa::read8(data + kFlameWeapon) != kFlame) return;
    msa::write32(data + kFlameSteps, (msa::read32(data + kFlameSteps) & 0xFFFF0000u) | kBigFlameSteps);
    msa::write32(data + (kFlameBig & ~3u), (msa::read32(data + (kFlameBig & ~3u)) & 0xFF00FFFFu) | 1u << 16u);
}

void tests_hit(std::uint32_t) {
    const std::uint32_t returns = g_cpu.R[14] & ~1u;
    if (returns != kFlameTests && returns != kCloudTests) return;
    if (msa::read8(msa::read32(g_cpu.R[0] + kData) + kFlameWeapon) == kFlame) g_cpu.R[1] = returns == kFlameTests ? kOurFlame : kOurCloud;
}

void item_gives(std::uint32_t) {
    for (const Giver& giver : kGivers)
        if ((g_cpu.R[14] & ~1u) == giver.returns) g_cpu.R[0] = static_cast<std::uint32_t>(giver.weapon);
}

void changed(bool on) {
    g_on = on;
    g_changed = true;
}

void damage_changed(bool on) {
    g_harder = on;
    g_changed = true;
}

void damage_install() {}

void install() {
    msa::before(kBulletMade, bullet_made);
    msa::before(kRocketMade, rocket_made);
    msa::before(kShotgunMade, shotgun_made);
    msa::before(kFlameMade, flame_made);
    msa::before(kTestsHit, tests_hit);
    msa::before(kItemGives, item_gives);
}

}  // namespace

bool msa::of_big_weapon(std::uint32_t record) { return record >= kOurs && record < kOursEnd; }

MSA_LIVE_FEATURE(big_weapons, "big_weapons", nullptr, install, frame, changed);
MSA_LIVE_FEATURE(big_damage, "big_damage", nullptr, damage_install, nullptr, damage_changed);
