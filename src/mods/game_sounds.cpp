// The arcade's sounds, the player's files: build/sounds.bin, which tools/sounds.py makes from sonidos/ as sounds.ini says. The framework mixes them into the
// game's sound (gbarecomp/src/gba/mod_audio.h, patches/0026-more-mod-sounds.patch), in emulated time, so they go with the picture and stop with fast forward
// as the game's own do. See CLAUDE.md, "The arcade's sounds".
//
// What this port plays by itself, by the names of [events], with msa::play_sound: the coins, the count at the end of a mission, the continue's numbers.
//
// And with the feature arcade_sounds, live, the game's own: each of its effects starts through 0x08071FA8(song), from an animation's command 05 or from code.
// For a song that has a file, the file plays and the song does not start, so it takes no voice of the engine's either. One whose file goes round, as the laser's
// or a tank's about to blow up, is left to the game, which says when it starts, stops and waits in the pause: the song goes on with no sound (volumes.cpp) and the
// file follows it. The soldiers' screams, the helicopters, the knife on metal and the rest of what the GBA has no sound for go with it too.
//
// [sound] arcade_volume in settings.ini, in percent, from 0 to 200, on top of the options' effects volume. MSA_SOUND_LOG=1 writes each sound asked for to the log,
// with the game's song, the type and state of who makes it, and what plays.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "mod_audio.h"

