// Less time from a button to the picture. The game's main step, 0x080003F8, does this, and its logic runs on every
// second vertical blank (V):
//
//   wait for V1, build the sprites, read the buttons, wait for V2, show the sprites, run the logic with those buttons
//   wait for V3, build its sprites, read the buttons, wait for V4, show them, ...
//
// So what the logic does at V2 with the buttons of V1 shows at V4. The two waits have room to go elsewhere, with the
// same two vertical blanks for each step:
//
//   at V1 read the buttons, run the logic, build its sprites and show them, wait for V2, wait for V3, read the buttons, ...
//
// All of that can fit in a vertical blank, with the faster CPU. What does not fit waits for the next one, as the game
// would, so nothing is shown in the middle of a frame. A step that takes more than two is late, as it always was.
//
// What is kept in the game's memory goes in saved states and recordings, which also stop inside these waits.
#include "mods.h"

#include "gba_bus.h"
#include "gba_io.h"
#include "runtime_bus_bridge.h"

extern "C" std::uint32_t g_runtime_late_input;

namespace {

constexpr std::uint32_t kWait = 0x0800027Cu;
constexpr std::uint32_t kReadButtons = 0x08002FD0u;
constexpr std::uint32_t kPauseTest = 0x08006418u;
constexpr std::uint32_t kVerticalBlank = 0x080002BCu;
constexpr std::uint32_t kLogicStarts = 0x0800063Cu;

// Where the main step calls them from, as return addresses.
constexpr std::uint32_t kStartWait = 0x08000417u;
constexpr std::uint32_t kStepRead = 0x0800042Bu;
constexpr std::uint32_t kStepWait = 0x0800042Fu;
constexpr std::uint32_t kStepPauseTest = 0x080004F5u;
constexpr std::uint32_t kCallsPauseTest = 0x080004F0u;

// Not zero while the game shows something in its own way, as the fades: it loops one vertical blank at a time, with no
// pause test to wait in. The flag 0x08007914 returns.
constexpr std::uint32_t kOtherLoop = 0x0200CEC4u;
// In the main step's data, r7 there: what the pause test returned, 0 for paused. A pause also goes one blank at a time,
// and these two cases stay as the game has them, as nothing is played in them.
constexpr std::uint32_t kRunning = 0x0Eu;

// 0x03000206 to 0x0300020F is padding, between the game's vertical blank flags and its shadow of the scroll registers:
// nothing refers to it, and it stays 0. This word holds these, by byte.
constexpr std::uint32_t kState = 0x03000208u;
struct State {
    std::uint8_t blanks;    // Vertical blanks so far, wrapping.
    std::uint8_t logic_at;  // Of the logic's last start.
    std::uint8_t test_at;   // Of the last pause test.
    std::uint8_t flags;
};
constexpr std::uint8_t kButtonsLater = 1u, kLogicRan = 2u;

// The last line where showing the sprites starts: the scroll registers come last, and all of it ends before line 0.
constexpr int kFirstBlankLine = 160, kLastLineToShow = 216;

State load_state() {
    const std::uint32_t word = msa::read32(kState);
    return {static_cast<std::uint8_t>(word), static_cast<std::uint8_t>(word >> 8), static_cast<std::uint8_t>(word >> 16),
            static_cast<std::uint8_t>(word >> 24)};
}

void save_state(const State& state) {
    msa::write32(kState, static_cast<std::uint32_t>(state.blanks) | static_cast<std::uint32_t>(state.logic_at) << 8 |
                             static_cast<std::uint32_t>(state.test_at) << 16 | static_cast<std::uint32_t>(state.flags) << 24);
}

bool g_on = false;

int scan_line() {
    return gbarecomp::active_bus()->io().read8(gba::IoReg::VCOUNT);
}

bool other_loop() {
    return msa::read16(kOtherLoop) != 0u;
}

void vertical_blank(std::uint32_t) {
    if (!g_on) return;
    State state = load_state();
    ++state.blanks;
    save_state(state);
}

void logic_starts(std::uint32_t) {
    if (!g_on) return;
    State state = load_state();
    state.logic_at = state.blanks;
    state.flags |= kLogicRan;
    save_state(state);
}

bool read_buttons(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || cpu->R[14] != kStepRead) return false;
    State state = load_state();
    const bool later = !other_loop() && msa::read8(cpu->R[7] + kRunning) != 0u;
    state.flags = later ? state.flags | kButtonsLater : state.flags & ~kButtonsLater;
    save_state(state);
    if (!later) return false;
    msa::guest_return(cpu);
    return true;
}

bool wait_for_blank(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on) return false;
    const int line = scan_line();
    if (cpu->R[14] == kStartWait) {
        // The logic ended in the same vertical blank it started in.
        if (other_loop() || line < kFirstBlankLine) return false;
    } else if (cpu->R[14] == kStepWait) {
        if ((load_state().flags & kButtonsLater) == 0u || line < kFirstBlankLine || line > kLastLineToShow) return false;
    } else {
        return false;
    }
    msa::guest_return(cpu);
    return true;
}

// Runs a function as if the main step called it right before the pause test, instead of that test, so it comes back to
// that call. Nothing of it stays on the runtime's stack of calls, so a saved state from inside it goes on in the same way.
bool run_before_pause_test(ArmCpuState* cpu, std::uint32_t target) {
    runtime_call_should_return(kStepPauseTest & ~1u);
    cpu->R[14] = kCallsPauseTest | 1u;
    cpu->R[15] = target;
    runtime_dispatch(target);
    return true;
}

bool before_pause_test(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || cpu->R[14] != kStepPauseTest) return false;
    State state = load_state();
    if ((state.flags & kButtonsLater) == 0u) return false;
    const bool ran = (state.flags & kLogicRan) != 0u;
    const std::uint8_t since = static_cast<std::uint8_t>(state.blanks - (ran ? state.logic_at : state.test_at));
    if (since < (ran ? 2u : 1u)) return run_before_pause_test(cpu, kWait);
    state.flags &= ~(kButtonsLater | kLogicRan);
    state.test_at = state.blanks;
    save_state(state);
    return run_before_pause_test(cpu, kReadButtons);
}

// The waits it leaves off can come back between one step and the next. Nothing that was kept counts from a change on.
void changed(bool on) {
    g_on = on;
    g_runtime_late_input = on ? 1u : 0u;
    save_state({0u, 0u, 0u, 0u});
}

void install() {
    msa::before(kVerticalBlank, vertical_blank);
    msa::before(kLogicStarts, logic_starts);
    msa::replace("lowlag_read", kReadButtons, read_buttons);
    msa::replace("lowlag_wait", kWait, wait_for_blank);
    msa::replace("lowlag_pause", kPauseTest, before_pause_test, true);
}

}  // namespace

MSA_LIVE_FEATURE(lowlag, "low_lag", nullptr, install, nullptr, changed);
