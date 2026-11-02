# Metal Slug Advance: PC port

Port of Metal Slug Advance (GBA) to PC with GBARecomp, with the goal of a better camera and two
players. Reply to the user in Spanish. Code, tools and config comments go in English.

## The ROM and BIOS

- `rom/MSA.gba`, the user's own dump: code `BSMP` (the `P` means Europe), revision 0, 8 MiB,
  SHA-1 `0719aee29b0da365e7ad52bb0ae9545bcd377152`. Every address here only fits this ROM.
- `bios/gba_bios.bin`, the user's own dump, SHA-1 `300c20df6731a33952ded8c436f7f186d25d3492`.
- Never share the ROM, the BIOS, `recomp/` or `recomp_cache/` (derived from them), or a build.
  `.gitignore` keeps them out.

## Build

No Visual Studio on this PC: `g++` and SDL2 come from MSYS2 (`C:\msys64\mingw64`), and CMake and
Ninja live in `tools/buildtools` (installed with `pip --target`, nothing system-wide). `gbarecomp/`
is the framework at `c1a5fda`, the same engine revision as the CLI in `tools/gbarecomp-cli-v0.4.1`,
with `patches/` applied (`git -C gbarecomp apply ../patches/*.patch` on a fresh clone).
`recomp/generated_bios` comes from the CLI's `_internal/gba_recompile-core.exe --bios`.

One command does everything and rebuilds only what changed:

```bash
python -I tools/build.py
```

Keep its parallel build low (4 jobs): the user works on this PC during builds. Generated code must
stay at `-O2`: its tail transfers only become jumps from there.

Keyboard controls, chosen by the user, live in `keybinds.ini`: WASD, K=A (jump), J=B (fire), L=R, U=L,
Enter=Start, Right Shift=Select. The game reads it from next to the exe at start, and `build.py` copies it
to `build/`, so changing it needs no recompile. To test bindings with no window or real keys, a temporary feature
can set `SDL_GetKeyboardState()` entries from its `frame()` and read `io().host_keyinput()`, running
with `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy` and `--window --frames N`.

## Documenting changes

The user wants every change documented. Each change that reaches the game gets an entry in `CHANGELOG.md`
in the same turn: what changes for whoever plays, why, and how it was checked, saying "measured" or
"played". Keep its "Known problems" current. Say so plainly when something only comes from reading the code.

This is a local git repository, branch `main`, with no remote. Commit only when the user asks, and never
push or publish unless they do. `.gitignore` must keep out everything derived from the game, including
states and recordings, so look at `git status` before any commit that adds files. Before publishing it needs
a README and a license decision: GBARecomp is PolyForm Noncommercial, and `patches/` derive from it.

## How to change the game

Never edit `recomp/generated`. Each game change is one file in `src/mods/`; `mods.h` documents the
API, and `MSA_DISABLE=name1,name2` turns features off at run time. What each kind of change costs:

| Change | Cost | Measured |
|---|---|---|
| A mod file in `src/mods/`, including new `before()` or `replace()` hooks on known functions | That file and a relink | 2.4 s |
| A new `[[mod_function_hook]]` or `[[thumb_alu_immediate_override]]` in `tools/reviewed.toml`, for a function outside the PUSH-LR list | One of 32 generated files | 23 s |
| A new `[[extra_func]]` (new code root) | All generated files | 3 min |
| A change to the framework | Whatever includes it | Varies |

Coverage misses can wait: the interpreter runs that code, so batch new `[[extra_func]]` entries.

- `msa::before(pc, fn)` works at the start of any generated block, with no declaration: `pc` must
  appear in `recomp/generated/symbol_map.cpp`. It sees and can change registers and memory, but the
  original code still runs. All hooks together cost under 5% speed.
- `msa::replace(id, pc, fn)` needs a guard, which every function in `game.toml` already has (5,074,
  those that start with `PUSH {.., LR}`). The framework allows 32 of these hooks at once
  (`kMaxFunctionHooks`), scanned linearly per guarded call.
- `gba::g_rom_read32_override` changes ROM data and literals in memory; `gba_ppu.h` has the `g_ws_*`
  drawing providers. `src/mods/mods.cpp` installs features after `run_game` clears those seams.
- Framework changes stay as diffs in `patches/`.

