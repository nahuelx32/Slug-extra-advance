// The golden bat of the arcade, only where spawns.txt says: one of the game's bats, types 0x33 and what that makes, which flies at the soldiers as any other and hurts nobody. Who touches
// it, on foot or in anything, gets 30,000, the points of the player's wiki, and it is gone. It can be shot, and then it is worth what any bat is, but with Metal Slug 6's gauge, where
// killing it counts as well (score.cpp). It is told from the others by a word of its record that the game copies to the ones it makes and reads nowhere.
// Its pictures are tools/golden_bat.py's, build/golden_bat.bin, and without them it is a plain bat to see.
//
// MSA_BATS_LOG=1 prints who touches one.
#include "enemy_sheets.h"

#include <cstdio>
#include <cstdlib>

namespace {

constexpr std::uint32_t kSteps = 0x03002B00u, kType = 4u, kState = 8u, kBody = 0xA4u, kData = 0xCCu, kBodyX = 0x16u, kBodyY = 0x1Au, kDead = 0xBCu, kIsDead = 0x80u, kPalette = 0x023u;
constexpr std::uint32_t kBats = 0x33u, kMark = 0xAu, kIsGolden = 0xA5E8u;  // As in tools/spawns.py.
// Where one that goes at a soldier hits who is near, each step, with the bat in r0, and the start of its death, by what killed it: 7 is fire, for which the game has it burn.
constexpr std::uint32_t kHitsWhoIsNear = 0x08034EF0u, kDies = 0x080347ACu, kKilledBy = 0x31u, kFire = 7u, kShot = 6u;
constexpr std::uint32_t kGoes = 0x08004365u;  // As its state: it and what it made leave, as the game has them out of the view.
// How far from its middle a soldier's place is for them to touch, or that of what they ride: to each side, and from the feet up.
constexpr int kAcross = 16, kUnder = -8, kOver = 46, kAcrossRiding = 36, kUnderRiding = -16, kOverRiding = 66;
constexpr int kNumberUnder = 24;
constexpr const char kSound[] = "coin";

msa::Sheet g_sheet;
bool g_loaded = false, g_log = false;

int s16(std::uint32_t address) { return static_cast<std::int16_t>(msa::read16(address)); }

bool touches(std::uint32_t bat, int who) {
    const std::uint32_t soldier = msa::soldier_playing(who);
    if (soldier == 0u || (msa::read8(soldier + kDead) & kIsDead) != 0u) return false;
    const std::uint32_t ridden = msa::soldier_vehicle(who), body = msa::read32((ridden != 0u ? ridden : soldier) + kBody), its = msa::read32(bat + kBody);
    const int across = s16(its + kBodyX) - s16(body + kBodyX), up = s16(its + kBodyY) - s16(body + kBodyY);
    return std::abs(across) <= (ridden != 0u ? kAcrossRiding : kAcross) && up >= (ridden != 0u ? kUnderRiding : kUnder) && up <= (ridden != 0u ? kOverRiding : kOver);
}

bool hits_who_is_near(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t bat = cpu->R[0];
    if (!msa::is_golden_bat(bat)) return false;
    for (int who = 0; who < 2; ++who) {
        if (msa::read32(bat + kState) == kGoes || !touches(bat, who)) continue;
        const std::uint32_t body = msa::read32(bat + kBody);
        msa::score_points(who, msa::kGoldenPoints);
        msa::show_number(msa::kGoldenPoints, false, s16(body + kBodyX), s16(body + kBodyY) - kNumberUnder);
        msa::play_sound(kSound, true);
        msa::write32(bat + kState, kGoes);  // On its next step: this one goes on with it.
        if (g_log) std::fprintf(stderr, "[bats] step %u: player %d touches the golden one\n", msa::read16(kSteps), who + 1);
    }
    msa::guest_return(cpu);
    return true;
}

// There is no picture of it burning.
void dies(std::uint32_t) {
    const std::uint32_t bat = g_cpu.R[0];
    if (!msa::is_golden_bat(bat)) return;
    const std::uint32_t by = msa::read32(bat + kData) + kKilledBy, shift = (by & 3u) * 8u;
    if (msa::read8(by) == kFire) msa::write32(by & ~3u, (msa::read32(by & ~3u) & ~(0xFFu << shift)) | kShot << shift);
}

bool art(std::uint32_t actor, bool flipped, msa::Picture* picture) {
    if (!g_loaded || !msa::is_golden_bat(actor)) return false;
    const msa::SheetCel* const cel = msa::sheet_cel(g_sheet, actor);
    if (cel == nullptr) return false;
    *picture = msa::sheet_picture(*cel, flipped);
    return true;
}

void install() {
    g_log = std::getenv("MSA_BATS_LOG") != nullptr;
    msa::replace("golden_bat", kHitsWhoIsNear, hits_who_is_near);
    msa::before(kDies, dies);
    g_loaded = msa::load_sheet("golden_bat.bin", kPalette, {"fly"}, &g_sheet);
    if (!g_loaded) return;
    msa::install_sheets();
    msa::actor_art(art);
}

}  // namespace

bool msa::is_golden_bat(std::uint32_t actor) {
    return msa::actor_number(actor) >= 0 && msa::read16(actor + kType) == kBats && msa::read16(msa::read32(actor + kData) + kMark) == kIsGolden;
}

MSA_FEATURE(golden_bat, "golden_bat", nullptr, install, nullptr);
