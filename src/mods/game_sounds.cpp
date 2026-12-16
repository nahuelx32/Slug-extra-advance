// Sounds of the player's own, brought from the arcade: sonidos/*.wav, which tools/sounds.py turns into build/sounds.bin at 65536 Hz, mono. The
// framework mixes them into the game's sound (gbarecomp/src/gba/mod_audio.h), up to 8 at once, in emulated time, so they go with the picture
// and stop with fast forward as the game's own do. Other features play them by their file's name, with msa::play_sound. [sound] arcade_volume
// in settings.ini, in percent, from 0 to 200, 100 as they come. MSA_SOUND_LOG=1 writes each one asked for to the log, with the step, for tests.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "mod_audio.h"

namespace {

std::map<std::string, GBAModAudioClip> g_clips;
int g_volume = 100;
// All of these against the game's own: they sounded about 30% louder to the player (2026-12-15).
constexpr int kAgainstTheGame = 77;
unsigned g_volume_version = ~0u;
unsigned g_frames = 0u;  // For the log.

void frame(const gbarecomp::ExtendedViewFrameInfo&) { ++g_frames; }

void install() {
    std::ifstream file(msa::next_to_exe("sounds.bin"), std::ios::binary);
    char magic[4] = {};
    std::uint32_t count = 0;
    if (!file.read(magic, 4) || std::memcmp(magic, "MSAS", 4) != 0 || !file.read(reinterpret_cast<char*>(&count), 4)) return;
    for (std::uint32_t i = 0; i < count; ++i) {
        char name[33] = {};
        std::uint32_t samples = 0;
        if (!file.read(name, 32) || !file.read(reinterpret_cast<char*>(&samples), 4)) break;
        std::vector<std::int16_t> pcm(samples);
        if (!file.read(reinterpret_cast<char*>(pcm.data()), static_cast<std::streamsize>(samples) * 2)) break;
        const GBAModAudioClip clip = gba_mod_audio_register_pcm_s16_mono(pcm.data(), samples, GBA_MOD_AUDIO_SAMPLE_RATE);
        if (clip == GBA_MOD_AUDIO_CLIP_INVALID) {
            std::fprintf(stderr, "[msa] game_sounds: no room for %s\n", name);
            continue;
        }
        gba_mod_audio_set_enabled(clip, 1);
        g_clips[name] = clip;
    }
    std::fprintf(stderr, "[msa] game_sounds: %zu sounds\n", g_clips.size());
}

int volume() {
    if (g_volume_version != msa::settings_version()) {
        g_volume_version = msa::settings_version();
        const std::string value = msa::setting("sound.arcade_volume");
        g_volume = value.empty() ? 100 : std::max(0, std::min(200, std::atoi(value.c_str())));
    }
    return g_volume;
}

}  // namespace

namespace msa {

bool play_sound(const char* name, bool cut, int gain) {
    if (!feature_on("game_sounds")) return false;
    const auto found = g_clips.find(name);
    if (found == g_clips.end()) return false;
    if (cut) gba_mod_audio_stop(found->second);
    const bool played = gba_mod_audio_play(found->second, (volume() * effects_volume() / 100 * std::max(0, gain) * kAgainstTheGame + 5000) / 10000, 0) != 0;
    static const bool log = std::getenv("MSA_SOUND_LOG") != nullptr;
    if (log) std::fprintf(stderr, "[msa] game_sounds: %s at frame %u, step %u%s\n", name, g_frames, read32(0x03002B00u), played ? "" : ", not played");
    return played;
}

bool has_sound(const char* name) {
    return feature_on("game_sounds") && g_clips.find(name) != g_clips.end();
}

void stop_sound(const char* name) {
    const auto found = g_clips.find(name);
    if (found != g_clips.end()) gba_mod_audio_stop(found->second);
}

}  // namespace msa

MSA_FEATURE(game_sounds, "game_sounds", nullptr, install, frame);
