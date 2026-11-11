// The arcade's difficulty: attacks of bosses and enemies changed as the player asked, each from a mark of the player's (F10 or L3, diagnostics/attacks).
// One switch, arcade_difficulty, and its numbers in arcade_difficulty.ini, which is read again when it changes, so that the player can tune them as the
// game runs. Off, or with a number at what the game has, each attack is the game's own.
//
// Mission 1's boss, the tank (type 0x76, code from 0x08064288). Read from the ROM: its data +1 has flags that its parts share, +2 its second half, +0xA
// where it goes, +0xC and +0xE the cannon's count and wait, +0x10 what it is doing (2: the gun is out).
//
// Its gun. 0x08065B48(boss, flags, count) makes a timer actor (0x08065B94) that, once the gun is out (flag 2), waits 60 steps and then asks for a bullet
// (flag 0x10) every 24, count times, and ends the attack (flag 8). The gun's own actor fires on that flag, at any step, and the boss asked for one bullet
// as it started. So it was 4 single bullets, or 2 from afar. Here the timer is held back, and bullets are asked for in bursts: two bursts of three, then
// two shells of the cannon at the soldier, then two bursts again. From afar, one burst.
//
// Its cannon. 0x08064BBC starts it with a count of 3, and its state 0x08064BDC fires one every time its wait runs out, by 0x08065D28(boss, count left),
// which takes the shell's speed sideways from a table of three: 6.25, 4 and 2 pixels a step, for a flight of 37 steps. Here the count is as many as
// the list of speeds in the file has, 6 as it comes, one right after the other, each with its own speed, so that they land all over the floor.
//
// Its jump, in its second half: 0x0806488C starts one. Here two soldiers of Mission 1 come in with each, one from each side of the view. Not with the
// jump it comes into the room with, from 0x08064698.
//
// Its life: 3600, or 5400 in Hard, written at 0x08064684 as it is made, and its second half starts under a third of it, 1200 or 1800, tested at
// 0x080644FC each step. Both are multiplied here, so the second half is still its last third.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "gba_ppu.h"
#include "mods.h"