## Testing without disturbing the user

Do not open a window or send real keys without telling the user. Run it with no window and drive it
through the local debug port; `tools/dbg.py` documents its commands and saves screenshots:

```bash
GBARECOMP_SELFHEAL_RECOMPILE=0 GBARECOMP_COVERAGE_JSON=logs/coverage.json GBARECOMP_MISS_FRAG=logs/misses.toml.frag build/MetalSlugAdvanceRecomp.exe --config game.toml --tcp 19870
python -I tools/dbg.py 19870 logs/shots run:700 shot:title tap:START quit
```

Route to gameplay from a blank save: `run:820`, `tap:START`, `run:90`, `tap:START`, `run:120`, then
`tap:A` for the file, difficulty and soldier, the intro, then `tap:A` at Base Camp and at "Proceed?".
Base Camp ignores input for a while: `run:240` first, then `hold:DOWN:8 run:60` per step. Test with
`--save-path` so the user's `saves/` stays untouched. With `--tcp`, reloading was only tested after
`quit`; `runtime.cpp` also flushes periodically in windowed play, which was not tested.

`tools/walk.py` plays through a level keeping the player alive, `tools/actors.py` reports where actors
are born and die, `tools/jumpshift.py` measures how far the background moves in a jump, and
`tools/levelmap.py` prints a level's art from the ROM. When a change touches what counts as on screen, check
that boss fights still happen: an actor removed in the frame it is born shows up nowhere (see the tank).

To see what the user saw: every windowed session leaves a `.replay.state` per segment, every 600 frames, in
`build/diagnostics/replays/`. `savestate_load` takes them directly, so a session is an index of the game
that `walk.py` could never reach. The view's position is not in a state and moves 1 pixel per frame, so
after loading a state with the same world size, run about 100 frames before judging the picture.

Reproducing a crash: every windowed session leaves segments in `build/diagnostics/replays/`.
`gbarecomp/tools/replay_diagnostic.py check` works, but its `replay` passes `--no-launcher`, which
this launcher-less host rejects, so run it directly, from the last segment for a quick result:

```bash
GBARECOMP_DIAGNOSTICS=0 GBARECOMP_SELFHEAL_RECOMPILE=0 GBARECOMP_DIAGNOSTICS_DUMP_FRAMES=A-B build/MetalSlugAdvanceRecomp.exe --replay-diagnostic "<segment .replay as a Windows path>" --rom rom/MSA.gba --bios bios/gba_bios.bin --save-path "<temp .sav>" --config game.toml --no-window
```

Frame dumps land beside the segment as `*-frame-N.replay.state`; load them with the TCP command
`savestate_load`. `GBARECOMP_FORCE_INTERP=1` runs everything in the reference interpreter, so stepping
the same state and buttons in both modes separates a codegen bug from a game or input problem.
The saved call stack starts at offset 0xF0 of a state file (u32 depth, then u32 return addresses).
`tests/crash_left_right/` holds the case below: a state, the last segment and the crash log.

Coverage grows from play: entries the static build missed are written to the miss fragment, and go
into `tools/reviewed.toml` after review. RAM entries need a `[[code_copy]]`, found with
`tools/find_code_copy.py`. Self-heal compilation fails here (`g_runtime_resume_pc` is missing from
the overlay header at this engine revision), so keep `GBARECOMP_SELFHEAL_RECOMPILE=0`; the
interpreter still runs that code.

## What is known about the ROM

- Compiled code is in the first ~0x79800 bytes. In that span 78-89% of BL pairs land on a
  `PUSH {.., LR}`; from 0xA0000 on the rate is about 0%, so the rest is data.
