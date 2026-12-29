// Sprites drawn from pictures in place of the game's, with any size and colors and as many frames as the pictures have. tools/sprite_art.py makes sprite_art.bin, next to the exe,
// from sheets in art/sprites. The game's own goes on as always, for damage and all: only its frames are not drawn, and the picture plays where they are, for as long as it lasts, which
// can be longer than they do, staying where they last were. It goes among the sprites by the depth the game gave them, and fades with them. It needs the camera, view, as it draws in its canvas.
// A rule that loops, as the items' from art/items/renovados, plays its sequence again and again while its frame is drawn, and shows only on the steps it is,
// so that an item blinks as the game makes it.
// A feature can also give a picture of its own for an actor, by msa::actor_art: all that the actor draws in a step is left out, and the picture goes
// where its first frame would, with that frame's depth.
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "gba_ppu.h"

namespace {

// 0x080026DC(frame, x, y, ...) draws all of the frames of actors and others. On the stack: +4 the slot of the palette, +0xC the horizontal flip, +0x14 the scale, +0x20 the priority, +0x28 the depth.
constexpr std::uint32_t kDrawFrame = 0x080026DCu;
// From these places it draws an actor's frame, and has the actor in r8.
constexpr std::uint32_t kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
constexpr std::uint32_t kActorState = 8u, kActorParent = 0x14u, kActorBody = 0xA4u, kBodyX = 0x16u;
constexpr std::int32_t kAnyPlace = INT32_MIN;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kStep = 0x03002B00u;  // Counts the game's steps, and stops in the pause.
constexpr std::uint32_t kGameData = 0x020001CCu, kGameDataPart = 6u;
constexpr std::uint32_t kSpriteList = 0x03000D90u, kSpriteListSize = 12u, kSpriteListDepth = 8u;
constexpr std::uint32_t kSpriteCount = 0x03000C80u;
constexpr std::uint32_t kSpritesBeingBuilt = 0x03000C88u;
constexpr std::uint32_t kSortedToOamBuffer = 0x080028E4u, kBufferToOam = 0x08002B00u;
constexpr std::uint32_t kFade = 0x030020B0u, kSendPalettes = 0x08003B64u;  // See scenery.cpp.
constexpr int kMostBlasts = 48;
constexpr int kAlsoSameRun = 3;  // Steps an actor can go without drawing and still be in the same run of frames.

struct Cel {
    int left = 0, top = 0, width = 0, height = 0;  // From where the game's frame goes.
    std::vector<std::uint16_t> pixels;
};

struct Rule {
    std::vector<std::uint32_t> frames, palettes;
    std::uint32_t scale = 0;
    std::int32_t hflip = -1;              // The flip it has to be drawn with, or any.
    std::uint32_t once = 0;               // Going back to an earlier frame is not a new start.
    std::uint32_t loop = 0;               // Again and again while drawn, and only on the steps it is.
    std::uint32_t also = 0;               // The game's frame is drawn too: the picture goes with it, as the rest of the boat of the first scene.
    std::int32_t from_parent = kAnyPlace; // How far to the side of its parent the actor has to be, for one of several that draw the same frame.
    std::int32_t way = -1;                // The way its parent has to be going, 0 right, 1 left, 2 up or down, or any: for what a shot leaves behind it.
    std::uint32_t vehicle = 0;            // Only for what has just hit a vehicle: one of the player's rockets or iron lizards.
    std::uint32_t water = 0;              // Only in the parts under water, where the frames that have such a rule go by no other.
    std::vector<std::uint32_t> states;    // The actor's, if it has to be in one of these.
    std::vector<std::uint32_t> sequence;  // The cel of each step of the game.
    std::vector<Cel> cels;                // None: the frames are not drawn, and nothing plays.
};

// One picture playing.
struct Blast {
    const Rule* rule;
    std::uint32_t actor;
    int x, y, camera_x, camera_y;
    int priority, depth;
    std::uint16_t born, last_drawn;
    std::uint16_t part;
    int last_index;
    std::uint32_t order;  // When it was last drawn, among all that is.
};

struct Shown {
    const std::uint16_t* pixels;
    int width, height;
    int left, top, key;
    std::uint32_t actor;  // Whose frame it is in place of on this step, or 0 for one that stays in the world.
    int depth;
    std::uint32_t order;
};

// A picture of a feature's, for an actor, on this step.
struct Direct {
    std::uint32_t actor;
    msa::Picture picture;
    int x, y, priority, depth;
    std::uint32_t order;
    int listed;  // The game's sprites before it, or -1 to go in front of all those of its depth.
};
constexpr int kMostDirect = 128;  // Nothing of the game's is drawn for one past them, so more than there are in any scene.

std::vector<Rule> g_rules;
std::map<std::uint32_t, std::vector<const Rule*>> g_rules_of_frame;
std::vector<Blast> g_blasts;
Shown g_built[kMostBlasts + kMostDirect], g_shown[kMostBlasts + kMostDirect];
std::vector<msa::ActorArt> g_providers;
std::vector<Direct> g_direct;
int g_built_count = 0, g_shown_count = 0;
std::uint32_t g_drawn = 0u;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;  // arcade.cpp draws this way too.
bool g_on = false;
constexpr std::uint32_t kManagerState = 0x02000108u, kPartComesIn = 0x08009281u, kPartPlays = 0x08009319u;  // The level manager's state, the one a part fades in with and the one it plays in.
std::uint32_t g_manager = 0u;

std::uint16_t current_part() {
    return msa::read16(msa::read32(kGameData) + kGameDataPart);
}

int s16(std::uint32_t addr) {
    return static_cast<std::int16_t>(msa::read16(addr));
}

// MSA_DRAW_LOG=1: each frame that an actor draws, once for each state of the actor and frame, with where and how. To find what draws something.
bool g_draw_log = false;
std::set<std::uint64_t> g_draws_logged;

void log_drawn(const ArmCpuState* cpu, std::uint32_t sp) {
    const std::uint32_t actor = cpu->R[8], state = msa::read32(actor + kActorState);
    if (!g_draws_logged.insert(static_cast<std::uint64_t>(state) << 32 | cpu->R[0]).second) return;
    std::fprintf(stderr, "[msa] draw: actor %08X type %02X state %08X frame %08X at %d,%d slot %u palette %03X tile %03X flip %u scale %X priority %u depth %04X step %u\n", actor,
                 msa::read16(actor + 4u), state, cpu->R[0], static_cast<std::int16_t>(cpu->R[1]), static_cast<std::int16_t>(cpu->R[2]), msa::read32(sp + 4u) & 0xFFu,
                 msa::palette_id(msa::read32(sp + 4u) & 0xFFu), msa::read32(sp + 8u) & 0xFFFFu, msa::read32(sp + 0xCu) != 0u ? 1u : 0u, msa::read32(sp + 0x14u) & 0xFFFFu,
                 msa::read32(sp + 0x20u) & 3u, msa::read32(sp + 0x28u) & 0xFFFFu, msa::read16(kStep));
}

// How far to the side of its parent an actor is, by their bodies, or kAnyPlace with no parent.
std::int32_t side_of_parent(std::uint32_t actor) {
    const std::uint32_t parent = msa::read32(actor + kActorParent);
    if (parent >> 24 != 2u) return kAnyPlace;
    const std::uint32_t body = msa::read32(actor + kActorBody), parent_body = msa::read32(parent + kActorBody);
    if (body >> 24 < 2u || body >> 24 > 3u || parent_body >> 24 < 2u || parent_body >> 24 > 3u) return kAnyPlace;
    return s16(body + kBodyX) - s16(parent_body + kBodyX);
}

// The way an actor's parent is going, by its body's speed: 0 right, 1 left, 2 up or down. A parent that has stopped goes the way it last went,
// kept here for a while by its address, or else the way it looks.
constexpr std::uint32_t kBodySpeedX = 8u, kBodySpeedY = 0xCu, kActorFlips = 0x27u;
constexpr std::uint16_t kWayLasts = 120u;  // Steps.
struct ParentWay {
    std::uint32_t parent;
    int way;
    std::uint16_t step;
};
std::vector<ParentWay> g_parent_ways;

int way_of_parent(std::uint32_t actor) {
    const std::uint32_t parent = msa::read32(actor + kActorParent);
    if (parent >> 24 != 2u) return -1;
    const std::uint32_t body = msa::read32(parent + kActorBody);
    if (body >> 24 < 2u || body >> 24 > 3u) return -1;
    const std::uint16_t step = msa::read16(kStep);
    const std::int32_t speed_x = static_cast<std::int32_t>(msa::read32(body + kBodySpeedX)), speed_y = static_cast<std::int32_t>(msa::read32(body + kBodySpeedY));
    const auto kept = std::find_if(g_parent_ways.begin(), g_parent_ways.end(), [&](const ParentWay& entry) { return entry.parent == parent; });
    if (speed_x != 0 || speed_y != 0) {
        const int way = std::abs(speed_y) > std::abs(speed_x) ? 2 : speed_x > 0 ? 0 : 1;
        if (kept != g_parent_ways.end()) *kept = {parent, way, step};
        else {
            if (g_parent_ways.size() >= 16u) g_parent_ways.erase(g_parent_ways.begin());
            g_parent_ways.push_back({parent, way, step});
        }
        return way;
    }
    if (kept != g_parent_ways.end() && static_cast<std::uint16_t>(step - kept->step) <= kWayLasts) return kept->way;
    return (msa::read8(parent + kActorFlips) & 1u) != 0u ? 1 : 0;
}

// What a rocket or an iron lizard of the player's hits, after the test of each of its steps, 0x0805E018, which gives what it is made of: 1 and 2 are vehicles, as the
// fire bomb's code has it (0x08018018), which makes its large explosion on those alone. By actor, with the step, and for as long as the explosion that comes lasts. A
// rocket's step has two more tests before that one, which only look for something to turn to.
constexpr std::uint32_t kRocketTested = 0x08018E40u, kLizardTested = 0x080198DCu;
constexpr std::uint16_t kHitLasts = 60u;
std::map<std::uint32_t, std::uint16_t> g_hit_a_vehicle;

void hit_tested(std::uint32_t pc) {
    const std::uint32_t actor = pc == kLizardTested ? g_cpu.R[4] : g_cpu.R[6], made_of = g_cpu.R[0] & 0xFFFFu;
    if (g_draw_log && made_of != 0u) std::fprintf(stderr, "[msa] draw: actor %08X hits what is made of %u, at %08X, step %u\n", actor, made_of, pc, msa::read16(kStep));
    if (made_of == 1u || made_of == 2u) g_hit_a_vehicle[actor] = msa::read16(kStep);
    else g_hit_a_vehicle.erase(actor);
}

bool has_hit_a_vehicle(std::uint32_t actor) {
    const auto found = g_hit_a_vehicle.find(actor);
    return found != g_hit_a_vehicle.end() && static_cast<std::uint16_t>(msa::read16(kStep) - found->second) <= kHitLasts;
}

bool drawing(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || !gba::g_ws_obj_attr_y_provider) return false;
    const std::uint32_t sp = cpu->R[13];
    ++g_drawn;
    if (g_draw_log && (cpu->R[14] == kAfterActorDrawn || cpu->R[14] == kAfterActorDrawnFromSet)) log_drawn(cpu, sp);
    if (!g_providers.empty() && (cpu->R[14] == kAfterActorDrawn || cpu->R[14] == kAfterActorDrawnFromSet)) {
        msa::Picture picture{};
        for (const msa::ActorArt provider : g_providers) {
            if (!provider(cpu->R[8], msa::read32(sp + 0xCu) != 0u, &picture)) continue;
            const bool already = !picture.each && std::any_of(g_direct.begin(), g_direct.end(), [&](const Direct& direct) { return direct.actor == cpu->R[8]; });
            if (picture.pixels != nullptr && !already && static_cast<int>(g_direct.size()) < kMostDirect) {
                if (picture.in_order) msa::list_unseen_part(msa::read32(sp + 0x28u) & 0xFFFFu, msa::read32(sp + 0x2Cu));
                g_direct.push_back({cpu->R[8], picture, static_cast<std::int16_t>(cpu->R[1]), static_cast<std::int16_t>(cpu->R[2]),
                                    static_cast<int>(msa::read32(sp + 0x20u) & 3u), static_cast<int>(msa::read32(sp + 0x28u) & 0xFFFFu), g_drawn,
                                    picture.in_order ? msa::sprites_listed() : -1});
            }
            cpu->R[0] = 0u;
            msa::guest_return(cpu);
            return true;
        }
    }
    const auto found = g_rules_of_frame.find(cpu->R[0]);
    if (found == g_rules_of_frame.end()) return false;
    // From 16 on it is one of palette_slots.cpp: cut to 4 bits it read another one, as the Walter or Tyra of slots 0 and 1 when the vulcan had filled the game's 16.
    const std::uint32_t slot = msa::read32(sp + 4u) & 0xFFu;
    const std::uint32_t palette = msa::palette_id(slot);
    const std::uint32_t scale = msa::read32(sp + 0x14u) & 0xFFFFu;
    const std::int32_t hflip = msa::read32(sp + 0xCu) != 0u ? 1 : 0;
    const std::uint32_t actor = cpu->R[14] == kAfterActorDrawn || cpu->R[14] == kAfterActorDrawnFromSet ? cpu->R[8] : 0u;
    const std::uint32_t state = actor != 0u ? msa::read32(actor + kActorState) : 0u;
    const Rule* rule = nullptr;
    const bool water = std::any_of(found->second.begin(), found->second.end(), [](const Rule* candidate) { return candidate->water != 0u; }) && msa::is_under_water();
    for (const Rule* candidate : found->second) {
        if ((candidate->water != 0u) != water) continue;
        if (scale < candidate->scale || (rule && candidate->scale <= rule->scale)) continue;
        if (candidate->hflip >= 0 && candidate->hflip != hflip) continue;
        if (!candidate->palettes.empty() && std::find(candidate->palettes.begin(), candidate->palettes.end(), palette) == candidate->palettes.end()) continue;
        if (!candidate->states.empty() && std::find(candidate->states.begin(), candidate->states.end(), state) == candidate->states.end()) continue;
        if (candidate->from_parent != kAnyPlace && (actor == 0u || side_of_parent(actor) != candidate->from_parent)) continue;
        if (candidate->vehicle != 0u && !has_hit_a_vehicle(actor)) continue;
        if (candidate->way >= 0) {
            // One that is already playing for this actor goes on, whatever its parent does since.
            const std::uint16_t now = msa::read16(kStep);
            const bool playing = actor != 0u && std::any_of(g_blasts.begin(), g_blasts.end(), [&](const Blast& blast) {
                return blast.actor == actor && blast.rule == candidate && static_cast<std::uint16_t>(now - blast.last_drawn) <= kAlsoSameRun;
            });
            if (!playing && (actor == 0u || way_of_parent(actor) != candidate->way)) continue;
        }
        rule = candidate;
    }
    if (!rule) return false;
    if (rule->cels.empty()) {
        cpu->R[0] = 0u;
        msa::guest_return(cpu);
        return true;
    }