namespace {

constexpr std::uint32_t kActorType = 4u, kActorState = 8u, kActorParent = 0x14u, kActorFlips = 0x27u, kActorAnimations = 0x38u, kActorBody = 0xA4u, kActorData = 0xCCu;
constexpr std::uint32_t kBodyX = 0x14u;
constexpr std::uint32_t kPlayer = 0x020048A0u, kFreeActor = 0x080040A9u, kCameraX = 0x0300443Au, kWorldWidth = 0x03002BB0u + 0x81Au;
constexpr std::uint32_t kStartAnimation = 0x080115BCu, kRandom = 0x08000708u;
// A call to the game's code that comes back here, as a guest BL would, with a return address that is nowhere in the game.
constexpr std::uint32_t kReturnsHere = 0xF0000001u;

// The tank's gun: its timer's making, with the count in r2, and its step, with the actor in r0. In the timer's data.
constexpr std::uint32_t kGunTimerMade = 0x08065B48u, kGunTimerStep = 0x08065B94u;
constexpr std::uint32_t kTimerFlags = 0u, kTimerCount = 4u, kTimerWait = 6u;
constexpr std::uint32_t kFlagGunOut = 0x02u, kFlagFire = 0x10u;
constexpr std::uint32_t kNearCount = 3u;  // The game's count when the tank is near, and 1 from afar.
// Its cannon: the start, its state's step, with the boss in r0, and in the boss's data.
constexpr std::uint32_t kCannonStarts = 0x08064BBCu, kCannonStep = 0x08064BDCu, kCannonCount = 0xCu, kCannonWait = 0xEu;
// 0x08065D28(boss, which): a shell. After it is placed, at 0x08065D84, r4 has its speed sideways, with its sign.
constexpr std::uint32_t kShellFired = 0x08065D28u, kShellSpeedSet = 0x08065D84u;
constexpr std::uint32_t kBossIdle = 0x080646DDu, kIdleAnimation = 4u, kFireAnimation = 0x10u;
constexpr int kShellStartX = 32, kShellSteps = 37, kFireSteps = 19;
constexpr std::uint32_t kJumpStarts = 0x0806488Cu, kJumpsIn = 0x0806469Cu;  // The second, where the jump it comes in with returns to.
// Where its life is written, in r0, and where the life its second half starts under is tested, in r1. A life is an s16.
constexpr std::uint32_t kLifeWritten = 0x08064684u, kSecondHalfTested = 0x080644FCu;
constexpr int kMostLife = 32000;
constexpr int kSoldierOut = 12, kSoldierY = 48, kFromTheEdge = 8;

// What this keeps, in memory that a saved state brings (all zero in the states from before): the gun's place in its list and its wait, which list, the
// cannon just started, the steps until the tank's own picture comes back after a shell fired from the gun's attack, and the soldiers that came to help.
constexpr std::uint32_t kKept = 0x0203FB80u;
constexpr std::uint32_t kKeptGunAt = kKept, kKeptGunWait = kKept + 4u, kKeptGunList = kKept + 8u, kKeptCannonNew = kKept + 0xCu, kKeptPicture = kKept + 0x10u;
constexpr std::uint32_t kKeptHelpers = kKept + 0x20u, kKeptHelperTypes = kKept + 0x40u, kHelperSlots = 8u;
constexpr std::uint32_t kListNear = 1u, kListFar = 2u;

bool g_on = false;
int g_shell_speed = 0;  // Of the shell being made, 16.16, or 0 for the game's.
bool g_own_shell = false;

// ----- The file.

struct Event {
    int wait;
    bool shell;
};

struct Boss1 {
    int burst_shots = 3, burst_gap = 6, bursts = 2, bursts_gap = 24, gun_shells = 2, shell_gap = 20, shells_pause = 30, aim = 1;
    std::vector<int> cannon_speeds;  // 16.16.
    int cannon_wait = 4;
    int soldiers = 2, soldiers_most = 4;
    int life = 170;  // In hundredths of the game's.
    std::vector<int> soldier_types;
    std::vector<Event> near, far;
};
Boss1 g_boss1;

std::map<std::string, std::string> g_values;
std::string g_file;
std::filesystem::file_time_type g_file_time{};
int g_frames = 0;

std::string trimmed(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1u);
}

int number(const char* key, int otherwise, int low, int high) {
    const auto found = g_values.find(key);
    if (found == g_values.end() || found->second.empty()) return otherwise;
    return std::clamp(std::atoi(found->second.c_str()), low, high);
}

std::vector<std::string> words(const char* key) {
    std::vector<std::string> list;
    const auto found = g_values.find(key);
    if (found == g_values.end()) return list;
    std::istringstream in(found->second);
    std::string word;
    while (in >> word) list.push_back(word);
    return list;
}

// The gun's list: what it fires after the bullet the game asks for as the attack starts, each with the steps to wait before it.
std::vector<Event> gun_events(const Boss1& boss, bool near) {
    std::vector<Event> events;
    const auto bursts = [&](int count, int first_wait) {
        for (int burst = 0; burst < count; ++burst) {
            for (int shot = 0; shot < boss.burst_shots; ++shot) events.push_back({shot != 0 ? boss.burst_gap : burst != 0 ? boss.bursts_gap : first_wait, false});
        }
    };
    bursts(near ? boss.bursts : 1, 0);
    events.erase(events.begin());  // The game's own first bullet.
    if (!near) return events;
    for (int shell = 0; shell < boss.gun_shells; ++shell) events.push_back({shell == 0 ? boss.shells_pause : boss.shell_gap, true});
    bursts(boss.bursts, boss.gun_shells != 0 ? boss.shells_pause : boss.bursts_gap);
    return events;
}

