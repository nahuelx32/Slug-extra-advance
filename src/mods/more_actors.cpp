// The game has 128 actors in a free list, and shots, effects and enemies all take from it. What finds none gets a dummy that does nothing, so it never appears. Some ask for
// more than one to be free (0x080041E0's third argument), to leave room for more important things. Here the list gets more when it runs out, in memory the game does not use.
// They are the same as the others, as nothing in the game goes by an actor's address. See "Blocks of tiles" in CLAUDE.md.
#include "mods.h"

namespace {

constexpr std::uint32_t kNewActor = 0x080041E0u, kNewActorOrdered = 0x0800423Cu, kPoolRemade = 0x08003FFEu, kActorReset = 0x080040C0u;
constexpr std::uint32_t kFreeList = 0x02004890u, kFreeCount = 0x020002A0u, kFreeState = 0x080040A9u;
constexpr std::uint32_t kPool = 0x02004AE0u, kPoolSize = 128u, kActorSize = 0xD0u, kDataSize = 0x80u;
constexpr std::uint32_t kState = 8u, kNext = 0x10u, kDataBytes = 0xCAu, kData = 0xCCu;
// All zero in 201 recorded states, from 0x0200E2B0 up. video_blocks.cpp has what comes before, and two_players.cpp starts where these end, 0x0203E000.
constexpr std::uint32_t kExtras = 0x02033800u, kMade = 0x0200E3F8u;
constexpr std::uint32_t kReturnsHere = 0xF0000001u;

std::uint32_t extra_actor(std::uint32_t index) {
    return kExtras + index * (kActorSize + kDataSize);
}

void guest_call(std::uint32_t target, std::uint32_t r0) {
    const ArmCpuState saved = g_cpu;
    g_cpu.R[0] = r0;
    g_cpu.R[14] = kReturnsHere;
    g_cpu.R[15] = target;
    runtime_call_push_return(kReturnsHere);
    runtime_dispatch(target);
    runtime_call_cancel_return(kReturnsHere);
    g_cpu = saved;
}

void write16(std::uint32_t addr, std::uint32_t value) {
    const std::uint32_t word = addr & ~3u, shift = (addr & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | (value & 0xFFFFu) << shift);
}

void actor_asked(std::uint32_t) {
    const std::uint32_t wanted = g_cpu.R[2] & 0xFFFFu;
    std::uint32_t free_ones = msa::read16(kFreeCount);
    std::uint32_t made = msa::read32(kMade);
    if (free_ones > wanted) return;
    const std::uint32_t arguments[3] = {g_cpu.R[0], g_cpu.R[1], g_cpu.R[2]};
    while (free_ones <= wanted && made < msa::kExtraActors) {
        const std::uint32_t actor = extra_actor(made++);
        write16(actor + kDataBytes, kDataSize);
        msa::write32(actor + kData, actor + kActorSize);
        guest_call(kActorReset, actor);
        msa::write32(actor + kState, kFreeState);
        msa::write32(actor + kNext, msa::read32(kFreeList));
        msa::write32(kFreeList, actor);
        write16(kFreeCount, ++free_ones);
    }
    msa::write32(kMade, made);
    g_cpu.R[0] = arguments[0];
    g_cpu.R[1] = arguments[1];
    g_cpu.R[2] = arguments[2];
}

// All the actors are made anew in the game's code, for a new level.
void pool_remade(std::uint32_t) {
    msa::write32(kMade, 0u);
}

void install() {
    msa::before(kNewActor, actor_asked);
    msa::before(kNewActorOrdered, actor_asked);
    msa::before(kPoolRemade, pool_remade);
}

}  // namespace

int msa::actor_number(std::uint32_t actor) {
    if (actor >= kPool && actor < kPool + kPoolSize * kActorSize) return static_cast<int>((actor - kPool) / kActorSize);
    if (actor >= kExtras && actor < extra_actor(msa::read32(kMade))) return static_cast<int>(kPoolSize + (actor - kExtras) / (kActorSize + kDataSize));
    return -1;
}

std::uint32_t msa::actor_at(int number) {
    return number < static_cast<int>(kPoolSize) ? kPool + static_cast<std::uint32_t>(number) * kActorSize : extra_actor(static_cast<std::uint32_t>(number) - kPoolSize);
}

int msa::actors_made() {
    return static_cast<int>(kPoolSize + msa::read32(kMade));
}

MSA_FEATURE(more_actors, "more_actors", nullptr, install, nullptr);
