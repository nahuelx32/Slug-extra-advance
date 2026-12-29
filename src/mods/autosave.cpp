// Winning a mission saves the game by itself, the player's wish of 2026-12-29. Only Base Camp's SAVE and its way out wrote the file, and with the arcade's rules a mission goes
// straight on to the next one: whoever closed the game there lost all of it.
//
// It is the game's own save, 0x080085C0, on the file that was opened, which quick_save.cpp makes take no time. When: once the mission's cards and prisoners are the file's
// (0x08007B30, as its last step ends) and the scene has given the cards of what is done (0x08007EE0, called from 0x08005AC4), right before it goes on to wherever is next.
#include "mods.h"

#include <cstdio>

#include "runtime_arm.h"

namespace {

constexpr std::uint32_t kFileGetsIt = 0x08007B30u, kAfterAMission = 0x08009577u;
constexpr std::uint32_t kGivesCards = 0x08007EE0u, kSceneGoesOn = 0x08005AC9u, kSaves = 0x080085C0u;
constexpr std::uint32_t kReturnsHere = 0xF0000001u;
constexpr int kToldFor = 150;

bool g_won = false;
int g_told = 0;

void mission_over(std::uint32_t) {
    if (g_cpu.R[14] == kAfterAMission) g_won = true;
}

// In place of the call that gives the cards: that, and then the save, which returns to where this one would. The first is short and waits for nothing, so it can be called from here.
// The save takes a few frames, so it is left to go on as if the game had called it.
bool gives_and_saves(std::uint32_t, ArmCpuState* cpu) {
    if (!g_won || cpu->R[14] != kSceneGoesOn) return false;
    g_won = false;
    const ArmCpuState before = *cpu;
    cpu->R[14] = kReturnsHere;
    cpu->R[15] = kGivesCards;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(kGivesCards);
    runtime_call_cancel_return(kReturnsHere);
    *cpu = before;
    std::fprintf(stderr, "[msa] autosave: file %u, stage %u\n", msa::read16(0x0200CCE8u) + 1u, msa::read8(0x0200CD69u) + 1u);
    g_told = kToldFor;
    cpu->R[15] = kSaves;
    runtime_dispatch(kSaves);
    return true;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_told > 0) --g_told;
}

void install() {
    msa::before(kFileGetsIt, mission_over);
    msa::replace("autosave", kGivesCards, gives_and_saves);
}

}  // namespace

int msa::saved_by_itself(int* frames) {
    *frames = kToldFor;
    return g_told == 0 ? -1 : kToldFor - g_told;
}

MSA_FEATURE(autosave, "autosave", nullptr, install, frame);