    const int index = static_cast<int>(std::find(rule->frames.begin(), rule->frames.end(), cpu->R[0]) - rule->frames.begin());
    const std::uint16_t step = msa::read16(kStep);
    const auto same = std::find_if(g_blasts.begin(), g_blasts.end(), [&](const Blast& blast) {
        return actor != 0u && blast.actor == actor && blast.rule == rule && (rule->once != 0u || rule->loop != 0u || index >= blast.last_index) &&
               static_cast<std::uint16_t>(step - blast.last_drawn) <= kAlsoSameRun;
    });
    if (same != g_blasts.end()) {
        same->last_index = index;
        same->last_drawn = step;
        same->order = g_drawn;
        same->x = static_cast<std::int16_t>(cpu->R[1]);
        same->y = static_cast<std::int16_t>(cpu->R[2]);
        same->camera_x = s16(kCameraX);
        same->camera_y = s16(kCameraY);
    } else {
        if (static_cast<int>(g_blasts.size()) >= kMostBlasts) g_blasts.erase(g_blasts.begin());
        g_blasts.push_back({rule, actor, static_cast<std::int16_t>(cpu->R[1]), static_cast<std::int16_t>(cpu->R[2]), s16(kCameraX), s16(kCameraY),
                            static_cast<int>(msa::read32(sp + 0x20u) & 3u), static_cast<int>(msa::read32(sp + 0x28u) & 0xFFFFu), step, step, current_part(), index, g_drawn});
    }
    if (rule->also != 0u) return false;
    cpu->R[0] = 0u;  // No tiles of a frame to load.
    msa::guest_return(cpu);
    return true;
}