namespace {

constexpr std::uint32_t kStartSong = 0x08071FA8u, kAfterAnimationSound = 0x08011A6Bu, kRunning = 0x02000630u;
constexpr std::uint32_t kSongTable = 0x080A3798u, kSongs = 151u, kFirstEffect = 30u, kGunsPlayer = 2u;
constexpr std::uint32_t kPlayer = 0x020048A0u, kType = 4u, kState = 8u, kBody = 0xA4u, kDead = 0xBCu, kIsDead = 0x80u;
constexpr std::uint32_t kBodyX = 0x16u, kBodyY = 0x1Au, kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu, kSteps = 0x03002B00u, kStepDrawn = 0x080028E4u;
constexpr std::uint32_t kAnyType = 0xFFFFu;

// The knife's two blows, after their test: r4 is what the one they hit is made of, 2 metal, and the block goes on with the sound it makes on flesh.
constexpr std::uint32_t kKnifeHits[] = {0x0801662Cu, 0x08016680u};
constexpr std::uint32_t kMetal = 2u, kKnifeSongs[] = {34u, 36u}, kGrenadeVoice = 119u;  // The second blow's and the first one's.
// Whom a blow or a bullet has just hit, and a soldier's shield, which the game has as made of the same as him.
constexpr std::uint32_t kLastHit = 0x03004990u, kShieldFirst = 0x080462D4u, kShieldEnd = 0x08046620u;
// What starts the explosion of the tank's shell, with the grenade's sound, and the first state of the R-Shobu's bomb.
constexpr std::uint32_t kShellBlows = 0x0801EAACu, kBombStarts = 0x08036980u;
constexpr std::uint32_t kGrenadeSong = 54u;
// The player's rocket and iron lizard as they blow up, with the large explosion's sound, which the arcade does not give them.
constexpr std::uint32_t kLargeBlast = 55u, kRocketBlows = 0x08018F0Du, kLizardBlows = 0x080199A5u, kChaserBlows = 0x0801926Du;
// The super grenade: the soldier's shot, for which the game asks for the shotgun's, by the weapon in their data, and its explosion, which the drop shot's
// shares, with the large explosion's sound. In the arcade it has those of the tank's cannon.
constexpr std::uint32_t kPlaneMissile = 32u, kShotgunSong = 33u, kRocketSong = 56u, kSuperBlows = 0x0801A31Du, kData = 0xCCu, kWeaponInHand = 0x5Du, kSuperGrenade = 15u;
// A soldier getting in the tank, in the walker or in the plane, which the submarine and the helicopter are, for which the game asks for the sound of a tank's jump.
// A bullet of a vehicle's gun asks for its sound as it is made, and its data says by then whose it is. The Slug Gunner's has the heavy machine gun's, the player's wish of 2026-12-28 and
// what their clip of Metal Slug 5 has: that very file, once for all the bullets of a press, and every 14 steps while it goes on.
constexpr std::uint32_t kVehicleShot = 47u, kVehicleBullet = 0x08018A5Du, kBulletOf = 0xEu, kOfTheWalker = 0x17u;
constexpr unsigned kWalkerSoundEvery = 28u, kWalkerStops = 8u;  // Frames.
constexpr std::uint32_t kJumpSong = 51u, kGetsIn[] = {0x0801D0E9u, 0x08020CCDu, 0x0801F1C9u};
// The walker as it lands, for which the game asks for the jump's too and not for the tank's landing. And the plane, which the submarine and the helicopter are,
// as its rider is in: the tank and the walker have the sound of a hatch then, the one of getting up from crouching, and it none.
constexpr std::uint32_t kLandingSong = 52u, kWalkerLands = 0x08022409u, kPlaneIsShut = 0x0801F260u;
// The iron lizard as it leaves, which asks for its own sound and in the arcade has the rocket launcher's shot too.
constexpr std::uint32_t kLizardSong = 87u, kLizardLeaves = 0x08019795u;
// The game's explosion with its large sound, and the fire bomb's palette, which is the player's.
// A soldier's hand grenade as it goes off, right after the call that makes its explosion, which is in r0.
constexpr std::uint32_t kGrenadeBlows = 0x0802CE72u;
// The same of a Japanese soldier who blows himself up.
constexpr std::uint32_t kKamikazeBlows = 0x0803EEC0u;
// Right after a bomb of the R-Shobu, one of its missiles, and itself at its end, have made their own, in r0. An explosion keeps the type of whatever had its place, so that says
// nothing. And the state of the small ones along it as it falls.
constexpr std::uint32_t kRshobuBlows[] = {0x08036B2Cu, 0x080360D0u, 0x08035E0Cu}, kRshobuFalls = 0x08037239u, kHyakutaroBlows = 0x08051672u;
constexpr std::uint32_t kExplosion = 0x0802C951u, kParent = 0x14u, kSlotNow = 0x26u, kFireBomb = 0x03Cu, kFreeActor = 0x080040A9u;
// A native letting go of the torch: far, near or in between. The ROM has a cry for it, song 107, that nothing asks for.
constexpr std::uint32_t kNativeThrows[] = {0x08063DD0u, 0x08063DF8u, 0x08063E20u};
// The helicopters as they fly: their states, not as they fall, nor their parts', which have their type. 0x56 and 0x57, two more of the Marksnell's code, are
// in no level, and subs.cpp has its submarines there, in their first states. Those of a row (helicopters.cpp) are also of 0x57, further on.
struct Flier {
    std::uint32_t type, first, end;
};
constexpr Flier kHelicopters[] = {{0x4Du, 0x080355B4u, 0x08035CF8u}, {0x59u, 0x080355B4u, 0x08035CF8u}, {0x5Au, 0x080355B4u, 0x08035CF8u}, {0x5Bu, 0x080355B4u, 0x08035CF8u},
                                  {0x55u, 0x08039DA4u, 0x0803AEFCu}, {0x57u, 0x0803AA3Cu, 0x0803ADFCu}, {0x58u, 0x0803C440u, 0x0803C488u}};
// All of these against the game's own: they sounded about 30% louder to the player (2026-12-15). tools/sounds.py counts on it.
constexpr int kAgainstTheGame = 77;
// A song asked for again before that is the same burst and is heard once: the fragments of a missile ask every 4. The Marksnell's three shots, 6 apart, are three, and
// one that comes that soon cuts the one before.
constexpr unsigned kBurstFrames = 5u, kCutsFrames = 12u;
constexpr std::uint32_t kCutFrames = 256u, kEndFrames = 5000u;  // Of fading, at 65536 Hz: one sound cut by itself, and one that goes round as it ends.

struct Clip {
    GBAModAudioClip sound = GBA_MOD_AUDIO_CLIP_INVALID;
    int loops_from = -1;
    std::string name;
};
struct Use {
    std::size_t clip;
    int gain;  // In thousandths.
};
struct Rule {
    std::uint32_t song, first, last;
    std::vector<Use> uses;
};
std::vector<Clip> g_clips;
std::vector<Rule> g_rules;
std::map<std::string, std::vector<Use>> g_events;
std::map<std::string, unsigned> g_held;
std::vector<std::uint32_t> g_followed;

bool g_on = true, g_log = false;
int g_volume = 100;
unsigned g_volume_version = ~0u;
unsigned g_frames = 0u;
unsigned g_asked[kSongs] = {};
bool g_shell_blows = false;
// The explosions of soldiers' grenades, of kamikazes and of what an R-Shobu fires, that have not asked for their sound yet, with the frame each was made on: they do on their first step.
struct GrenadeBlast {
    std::uint32_t actor;
    unsigned made;
    const char* sound;
};
constexpr unsigned kBlastAsksWithin = 10u;
std::vector<GrenadeBlast> g_grenade_blasts;
unsigned g_knife_on_metal = ~0u;
std::uint32_t g_last_step = 0xFFFFFFFFu, g_chance = 0x2545F491u;

std::uint32_t chance() {
    g_chance ^= g_chance << 13;
    g_chance ^= g_chance >> 17;
    g_chance ^= g_chance << 5;
    return g_chance;
}

int percent(const Use& use) {
    if (g_volume_version != msa::settings_version()) {
        g_volume_version = msa::settings_version();
        const std::string value = msa::setting("sound.arcade_volume");
        g_volume = value.empty() ? 100 : std::max(0, std::min(200, std::atoi(value.c_str())));
    }
    return static_cast<int>((static_cast<long long>(g_volume) * msa::effects_volume() * use.gain * kAgainstTheGame / 1000 + 5000) / 10000);
}

void play(const Use& use, bool cut) {
    const Clip& clip = g_clips[use.clip];
    if (cut) gba_mod_audio_release(clip.sound, kCutFrames);
    if (clip.loops_from >= 0) gba_mod_audio_play_looped(clip.sound, percent(use), static_cast<std::uint32_t>(clip.loops_from));
    else gba_mod_audio_play(clip.sound, percent(use), 0);
}

const Use& one_of(const std::vector<Use>& uses) {
    return uses[uses.size() == 1u ? 0u : chance() % uses.size()];
}

const std::vector<Use>* event(const char* name) {
    const auto found = g_events.find(name);
    return found == g_events.end() || found->second.empty() ? nullptr : &found->second;
}

// ----- The game's own sounds.

const Rule* rule_for(std::uint32_t song, std::uint32_t type) {
    for (const Rule& rule : g_rules) {  // Those for some types come first.
        if (rule.song == song && type >= rule.first && type <= rule.last && !rule.uses.empty()) return &rule;
    }
    return nullptr;
}

bool follows(const Rule& rule) {
    return g_clips[rule.uses.front().clip].loops_from >= 0;
}

// If an explosion with the large sound is of something an enemy fired, as a shell, a missile or a tank's ball, and not of what drives or flies blowing up. The
// game makes the same actor for both, and its sound is asked by its animation: what made it, its parent, is gone by then if it was a shot, which ends as it
// makes it, and still there, as a wreck, if it was the vehicle (measured with each enemy that fires). The fire bomb's on a vehicle is the player's.
bool shell_landed(std::uint32_t actor, std::uint32_t state, bool by_animation) {
    if (state != kExplosion || !by_animation || msa::palette_id(msa::read8(actor + kSlotNow)) == kFireBomb) return false;
    const std::uint32_t maker = msa::read32(actor + kParent);
    return msa::actor_number(maker) >= 0 && msa::read32(maker + kState) == kFreeActor && event("enemy shell hits") != nullptr;
}

// If that explosion is a soldier's grenade's, a kamikaze's or an R-Shobu's bomb's or missile's, once: the event it has.
const char* grenade_landed(std::uint32_t actor) {
    const auto old = [](const GrenadeBlast& blast) { return g_frames - blast.made > kBlastAsksWithin; };
    g_grenade_blasts.erase(std::remove_if(g_grenade_blasts.begin(), g_grenade_blasts.end(), old), g_grenade_blasts.end());
    const auto found = std::find_if(g_grenade_blasts.begin(), g_grenade_blasts.end(), [actor](const GrenadeBlast& blast) { return blast.actor == actor; });
    if (found == g_grenade_blasts.end()) return nullptr;
    const char* const sound = found->sound;
    g_grenade_blasts.erase(found);
    return sound;
}

bool is_tyra(std::uint32_t soldier) { return msa::read8(msa::read32(soldier + kData)) == 1u; }

bool song_asked(std::uint32_t, ArmCpuState* cpu) {
    const std::uint32_t song = cpu->R[0] & 0xFFFFu;
    if (song < kFirstEffect || song >= kSongs) return false;
    const std::uint32_t actor = cpu->R[14] == kAfterAnimationSound ? cpu->R[8] : msa::read32(kRunning);
    const bool made = actor == kPlayer || msa::actor_number(actor) >= 0;
    const std::uint32_t type = made ? msa::read16(actor + kType) : kAnyType;
    if (g_on && (song == kKnifeSongs[0] || song == kKnifeSongs[1]) && g_knife_on_metal == g_frames) {  // It has had its sound.
        msa::guest_return(cpu);
        return true;
    }
    const bool shell = g_shell_blows && song == kGrenadeSong;
    g_shell_blows = false;
    const Rule* rule = g_on ? rule_for(song, type) : nullptr;
    if (song == kJumpSong && g_on && made && msa::read32(actor + kState) == kWalkerLands && rule_for(kLandingSong, type) != nullptr) rule = rule_for(kLandingSong, type);
    const std::vector<Use>* uses = rule != nullptr && !follows(*rule) ? &rule->uses : nullptr;
    if (shell && g_on && event("cannon") != nullptr) uses = event("cannon");
    // A swimmer's bomb goes off with another one, as in the player's clip of 2026-12-24.
    if (song == kGrenadeSong && g_on && !shell && msa::is_under_water() && event("water bomb hits") != nullptr) uses = event("water bomb hits");
    const std::uint32_t state = made ? msa::read32(actor + kState) : 0u;
    const bool players = state == kRocketBlows || state == kLizardBlows || state == kChaserBlows;
    if (song == kLargeBlast && g_on && players && event("rocket hits") != nullptr) uses = event("rocket hits");
    if (song == kLargeBlast && g_on && uses == nullptr && made && shell_landed(actor, state, cpu->R[14] == kAfterAnimationSound)) uses = event("enemy shell hits");
    if (song == kLargeBlast && g_on && state == kRshobuFalls && event("helicopter bomb hits") != nullptr) uses = event("helicopter bomb hits");
    if (const char* const its = song >= kGrenadeSong && song <= kRocketSong && g_on && made ? grenade_landed(actor) : nullptr; its != nullptr && event(its) != nullptr) uses = event(its);
    if (const char* const its = song == kLargeBlast && g_on && made && state == kExplosion ? msa::subs_blast(actor) : nullptr; its != nullptr) {
        if (*its == '\0' && event("minisub breaks") != nullptr) {
            msa::guest_return(cpu);
            return true;
        }
        if (event(its) != nullptr) uses = event(its);
    }
    const bool soldiers = made && (actor == kPlayer || actor == msa::second_soldier());
    // Tyra's second blow is with the butt of her gun.
    if (song == kKnifeSongs[0] && g_on && soldiers && is_tyra(actor) && event("butt") != nullptr) uses = event("butt");
    // The stone has the grenade's place in the game's voices, and says its own name.
    if (song == kGrenadeVoice && g_on && msa::stone_says_its_name() && event("stone") != nullptr) uses = event("stone");
    if (song == kShotgunSong && g_on && soldiers && msa::read8(msa::read32(actor + kData) + kWeaponInHand) == kSuperGrenade && event("super grenade leaves") != nullptr) uses = event("super grenade leaves");
    if (song == kRocketSong && g_on && state == kSuperBlows && event("super grenade hits") != nullptr) uses = event("super grenade hits");
    // The helicopter's bomb is the plane's missile for the game: it falls, and goes off as a rocket, copter.cpp.
    if ((song == kPlaneMissile || song == kRocketSong) && g_on && made && msa::copter_bomb(actor)) {
        const char* const its = song == kPlaneMissile ? "bomb falls" : "copter bomb hits";
        if (event(its) != nullptr) uses = event(its);
    }
    if (song == kJumpSong && g_on && std::find(std::begin(kGetsIn), std::end(kGetsIn), state) != std::end(kGetsIn) && event("slug boards") != nullptr) uses = event("slug boards");
    if (song == kVehicleShot && g_on && made && state == kVehicleBullet && msa::read8(msa::read32(actor + kData) + kBulletOf) == kOfTheWalker && event("walker fires") != nullptr) {
        static std::unordered_map<std::uint32_t, std::pair<unsigned, unsigned>> fired;  // By who fires, when it last did and when that was last heard.
        auto& [last, heard] = fired.try_emplace(msa::read32(actor + kParent), g_frames - kWalkerSoundEvery, g_frames - kWalkerSoundEvery).first->second;
        const bool plays = g_frames - last >= kWalkerStops || g_frames - heard >= kWalkerSoundEvery;
        last = g_frames;
        if (plays) heard = g_frames, msa::play_sound("walker fires", true);
        msa::guest_return(cpu);
        return true;
    }
    if (song == kLizardSong && g_on && state == kLizardLeaves) msa::play_sound("lizard leaves", true);
    const Use* use = uses != nullptr ? &one_of(*uses) : nullptr;
    if (g_log)
        std::fprintf(stderr, "[sound] frame %u step %u song %u type %02X state %08X: %s\n", g_frames, msa::read16(kSteps), song, type, state,
                     use != nullptr ? g_clips[use->clip].name.c_str() : rule != nullptr ? "its file goes round" : "the game's");
    if (use == nullptr) return false;
    const bool guns = msa::read16(kSongTable + song * 8u + 4u) == kGunsPlayer;
    const unsigned since = g_frames - g_asked[song];
    g_asked[song] = g_frames;
    // A gun's sound cuts itself, as it does in the game, and a burst of one sound, as the fragments of a missile ask for, is heard as one.
    const bool said = std::any_of(uses->begin(), uses->end(), [](const Use& one) { return gba_mod_audio_playing(g_clips[one.clip].sound) != 0; });
    if (since != 0u && (guns || since >= kBurstFrames || !said)) play(*use, guns || since < kCutsFrames);
    else if (g_log) std::fprintf(stderr, "[sound] frame %u part of a burst\n", g_frames);
    msa::guest_return(cpu);
    return true;
}

// ----- What the GBA has no sound for.

int s16(std::uint32_t address) {
    return static_cast<std::int16_t>(msa::read16(address));
}

bool in_view(std::uint32_t actor) {
    const std::uint32_t body = msa::read32(actor + kBody);
    const int x = s16(body + kBodyX) - s16(kCameraX) - 120, y = s16(body + kBodyY) - s16(kCameraY) - 80;
    return x > -200 && x < 200 && y > -150 && y < 150;
}

void knife_hits(std::uint32_t pc) {
    const std::uint32_t hit = g_cpu.R[4] & 0xFFFFu;
    if (hit == 0u) return;
    const std::uint32_t whom = msa::read32(kLastHit), state = msa::actor_number(whom) >= 0 ? msa::read32(whom + kState) : 0u;
    if (g_log) std::fprintf(stderr, "[sound] frame %u step %u the knife hits %08X, made of %u, state %08X\n", g_frames, msa::read16(kSteps), whom, hit, state);
    if (!g_on || (hit != kMetal && (state < kShieldFirst || state >= kShieldEnd)) || !msa::play_sound(pc == kKnifeHits[1] && is_tyra(g_cpu.R[5]) ? "butt" : "knife on metal", true)) return;
    g_knife_on_metal = g_frames;
}

void shell_blows(std::uint32_t) {
    g_shell_blows = true;
}

void grenade_blows(std::uint32_t) {
    if (msa::actor_number(g_cpu.R[0]) >= 0) g_grenade_blasts.push_back({g_cpu.R[0], g_frames, "soldier grenade hits"});
}

void kamikaze_blows(std::uint32_t) {
    if (msa::actor_number(g_cpu.R[0]) >= 0) g_grenade_blasts.push_back({g_cpu.R[0], g_frames, "kamikaze blast"});
}

// What Hyakutaro throws goes off with the arcade's sound for a rocket (the player's clip of 2026-12-28).
void hyakutaro_blows(std::uint32_t) {
    if (msa::actor_number(g_cpu.R[0]) >= 0) g_grenade_blasts.push_back({g_cpu.R[0], g_frames, "rocket hits"});
}

void rshobu_blows(std::uint32_t) {
    if (msa::actor_number(g_cpu.R[0]) >= 0) g_grenade_blasts.push_back({g_cpu.R[0], g_frames, "helicopter bomb hits"});
}

void native_throws(std::uint32_t) {
    if (g_on && msa::actor_number(g_cpu.R[0]) >= 0) msa::play_sound("native throws", true);
}

void plane_is_shut(std::uint32_t) {
    // By its state, and not as one gets on in the air, which goes there at once.
    if (g_on && msa::actor_number(g_cpu.R[0]) >= 0 && msa::read32(g_cpu.R[0] + kState) == (kPlaneIsShut | 1u)) msa::play_sound("slug shuts", true);
}

void bomb_starts(std::uint32_t) {
    if (g_on) msa::play_sound("bomb falls");
}

void step_drawn(std::uint32_t) {
    const std::uint32_t now = msa::read16(kSteps);
    if (now == g_last_step || !g_on) return;
    g_last_step = now;
    bool flies = false;
    for (int number = 0; number < msa::actors_made(); ++number) {
        const std::uint32_t actor = msa::actor_at(number);
        if (actor == 0u) continue;
        const std::uint32_t type = msa::read16(actor + kType), state = msa::read32(actor + kState);
        for (const Flier& flier : kHelicopters) {
            if (type != flier.type || state < flier.first || state >= flier.end) continue;
            flies = flies || ((msa::read8(actor + kDead) & kIsDead) == 0u && in_view(actor));
        }
    }
    if (flies) msa::hold_sound("helicopter");
}

// ----- What goes round.

// One that goes round, held by the game's song or by who asks for it each step.
void goes_on(const Use& use, bool on) {
    const Clip& clip = g_clips[use.clip];
    const bool playing = gba_mod_audio_playing(clip.sound) != 0;
    if (on == playing) return;
    if (on) play(use, false);
    else gba_mod_audio_release(clip.sound, kEndFrames);
    if (g_log) std::fprintf(stderr, "[sound] frame %u step %u %s %s\n", g_frames, msa::read16(kSteps), clip.name.c_str(), on ? "goes round" : "ends");
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    ++g_frames;
    // Two songs of the game's can have the same file, as the engines of the tanks: it goes on while either does.
    for (const Rule& rule : g_rules) {
        if (rule.uses.empty() || !follows(rule)) continue;
        const std::size_t clip = rule.uses.front().clip;
        const auto same = [clip](const Rule& other) { return !other.uses.empty() && other.uses.front().clip == clip; };
        if (&*std::find_if(g_rules.begin(), g_rules.end(), same) != &rule) continue;
        goes_on(rule.uses.front(), g_on && std::any_of(g_rules.begin(), g_rules.end(), [&same](const Rule& other) { return same(other) && msa::song_plays(other.song); }));
    }
    for (const auto& [name, asked] : g_held) {
        const std::vector<Use>* uses = event(name.c_str());
        if (uses != nullptr) goes_on(uses->front(), g_on && g_frames - asked <= 4u);  // A step is two frames, or three in a busy scene.
    }
}

// ----- The file.

struct Reader {
    std::ifstream file;
    template <class T>
    T number() {
        T value = 0;
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
        return value;
    }
    std::string text() {
        std::string value(number<std::uint16_t>(), '\0');
        file.read(value.data(), static_cast<std::streamsize>(value.size()));
        return value;
    }
    std::vector<Use> uses() {
        std::vector<Use> found(number<std::uint16_t>());
        for (Use& use : found) use.clip = number<std::uint16_t>(), use.gain = number<std::uint16_t>();
        found.erase(std::remove_if(found.begin(), found.end(), [](const Use& use) { return use.clip >= g_clips.size() || g_clips[use.clip].sound == GBA_MOD_AUDIO_CLIP_INVALID; }), found.end());
        return found;
    }
};

void install() {
    g_log = std::getenv("MSA_SOUND_LOG") != nullptr;
    Reader in{std::ifstream(msa::next_to_exe("sounds.bin"), std::ios::binary)};
    char magic[4] = {};
    if (!in.file.read(magic, 4) || std::memcmp(magic, "MSAT", 4) != 0) return;
    for (std::uint32_t left = in.number<std::uint32_t>(); left != 0u && in.file; --left) {
        Clip clip;
        clip.name = in.text();
        clip.loops_from = in.number<std::int32_t>();
        std::vector<std::int16_t> pcm(in.number<std::uint32_t>());
        if (!in.file.read(reinterpret_cast<char*>(pcm.data()), static_cast<std::streamsize>(pcm.size()) * 2)) break;
        clip.sound = gba_mod_audio_register_pcm_s16_mono(pcm.data(), static_cast<std::uint32_t>(pcm.size()), GBA_MOD_AUDIO_SAMPLE_RATE);
        if (clip.sound == GBA_MOD_AUDIO_CLIP_INVALID) std::fprintf(stderr, "[msa] game_sounds: no room for %s\n", clip.name.c_str());
        else gba_mod_audio_set_enabled(clip.sound, 1);
        g_clips.push_back(clip);
    }
    for (std::uint32_t left = in.number<std::uint32_t>(); left != 0u && in.file; --left) {
        Rule rule;
        rule.song = in.number<std::uint16_t>(), rule.first = in.number<std::uint16_t>(), rule.last = in.number<std::uint16_t>();
        rule.uses = in.uses();
        g_rules.push_back(rule);
        if (!rule.uses.empty() && follows(rule)) g_followed.push_back(rule.song);
    }
    for (std::uint32_t left = in.number<std::uint32_t>(); left != 0u && in.file; --left) {
        const std::string name = in.text();
        g_events[name] = in.uses();
    }
    for (unsigned& asked : g_asked) asked = 0u - kBurstFrames;
    std::fprintf(stderr, "[msa] game_sounds: %zu sounds, for %zu of the game's and %zu of the port's\n", g_clips.size(), g_rules.size(), g_events.size());
}

void install_arcade() {
    msa::replace("arcade_sounds", kStartSong, song_asked);
    for (const std::uint32_t pc : kKnifeHits) msa::before(pc, knife_hits);
    msa::before(kShellBlows, shell_blows);
    msa::before(kBombStarts, bomb_starts);
    msa::before(kGrenadeBlows, grenade_blows);
    msa::before(kKamikazeBlows, kamikaze_blows);
    for (const std::uint32_t pc : kRshobuBlows) msa::before(pc, rshobu_blows);
    msa::before(kHyakutaroBlows, hyakutaro_blows);
    msa::before(kPlaneIsShut, plane_is_shut);
    for (const std::uint32_t pc : kNativeThrows) msa::before(pc, native_throws);
    msa::before(kStepDrawn, step_drawn);
}

void changed(bool on) {
    g_on = on;
}

}  // namespace

