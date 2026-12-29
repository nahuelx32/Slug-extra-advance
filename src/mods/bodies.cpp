// The bodies of those a bullet kills, which stop some more of them before they fall, as in the arcade (the player's clip of 2026-12-29, and the Namu wiki's page
// on the Morden infantry). One of the modes' rules, by msa::arcade_enemies. For soldiers on foot, natives and Japanese soldiers.
//
// A soldier has no life: the first bullet kills him. But he stays on his feet for 6 steps, shaking, and a bullet that reaches him in that time ends on him and
// has him shake again from the start, leaning further each time: up to 4 after the one that killed him, whatever the weapon. With the pistol, a bullet every 4
// steps, and the machine gun, one every 2, it is those 4 in all that were seen to the end; past them, or once he starts to fall, bullets go through. A machine
// gun may throw him back before that: 3 of the 8 it killed there, with 18 bullets, so one in 6. And 1 of 12 stopped none.
//
// All the bullets of the players and of what they ride test what they hit at one place, 0x08018682 in their state 0x08018665. Those a body stops make no sound
// there (the arcade's file for it is not to be heard in the clip), and give no points. What goes through or blows up is not stopped.
//
// Kept in the host, as the deaths are: a state or a rewind does not bring them back. MSA_BODIES_LOG=1 prints each bullet stopped.
#include "mods.h"
#include "enemy_sheets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

constexpr std::uint32_t kTestsHit = 0x0805E018u, kAfterBulletTests = 0x08018687u;
constexpr std::uint32_t kSteps = 0x03002B00u, kData = 0xCCu, kBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au, kBodyWasX = 0x1Eu, kBodyWasY = 0x22u;
constexpr std::uint32_t kWeapon = 0xEu, kMachineGun = 5u, kBigMachineGun = 10u, kOfAVehicle = 0x13u;
constexpr std::uint32_t kMadeOfNoSound = 5u;  // What 0x080188A4 ends a bullet for with nothing heard.
constexpr int kShakes = 6, kMostHits = 5, kHalfWidth = 9, kLowest = 2, kHighest = 33, kBulletReach = 4;
constexpr std::uint32_t kThrownOneIn = 6u, kNoneOneIn = 12u;
// How far it leans at each step, 0 to 5, by how many have hit it: measured picture by picture, with those of the sheet.
constexpr int kLeans[kMostHits][kShakes] = {{1, 0, 1, 2, 1, 0}, {2, 1, 0, 2, 1, 0}, {3, 2, 3, 2, 3, 2}, {4, 3, 2, 4, 3, 2}, {5, 4, 3, 3, 2, 1}};

struct Body {
    int id = 0, x = 0, y = 0, hits = 1, shake = 0;
    std::uint32_t stepped = 0u;
    bool stops = true, thrown = false;
};
std::vector<Body> g_bodies;
int g_last_id = 0;
bool g_log = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

// Whether the way from one place to another goes by the body.
bool goes_by(const Body& body, int x0, int y0, int x1, int y1) {
    const int parts = std::max({std::abs(x1 - x0), std::abs(y1 - y0), 1}) / kBulletReach + 1;
    for (int part = 0; part <= parts; ++part) {
        const int x = x0 + (x1 - x0) * part / parts - body.x, y = y0 + (y1 - y0) * part / parts - body.y;
        if (std::abs(x) <= kHalfWidth && y >= kLowest && y <= kHighest) return true;
    }
    return false;
}

bool bullet_tests(std::uint32_t, ArmCpuState* cpu) {
    if (g_bodies.empty() || cpu->R[14] != kAfterBulletTests) return false;
    const std::uint32_t bullet = cpu->R[0], place = msa::read32(bullet + kBody), now = msa::read16(kSteps);
    const int x0 = s16(place + kBodyWasX), y0 = s16(place + kBodyWasY), x1 = s16(place + kBodyX), y1 = s16(place + kBodyY);
    // The first one on its way.
    Body* first = nullptr;
    for (Body& body : g_bodies) {
        if (!body.stops || ((now - body.stepped) & 0xFFFFu) > 2u || !goes_by(body, x0, y0, x1, y1)) continue;
        if (first == nullptr || std::abs(body.x - x0) < std::abs(first->x - x0)) first = &body;
    }
    if (first == nullptr) return false;
    ++first->hits;
    first->shake = 0;
    first->stops = first->hits < kMostHits;
    const std::uint32_t weapon = msa::read8(msa::read32(bullet + kData) + kWeapon);
    if ((weapon == kMachineGun || weapon == kBigMachineGun || weapon >= kOfAVehicle) && msa::sheet_chance(bullet) % kThrownOneIn == 0u) first->thrown = true, first->stops = false;
    if (g_log)
        std::fprintf(stderr, "[bodies] step %u body %d at %d,%d stops bullet %08X of %u, hit %d%s\n", now, first->id, first->x, first->y, bullet, weapon, first->hits, first->thrown ? ", thrown" : "");
    cpu->R[0] = kMadeOfNoSound;
    msa::guest_return(cpu);
    return true;
}

void install() {
    g_log = std::getenv("MSA_BODIES_LOG") != nullptr;
    msa::replace("bodies_stop", kTestsHit, bullet_tests, true);
}

}  // namespace

bool msa::bodies_stand() { return msa::arcade_enemies() && msa::feature_on("bodies"); }

int msa::body_stands(std::uint32_t actor) {
    if (!bodies_stand() || !msa::killed_by_bullet(actor)) return 0;
    const std::uint32_t place = msa::read32(actor + kBody), now = msa::read16(kSteps);
    g_bodies.erase(std::remove_if(g_bodies.begin(), g_bodies.end(), [now](const Body& body) { return ((now - body.stepped) & 0xFFFFu) > 2u; }), g_bodies.end());
    Body body;
    body.id = ++g_last_id;
    body.x = s16(place + kBodyX);
    body.y = s16(place + kBodyY);
    body.stepped = now;
    body.stops = msa::sheet_chance(actor) % kNoneOneIn != 0u;
    g_bodies.push_back(body);
    if (g_log) std::fprintf(stderr, "[bodies] step %u body %d of %08X at %d,%d%s\n", now, body.id, actor, body.x, body.y, body.stops ? "" : ", stops none");
    return body.id;
}

int msa::body_step(int id) {
    const auto body = std::find_if(g_bodies.begin(), g_bodies.end(), [id](const Body& one) { return one.id == id; });
    if (body == g_bodies.end()) return kBodyFalls;
    if (body->thrown || body->shake >= kShakes) {
        const int how = body->thrown ? kBodyThrown : kBodyFalls;
        if (g_log) std::fprintf(stderr, "[bodies] step %u body %d %s after %d\n", msa::read16(kSteps), id, body->thrown ? "is thrown" : "falls", body->hits);
        g_bodies.erase(body);
        return how;
    }
    body->stepped = msa::read16(kSteps);
    return kLeans[body->hits - 1][body->shake++];
}

MSA_FEATURE(bodies, "bodies", nullptr, install, nullptr);
