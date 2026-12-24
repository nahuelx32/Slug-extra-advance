// A bubble with a soldier the view does not show: a piece of the level around it, what it is doing, and its sign on top to say who it is. Only a picture: nothing here feeds the game, and two_players.cpp says what happens to who is out of the view.
// See CLAUDE.md, "Two players".
#include "mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "gba_ppu.h"

namespace {

constexpr std::uint32_t kPlayer = 0x020048A0u, kLevelManager = 0x02000100u, kManagerPlays = 0x08009319u, kPaused = 0x0300220Eu, kStep = 0x03002B00u;
constexpr std::uint32_t kCameraX = 0x0300443Au, kCameraY = 0x0300443Eu;
constexpr std::uint32_t kActorState = 8u, kActorParent = 0x14u, kActorBody = 0xA4u, kBodyX = 0x16u, kBodyY = 0x1Au;
constexpr std::uint32_t kDrawFrame = 0x080026DCu, kAfterActorDrawn = 0x0801191Fu, kAfterActorDrawnFromSet = 0x080119E7u;
constexpr std::uint32_t kPartTiles = 0x083CCFB8u, kPartWidths = 0x083CD000u, kPartHeights = 0x083CD018u;

constexpr int kCanvasWidth = 320, kCanvasHeight = 224;
constexpr int kRadius = 26, kSize = kRadius * 2 + 1;  // Its ring is in that.
constexpr int kFeetRow = 42;  // The soldier's feet, from the top of the bubble.
constexpr int kSignRows = 31, kSignOverlap = 4;  // The sign's cells are this tall, and the tip of its arrow goes a little over the ring.
constexpr int kPictureWidth = kSize, kPictureHeight = kSignRows - kSignOverlap + kSize;
constexpr int kBubbleTop = kPictureHeight - kSize;
constexpr int kFramesToShow = 8;  // Out of the view for this long, or going in and out of it at its edge would make it blink.
constexpr int kFromTheEdge = 3;
constexpr int kHudRows = 24;

constexpr int kMostFrames = 8;
struct Drawn {
    std::uint32_t frame;
    int x, y;  // From the soldier's feet, with the flips' offset in it.
    int slot, depth;
    bool flip_x, flip_y;
};
struct Frames {
    Drawn drawn[kMostFrames];
    int count;
};
struct Bubble {
    Frames building{}, shown{};
    int step_building = -1, first_x = 0, first_y = 0;
    int frames_out = 0;
    int step_built = -1;
    bool on = false;
    int left = 0, top = 0;
    std::uint16_t pixels[kPictureHeight][kPictureWidth]{};
};
Bubble g_bubbles[2];

bool g_on = false;
int (*g_next_painter)(int, int, gba::WsObjPaintSpan*) = nullptr;
std::uint16_t g_levels[3][32];
bool g_faded = false;
int g_hud_down = 7, g_hud_panel_down = 4;
unsigned g_settings_seen = ~0u;

int s16(std::uint32_t addr) {
    return static_cast<std::int16_t>(msa::read16(addr));
}

std::uint32_t soldier_of(int who) {
    return who == 0 ? kPlayer : msa::second_soldier();
}

// Each frame on its way to the screen, at 0x080026DC(frame, x, y, dx, dy, palette's slot, ...), from an actor's animation, which goes on with no regard for the view: what it would have drawn stays here, whole, and the game goes on as it was.
bool frame_drawn(std::uint32_t, ArmCpuState* cpu) {
    if (!g_on || (cpu->R[14] != kAfterActorDrawn && cpu->R[14] != kAfterActorDrawnFromSet)) return false;
    const std::uint32_t actor = cpu->R[8];
    for (int who = 0; who < 2; ++who) {
        const std::uint32_t soldier = soldier_of(who), ridden = msa::soldier_vehicle(who);
        if (soldier == 0u) continue;
        const bool its_own = actor == soldier || (ridden != 0u && (actor == ridden || msa::read32(actor + kActorParent) == ridden));
        if (!its_own) continue;
        Bubble& bubble = g_bubbles[who];
        const int step = msa::read16(kStep);
        const int at_x = static_cast<std::int16_t>(cpu->R[1]), at_y = static_cast<std::int16_t>(cpu->R[2]);
        if (step != bubble.step_building) {
            bubble.shown = bubble.building;
            bubble.building.count = 0;
            bubble.step_building = step;
            // Where this step's first one goes is where it is. The rest go from there: the body does not say, as the game moves it for a moment to draw a soldier's upper half (0x080157DE).
            bubble.first_x = at_x;
            bubble.first_y = at_y;
        }
        if (bubble.building.count == kMostFrames) return false;
        const std::uint32_t stack = cpu->R[13];
        const bool flip_x = (msa::read32(stack + 0xCu) & 0xFFu) != 0u, flip_y = (msa::read32(stack + 0x10u) & 0xFFu) != 0u;
        const int x = at_x - bubble.first_x, y = at_y - bubble.first_y;
        const int dx = static_cast<std::int16_t>(cpu->R[3]), dy = static_cast<std::int16_t>(msa::read32(stack));
        bubble.building.drawn[bubble.building.count++] = {cpu->R[0], x + (flip_x ? -dx : dx), y + (flip_y ? -dy : dy), static_cast<int>(msa::read32(stack + 4u) & 0xFFu), static_cast<int>(msa::read32(stack + 0x28u) & 0xFFFFu), flip_x, flip_y};
        return false;
    }
    return false;
}

// As the drawer at 0x08001DD0 places a frame's parts, from the last, as the first ones go in front.
void draw_frame(const Drawn& drawn, int origin_x, int origin_y, std::uint16_t* pixels) {
    const std::uint32_t count = msa::read8(drawn.frame);
    if (drawn.frame < 0x08000000u || count > 0x1Fu) return;
    const std::uint32_t colors = msa::palette_colors(static_cast<std::uint32_t>(drawn.slot));
    const std::uint32_t tiles = drawn.frame + 2u + count * 6u;
    std::uint32_t first_tile[0x20];
    std::uint32_t next_tile = 0u;
    for (std::uint32_t part = 0u; part < count; ++part) {
        first_tile[part] = next_tile;
        next_tile += msa::read16(kPartTiles + msa::read8(drawn.frame + 2u + part * 6u) * 2u);
    }
    for (std::uint32_t part = count; part-- > 0u;) {
        const std::uint32_t at = drawn.frame + 2u + part * 6u;
        const std::uint32_t shape = msa::read8(at);
        const std::uint32_t flip = msa::read8(at + 1u) ^ (drawn.flip_x ? 1u : 0u) ^ (drawn.flip_y ? 2u : 0u);
        const int part_x = static_cast<std::int16_t>(msa::read8(at + 2u) << 8 | msa::read8(at + 3u));
        const int part_y = static_cast<std::int16_t>(msa::read8(at + 4u) << 8 | msa::read8(at + 5u));
        const int width = msa::read16(kPartWidths + shape * 2u), height = msa::read16(kPartHeights + shape * 2u);
        const int left = origin_x + drawn.x + (drawn.flip_x ? -part_x - width : part_x);
        const int top = origin_y + drawn.y + (drawn.flip_y ? -part_y - height : part_y);
        for (int py = 0; py < height; ++py) {
            const int row = top + ((flip & 2u) != 0u ? height - 1 - py : py);
            if (row < 0 || row >= kSize) continue;
            for (int px = 0; px < width; ++px) {
                const int column = left + ((flip & 1u) != 0u ? width - 1 - px : px);
                if (column < 0 || column >= kSize) continue;
                const std::uint32_t tile = first_tile[part] + static_cast<std::uint32_t>(py / 8 * (width / 8) + px / 8);
                const std::uint32_t byte = msa::read8(tiles + tile * 32u + static_cast<std::uint32_t>(py % 8) * 4u + static_cast<std::uint32_t>(px % 8) / 2u);
                const std::uint32_t value = (px & 1) != 0 ? byte >> 4 : byte & 15u;
                if (value != 0u) pixels[row * kSize + column] = static_cast<std::uint16_t>(msa::read16(colors + value * 2u) | 0x8000u);
            }
        }
    }
}

constexpr std::uint16_t color_of(int red, int green, int blue) {
    return static_cast<std::uint16_t>(0x8000 | red | green << 5 | blue << 10);
}

// Inside its ring, the picture. A dark line goes around a light one, and a shine goes over the upper left.
void build(Bubble& bubble, int who, std::uint32_t actor) {
    static std::uint16_t inside[kSize * kSize];
    const std::uint32_t body = msa::read32(actor + kActorBody);
    const int x = s16(body + kBodyX), y = s16(body + kBodyY);
    msa::level_window(x - kSize / 2, y + kFeetRow, kSize, kSize, inside);
    // Those of a greater depth go in front, and of the same one, the first ones, by how they end up in OAM.
    const Frames& frames = bubble.shown;
    int order[kMostFrames];
    for (int i = 0; i < frames.count; ++i) order[i] = frames.count - 1 - i;
    std::stable_sort(order, order + frames.count, [&](int a, int b) { return frames.drawn[a].depth < frames.drawn[b].depth; });
    msa::Picture diver;
    const bool sails = msa::mariner_picture(actor, &diver);
    const bool flies = !sails && msa::copter_picture(actor, &diver);
    if (sails || flies || msa::scuba_picture(actor, &diver)) {
        // Floating, a little over where it would stand. The submarine goes by its middle, and the helicopter by its skids.
        const int kLower = sails ? -14 : flies ? 0 : 9;
        for (int row = 0; row < kSize; ++row) {
            for (int column = 0; column < kSize; ++column) {
                const int from_x = column - kSize / 2 - diver.left, from_y = row - kFeetRow - kLower - diver.top;
                if (from_x < 0 || from_x >= diver.width || from_y < 0 || from_y >= diver.height) continue;
                const std::uint16_t pixel = diver.pixels[from_y * diver.width + from_x];
                if (pixel != 0u) inside[row * kSize + column] = pixel;
            }
        }
    } else {
        for (int i = 0; i < frames.count; ++i) draw_frame(frames.drawn[order[i]], kSize / 2, kFeetRow, inside);
    }

    std::memset(bubble.pixels, 0, sizeof(bubble.pixels));
    const int inner = (kRadius - 3) * (kRadius - 3) + 16, light = (kRadius - 1) * (kRadius - 1) + 16, outer = kRadius * kRadius + 16;
    for (int row = 0; row < kSize; ++row) {
        for (int column = 0; column < kSize; ++column) {
            const int across = column - kRadius, down = row - kRadius, distance = across * across + down * down;
            if (distance > outer) continue;
            std::uint16_t pixel = color_of(3, 5, 10);
            if (distance <= inner) {
                pixel = inside[row * kSize + column];
                // A part of a circle, up and to the left.
                const int shine = (across + 3) * (across + 3) + (down + 3) * (down + 3);
                if (shine >= 15 * 15 && shine <= 17 * 17 && across < -5 && down < -5) pixel = color_of(31, 31, 31);
            } else if (distance <= light) {
                pixel = color_of(29, 30, 31);
            }
            bubble.pixels[kBubbleTop + row][column] = pixel;
        }
    }
    msa::Picture sign;
    if (!msa::soldier_sign(who, &sign)) return;
    for (int row = 0; row < sign.height; ++row) {
        const int to_row = kBubbleTop + kSignOverlap + sign.top + row;
        if (to_row < 0 || to_row >= kPictureHeight) continue;
        for (int column = 0; column < sign.width; ++column) {
            const int to_column = kSize / 2 + sign.left + column;
            const std::uint16_t pixel = sign.pixels[row * sign.width + column];
            if (to_column >= 0 && to_column < kPictureWidth && (pixel & 0x8000u) != 0u) bubble.pixels[to_row][to_column] = pixel;
        }
    }
}

void palettes_sent(std::uint32_t) {
    g_faded = false;
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
        const int added = static_cast<std::int16_t>(msa::read16(0x030020B0u + channel * 2u)) >> 8;
        g_faded = g_faded || added != 0;
        for (int level = 0; level < 32; ++level) g_levels[channel][level] = static_cast<std::uint16_t>(std::clamp(level + added, 0, 31) << (channel * 5u));
    }
}