namespace msa {

bool play_sound(const char* name, bool cut) {
    const std::vector<Use>* uses = feature_on("game_sounds") ? event(name) : nullptr;
    if (uses == nullptr) return false;
    const Use& use = one_of(*uses);
    if (cut) stop_sound(name);
    play(use, false);
    if (g_log) std::fprintf(stderr, "[sound] frame %u step %u %s: %s\n", g_frames, read16(kSteps), name, g_clips[use.clip].name.c_str());
    return true;
}

void stop_sound(const char* name) {
    if (const std::vector<Use>* uses = event(name)) {
        for (const Use& use : *uses) gba_mod_audio_release(g_clips[use.clip].sound, kCutFrames);
    }
}

void hold_sound(const char* name) {
    if (feature_on("game_sounds")) g_held[name] = g_frames;
}

Scream scream_of(DeathKind kind) {
    switch (kind) {
        case DeathKind::Burn: return Scream::Fire;
        case DeathKind::Blown: case DeathKind::Vanish: return Scream::Blast;
        // What a vehicle or its shell hits and the shotgun have one alone, and bullets and blows, the knife's too, any of them (the player, 2026-12-28).
        case DeathKind::Pierced: case DeathKind::Thrown: case DeathKind::Blasted: return Scream::Heavy;
        default: return Scream::Any;
    }
}

bool scream(Scream which) {
    static constexpr const char* kNames[] = {"death", "death blast", "death fire", "death heavy"};
    if (which == Scream::None || !g_on || !feature_on("game_sounds")) return false;
    const char* name = kNames[static_cast<int>(which) - 1];
    if (event(name) == nullptr && which == Scream::Heavy) name = kNames[0];
    if (event(name) == nullptr) return false;
    // One at a time, so that six soldiers burned at once are not six echoes (the player's rule).
    for (const char* other : kNames) stop_sound(other);
    return play_sound(name);
}

int followed_songs(const std::uint32_t** songs) {
    *songs = g_followed.data();
    return g_on && feature_on("game_sounds") ? static_cast<int>(g_followed.size()) : 0;
}

}  // namespace msa

MSA_FEATURE(game_sounds, "game_sounds", nullptr, install, frame);
MSA_LIVE_FEATURE(arcade_sounds, "arcade_sounds", nullptr, install_arcade, nullptr, changed);
