# Changelog

Every change to the port, newest first: what changes for whoever plays, why, and how it was checked.
"Measured" means with no window, through `tools/` or a recorded state. "Played" means by a person in a
real window. How things work is in `CLAUDE.md`. The git history starts with the state described by the
2026-11-02 entries below, so what came before its first commit is only told here.

## Known problems

- The tank in Mission 1 pops in at the right edge of the view. Its script places it just past the GBA's
  screen, on a ledge that ends 24 pixels further on. Moved along the ledge, it did not come in by itself.
- Some enemies placed by a script just past the GBA's screen still pop in at the sides of the view: where the ground
  does not go on out there, and types not measured yet. The list is in `CLAUDE.md`.
- Map cells changed by something other than the game's animated areas, such as destroyed walls, have not
  been checked in the margins.
- Each enemy's own rules still use the original screen, so one in the margin may wait before acting. In Mission 3, a warrior
  that retreats can wait half out of the view at its left edge until the player gets closer.
- Played so far: all the missions and the Dungeon, through the test menu, with Walter and Tyra, up to "Sprites at the bottom of the view", and the input lag. The player has not said about the rest of what came after that.

## 2026-11-03

### Less input lag

- Changed: a button reaches the picture much sooner. In the game alone it took 4 or 5 frames, and now 1 or 2, by moving where its step waits: the buttons are read right before the logic, and what it does shows at the next
  vertical blank, not two later. The game still runs one step every two frames, and it is the same game step by step. On the host, the controls are read right before running each frame, and not a frame earlier, which saves about 9 ms. All together, from reading the
  controls to seeing it goes from 67-84 ms to 7-24 ms, plus up to a frame for the next read and what the screen takes. It is `low_lag` in `settings.ini`. `play.cmd` keeps it off.
- Changed: the faster CPU goes from 4 to 8 times, so all of a step fits in the vertical blank. The game's speed does not change, and it runs at the same pace.
- Measured with no window: `tools/inputlag.py` in Mission 4 part 0 and the final battle, with fire, jump, grenade and walking, and timing a whole frame's phases in real time. 600 steps in 1200 frames in six scenes of all the missions, on and off, with and without the faster CPU. The picture changes on one
  kind of frame only. At 8 times, 1,798 to 1,800 of 1,800 steps fit in the vertical blank in the 10 parts measured. Walking all parts of Missions 1 to 5 and 10 rooms of the Dungeon, 62 in all, each walk ends where it did without the change, with no errors. Going to 101 parts with the test menu. The pause and its
  Continue, and the test menu, open for 6,000 frames, with the runtime's call stack the same after them, also in the windowed path for 8,000. From a blank save to Mission 1, also with everything off. A recording with it replays bit by bit from the middle, over 5,299 frames with pauses and the menu, and 4,699 with no faster CPU. From other segments a replay fails at once, in the final battle for one, and it does the same with `low_lag` off.
  Played: the player says the difference is very clear, and that it feels smooth.

### Settings file

- Added: `settings.ini`, next to `keybinds.ini`, with what can be turned on and off, and how the window starts: `view`, `overclock`, `low_lag`, `cheats`, `fullscreen` and `scale`. Change it and start the game again. Anything missing stays on, and what it does not understand goes to
  the log. `play.cmd` still starts the original game whatever it says. Measured with no window, with one that turns all off (240x160, as on the GBA), one that turns off one thing, and none at all.

### Pads

- Changed: all the pads connected work, and the one in use is the last one touched. Before, it was the first one found, which could be the wrong one. If it is unplugged, another one takes over, and one plugged in later works. The test menu says which one is in use.
- Added: a pad the game does not recognize can go in a `gamecontrollerdb.txt` next to `keybinds.ini`, in the format of the community's file. The log says its name and the code for its line.
- Measured with no window, with virtual pads: use, change, unplug, none left, plug in again, and a stick that does nothing without its line and works with it. Not tried with two real pads.

### Mission 2 part 1, the forest

- Changed: on the wooden platforms after the deep part, the view is at the height it takes later on, from when the player enters that stretch. It stayed 48 rows lower while the deep part was in view, which left the platforms ahead hanging over nothing. It was the player's request.
  Checked in pictures from the player's recording, on those platforms and walking back. The low ground of the deep part cannot get there: it ends at a wall before that stretch. Not played yet.

### Sprites at the bottom of the view