void read_file() {
    g_values.clear();
    std::ifstream file(g_file);
    std::string line, section;
    while (std::getline(file, line)) {
        line = trimmed(line.substr(0, line.find('#')));
        if (line.empty()) continue;
        if (line.front() == '[' && line.back() == ']') {
            section = trimmed(line.substr(1u, line.size() - 2u));
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) continue;
        g_values[section + "." + trimmed(line.substr(0, equals))] = trimmed(line.substr(equals + 1u));
    }
    Boss1 boss;
    boss.burst_shots = number("boss1.burst_shots", boss.burst_shots, 1, 8);
    boss.burst_gap = number("boss1.burst_gap", boss.burst_gap, 1, 120);
    boss.bursts = number("boss1.bursts", boss.bursts, 1, 6);
    boss.bursts_gap = number("boss1.bursts_gap", boss.bursts_gap, 1, 240);
    boss.gun_shells = number("boss1.gun_shells", boss.gun_shells, 0, 6);
    boss.shell_gap = number("boss1.shell_gap", boss.shell_gap, 1, 120);
    boss.shells_pause = number("boss1.shells_pause", boss.shells_pause, 1, 240);
    boss.aim = number("boss1.gun_shells_aim", boss.aim, 0, 1);
    boss.cannon_wait = number("boss1.cannon_wait", boss.cannon_wait, 1, 60);
    boss.soldiers = number("boss1.jump_soldiers", boss.soldiers, 0, 4);
    const auto life = g_values.find("boss1.life");
    if (life != g_values.end() && !life->second.empty()) boss.life = std::clamp(static_cast<int>(std::atof(life->second.c_str()) * 100.0 + 0.5), 10, 500);
    boss.soldiers_most = number("boss1.jump_soldiers_most", boss.soldiers_most, 0, static_cast<int>(kHelperSlots));
    for (const std::string& word : words("boss1.cannon_speeds")) {
        const double speed = std::clamp(std::atof(word.c_str()), 0.5, 12.0);
        if (boss.cannon_speeds.size() < 12u) boss.cannon_speeds.push_back(static_cast<int>(speed * 65536.0));
    }
    if (boss.cannon_speeds.empty()) {
        for (const double speed : {7.0, 5.9, 4.8, 3.7, 2.6, 1.5}) boss.cannon_speeds.push_back(static_cast<int>(speed * 65536.0));
    }
    for (const std::string& word : words("boss1.jump_soldier_types")) boss.soldier_types.push_back(static_cast<int>(std::strtol(word.c_str(), nullptr, 16)) & 0xFF);
    if (boss.soldier_types.empty()) boss.soldier_types = {0x0C};
    boss.near = gun_events(boss, true);
    boss.far = gun_events(boss, false);
    g_boss1 = boss;
    std::fprintf(stderr, "[msa] arcade difficulty: %s, %zu values. Boss 1: %d bursts of %d, %d shells, then again; %zu cannon shots; %d soldiers a jump; life x%.2f\n", g_file.c_str(), g_values.size(),
                 boss.bursts, boss.burst_shots, boss.gun_shells, boss.cannon_speeds.size(), boss.soldiers, boss.life / 100.0);
}

// The player's file is in the folder above, and the scripts copy it next to the exe at each start: the one above is read if it is there, so that a change
// to it counts as the game runs. MSA_ARCADE_DIFFICULTY names another, for tests.
void find_file() {
    if (const char* named = std::getenv("MSA_ARCADE_DIFFICULTY")) {
        g_file = named;
        return;
    }
    std::error_code ec;
    const std::string above = msa::next_to_exe("../arcade_difficulty.ini");
    g_file = std::filesystem::exists(above, ec) ? above : msa::next_to_exe("arcade_difficulty.ini");
}

void read_if_changed() {
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(g_file, ec);
    if (ec || time == g_file_time) return;
    g_file_time = time;
    read_file();
}

// ----- Calls to the game's code.

std::uint32_t guest_call(std::uint32_t target, std::uint32_t r0 = 0u, std::uint32_t r1 = 0u, std::uint32_t r2 = 0u) {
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

void write8(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 3u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFu << shift)) | (value & 0xFFu) << shift);
}

void write16(std::uint32_t address, std::uint32_t value) {
    write8(address, value);
    write8(address + 1u, value >> 8);
}

int body_x(std::uint32_t actor) {
    return static_cast<std::int32_t>(msa::read32(msa::read32(actor + kActorBody) + kBodyX)) >> 16;
}

