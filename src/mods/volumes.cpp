// Three volumes, in percent, [sound] of settings.ini and the options' AUDIO: master_volume, for all that sounds, music_volume and effects_volume.
//
// The master is the host's, on what it sends to the device (patches/0017-master-volume.patch). The music from files has its own level in
// music.cpp, up to 200, and the arcade's sounds in game_sounds.cpp. What is here is the game's own sound, which its engine (m4a) mixes from up to 12
// voices and the sound chip's 4: each voice has a right and a left volume, which the engine writes when a note starts and when its track's volume
// changes, and from which the mixer makes its level again each frame. A voice's track says whose it is: one of the music's 9, or an effect's.
// After the players have run and before the chip's voices and the mixer, each voice's two volumes are made what the engine wrote times its share:
// the music's (none at all while a file plays in the song's place), or the effects', with none for an effect whose file goes round in its place
// (game_sounds.cpp). The game's own sound has no room over 100.
//
// What the engine wrote is kept for each voice, in memory that a saved state brings, with the share it was last written with: the engine only
// writes those two bytes now and then, so without that a voice would be made quieter again each frame. They are the engine's again when they are
// not what was written here, when the voice has another track, or when a note has just started.
#include "mods.h"

#include <algorithm>
#include <cstdlib>
#include <string>

#include "mod_audio.h"

extern "C" int g_host_master_volume;

namespace {

// In the engine's main, 0x080712F8: the players have run, setting each voice's two volumes for the notes and changes of this frame, and what comes
// next is the sound chip's voices (the call through +0x28) and the mixer, which make each voice's level from those two volumes again each frame.
constexpr std::uint32_t kPlayersHaveRun = 0x0807133Au;
constexpr std::uint32_t kSoundInfoPointer = 0x03007FF0u, kInfoChipVoices = 0x1Cu, kInfoVoices = 0x50u;
constexpr std::uint32_t kVoices = 12u, kChipVoices = 4u, kVoiceSize = 0x40u, kVoiceTrack = 0x2Cu;
// A voice's first word: status, type, right volume, left volume. In its status, 0x80 is a note that has just started.
constexpr std::uint32_t kVoiceStarts = 0x80u;
constexpr std::uint32_t kMusicTracks = 0x0200CEC8u, kTrackSize = 0x50u, kTrackCount = 9u;
// For each of the 16 voices: its track, the two volumes the engine wrote, and the share they were last written with. All zero in 201 recorded states.
constexpr std::uint32_t kKept = 0x0200FC00u, kKeptSize = 8u, kKeptTrack = 0u, kKeptVolumes = 4u, kKeptShare = 6u;

// How loud the game's own sound is against what is added to it, the music's files and the arcade's sounds, in percent. It is what the player heard
// and set the rest by: the better mixer used to come out at 0.465 of the GBA's level, in some runs and not in others (patches/0025).
constexpr int kGameLevel = 47;

bool g_on = true;
int g_music = 100, g_effects = 100;
unsigned g_settings_seen = ~0u;

int percent(const char* key, int most) {
    const std::string value = msa::setting(key);
    return value.empty() ? 100 : std::clamp(std::atoi(value.c_str()), 0, most);
}

void read_settings() {
    g_settings_seen = msa::settings_version();
    g_host_master_volume = g_on ? percent("sound.master_volume", 100) : 100;
    g_music = std::min(percent("sound.music_volume", 200), 100);
    g_effects = percent("sound.effects_volume", 100);
    gba_mod_audio_set_guest_level(g_on ? kGameLevel : 100);
}

void write16(std::uint32_t address, std::uint32_t value) {
    const std::uint32_t word = address & ~3u, shift = (address & 2u) * 8u;
    msa::write32(word, (msa::read32(word) & ~(0xFFFFu << shift)) | ((value & 0xFFFFu) << shift));
}

std::uint32_t scaled(std::uint32_t volumes, std::uint32_t share) {
    return ((volumes & 0xFFu) * share / 100u) | (((volumes >> 8) & 0xFFu) * share / 100u) << 8;
}

void players_have_run(std::uint32_t) {
    const std::uint32_t info = msa::read32(kSoundInfoPointer);
    if (info >> 24 != 2u && info >> 24 != 3u) return;
    const bool file_plays = msa::music_file_plays();
    const std::uint32_t music = file_plays ? 0u : g_on ? static_cast<std::uint32_t>(g_music) : 100u;
    const std::uint32_t effects = g_on ? static_cast<std::uint32_t>(g_effects) : 100u;
    const std::uint32_t* followed = nullptr;
    const int followed_count = msa::followed_songs(&followed);
    const auto has_a_file = [&](std::uint32_t track) {
        return std::any_of(followed, followed + followed_count, [track](std::uint32_t song) { return msa::track_plays(track, song); });
    };
    const auto set = [&](std::uint32_t voice, std::uint32_t count, std::uint32_t first) {
        for (std::uint32_t i = 0u; i < count; ++i, voice += kVoiceSize) {
            const std::uint32_t kept = kKept + (first + i) * kKeptSize;
            const std::uint32_t word = msa::read32(voice), track = msa::read32(voice + kVoiceTrack);
            const std::uint32_t now = word >> 16;
            std::uint32_t wrote = msa::read16(kept + kKeptVolumes);
            const std::uint32_t share_before = msa::read8(kept + kKeptShare);
            if (track != msa::read32(kept + kKeptTrack) || (word & kVoiceStarts) != 0u || now != scaled(wrote, share_before)) {
                wrote = now;
                msa::write32(kept + kKeptTrack, track);
                write16(kept + kKeptVolumes, wrote);
            }
            const bool of_music = track >= kMusicTracks && track < kMusicTracks + kTrackCount * kTrackSize;
            const std::uint32_t share = of_music ? music : (word & 0xC7u) != 0u && has_a_file(track) ? 0u : effects;
            if (share != share_before) write16(kept + kKeptShare, share);
            const std::uint32_t want = scaled(wrote, share);
            if (want != now) msa::write32(voice, (word & 0xFFFFu) | want << 16);
        }
    };
    set(info + kInfoVoices, kVoices, 0u);
    const std::uint32_t chip = msa::read32(info + kInfoChipVoices);
    if (chip >> 24 == 2u || chip >> 24 == 3u) set(chip, kChipVoices, kVoices);
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_settings_seen != msa::settings_version()) read_settings();
}

void install() {
    msa::before(kPlayersHaveRun, players_have_run);
}

void changed(bool on) {
    g_on = on;
    g_settings_seen = ~0u;
}

}  // namespace

namespace msa {

int effects_volume() {
    return g_on ? g_effects : 100;
}

}  // namespace msa

MSA_LIVE_FEATURE(volumes, "volumes", nullptr, install, frame, changed);