- Fixed: sprites just above the view showed at its bottom. This is what the player saw with the flame shot fired upward, and with enemies above the rocks in Mission 4 part 0. The GBA keeps
  8 bits of a sprite's Y, and the view with what sticks out of it takes more than those 256 rows, so the place had to be guessed. Now each part's whole Y is kept aside on its way to
  the GBA's sprite memory, as `CLAUDE.md` tells, and nothing is guessed.
- Fixed by the same change: sprites just below the view showed at its top, and parts 64 or more pixels tall were not drawn at the very top or bottom of the view, which was on the list of known problems.
- Measured with no window: from a new start, walking all the parts of Missions 1 to 5 and 10 rooms of the Dungeon, 62 in all, with `tools/rush.py`, the kept Y agreed with the GBA's 8 bits in every part
  of every step. The old guess was wrong in the place 926 times and hid 148 parts that had to show. In pictures, on the same inputs, firing the flame upward on the player's rocks and walking
  Mission 4 part 1, the frames that change are those with a stray part at an edge, such as a rocket at the bottom. A new game still reaches Mission 1, also with everything off. Speed goes from 213 to 211 frames per
  second in the same scene. Not played yet.
- Changed: Go to says DUNGEON for the last mission, the name the game gives it (read from the ROM). The player says it is the game's secret mission. How the game opens it was not researched.

### Test menu

