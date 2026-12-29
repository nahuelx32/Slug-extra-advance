// A grenade hits twice, as in the arcade: with what it touches, and a step later with its explosion. By the Namu wiki each is worth 10 there, where a pistol's bullet is 1,
// and the explosion hits machines as much, while from Metal Slug 3 on it does a tenth to what is alive. The GBA has the first hit whole, 100 where a bullet is 10, and of
// the explosion only that tenth, 1, by two records of class 5 (0x0807F378 and 0x0807F390), which no machine takes. So here the explosion's first step makes one more hit,
// of 100, on machines alone. One of the modes' rules, by msa::arcade_enemies.
//
// What is one machine takes it once: the part that the grenade touched, or else the one nearest to the explosion. So the blade of the Melty Honey, which it has to stop
// just that, covers the tank behind it also from one that goes off on the ground in front, while one from behind or over it gets to the tank.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "gba_bus.h"
#include "runtime_bus_bridge.h"

namespace {

// 0x08017ED0 is each step of a grenade's explosion, whose data +0x14 goes through a list of records from this one on. 0x0805E018(actor, record) looks for what it hits, and
// 0x0805D948(attacker, target, record) makes each hit.
constexpr std::uint32_t kExplodes = 0x08017ED0u, kRecordNow = 0x14u, kFirstRecord = 0x083CE260u, kTestsHit = 0x0805E018u, kMakesHit = 0x0805D948u;
constexpr std::uint32_t kGrenadeFlies = 0x08017C89u, kGrenadeHit = 0x0807F360u, kFirstBlast = 0x0807F378u, kRecordSize = 0x18u, kRecordBoxEnd = 8u;
constexpr std::uint32_t kOurs = 0x087EE000u;                 // The grenade's own record with its explosion's box, where the ROM has nothing.
constexpr std::uint32_t kState = 8u, kParent = 0x14u, kFlip = 0x27u, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kCanBeHit = 0xACu, kData = 0xCCu;
constexpr std::uint32_t kBoxOf = 0xCu;                       // In the list at +0xAC, its first box, which holds the rest: x, y, width and height, for one that looks left.
constexpr std::uint32_t kTouched = 0x5Cu;                    // In a grenade's data, free there: whom it touched.
constexpr std::uint32_t kVehicle = 1u, kMetal = 2u;          // What a target is made of, the first word of its box.
constexpr std::uint32_t kScriptsFirst = 0x0802E000u, kScriptsEnd = 0x0802F000u;
bool g_log = false, g_written = false, g_looking = false;
std::vector<std::uint32_t> g_found;  // The machines that an explosion reaches, while it looks for them.

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

void guest_call(std::uint32_t target, std::uint32_t r0, std::uint32_t r1, std::uint32_t r2 = 0u) {
    constexpr std::uint32_t kReturnsHere = 0xF0000001u;
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[1] = r1;
    g_cpu.R[2] = r2;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

void put16(std::uint32_t address, std::uint32_t value) {
    std::uint8_t* at = const_cast<std::uint8_t*>(gbarecomp::active_bus()->rom_ptr()) + (address - 0x08000000u);
    at[0] = static_cast<std::uint8_t>(value);
    at[1] = static_cast<std::uint8_t>(value >> 8);
}

// Two parts of the same thing: one made by the other, or both by a third one, but for who comes from the level's script.
bool are_one(std::uint32_t one, std::uint32_t other) {
    const std::uint32_t parent = msa::read32(one + kParent), its = msa::read32(other + kParent);
    if (parent == other || its == one) return true;
    if (parent != its || msa::actor_number(parent) < 0) return false;
    const std::uint32_t state = msa::read32(parent + kState);
    return state < kScriptsFirst || state >= kScriptsEnd;
}

// How far a target's box is from a place, squared: 0 inside it.
int far_from(std::uint32_t target, int x, int y) {
    const std::uint32_t body = msa::read32(target + kBody), box = msa::read32(target + kCanBeHit) + kBoxOf;
    const int width = s16(box + 4u), left = (msa::read8(target + kFlip) & 1u) != 0u ? -(s16(box) + width) : s16(box);
    const int from_x = x - s16(body + kBodyX) - left, from_y = y - s16(body + kBodyY) - s16(box + 2u);
    const int dx = std::max({-from_x, 0, from_x - width}), dy = std::max({-from_y, 0, from_y - s16(box + 6u)});
    return dx * dx + dy * dy;
}

void explodes(std::uint32_t) {
    const std::uint32_t grenade = g_cpu.R[0];
    if (!g_written || !msa::arcade_enemies() || msa::actor_number(grenade) < 0) return;
    const std::uint32_t data = msa::read32(grenade + kData), touched = msa::read32(data + kTouched), body = msa::read32(grenade + kBody);
    if (msa::read32(data + kRecordNow) != kFirstRecord) return;
    g_found.clear();
    g_looking = true;
    guest_call(kTestsHit, grenade, kOurs);
    g_looking = false;
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    const std::vector<std::uint32_t> found = g_found;
    for (const std::uint32_t target : found) {
        const int far = far_from(target, x, y);
        const bool covered = target != touched && ((touched != 0u && are_one(touched, target)) || std::any_of(found.begin(), found.end(), [&](std::uint32_t other) {
            return other != target && are_one(other, target) && far_from(other, x, y) < far;
        }));
        if (g_log) std::fprintf(stderr, "[blasts] step %u: the explosion of %08X at %d,%d %s %08X, type %02X, life %d\n", msa::read16(0x03002B00u), grenade, x, y, covered ? "leaves" : "hits", target,
                                msa::read16(target + 4u), s16(target + 0xA8u));
        if (!covered) guest_call(kMakesHit, grenade, target, kOurs);
    }
}

bool makes_hit(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t attacker = cpu->R[0], target = cpu->R[1];
    if (cpu->R[2] != kOurs) {
        if (msa::actor_number(attacker) >= 0 && msa::read32(attacker + kState) == kGrenadeFlies) {
            const std::uint32_t touched = msa::read32(attacker + kData) + kTouched;
            if (msa::read32(touched) == 0u) msa::write32(touched, target);
        }
        return false;
    }
    if (!g_looking) return false;
    const std::uint32_t box = msa::read32(target + kCanBeHit), made_of = box != 0u ? msa::read16(box) : 0u;
    if ((made_of == kVehicle || made_of == kMetal) && std::find(g_found.begin(), g_found.end(), target) == g_found.end()) g_found.push_back(target);
    msa::guest_return(cpu);
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_written) return;
    g_written = true;
    for (std::uint32_t at = 0u; at < kRecordSize; at += 2u) put16(kOurs + at, msa::read16((at < kRecordBoxEnd ? kFirstBlast : kGrenadeHit) + at));
}

void install() {
    g_log = std::getenv("MSA_BLASTS_LOG") != nullptr;
    msa::before(kExplodes, explodes);
    msa::replace("blasts_hit", kMakesHit, makes_hit);
}

}  // namespace

bool msa::of_a_blast(std::uint32_t record) { return record == kOurs; }

MSA_FEATURE(blasts, "blasts", nullptr, install, frame);
