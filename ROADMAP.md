# Roadmap

What the player wants next, ordered from easiest to hardest. The order and the difficulty are estimates and
will change as each item is researched. What is marked as read, measured or available comes from the ROM,
a test or the framework's code. Nothing here has started.

Rules set by the player:

- The camera comes first: it has to be finished in every level before the rest.
- Many of these changes can be turned on and off, so the original experience stays available.
- The game keeps its 320x224 size at any window or screen resolution.

## First: finish the camera

Not on the wishlist, but everything waits for it: playing the final battle again with its last changes, playing as Tyra,
and what is left of the known problems in `CHANGELOG.md`.

## Easy

### 1. Settings file with on/off switches

Today the only switch is the environment variable `MSA_DISABLE`, for whole features of `src/mods/`. It needs a
file read at startup, with one line per feature. It comes first because everything optional depends on it.

### 2. Controller detection

Mostly there (available): `host_window.cpp` opens a controller, follows plugging and unplugging, and keeps the
keyboard working alongside it. The buttons can be changed in `keybinds.ini` since 2026-11-02. To do: choosing them
from the settings screen. It holds one controller at a time, which matters for item 15.

### 3. Full screen and choosing the resolution

Mostly there (available): Alt+Return, and windowed, borderless and exclusive modes in `host_window`, with the
picture scaled. To do: remember the choice in the settings file and offer it in the menu.

## Medium

### 4. Minimum input lag

Measured with `tools/inputlag.py`: 4 or 5 frames (67 to 83 ms) from the button to the picture in the game alone,
with the host's reading and the monitor on top. Read from the ROM (see the main step in `CLAUDE.md`): the
buttons are read a frame before the logic that uses them, and the logic's result then waits two vertical blanks.

- Reading the buttons again right before the logic should save a frame, and looks cheap.
- Running the logic right before the copy to the screen, reordering the game's step, should save another.
- Zero is not possible. The logic runs at 30 Hz, so a button can wait for the next step, and the step has
  to run before it can show. The realistic target is 2 or 3 frames plus the host (inferred, not tried).

### 5. Better sound from the same music

Available: the framework has `mp2k_shadow`, which renders this game's kind of sound engine again at 65536 Hz
without its 8-bit limit, turned on with `[audio].shadow` or `GBARECOMP_AUDIO_SHADOW=1`. Measured: it recognizes
this ROM ("ARMED") but reports 0 driver ticks in our build, so it does not play yet. Finding out why comes
first. If the cause is small, this becomes easy.

### 6. Arcade life: one hit kills, then respawn

Known: life is at `actor+0xA8` (starts at 50, drops by 10), `0x0805DB08` applies damage, and the game has a
Mission Failed screen. To research: the player's death state, what ends the mission, how to bring the player
back in place with the blinking they already get after a hit, and how to show lives instead of the life bar.

### 7. Continues

Needs item 6. The game's Mission Failed screen may do most of it, since the mission can already be retried:
what it offers has to be checked, and a limit on continues added.

### 8. Selector of lives, difficulty and continues

Easy once items 6, 7 and 10 exist. The game already asks for difficulty in a new file.

### 9. Better colors

Two different jobs:

- A color adjustment of the whole picture, in the last step of the renderer: easy, and a good first try.
- Replacing specific palettes by catching when the game loads them: medium to program, and then long art
  work, which can go little by little.

### 10. Own menu: information, switches, audio, resolution, controls

A menu drawn by the port over the game, without touching the game's own screens. This covers "everything
configurable from the interface", and it grows with each feature. The framework has an optional interface
(`GBARECOMP_RUNTIME_UI`, with ImGui), which comes from a project that is not in our copy: check if it can be had,
or draw our own. Its in-game menu already has an "Enhanced audio" item, which is a good sign. `src/mods/cheats.cpp` already draws a
simple one for testing, with `g_ws_ui_pixel_provider` and its own font, so drawing our own is shown to work.

### 11. Replacing music tracks, with a switch between original and new

To research: where the game asks for a song, around the sound engine at `0x08071xxx`. The table of levels seems to
hold each level's song number at `+0x10` (read: 7 for Mission 1, 9 for Mission 2, 4 for bosses). Available:
`gba/mod_audio.h` plays a stream from a mod, but in mono at 65536 Hz, so stereo needs a change or another way
out. A decoder is also needed, such as stb_vorbis. The tracks themselves have to be provided.

## Hard

### 12. Real 60 frames per second

Measured: the screen already runs at a steady 60, but the logic at 30 (`tools/framechanges.py`), so half of the
frames repeat the one before. The game's own slowdowns are gone since 2026-11-02 (`src/mods/overclock.cpp`), so the 30
are steady too. Real motion at 60 means making up the frames in between:

- The camera, the far layers and every sprite all have to go together. Moving only the camera shook sprites by 7
  pixels each way in a fall, as this project measured in Mission 3.
- Each sprite on screen must be matched to its actor. Bodies keep their previous position (`+0x1C`, `+0x20`).
- Making up a frame between two steps adds lag, against item 4, unless it predicts the motion and is sometimes
  wrong. That choice is worth a switch.
- Running the logic itself at 60 does not look viable: speeds and timers are made for 30 (inferred).

### 13. Replacing the game's own menus

Base Camp, mission select and the rest are separate screens with their own logic and art, to be replaced one by
one. Item 10 covers most of the need, so this can be done only where it matters.

### 14. Better effects and sprites, uncompressed

A new sprite has to be recognized, by where the game takes its frame from in the ROM (the sprite drawers
are known, `CLAUDE.md` part 4), and drawn by the port in place of the GBA's tiles, with no limit of colors or memory.
That is new renderer work plus art for every frame. The framework's internal resolution does not help: it says
it adds no detail to sprites. Self-contained effects such as explosions are the place to start.

### 15. Two players: one Walter, the other Tyra, chosen before the level

The hardest by far. Known:

- The player's actor is fixed at `0x020048A0`, and 79 places in the ROM load that address (read), besides those
  that keep it in a pointer. Every enemy that looks for a target goes through something like this.
- The camera is made for it: `0x08008624` adds points to follow and keeps their minimum and maximum (read).
- Each player needs its own buttons. `data[1]` at `0x08013390` may be a controller index (a lead, not confirmed).
  The host holds only one controller today.
- It needs item 6 for each player, and a character choice before the level for both.
- Size reference: Mega Man X4's co-op on PSXRecomp is about 10,000 lines of mod and 10,000 of tests.

## Suggested order

Camera, then 1, 2 and 3 together, as a first release with the camera finished. Then 4 and 5, which are cheap and felt
at once; 6, 7, 10 and 8, which change how the game plays; 9 and 11 at any time, as they depend on nobody; and
last 12, 14, 13 and 15, each one a project of its own.