- Save: 4 Kbit EEPROM (the runtime detected it from the game's requests; `EEPROM_V124` at 0x1DF650).
- Sound: m4a engine (inferred from its magic constant in the ROM). The entry at 0x03002740, copied
  from 0x0807137C, is probably its mixer and runs from IWRAM once per frame.
- Heavily callback-driven: about 3,000 ROM pointers land on function entries.
- Flow seen: logos, title, File Select, Difficulty, Soldier Select (Walter / Tyra), an intro on a
  boat, Base Camp (Mission, Card, Prisoner, Save, Quit), mission art, Mission 1 in the jungle.
  A save shows 5 stages, 100 cards and 100 prisoners.

Player code, read from the ROM (names are mine):

- Actor: `[actor+8]` is its current state function; `[actor+0xCC]` points to the player data.
- `0x08014410` is a player state. It calls `0x080134A8`, which returns 2 when `data[0x4D]` is not 0
  or 1 and bit 3 of `data[0x4A]` is set; it then flips `actor[0x27]` bit 0 (probably facing), clears
  that bit, and the state calls `0x080143D0`, which sets an animation, stores `0x08014411` in
  `[actor+8]` and calls it right away through `_call_via_r1` at `0x08073778`.
- Pressing Left and Right together makes that pair recurse without end: the guest stack runs down
  through IWRAM (SP reached 0x03004460), memory corrupts, and the game lands in the BIOS boot code.
  The original game does it too, in the reference interpreter as well; a real D-pad just cannot
  produce the input. `patches/0001-block-opposite-dpad.patch` releases both directions, like mGBA.
- `0x08013390` reads the buttons once per frame (flag `data[0x4B]` bit 7, cached in `data[0x54]`). It
  loads `data[1]` into r0 and calls `0x080031F8`, which ignores r0 and returns `0x030019B0`, read as
  the button state. Lead for two players, not confirmed: `data[1]` may be a controller index.
- The player's actor is fixed at `0x020048A0`, not in the pool below; its life is at `+0xA8`
  (`0x02004948`, starts at 50, seen dropping by 10), and its body at `0x0200491C`.

Actors: a pool of 128, 0xD0 bytes each, at `0x02004AE0`. A free one has state `0x080040A9`. `+4` type, `+8`
state function, `+0xC`/`+0x10` previous and next in the list, `+0x14` parent, `+0x27` flip bits,
`+0xA4` body, `+0xCC` data (0x80 bytes per actor from `0x02000640`). A body has `+0x14`/`+0x18` x and y
as 16.16 and `+0x1C`/`+0x20` the previous ones. `0x080041E0` creates an actor and `0x08004334` removes one.

Sprites and game state only changed on even frames in everything measured in Mission 1, so the game's
logic seems to run at 30 Hz. OAM use peaked at 44 of 128 there.

## Status

Runs natively. The user played it in a real window and it runs well; their one crash was the Left+Right
case above, fixed and checked by stepping the same state and buttons. Verified with no window: boot,
every menu above, Mission 1 movement, damage, the Mission Failed screen, and saving and reloading.
Not verified yet: the rest of the game and Tyra.

## Arcade camera (in progress)

Goal set by the user: 320x224, the resolution of the arcade Metal Slug, built in parts.
`MegaManZeroRecomp/src/mmz_extended_view.cpp` is the reference: it runs the game's own background
streamers at shifted positions, caching maps for the margins, and hooks spawn and OBJ clipping.

Parts, all in `src/mods/view.cpp` (`play_320x224.cmd` shows it, `play.cmd` stays at 240x160):

1. Done: the 320x224 surface. `view_geometry` sets the margins.
2. Done: real background on all four sides, read straight from the level data, simpler than the
   Mega Man Zero method because this game's maps are random access. `patches/0002-native-view-top.patch`
   adds `g_ws_native_view_top`: the canvas stays inside the world and the original picture slides
   inside the canvas. Background (parallax) layers wrap sideways and reflect above their art. Screens
   whose world is narrower than 320 (menus, title, the boat intro at 256x176) get black margins.
3. Done: the HUD (BG0) anchored to the canvas corner in levels.
4. Done: sprites past the original edges. The clip limits of the frame drawers are widened with
   `[[thumb_alu_immediate_override]]`, and the renderer decodes coordinates with the X and Y providers.
5. Done: objects appear past the canvas and the player's shots fly up to its edge, because the generic
   on-screen tests below follow the canvas. Each enemy's own tests still use the original screen.
6. Done: the player's walls follow the canvas, staying 16 pixels from its edges (live, Mission 1: the
   tank's fight, the helicopter's, the level start, where x 16 still has ground). See `0x0800E7F4` below.
7. Done: the canvas stays still in a jump. See below.

Known problems are listed in `CHANGELOG.md`. The user played Missions 1 and 2 at 320x224 and found it
stable; `tools/walk.py` cannot pass the climb at 384x1024, so use the states of those sessions.