// ----- The gun.

void gun_timer_made(std::uint32_t) {
    msa::write32(kKeptGunList, !g_on ? 0u : (g_cpu.R[2] & 0xFFu) == kNearCount ? kListNear : kListFar);
    msa::write32(kKeptGunAt, 0u);
    msa::write32(kKeptGunWait, 0u);
    msa::write32(kKeptPicture, 0u);
}

// A shell of the cannon as the gun fires: at where the soldier is, by a flight of 37 steps, with the tank's own picture of firing for as long as it lasts.
void shell_at_the_soldier(std::uint32_t boss) {
    const int from = body_x(boss) + ((msa::read8(boss + kActorFlips) & 1u) != 0u ? kShellStartX : -kShellStartX);
    const int away = std::abs(body_x(kPlayer) - from);
    g_shell_speed = g_boss1.aim != 0 ? std::clamp(away * 65536 / kShellSteps, 0x18000, 0x78000) : 0x40000;
    g_own_shell = true;
    guest_call(kStartAnimation, boss, msa::read32(msa::read32(boss + kActorAnimations) + kFireAnimation), 0x100u);
    guest_call(kShellFired, boss, 1u);
    g_own_shell = false;
    g_shell_speed = 0;
    msa::write32(kKeptPicture, static_cast<std::uint32_t>(kFireSteps));
}

void gun_timer_step(std::uint32_t) {
    const std::uint32_t list = msa::read32(kKeptGunList);
    if (!g_on || list == 0u) return;
    const std::vector<Event>& events = list == kListNear ? g_boss1.near : g_boss1.far;
    const std::uint32_t timer = g_cpu.R[0], data = msa::read32(timer + kActorData), boss = msa::read32(timer + kActorParent);
    const std::uint32_t flags = msa::read32(data + kTimerFlags);
    std::uint32_t at = msa::read32(kKeptGunAt), wait = msa::read32(kKeptGunWait);
    // The tank's picture, back to what it was, when the shell's is over.
    const std::uint32_t picture = msa::read32(kKeptPicture);
    if (picture != 0u) {
        msa::write32(kKeptPicture, picture - 1u);
        if (picture == 1u && msa::read32(boss + kActorState) == kBossIdle) guest_call(kStartAnimation, boss, msa::read32(msa::read32(boss + kActorAnimations) + kIdleAnimation), 0x100u);
    }
    if (at >= events.size()) return;  // Its last one is the game's own, below.
    // The game's timer does not run meanwhile.
    write8(data + kTimerCount, 2u);
    write16(data + kTimerWait, 0x7FFFu);
    if ((msa::read8(flags) & kFlagGunOut) == 0u) return;
    if (wait == 0u) wait = static_cast<std::uint32_t>(events[at].wait);
    if (--wait != 0u) {
        msa::write32(kKeptGunWait, wait);
        return;
    }
    const Event& event = events[at];
    if (at + 1u == events.size() && !event.shell) {
        // The last bullet: the game's timer, with one to go and no wait left, asks for it and ends the attack, this same step.
        write8(data + kTimerCount, 1u);
        write16(data + kTimerWait, 1u);
    } else if (event.shell) {
        shell_at_the_soldier(boss);
    } else {
        write8(flags, msa::read8(flags) | kFlagFire);
    }
    msa::write32(kKeptGunAt, at + 1u);
    msa::write32(kKeptGunWait, 0u);
}

// ----- The cannon.

void cannon_starts(std::uint32_t) {
    msa::write32(kKeptCannonNew, g_on ? 1u : 0u);
}

void cannon_step(std::uint32_t) {
    if (!g_on) return;
    const std::uint32_t data = msa::read32(g_cpu.R[0] + kActorData);
    if (msa::read32(kKeptCannonNew) != 0u) {
        msa::write32(kKeptCannonNew, 0u);
        write16(data + kCannonCount, static_cast<std::uint32_t>(g_boss1.cannon_speeds.size()));
    }
    if (msa::read16(data + kCannonWait) > static_cast<std::uint32_t>(g_boss1.cannon_wait)) write16(data + kCannonWait, static_cast<std::uint32_t>(g_boss1.cannon_wait));
}