// When the sprites of this step are done, as view.cpp has it: each goes to OAM in order of depth, the greatest first.
void sorted_to_oam_buffer(std::uint32_t) {
    const std::uint16_t step = msa::read16(kStep);
    const std::uint16_t part = current_part();
    const int camera_x = s16(kCameraX), camera_y = s16(kCameraY);
    const int count = msa::read8(kSpriteCount);
    g_built_count = 0;
    // The old part's explosions go on for the 16 steps in which its picture goes dark, and showed in the new one.
    const std::uint32_t manager = msa::read32(kManagerState);
    if (manager != g_manager && manager == kPartComesIn) g_blasts.clear();
    g_manager = manager;
    // One that has played stays while its actor goes on drawing, or that would be a new start.
    g_blasts.erase(std::remove_if(g_blasts.begin(), g_blasts.end(), [&](const Blast& blast) {
        const bool over = blast.rule->loop != 0u || static_cast<std::uint16_t>(step - blast.born) >= blast.rule->sequence.size();
        // The part's number is the next one's from when the picture starts to go dark, and one taken away then started again.
        return (blast.part != part && manager == kPartPlays) || (over && static_cast<std::uint16_t>(step - blast.last_drawn) > kAlsoSameRun);
    }), g_blasts.end());
    for (const Blast& blast : g_blasts) {
        std::uint16_t age = static_cast<std::uint16_t>(step - blast.born);
        if (blast.rule->loop != 0u) {
            if (blast.last_drawn != step) continue;
            age = static_cast<std::uint16_t>(age % blast.rule->sequence.size());
        }
        if (age >= blast.rule->sequence.size()) continue;
        const Cel& cel = blast.rule->cels[blast.rule->sequence[age]];
        const int in_front = msa::sprites_in_front(blast.depth);
        g_built[g_built_count++] = {cel.pixels.data(), cel.width, cel.height, blast.x - (camera_x - blast.camera_x) + cel.left, blast.y + (camera_y - blast.camera_y) + cel.top,
                                    blast.priority * 256 + std::min(in_front, 127), blast.last_drawn == step ? blast.actor : 0u, blast.depth, blast.order};
    }
    for (const Direct& direct : g_direct) {
        g_built[g_built_count++] = {direct.picture.pixels, direct.picture.width, direct.picture.height, direct.x + direct.picture.left, direct.y + direct.picture.top,
                                    direct.priority * 256 + std::min(msa::sprites_in_front(direct.depth, direct.listed), 127), direct.actor, direct.depth, direct.order};
    }
    g_direct.clear();
    // Two with the same key, as with no sprite of the game's between them, are drawn with the first one in front. As the game sorts its own: the greatest depth in
    // front, and of the same depth the last one drawn. The other way around, the Melty Honey's blade was behind its cannon, and behind the blast that breaks it.
    std::stable_sort(g_built, g_built + g_built_count, [](const Shown& a, const Shown& b) { return a.depth != b.depth ? a.depth > b.depth : a.order > b.order; });
}

