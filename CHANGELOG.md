# Changelog

Every change to the port, newest first: what changes for whoever plays, why, and how it was checked.
"Measured" means with no window, through `tools/` or a recorded state. "Played" means by a person in a
real window. How things work is in `CLAUDE.md`. The git history starts with the state described by the
2026-11-02 entries below, so what came before its first commit is only told here.

## Known problems

- The tank in Mission 1 pops in at the right edge of the view. Its script places it just past the GBA's
  screen, and moving it further breaks the fight (it gets stuck behind a step in the ground).
- Animated or destroyed map cells do not show in the margins, only inside the original picture.
- A sprite part over 32 pixels tall that shows only at the very top or bottom of the view is not drawn,
  because the GBA's sprite position has too few bits to tell which of the two it is.
- Each enemy's own rules still use the original screen, so one in the margin may wait before acting.
- Seen so far: Missions 1 and 2. Missions 3 to 5 and Tyra have not been checked.

## 2026-11-02

### View fixes after playing Missions 1 and 2

- Fixed: the margins garbled for one frame in fast camera moves. They read the game's scroll at the start
  of a frame, and the game can write it just before the first line is drawn. They now read it while
  drawing. Measured in fast turns in Mission 1: 1 of 220 frames wrong before, 0 of 200 after.
- Fixed: bands of nothing at the bottom of the view, as in the forest zone of Mission 2 and in both
  bosses. A world is as tall as its tallest part: that zone is 288 pixels tall, but most of its art ends at
  176 or 192. The view now rises until its bottom edge meets the lowest art of the columns in view, and it
  can go above the top of the world, where the far layer still shows. Checked on recorded states.
- Fixed: the far layer ran out at the bottom when the camera was high, as on the log in Mission 2. It
  now reflects past its bottom too, as it already did past its top. Checked on recorded states.
- Added: art cut by the edge of the map goes on, by repeating its last row of cells. Upward for anything
  that touches the top of the world, such as tree trunks, and downward only for solid ground, as a
  repeated net or pile of logs looked wrong. Checked on recorded states.
- Fixed: an earthquake that takes the game's camera out of the world (seen at y -6 in a recording of
  Mission 2) could make the picture jump to the middle of the view. This comes from reading the code: the
  scene was not compared before and after.
- Changed: J fires and K jumps, swapped by the player in `keybinds.ini`.

### Keyboard controls

- Added: `keybinds.ini`, copied next to the exe by `tools/build.py`. W A S D move; L is the R button and
  U is the L button; Enter is Start and Right Shift is Select. A gamepad keeps working. Measured: every
  key reaches its button and the old keys do nothing.

### Camera: steady background and no invisible walls

- Fixed: the background moved on every jump. The view now stays still, since it has rows to spare, and it
  follows the ground gently when the player lands somewhere else. The far layer depends only on the view.
  Measured in a jump: the level layer moved 16 rows and the far layer 8, in opposite directions; now 0.
- Fixed: the player's invisible walls were the GBA's screen. They are now 16 pixels from the edges of the
  view. Measured at the level start and in the fights with the tank and the helicopter. Both reported by
  playing.
- Fixed: a seam in the far layer at the ends of a level, as its art ran out before the wider view did.

### Camera: sprites and what counts as on screen

- Added: sprites past the original edges on all four sides.
- Changed: objects appear 40 pixels further out, past the edge of the view, in the same place in the
  world; the player's shots and other effects last until the edge of the view. This changes the game a
  little: shots reach enemies in the margins. Played: stable through Missions 1 and 2.

### Camera: 320x224

- Added: the 320x224 view of the arcade games (`play_320x224.cmd`), with the real level on all four sides
  and the HUD anchored to the corner. Menus and small scenes keep the 240x160 picture, with black around
  it. `play.cmd` stays at 240x160.

### Build

- Added: game changes live in `src/mods/`, on an untouched recompiled base, and `tools/build.py` rebuilds
  only what changed: about 2 seconds for a change in a mod.

### Port

- Added: Metal Slug Advance (GBA) runs natively on PC with GBARecomp, from your own ROM and BIOS.
- Fixed: a crash with Left and Right held together, which a real D-pad cannot do: the game recurses
  until its stack overflows. Both directions are now released, as in mGBA. Checked by stepping the crash's
  own state and buttons.