Worlds seen, as width x height: Mission 1: 2416x240, 384x1024 (climb, no far layer), 1536x208, 496x176
(boss). Mission 2: 2560x640, 1984x288, 512x176 (a hidden room and the boss, which has 3 layers).

Vertical position of the canvas (`next_canvas_top`). The game's camera follows jumps: it rose 31 rows
in one, measured live. The canvas has 64 rows to spare, so it stays still and the original picture moves
inside it. It eases, 1 pixel per frame, towards keeping the player's feet at canvas row 160, where they
are when the game's camera has settled, using the ground they last stood on; a jump changes nothing. It
only jumps with the picture when the picture would leave it, as in a long fall. This position is state kept
by the mod, so it must not feed the game's logic: `logic_canvas` counts all 64 rows above and below the
picture as on screen.

A world is as tall as its tallest part, so the canvas also stays above the lowest art of the columns in
view (`column_art_bottom`). Mission 2's 1984x288 only reaches 288 in columns 42 to 67; the rest ends at 176
or 192, which left up to 48 empty rows. So the canvas can go above the top of the world, by up to 64 rows if
there is a far layer to show there. Print a level with `tools/levelmap.py <regions>`; the `[view]` lines of
the log give each layer's regions. The Mission 2 lists are `0x080982C0`, `0x080983E8`, `0x08098580`, `0x080984C0`.

Art at the edge of the map (`margin_tile`). Above the top of the world, and below the art of a column, the
last row of cells repeats if its art was cut by the edge. Above, it is enough that a pixel touches the
edge (`cell_edge_pixels`), since a shape drawn to end leaves that line empty: tree trunks go on. Below, the
whole line must be solid: ground goes on, while a net or logs do not, which matters while the canvas is
still moving towards its place. Below only applies if the art goes past the original picture, or it would
float under a gap the picture shows.

When the game writes its scroll registers: `0x0800092C`, called from `0x080003F8`, copies them from a
shadow at `0x03000210`, with no fixed moment. `frame()` runs when line 227 wraps to 0, and line 0 is drawn
960 cycles later. A write between those two made the margins disagree with the picture for one frame, so
`margin_tile` reads the registers while drawing (`g_io`). Far layers' `shift_x/y` still come from `frame()`:
they stay right within a pixel or two, since the scroll they add to is the live one.

Far layers (`place_far_layers`). The hardware scroll of a far layer comes from the game's camera. Added
to the picture's place in the canvas, it made the layer slide against the level: in a jump the level
moved 16 rows down and the far layer up to 8 rows up, in jerks. A far layer's place now depends only on
the canvas, drawn through `g_ws_bg_xy_provider` with `g_ws_bg_xy_provider_layers`. The game's formula,
at `0x08000B84`, is `camera * ratio / 256`, plus offsets the game can change (`+0x822` to `+0x828`). The
ratios are `(layer - screen) / (world - screen)`, so the layer's ends meet the world's: Mission 1's is
1088x176 in a 2416x240 world, for 99 and 51. A layer wider than the canvas uses that same formula with
320, or its art runs out and shows a seam at the ends of the level. A shorter one, as there in height,
uses the game's ratio as if the camera were centered in the canvas, and repeats. `tools/jumpshift.py`
measures this from screenshots: it must print 0 rows for both layers (also from
`logs/states/mission1_climb.state`, the start of the climb, which `walk.py` can make).

The game's camera (read from the ROM): `0x08008624(x, y, flags)` adds a point to follow, `0x080086B0` and
`0x0800879C` return how much to move in x and y to bring those points to the middle (`0x03002232`,
`0x03002234`), keeping them 44 pixels from the left, 196 from the right, 40 and 120 up from the bottom.
`0x08001A78` sets the layers with Y from the bottom, using the world's height in layer 0. `[actor+0x27]`
bit 7 is set while on the ground (live: all samples standing and walking, none in a jump).

What the game counts as on screen (read from the ROM, behavior checked live in Mission 1). World
coordinates for logic have **Y growing up**: `layer_y = world_height - 160 - camera_y`.