void buffer_to_oam(std::uint32_t) {
    if (msa::read32(kSpritesBeingBuilt) != 0u) return;
    std::copy(g_built, g_built + g_built_count, g_shown);
    g_shown_count = g_built_count;
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(kFade + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level)
            g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index >= g_shown_count) return g_next_painter ? g_next_painter(index - g_shown_count, y, span) : 0;
    const Shown& shown = g_shown[index];
    // In a frame between two steps, with its actor, or with the world.
    int dx = 0, dy = 0;
    msa::between_actor(shown.actor, &dx, &dy);
    const int line = y - shown.top - dy;
    if (line >= 0 && line < shown.height) {
        span->pixels = shown.pixels + static_cast<std::size_t>(line) * shown.width;
        span->x = shown.left + dx;
        span->width = shown.width;
        span->key = shown.key;
        span->levels = g_faded ? g_levels : nullptr;
    }
    return 1;
}

std::uint32_t read_u32(std::ifstream& file) {
    std::uint32_t value = 0;
    file.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}

void read_list(std::ifstream& file, std::vector<std::uint32_t>& list) {
    list.resize(read_u32(file));
    file.read(reinterpret_cast<char*>(list.data()), static_cast<std::streamsize>(list.size() * sizeof(std::uint32_t)));
}