- Added: a test menu, in levels. Select opens it (Right Shift on the keyboard, Back on the player's pad), with the game paused and dimmed.
  Up and Down choose a line, Left, Right or A change it, and Select, B or Start go back to the game. It has Invincible, Infinite grenades,
  Infinite ammo and Weapon, with the ten weapons the game's items give. The three options are the game's own debug options, left in the ROM, so
  they also cover vehicles (read from the ROM, not tried). `MSA_DISABLE=cheats` turns it off, and `play.cmd` keeps it off.
  Measured with no window: 900 frames under the final boss's lasers take the life from 50 to 0 with nothing on, and with it on the life stays at 50
  and the player is not even knocked back. Firing and 4 grenades take the count from 100 to 84 and from 10 to 6 with nothing on, and nothing with them on.
  The options last through rooms. Select does nothing in the game's own pause, and Start closes the menu without opening it. Not played yet.
- Added: Invincible also covers falling in a pit, which the game's option does not: the player goes back to the last ground they stood on.
  Measured by placing the player under the pit's line: back on the ground with it on, and dead with it off.
- The names of the weapons come from what each one looks like when fired. Super grenade is the least sure.
- Added: Hit boxes in the menu: red for what hits, green for what can be hit, yellow for what pushes. The game has this option too, but
  draws four corners, all alike, so here they are outlines. Checked in pictures, with the player, soldiers, the final boss and its lasers.
- Added: Go to in the menu, to jump to any part of the six missions: Left and Right change the part, L and R the mission, and A goes. The sixth is the 50
  rooms the developers call 6-xx, which come after Mission 5 in the ROM. Numbers are as in `play_320x224.cmd`, with the mission from 1. It asks the game as its
  ways out do, also from inside a vehicle. Measured by going through all 102 parts with it: each one loads, with the player in it.
  The exception is Mission 6 part 43, which starts over a pit, so the player falls and the game says Mission Failed. Part 13 of it takes the player back to part 11 by itself.
- Fixed: the menu made the game close after being open for about 17 seconds, in the first version of it. Each frame open left one call on the runtime's stack of calls,
  and it aborted when that filled up. This was in how all replaced functions return, but the others are called by something that returns and cleans up. Measured: the stack stays
  at 0 calls through 25 uses of each part of the menu, and with the menu open for 6,000 frames, where it grew by one each frame.

### The final battle, after playing it

- Changed: the final boss's lasers go by the view. Those it scatters bounced at the sides of the GBA's screen, and now bounce at the sides of the
  view. Those it sweeps to both sides went away just past those same sides, and now cross the whole view. Measured from the player's recording,
  with the sweeping ones turned on by hand: the first go from x -28 to 283, where they went from 13 to 234, and the second from -48 to 303, where they
  went from -16 to 255. Not played yet.
- Fixed: the blue layer at the back of the final battle slid on every jump, by up to 7 rows, as the far layers of other levels did before. Now it does
  not move at all, jumping or climbing, at the player's request. The steel and the floor still rise with the view when the player climbs
  the platforms, as the boss's eye is out of the view from below. Measured on a jump: 7 rows before, 0 in all frames now. Not played yet.
- Fixed: the same slide in the sky of the parachute room of Mission 5, the only other layer of this kind. It keeps its slow movement as the
  view goes down. Checked in pictures.
- Changed: the black band of the final battle is now avoided by where that layer sits, not by reflecting it.

## 2026-11-02

### After playing Missions 4 and 5

- Added: a faster CPU, so the game no longer slows down in busy scenes. The GBA's CPU ran out of time there. Now its
  instructions take a quarter of the time against the screen, the sound and the timers, which keep their real rate, so
  the game's speed stays the same. `MSA_DISABLE=overclock` turns it off, and `play.cmd` keeps the GBA's speed. Measured on the
  player's recording of Mission 4: a stretch that did 104 steps of the game's logic in 240 frames now does the normal
  120. Measured with a bench: it costs nothing, 966 frames per second against 911. Not played yet.
- Fixed: the view swung back and forth every 3 seconds in the air battle of Mission 5. The game moves that sky on its
  own and loops it, and the view took its position for the camera. Measured over the fight: the picture stays at
  the same place in the view, where it moved up to 40 pixels each way. Not played yet.
- Fixed: rooms narrower than the view still had the GBA's limits. This is what the final battle of Mission 5 showed: shots
  cut off before the top of the view and at its sides, invisible walls, and no way to walk off the end of a platform.
  Those rooms now follow the view in all of that. Walls are 16 pixels from the edges of the view, as everywhere else, and
  the player can walk on the reflection at the sides. The final battle also has walls of its own at the ends of the room,
  which the GBA's screen never got to, and those no longer count. Measured in that battle: the player walks from x -16 to x
  272, where the GBA allowed 24 to 232, and walks off the outer ends of the platforms on both sides, down to the floor. In
  the 288-wide rooms it goes from x 0 to the room's own walls, as the door at x 247 in most. Not played yet.
- Fixed: a black band at the bottom of the view in the final battle, with the camera at mid height, found while checking
  the above. The layer at the back of that room ran out at its own bottom. It now reflects there, as other far layers do.
  Checked on the same frames before and after: the band is gone, with no seam.
- Changed: soldiers and tanks that a fight's script placed just past the side of the GBA's screen appeared out of nowhere
  in the view. They now start past the side of the view and walk in, as far as the ground goes on out there. In narrow
  rooms they walk on the reflection the view shows. A tank only does this if it can get all the way out of view. Reported
  by playing, in two rooms of Mission 5: the second tank of one, which comes when the first dies (the first is already
  there when the room starts, as on the GBA), and the soldiers behind the shelf of the other. Checked in pictures: the tank
  comes in by the left edge, and the soldiers by the door at the right edge. Measured over 51 parts of the five missions with
  `tools/rush.py`: of 72 enemies placed like this, 60 were moved, and 53 of those are in view within a second. The other 7
  are tanks, in 2 seconds at most. Not played yet.

### Scenery that jumped for one frame

- Fixed: the whole picture jumped up or down for a single frame during some jumps, as on the ledge at the start of Mission
  3, reported by playing. When the game has a lot to do, as when the camera brings in new rows of the map, it writes
  the scroll just after the view was placed for that frame, so the picture was drawn with one and placed with the other.
  The view is now placed again on each of those writes. Measured on the player's recording, in the same jump: 5 frames
  were off by 4, 4, 1, 3 and 6 rows, and now none is. Not played yet.
- Still there: on those late frames, part of a torch in the margins can change a frame after the rest of it (739 pixels, once in that jump).

### A fight that could never end

- Fixed: the game got stuck in a fight in the waterfall part of Mission 3, with no enemies in sight, reported by
  playing. The wider view made objects appear 40 pixels earlier, so one soldier appeared past where the camera stops for
  that fight. The fight waits for its group of enemies to die, and that one was out of reach, waiting for the
  original screen to get to it. Caused by the wider view since its first version. Objects that count in a group now
  appear and leave as on the GBA. Checked from the player's recording: the same spot, which stayed locked, now
  starts its fight, ends it and goes on to the train boss.
- Added: `tools/rush.py`, which goes through a part finishing every enemy in view and reports any lock that never
  ends. Run on all parts of the five missions: none is held by anything out of reach. The one it flags, the air
  battle in Mission 5, is held by the boss, which is in view. Where it fell in water or a pit it did not get to the end.
  It walks only to the right, so it stays in rooms whose way out is on the left.

### Missions 4 and 5, checked with no window

All of this also applies to the other missions. Nobody has played Missions 4 and 5 with it yet: they were toured from
any part with a new testing shortcut, walking and fighting with the player kept alive, and each level was also seen whole
on a grid. Nothing crashed, and the fights seen ran as they should: the train in Mission 3, the airship in Mission 4, and
the big machine and the air battle in Mission 5. No tour reached the end of a mission.

- Fixed: bands of nothing at the end of corridors, as in the fortress of Mission 4. A world is as wide as its widest
  part, and the view went past where the original camera stopped. Each level has zones in the ROM saying where the
  camera can go, and the view now shows no more than that if it can. When a zone changes, the view glides there.
- Fixed: a black band of 24 rows under the floor in levels only 176 tall, which most of Mission 5 is. The floor now
  goes on down, as it already did in other places.
- Changed: rooms narrower than the view, common in Mission 5, showed the small 240x160 picture with black around it.
  They now fill the view, and reflect past their sides, which looks seamless on walls and floors. The player's walls there
  stay as in the original game, so the reflected sides cannot be walked on. This also reaches the small rooms of
  Missions 1, 3 and 4. The boat scene at the start of the game stays as it was: the reflection showed in its open
  landscape.
- Fixed: black pieces at the edges of the air battle in Mission 5, whose sky moves on its own. It now goes on.
- Fixed: soldiers and parachutists appeared in mid-air at the top of the view, as the warriors with feathers did in
  Mission 3. Their scripts place them just over the GBA's screen, which the view shows. Those seen falling now start
  higher, unless the game's map has a floor there, where they would stay out of reach. Measured in Missions 3, 4 and 5:
  none of 124 was born in that top band, and the parachutists now enter by the top edge. Enemies that pop in at the sides
  stay as they were.
- Fixed: water and other animated map areas changed in the margins a frame before the picture next to them.
  Measured: 13 of 60 in-between frames changed, by about 2,400 pixels, and now none does.
- Added: `play_320x224.cmd 3:0` goes straight to any part of the game, counting missions and parts from 0, whichever
  one is chosen in the menus (`MSA_WARP`). Also `tools/tour.py`, `tools/scan.py` and `tools/zones.py`.

### Gamepad controls

- Added: a `[gamepad]` section in `keybinds.ini`, to put any GBA button on any control of the pad, triggers and
  sticks included, with several controls per button. Change the file and start the game again: `play.cmd` and
  `play_320x224.cmd` now copy it next to the exe each time, so nothing needs a rebuild. A wrong name is reported
  in the console and ignored. Measured with a virtual pad, control by control: the shipped layout and a different
  one both reach the right buttons, and nothing else does. Not tried with a real pad.
- Added: the left stick moves too, as well as the D-pad.
- Noted: the triggers were already doing something nobody chose, from the framework: the left one goes back a
  second and the right one runs the game at 4x. They stay, now written in the file as `rewind` and `fast_forward`. A
  control given to a game button stops doing that. Measured: left trigger as L no longer rewinds.

### Shots, camera shake, water and enemies from the sky, after playing Mission 3

- Fixed: shots and grenades went through anything past the GBA's screen. The game finds what hits what
  with a grid that left out every box outside the original area around its camera. The grid now covers
  the whole view, so this also works the other way: enemies past the old area can hit the player. Measured
  on recorded states against the old code, with heights from the bottom of the GBA's screen, which is 160
  tall: breakable objects at 168, 175 and 190 take damage now and did not before; one held at -24 takes
  damage now and did not before, and held at 30, inside the old area, it takes damage in both.
- Fixed: the camera shook and moved abruptly in long falls, as on entering Mission 3. The view moved in
  rigid steps tied to the game's camera. It now speeds up and slows down on its own, and only moves on the
  frames where the game shows a new step of its logic, every other frame. Moving it in between shook
  sprites against the level, by 7 pixels in that fall (found while testing this change). Measured in that
  fall: steps of 2, 3, 6, 7, 10, 11 and 14 pixels at the start and 16, 11, 5, 2, 2, 1 at the end, and none
  of the 55 frames in between has a single changed pixel. Not played yet.
- Fixed: waterfalls and water were cut at the edge of the original picture. The game copies animated areas
  of the map only where its screen can show them, and the margins now apply them too. Measured with a map
  of the pixels that change over time: a vertical cut at the old edge before, none now.
- Changed: the warriors with feathers in Mission 3 start 64 pixels higher, above the view, so they fall
  in instead of appearing in the sky. Checked on a recorded state. Only this enemy was moved.
- Added: `tools/framechanges.py` and `tools/inputlag.py`, `ROADMAP.md` with the planned improvements.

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