// The game asks for the shell of the count left, of a table of three. The count is longer here, and each has its speed: the first of the list first.
void shell_fired(std::uint32_t) {
    if (!g_on || g_own_shell) return;
    const std::size_t count = g_boss1.cannon_speeds.size(), left = g_cpu.R[1] & 0xFFu;
    g_shell_speed = left < count ? g_boss1.cannon_speeds[count - 1u - left] : 0;
    if (g_cpu.R[1] > 2u) g_cpu.R[1] = 2u;
}

void shell_speed_set(std::uint32_t) {
    if (g_shell_speed == 0) return;
    g_cpu.R[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(g_cpu.R[4]) < 0 ? -g_shell_speed : g_shell_speed);
    if (!g_own_shell) g_shell_speed = 0;
}

// ----- The jump.

void life_scaled(std::uint32_t reg) {
    if (g_on) g_cpu.R[reg] = static_cast<std::uint32_t>(std::min(static_cast<int>(g_cpu.R[reg] & 0xFFFFu) * g_boss1.life / 100, kMostLife));
}

void life_written(std::uint32_t) { life_scaled(0u); }
void second_half_tested(std::uint32_t) { life_scaled(1u); }

void jump_starts(std::uint32_t) {
    if (!g_on || g_boss1.soldiers == 0 || (g_cpu.R[14] & ~1u) == kJumpsIn) return;
    int there = 0;
    for (std::uint32_t slot = 0u; slot < kHelperSlots; ++slot) {
        const std::uint32_t actor = msa::read32(kKeptHelpers + slot * 4u);
        if (actor == 0u) continue;
        if (msa::read32(actor + kActorState) == kFreeActor || msa::read16(actor + kActorType) != msa::read32(kKeptHelperTypes + slot * 4u)) msa::write32(kKeptHelpers + slot * 4u, 0u);
        else ++there;
    }
    // One from each side of what the view shows, as far out as the room goes.
    const bool wide = msa::feature_on("view");
    const int left = static_cast<std::int16_t>(msa::read16(kCameraX)) - (wide ? gba::g_ws_native_view_left : 0), right = left + (wide ? 320 : 240);
    const int room = msa::read16(kWorldWidth);
    for (int soldier = 0; soldier < g_boss1.soldiers && there < g_boss1.soldiers_most; ++soldier) {
        const std::uint32_t type = static_cast<std::uint32_t>(g_boss1.soldier_types[guest_call(kRandom) % g_boss1.soldier_types.size()]);
        const int x = (soldier & 1) == 0 ? std::max(left - kSoldierOut, kFromTheEdge) : std::min(right + kSoldierOut, room - kFromTheEdge);
        const std::uint32_t actor = msa::spawn_enemy(type, x, kSoldierY);
        if (actor == 0u) break;
        for (std::uint32_t slot = 0u; slot < kHelperSlots; ++slot) {
            if (msa::read32(kKeptHelpers + slot * 4u) != 0u) continue;
            msa::write32(kKeptHelpers + slot * 4u, actor);
            msa::write32(kKeptHelperTypes + slot * 4u, type);
            break;
        }
        ++there;
    }
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (++g_frames % 60 == 0) read_if_changed();
}

void install() {
    find_file();
    read_if_changed();
    if (g_values.empty()) read_file();
    msa::before(kGunTimerMade, gun_timer_made);
    msa::before(kGunTimerStep, gun_timer_step);
    msa::before(kCannonStarts, cannon_starts);
    msa::before(kCannonStep, cannon_step);
    msa::before(kShellFired, shell_fired);
    msa::before(kShellSpeedSet, shell_speed_set);
    msa::before(kJumpStarts, jump_starts);
    msa::before(kLifeWritten, life_written);
    msa::before(kSecondHalfTested, second_half_tested);
}

void changed(bool on) {
    g_on = on;
}

}  // namespace

MSA_LIVE_FEATURE(arcade_difficulty, "arcade_difficulty", nullptr, install, frame, changed);