bool load() {
    std::ifstream file(msa::next_to_exe("sprite_art.bin"), std::ios::binary);
    char magic[4] = {};
    if (!file.read(magic, 4) || std::string(magic, 4) != "MSBC") return false;
    g_rules.resize(read_u32(file));
    std::size_t cels = 0;
    for (Rule& rule : g_rules) {
        read_list(file, rule.frames);
        read_list(file, rule.palettes);
        rule.scale = read_u32(file);
        rule.hflip = static_cast<std::int32_t>(read_u32(file));
        rule.once = read_u32(file);
        rule.loop = read_u32(file);
        rule.also = read_u32(file);
        rule.from_parent = static_cast<std::int32_t>(read_u32(file));
        rule.way = static_cast<std::int32_t>(read_u32(file));
        rule.vehicle = read_u32(file);
        rule.water = read_u32(file);
        read_list(file, rule.states);
        read_list(file, rule.sequence);
        rule.cels.resize(read_u32(file));
        for (Cel& cel : rule.cels) {
            std::int16_t place[2];
            std::uint16_t size[2];
            file.read(reinterpret_cast<char*>(place), sizeof(place));
            file.read(reinterpret_cast<char*>(size), sizeof(size));
            cel.left = place[0];
            cel.top = place[1];
            cel.width = size[0];
            cel.height = size[1];
            cel.pixels.resize(static_cast<std::size_t>(cel.width) * cel.height);
            file.read(reinterpret_cast<char*>(cel.pixels.data()), static_cast<std::streamsize>(cel.pixels.size() * 2u));
        }
        cels += rule.cels.size();
    }
    if (!file) {
        std::fprintf(stderr, "[msa] sprite_art: its file ends too soon\n");
        g_rules.clear();
        return false;
    }
    for (const Rule& rule : g_rules) {
        for (const std::uint32_t frame : rule.frames) g_rules_of_frame[frame].push_back(&rule);
    }
    std::fprintf(stderr, "[msa] sprite_art: %u kinds, %u frames\n", static_cast<unsigned>(g_rules.size()), static_cast<unsigned>(cels));
    return true;
}

void changed(bool on) {
    g_on = on;
    if (!on) g_blasts.clear();
    if (!on) g_direct.clear();
}

// With no sheets there are no rules, and the hooks are still there for the pictures that other features give.
void install() {
    msa::keep_here("sprite_blasts", g_blasts);
    msa::keep_here("sprite_parent_ways", g_parent_ways);
    msa::keep_here("sprite_drawn", g_drawn);
    msa::keep_here("sprite_manager", g_manager);
    load();
    g_draw_log = std::getenv("MSA_DRAW_LOG") != nullptr;
    msa::replace("sprite_art_draw", kDrawFrame, drawing);
    for (const std::uint32_t pc : {kRocketTested, kLizardTested}) msa::before(pc, hit_tested);
    msa::before(kSortedToOamBuffer, sorted_to_oam_buffer);
    msa::before(kBufferToOam, buffer_to_oam);
    msa::before(kSendPalettes, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

void msa::actor_art(ActorArt provider) {
    g_providers.push_back(provider);
}

MSA_LIVE_FEATURE(sprite_art, "sprite_art", nullptr, install, nullptr, changed);