int paint_row(int index, int y, gba::WsObjPaintSpan* span) {
    if (index > 1) return g_next_painter ? g_next_painter(index - 2, y, span) : 0;
    const Bubble& bubble = g_bubbles[index];
    const int row = y + gba::g_ws_native_view_top - bubble.top;
    if (!g_on || !bubble.on || row < 0 || row >= kPictureHeight) return 1;
    span->pixels = bubble.pixels[row];
    span->x = bubble.left - gba::g_ws_native_view_left;
    span->width = kPictureWidth;
    span->key = 0;
    span->levels = g_faded ? g_levels : nullptr;
    return 1;
}

void frame(const gbarecomp::ExtendedViewFrameInfo&) {
    if (g_settings_seen != msa::settings_version()) {
        g_settings_seen = msa::settings_version();
        const std::string down = msa::setting("hud.down"), panel = msa::setting("hud.panel_down");
        if (!down.empty()) g_hud_down = std::atoi(down.c_str());
        if (!panel.empty()) g_hud_panel_down = std::atoi(panel.c_str());
    }
    const bool in_play = msa::second_soldier() != 0u && msa::read32(kLevelManager + kActorState) == kManagerPlays && msa::read8(kPaused) == 0u && !msa::continue_on_screen() && !msa::mariner_scene() && !msa::mariner_rises(0) && !msa::mariner_rises(1);
    const int canvas_left = s16(kCameraX) - gba::g_ws_native_view_left, canvas_y = s16(kCameraY) + 160 + gba::g_ws_native_view_top;
    const int step = msa::read16(kStep);
    for (int who = 0; who < 2; ++who) {
        Bubble& bubble = g_bubbles[who];
        const std::uint32_t soldier = in_play ? msa::soldier_playing(who) : 0u;
        const std::uint32_t ridden = soldier != 0u ? msa::soldier_vehicle(who) : 0u;
        const std::uint32_t actor = ridden != 0u ? ridden : soldier;
        bool seen = true;
        if (actor != 0u) {
            const std::uint32_t body = msa::read32(actor + kActorBody);
            const int x = s16(body + kBodyX), y = s16(body + kBodyY);
            seen = x > canvas_left - 8 && x < canvas_left + kCanvasWidth + 8 && y + 30 > canvas_y - kCanvasHeight && y + 8 < canvas_y;
            if (!seen && bubble.frames_out >= kFramesToShow) {
                // On the edge of the view that it is past, by its column and row, under the HUD and its sign.
                const int column = x - canvas_left, row = canvas_y - y;
                bubble.left = std::clamp(column - kPictureWidth / 2, kFromTheEdge, kCanvasWidth - kPictureWidth - kFromTheEdge);
                bubble.top = std::clamp(row - kFeetRow - kBubbleTop, g_hud_down + g_hud_panel_down + kHudRows, kCanvasHeight - kPictureHeight - kFromTheEdge);
            }
        }
        if (seen) {
            bubble.frames_out = 0;
            bubble.on = false;
            continue;
        }
        if (bubble.frames_out < kFramesToShow) {
            ++bubble.frames_out;
            continue;
        }
        if (!bubble.on || step != bubble.step_built) {
            build(bubble, who, actor);
            bubble.step_built = step;
            bubble.on = true;
        }
    }
}

void changed(bool on) {
    g_on = on;
    if (!on) g_bubbles[0].on = g_bubbles[1].on = false;
}

void install() {
    msa::replace("bubble_frames", kDrawFrame, frame_drawn, true);
    msa::before(0x08003B64u, palettes_sent);
    g_next_painter = gba::g_ws_obj_paint_row;
    gba::g_ws_obj_paint_row = paint_row;
}

}  // namespace

MSA_LIVE_FEATURE(bubble, "bubble", nullptr, install, frame, changed);