- `0x0800E7F4` applies an actor's velocity and keeps it inside a box from the camera, if `0x03004508` (x)
  and `0x030044E0` (y) are 0. The box is at `0x083CDB48`: 16, -16, 208, 168. These are the invisible
  walls. Only sideways limits changed. Inside a fight the player can now reach ground that the original
  never let them on: the walk in the tank's and the helicopter's fights showed nothing wrong.
- `0x0805B860(record)` decides if a map object appears: its spot must enter a box of 168x128 half-size
  around the middle of the screen, and not be inside one of 136x96. Objects used to be born 288 pixels
  right of the camera; the boxes now grow with the canvas, so they are born 328 right of it. Their
  position in the world is the same, they just exist earlier.
- `0x08008D98(actor, box)` is the screen plus 32 pixels (160 callers): shots, debris, effects. Most
  remove the actor when it is outside.
- `0x08008CA8` is the screen plus 240 or 160 pixels, already wider than the canvas: left alone.
- `0x0805C1AC(actor)` is the screen plus 64 pixels, for actors not coming back. It also removes the
  actors that start boss fights: leaving it at the old size made the tank fight vanish, silently.
- `0x0802A75C` and `0x0802A708(actor, x, y)` are the player's shots.
- State `0x0805C2E8` (object types 1 to 5 and 7) has its own limits, widened as immediates. State
  `0x0802F89C` has limits of 248 and 208 pixels, wide enough already.
- Not changed: `0x08007620`, an on-screen helper for some enemies, and about 200 reads of the camera
  with their own numbers, mostly enemy behavior. An enemy in the margin may wait for the old screen.

The level script (`[data+0xC]` of a script actor, Mission 1 at `0x083D3D18`): byte 0 opcode, byte 1
length. Opcode 8 is `0x0802EE08`, spawn: byte 3 flags, `+4` x and `+6` y as s16 in the world, `+8` type,
an index into the state table at `0x083D39C4`, then parameters copied to the new actor. A record that
locks the camera (type 0x6B, `0x0802F6C4`) starts a script when the camera is close, which spawns its
list with no box test. That is how the tank (type 0x4E, state `0x08057309`) appears, at world x 1020,
278 pixels right of the locked camera, with its body starting 39 pixels left of that. It shows at once in
the canvas. Moving it 40 pixels right breaks the fight: the ground drops at about x 1030, and the tank
gets stuck behind that step. So this stays until there is a better idea, such as easing the canvas
to the left during a lock.

The game's background engine (read from the ROM; checked: recomputing the visible cells from the
level data matched the game's shadow maps, 704 of 704 entries in both layers):

- Layers at `0x03002BB0`, 0x82C bytes each, up to 3: `+8/+0xA` position after parallax, `+4/+6` the
  previous one, `+0xC` id (hardware BG minus one, or -1), `+0x10` region list, `+0x14` map base,
  `+0x16` char base, `+0x1A` the 0x800-byte shadow map, `+0x81A/+0x81C` world size,
  `+0x81E/+0x820` parallax ratio (0x100 moves with the camera), `+0x822..+0x828` offsets.
- A region is 12 bytes: `x0,y0,x1,y1` (s16, in 16x16 cells), then a chunk pointer; a null chunk ends
  the list. A chunk has `+4` width in cells, `+8` a table of four u16 tile entries per cell, `+0xC`
  the cells: u16, palette in the top 4 bits and cell number in the low 12.
- `0x08000CF8` draws cells into the shadow, `0x080018D0` is `set_camera(x, y)` (stores it at
  `0x03000858`, computes each layer's position, streams new rows and columns, queues the upload),
  and `0x08001A78` is the same with Y measured from the bottom, called from `0x08008C00`.
- World sizes seen: title and menus 240x160, boat intro 256x176, Mission 1 2416x240 (BG1 cells
  x 0..150, y 6..14; BG2 cells x 0..67, y 0..10, parallax ratio 99/51).

Mission 1 video setup, read live: mode 0, DISPCNT 0x1740 (BG0, BG1, BG2, OBJ, 1D sprites). BG0 is
the HUD (map base 28, priority 0); BG1 the level (map base 30, priority 1); BG2 the far background
(map base 31, priority 2). All three are 256x256.

`tools/ana.py` disassembles the ROM and finds literal uses and callers. `logs/states/` holds saved
states to skip the route; load them with the TCP command `savestate_load`.

Not started: two players. `MegaManX4Recomp` is the reference for co-op.
