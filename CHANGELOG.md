# Changelog

Every change to the port, newest first: what changes for whoever plays, why, and how it was checked.
"Measured" means with no window, through `tools/` or a recorded state. "Played" means by a person in a
real window. How things work is in `CLAUDE.md`. The git history starts with the state described by the
2026-11-02 entries below, so what came before its first commit is only told here.

## Known problems

- Recordings: with the camera on, replaying from a middle segment fails at its first checkpoint, as this file and `CLAUDE.md` already say of some, and with the interface on also the last one, which matched without it (Mission 1, 3 segments, not looked into). Without `view`, `sprite_art` and `interface` all match.
- The tank in Mission 1 pops in at the right edge of the view. Its script places it just past the GBA's
  screen, on a ledge that ends 24 pixels further on. Moved along the ledge, it did not come in by itself.
- Some enemies placed by a script just past the GBA's screen still pop in at the sides of the view: where the ground
  does not go on out there, and types not measured yet. The list is in `CLAUDE.md`.
- Map cells changed by something other than the game's animated areas, such as destroyed walls, have not
  been checked in the margins.
- Each enemy's own rules still use the original screen, so one in the margin may wait before acting. In Mission 3, a warrior
  that retreats can wait half out of the view at its left edge until the player gets closer.
- Two players: around whoever the camera leaves out there are no enemies or objects, as the game only keeps them near the camera, and the shots it fires go away at once (measured in the climb of Mission 1). So it is safe there, and it cannot do much either. Enemies that were close to it when it was left out keep going, and do not look at it.
- Two players: where the way goes down, who drops ahead is the one left out, and if the other one does not follow within the 8 seconds, it is brought back up. Set by the player's choice below, and not met in play so far as they have said. `come_down` at 0 leaves it to its Start.
- Played so far: all the missions and the Dungeon, through the test menu, with Walter and Tyra, up to "Sprites at the bottom of the view", the input lag, the grenades' explosions, the fire bomb and the recolored helicopter, tanks, swimmer and mine, which they approved, and the camera for two with its bubble, which they said works very well. The player has not said about the rest of what came after that.

## 2026-11-05

### The camera stays with who did not fall, and Tyra's own fall and drop

- Changed, the player's choice after playing the entry below, where how the camera chose looked odd at times: when they do not fit, the camera stays with the higher one, and not with the last that changed height. Who climbs keeps it, and who falls never takes it, also on landing. That one is in the bubble, and walks back, or its Start or the 8 seconds bring it up to the other one.
- New, the player's sheets: `tyra muerte.png` for Tyra's fall when shot, 18 frames, and `tyra animacion de reaparicion.png` for her drop from the sky, 7. They go as they come, in her colors from `palettes.txt`, with their own white. Before, hers were Walter's shapes with her colors. Without those files that still goes.
- New: the second one has the fall of these sheets too, as the first one, so Tyra as the second player shows it, and so does Walter if he is the second one. It had the game's own frames. As for the first one, a knife or a death in the air keep the game's own, and the frames play over its 48 steps while it goes back 45 pixels, as Walter's. That table of how far back is by eye for Walter's 19 frames, and Tyra's 18 use it as it is.
- Measured with no window, in pictures, a frame of the sheet every 2 steps. Tyra as the second player and as the first one, with Walter as the other: on the ground the fall and then the drop with her `P2` or `P1`, and Walter as the first one as before. A death in the air: the game's frames, also on landing. Beside a soldier until its knife hit her, by class 2 in the log: the game's frames.
- Measured in the climb of Mission 1, each with either player. Both on the floor at y 240, and one walks off into a drop to y 48: it is the one left out at 172 rows, the camera dips with both in view, and goes back to y 184, with the other one, and stays there on landing. At step 240 the one left out comes up beside the other one. The one with the camera falling past the one left out: together while they fit, and then that one is left out. The Starts and the pause on the windowed path, with the keys and a virtual pad, and a trace through the tabs of the options, 7,406 frames, ended well. Not played.

### Two players: a camera for both, a bubble and a way down

The player chose this from what is in `ROADMAP.md`, 15: the camera follows both while they fit, a bubble shows the one who does not, and that one can walk back or drop down to the other.

- New: while both fit on the screen, the camera goes by both, also up and down. Before, up and down it only followed the first one, and the second one could stay out of view for good. They fit up to 160 rows apart, with the feet of the higher one at least 48 rows from the top of the view, and sideways up to 288 pixels, as the walls already had it.
- New: when they do not fit, the camera stays with the last one that changed height, the one that climbed or the one that fell, and the other one is left out, with no walls. Who is still falling does not take the camera until it lands, so a fall into a pit does not shake the view. Nobody looks at the one left out, so enemies go for the other one.
- New: the one left out shows in a bubble at the edge of the view on its side, with the ground it is on, what it is doing, and its `P1` or `P2` on top. It also shows a tank if that is what it rides, and the far layers of the level behind it. It only draws on top: `bubble` in `settings.ini` and "Bubble" in the options, which change at once, turn it off and the rest goes on the same. It also shows anyone out of the view for a moment.
- New: the one left out can walk back, which counts as soon as they fit again with 16 rows or pixels to spare. Or it comes down from the sky beside the other one, with no life lost and with what it carries, with its Start, which then does not pause, or after 8 seconds of not getting closer. `come_down` in `[two_players]` and "Comes down after" in the options change those seconds, and 0 leaves it only for its Start. Not while it rides: it has to get out first.
- New, the player's picture: `P2` over the second one's head when it comes in or comes back, as the first one has `P1`.
- Fixed, found measuring this. With the first one out of lives the camera's zones still went by where that one had stood, so the camera could not go where the second one was, in levels with several zones: the second one had inherited the mark of not being in play. With both playing, the camera can now go where the zone of either one lets it.
- Changed: who dies far from the other one comes back beside that one, and not on its own last floor if the view still had it for a moment. The first one lying dead no longer pulls the camera, as the second one already did not.
- Measured with no window, in the climb of Mission 1 part 5 (floors at y 48, 192, 240...), and each with either player: 144 rows apart, both in the picture and nobody left out. 192 rows, the one that climbed has the camera and the bubble shows the other one. Its Start, down in 2 frames with no pause. The time, at step 240 of not getting closer. On the floor 48 rows from the other one, together again. Weapon 5, 33 grenades and 123 of ammo stay after coming down, with the gun in the picture. The one left out walks 180 pixels past where the walls would stop it. Falling from y 400 to y 48: left out at 168 rows, and the camera goes to it on landing. Death of the one left out and of the one with the camera: the camera stays with the living, and it comes back beside that one, a life less.
- Measured too. On a tank in Mission 1 part 1, left out by the other one going 400 pixels off: the bubble shows the tank, and nothing brings it down in 359 steps. Mission 2 part 1, with the first one out of lives and the second one deep: zone `083DF26C` and camera y 0, where it stayed at 104 before. With both playing there, on floors 144 rows apart: a box of x 24 to 860 and y 0 to 128, of both zones, and both in the picture. The bubble over the far layer of Mission 2 part 0. A change of part with one left out, by the test menu's way: both in the next part. The mission's end with one left out: it ends and goes to the camp. A way out with one left out, which no room really has, as ways out are all in rooms 176 tall, so forced by holding the other one up in a test: that one drops beside it first, and they leave.
- Fixed, found measuring this, with one player too: after dying out of the view, as in a pit, the camera no longer followed the soldier that came back, as the game stops counting it on such a death and only gives that back on a way in. Measured in Mission 2 part 1, in a fall past x 1088 and with the player then walking left: the camera stayed at x 280 before, and goes with it to x 152 now.
- Measured on the windowed path, with no window, the keys for the first one and a virtual Xbox pad for the second, in the climb of Mission 1. The first one left out: its Start brings it down and the game is not paused. The second one left out: the same on the pad, after walking down there. With nobody left out, the pad's Start pauses and B goes back to play. Not played: how it feels is the player's to say.

### The tank with two players

- Fixed, the player's report, with a picture: when the second one got in a tank, the first one stayed half drawn, with the dust of getting in at its feet, until its picture changed by moving. The picture of a soldier getting in is an actor of its own, which always loads its frames at the first one's place in video memory, and so went over it. It now goes at the second one's. That was also what looked odd in the second one getting in, as the frames of each went over the other's. The other kind of vehicle whose code does the same goes the same way, from reading the ROM: not tried, as no recording has one.
- Fixed, the player's report: the second one did not die when a tank blew up with it inside, and only the first one did. It now costs it a life as well, with its fall, and it comes back from the sky. If it jumps out in time, nothing happens to it.
- Measured with no window. Frame by frame, Walter stays as he was while Tyra gets in, and she goes as he does with her own colors, in pictures. The tank with no life, in Mission 1 part 1: the second one staying in goes from `2UP=2` to 1 and comes back, the first one as before, and the second one jumping out stays at 2. Not played.
- Added to the known problems: up and down the view only follows the first one. Measured in the climb of Mission 1: with the first one at y 736 and the second one left at y 48, or the other way round, the one left stays out of view for good, and nothing happens to it. Sideways they stop at 288 pixels apart, by the walls, with the camera between them.

### The gun is for whoever touches it

- Changed, the player's answer: the heavy machine gun that a soldier out of lives leaves is an item like any other. Whoever touches it takes it, and loses what it carried, so with both side by side the other one takes it as soon as it can be touched. It was kept for who left it, as the entry below says.
- So there is one for each death. Who comes back by Start lands on it if it is still there, and if someone took it, it comes back with the pistol, with the same second and a half of blinking. This second part is my reading of that answer, not the player's words. If the gun went with the view, or it could leave none, as in a part with no floor to go by, one still lands with it. That one alone is only for who comes back: it comes down beside the other one, who would take it first, with that one still in the air.
- Fixed, found measuring this. A gun went beside the other one, away from where the soldier fell, if that place was in view but less than 16 pixels from its sides, where someone can well be: a death at x 60, with the view from x 48, left it at x 180, in the other one's hands. It now goes by all of the view. Who comes back no longer lands on a gun that lies out of view, which pulled the camera back for it: that one counts as gone with the view. And who comes back beside the other one now lands ahead of where that one looks: on its right, in Mission 5 part 2, it touched the way out they had come in by, and sent them both out.
- Measured with no window, with `lives = 1`. Side by side, at 20 pixels: the other one has the heavy machine gun and 100 of ammo as soon as the first one is out, its word says taken, and the first one's Start lands it with the pistol, for both players. Apart, nobody touches it, and its Start lands it on it and takes it, for both. One player walking over the other one's on purpose takes it, and the other comes back with the pistol. With the view gone on, the word says gone, a new one lands beside the other one, and the other one keeps its pistol while who comes back takes it, for both. The countdown's end, both out with each one's Start, Mission Failed and its continue, a way out, and the mission's end went as before, with what comes from this: a gun taken at the start is gone in them too.
- Measured on the windowed path, with no window, the keys for the first one and a virtual Xbox pad for the second: the same turns with the gun taken each time, and a trace through the tabs of the options ended as before, 7,250 frames. Not played.

## 2026-11-04

### Who runs out of lives stays out while the other plays

- Changed, the player's request, with two pictures of the arcade: the mission goes on while one of the two is playing, and the continue no longer gets in the way. Who runs out of lives, the first one or the second one, has `CONTINUE? 9` in its place of the HUD, on its side, in the tall letters of `letras.png`, counting to 0 a second at a time. The first one's own HUD is not shown meanwhile. After that it is `PRESS START`, blinking, and either way its Start brings it back, with `arcade.lives` again. The two take from the same `arcade.continues`, and with none left the sign says `GAME OVER` and its Start is the pause, as always. The second one's Start still pauses.
- Added, the player's request: a heavy machine gun, the game's own H, drops where the soldier died, or if it fell in a pit, on the last floor it stood on. It lies there as long as the countdown lasts, blinks for its last 36 steps and goes, the game's own way of ending an item. Who comes back by Start during the countdown drops from the sky onto it and takes it on landing, with the arcade's second and a half of blinking (45 steps), in place of the 3 seconds of coming back from a life. If it is no longer in view, a new one lands with them. After the countdown there is no gun: in the player's second picture it is gone when `PRESS START` shows (inferred from that picture). Alone, or with both out, the Start of the whole screen's continue also lands on one.
- Decided here, to see once played: only who left that gun can take it. With both side by side, the other one took it at once, and lost the weapon it carried. In the arcade it may be any item (not known). The player chose that the next day: see 2026-11-05.
- If both are out, the whole screen's continue comes as it always did, with the game stopped, and either one's Start goes on, with the other one out. If it runs out, or there are no continues, Mission Failed. A new mission, or the game's own continue after Mission Failed, has both back with their lives, by themselves.
- Changed: the second one now comes back as the first one does, dropping from the sky where it was, and not beside the first one, and it comes in that way with its first Start too. Who comes back in a place the view no longer has lands beside the other one, which is a place that can be reached. At a change of part it comes in standing beside the first one, as before.
- Fixed, found on the way, and it had been so since the second one exists: the game restarted by itself. It copied the first one's actor, also the word that says how large its data is, and the first one's is larger. When that actor of the pool left, the game cleared that much, over the data of the next actor, which could be anything, and in Mission 5 part 2 a soldier leaving wiped the second one's and took the game to the BIOS. Found by logging every block of code before the restart. Measured: with the second one in that room for 600 frames it no longer restarts, and it did in all 3 tries before.
- Fixed: at the start of a room the second one came in behind the first one, on the way out they had just come in by, and touching it sent them both back at once (seen in Mission 5 part 3). It now comes in ahead of where the first one looks, or behind if the view does not have that place. It also could come in off the view, at the left of Mission 1 part 0.
- Fixed: falling in a pit did not cost the second one a life, as the game takes that actor away with no death to look at. It does now, and it comes back where it last stood.
- Measured with no window, with `lives = 1` in a copy of `settings.ini`: the first one out, with its sign and the gun at 40,56, the second one walking on with the camera following it, its Start landing it on the gun with the heavy machine gun and 100 of ammo, safe for 45 steps. The same for the second one on the right. The countdown to its end, with the gun gone on the same step, and its Start with no gun. A life of the second one, where it was. Both out, each one's Start, and letting it run out, to Mission Failed and the game's continue. No continues, with `GAME OVER`. A way out with the first one out, which stays out in the next room, and its Start there. The mission's end with the first one out, with no sign over the big letters, and both in the next mission. Alone in the climb of Mission 1, the camera goes up and down with the second one (y 48, 240, 576 for camera 8, 184, 520). All in pictures too. Items, tank, prisoner and way out went as before.
- Measured on the windowed path, with no window, the keys for the first one and a virtual Xbox pad for the second: all of the above, the pad's Start pausing with the first one out and the keys' Start bringing it back. A trace through the tabs of the options ended as before, 7,250 frames.
- Not played. Not done: the second one's fall when shot is the game's, not the sheet's, and it has no `P2` over its head, as there is no picture for one. A real air battle with two was not tried, as going there with no plane is not the way the game goes there: with a way in that does not fit, the player falls and stays dying, also alone. Saved states bring who is out, but not how many lives and continues are left, as with the first one so far.

### The boat scene with the player's art

- Fixed: `art/scenery/level_04_layer_1.png`, the back of the boat scene, was read and never drawn, though the log said it loaded. That scene stayed at 240x160 with black around it, as its landscape showed the reflection at its sides, and art only goes on where the wide view does. Now a picture for either of its two layers opens the scene to 320x224, as any other room, and with none, or with `scenery` off, it is as it was. The player's picture has sky over the world, so the canvas goes up to show it and ends where the sea ends: at first, centered, it repeated the last 24 rows of sand under the world, and that showed.
- Measured with no window, in pictures, from a new file through the whole scene: the player's palms, cloud and sky, the boat coming in from the left edge, the soldiers, and no seam at the bottom, then Base Camp. With `scenery` off, 240x160 and black. The sea and sand in front are the game's layer 0, reflected past its sides, as no picture was left for it: a picture of that layer would take that away.

### The second player plays the game

- Changed, the player's request: its HUD is the first one's as it is, with the picture on the left and the same order, not mirrored. It is as far from the right edge as the first one is from the left, 7 pixels drawn at each side (measured in a picture), and goes by the same `hud.left`, `hud.down` and `hud.panel_down`. `2UP=n` and the bar go as the first one's: orange in a vehicle, and empty on foot with the arcade's rules. `PUSH START` is there until someone comes in.
- Fixed, the player's report: the second one walked over what lies on the ground and took nothing. Every item only looks at the box of the first one, so now it looks at the second one's too, in the place the game keeps for it and never uses. What it gives goes to who touched it, and if both do, to the first one.
- Measured with no window, with a prisoner's gift from one saved state, changing its kind: 17 kinds, the same for each player and only for that one, among them the heavy machine gun, shotgun, rocket launcher, flame shot, laser and iron lizard, grenades, fire bombs and food (life from 20 to 30, 35 and 40). Also with the first one nearer sideways and in the air above, where it still goes to the one that touches it. Nobody near, and nothing happens. In a vehicle it goes by the vehicle's box, as for the first one: from reading the ROM, not tried.
- Added: vehicles. It gets in a tank by landing on it, as the first one does, drives it, fires it and gets out. Each one has its own vehicle in its own record. Measured: `veh 4AE0`, from x 132 to 173 with its keys, out with down and jump, and the tank goes back to free. Its own life bar and `CANNON` on its HUD, seen in pictures.
- Added: prisoners see it, by the game's own helpers for two players, which only answered for one, and so do some enemies. Measured: it frees one, gets saluted and takes what it drops.
- Added: ways out and the end of a mission. If it touches a way out, both walk there on their own and leave, as with the first one (measured in Mission 5 part 3). The end of a mission takes the controls from both, and the next mission has both in it (measured from Mission 1 to Mission 2).
- Added: what it carries stays from part to part, as the first one's does, and starts anew when the first one's does, at a new mission. Measured: the heavy machine gun, 7 grenades and 150 of ammo through a way out and through going to a part, and the pistol and 10 grenades in the next mission. At first it came back from a way out with no grenades and no ammo, as the game clears the data of the pool before that actor leaves: now it is kept only while the level plays.
- Added: lives, as many as `arcade.lives`, with the arcade's rules. One hit, and when it runs out it stays out until its Start, with the mission going on. Measured: 2, 1, 0, out, and back with 2. The first one still ended the mission when it ran out, until the entry above. Off the arcade's rules, it comes back as it always did.
- Measured on the windowed path, with no window and a virtual Xbox pad: joining with its Start, walking, jumping, firing, the pause for both and back to play, with the first one on the keys.
- The player has played it and asked for the two changes above. Vehicles, ways out, lives and the rest were not played yet, as far as they have said.
- Not done: a recording keeps only the first one's buttons, so one with a second player will not reproduce. The test menu's invincible does not save the second one from a pit. Joining during the boat scene works: it runs off the boat with the others (seen in pictures).

### Tabs in the options

- Changed, the player's request: the options are in tabs, CONTROLS, GAMEPLAY, VIDEO, AUDIO and SYSTEM, changed with L and R, whose buttons show at the sides of the title. `menu_prev` and `menu_next` in `keybinds.ini` say which they are in the menus, U and L on the keys and the shoulder buttons on a pad (`patches/0010-menu-tabs.patch`). "Mejoras" went into VIDEO, AUDIO and SYSTEM, by what each one changes.
- Measured with no window, on the windowed path: each tab in pictures with the keys and with a virtual pad, going round at both ends. A trace of keys went through all the tabs 6 times with play between them, 90 changes of what says NOW: it ended well, 7,230 frames, every feature as it began and the numbers where they should be, in a copy of `settings.ini`. All the patches apply on a fresh clone and give these same files.

### A test of two players

- Added: `two_players` in `settings.ini` and in the options, off as it comes. A second soldier joins with Start on another control, as in the arcade: the second pad connected, or with one pad that one, and then the first player has the keyboard. `[player2]` in `keybinds.ini` is a second set of keys (arrows, `.` jumps, `,` fires, `/` grenade, Right Ctrl Start). `Second soldier` in the options chooses Tyra, as it comes, or a copy of Walter. It walks, jumps, fires, throws grenades, takes hits and dies with the game's own code for a player, on its own tiles and buttons. Enemies look at whichever is nearer, and the camera follows both sideways. Either one's Start pauses. Turned off from the options, the second one leaves.
- Measured with no window, in pictures and reading memory: joining beside the first one with the first one standing still, as Walter and as Tyra in her colors, walking, jumping, a shot and a grenade with its explosion, a hit from a soldier (50 to 40), dying and coming back beside the first one, and going on after a change of part. The camera moved with only the second one walking (from 24 to 40). On the windowed path with real keyboard state and a virtual pad: the pad moves the second one and the keyboard the first one, the pad's Start pauses and its BACK goes on, and the second set of keys works. Not played, and not tried with two real pads.
- Not done, and to decide after trying it: the second one has no HUD. It has the game's life, 50, and comes back at once, with no lives and no arcade rules. Each new part it starts again with a pistol. Only the first one rides vehicles, goes through the ways out, and ends a mission. A recording keeps only the first one's buttons, so one with a second player will not reproduce.

### Sound effects no longer cut each other

- Added: `more_sounds` in `settings.ini` and in the options, on as it comes. The limit was not the voices: the game has 4 players for effects, each with one song at a time, and a new one cuts what that player was saying, as an explosion cuts the one before. Now a sound that would cut something still heard goes to a free player of 12 more. A gun's own sound again still cuts itself, wherever it is sounding, as it is made to, or a machine gun takes all the voices. The mixer no longer leaves out its last voices when it runs late.
- Measured over a minute of walking, firing the heavy machine gun and throwing grenades without stop, in 3 parts: sounds cut while still heard, leaving out a gun's own, went from 126 to 0 in Mission 1, from 59 to 0 in Mission 4 and from 77 to 0 in the final battle, with up to 9 at once on the extra players. No note of an effect was lost in those runs. The pause stops all 12 and lets them go on, and a saved state from before they existed opens them when it loads. Recordings with the new camera off reproduce bit by bit with it on, in all of 3 segments of 1,839, 1,239 and 639 frames. Not heard: nobody has played it.
- What is left: the engine has 12 voices in all, and when they run out the music gives way first. In that minute of fire, 47 notes of the music were taken and 48 did not start in Mission 1, against none before, 0 in Mission 4, and 13 and 22 in the final battle. Going over 12 means moving the mixer's buffer, which three places of the code have fixed. To do if the music is heard to thin out.

### Icons for each pad, and changing the controls

- Added: the menus show the buttons as the pad in use has them, in new pixel art: Xbox, PlayStation or Switch, or the keyboard's keys with their names. They follow what was touched last, and `Button icons` in the options can fix them. They are in the title, the pause, the options, File Select, Base Camp, Soldier Select, Mission Failed, and beside `PUSH START` in the continue. The one question where the game names its buttons, "A Button : Delete, B Button : Cancel", shows them this way too. What they show is what is bound at that moment. `tools/button_icons.py` draws them, and `art/sprites/botones.png` can be painted over.
- Added: `CONTROLS` at the top of the options, from File Select and from the pause: jump, fire and grenade, on the pad in use or on the keyboard. A on a line, then the new button or key. If another button has it, the two swap. Directions, Start, Select and the keys the host uses (Escape, F1 to F12, Tab, F, 1 and 2) are not taken, and after 5 seconds it leaves things as they were. It changes at once and goes into `keybinds.ini`. `Default controls` puts them back. A trigger given to a button stops being the rewind or the 4x speed until it is free again.
- Changed: OK and BACK in the menus are apart from jump and fire, and stay where they are when those change. On a pad they are A and B, so BACK moves from X, where fire is, to B, and on the keyboard K and J. That goes for all the game's menus, the pause and the options. `Menu OK` and `Menu BACK` under `CONTROLS` change them, on the pad and the keyboard, and they swap if the other one has it. They go in `keybinds.ini` as `menu_ok` and `menu_back`. In a level, except the pause, those buttons are what the controls say. The test menu goes on with the game's buttons, as it needs L and R.
- Changed: OPTIONS in File Select has nothing under it, and A goes straight to the options menu. Auto fire is only there, among `CONTROLS`, and it is saved in `settings.ini`, where the game forgot it at each start. LEFT and RIGHT on that row no longer change it unseen.
- Fixed: leaving the pause with A made the player jump, as the game took the button still held as new. Now it waits until it is let go. It came with the pause of this skin.
- Measured with no window, on the windowed path, with real keyboard state and virtual pads with the vendor and product of an Xbox 360 pad, a DualShock 4 and a Switch Pro: each one's icons in pictures of every screen named above. Jump moved to Space: KEYINPUT's bit goes with Space and not with K, and with it the player jumps in a level, in the same session, after changing it from the pause. With fire moved too, Space and H do nothing in a menu and K and J do nothing in play. On a pad, B closes the pause with no grenade thrown, X does nothing in a menu, and in play A jumps, X fires and B throws. Pausing with B still held does not close the pause until it is let go and pressed again. With jump on B and grenade on A, those two still are BACK and OK in the menus, and do their new things in play. `menu_ok` and `menu_back` read from a copy of the file. A swap between jump and fire. Keys it must not take, and the 5 seconds, leave all as it was. `Default controls` from a swap. Holding RT for 240 frames: 1033 ms free, 4018 ms on grenade, 1029 ms free again. From a copy of the exe, both `keybinds.ini` get only the lines that changed and the next start reads them, with the real file untouched. Auto fire, holding fire for 180 frames: 2 actors born off and 23 on, and it comes back from the file on a new start. 72 changes in 6 rounds with play between them on the windowed path ended well. All the patches apply on a new clone and give these same files. Not played, and not tried with a real pad: the Switch's letters come from reading SDL's header.
- Not done: the rewind and speed keys, and L, Start and Select, have no line in the options: `keybinds.ini` has them. The game's own art with buttons, as How to Play, stays as it is. The arcade's `PUSH START` keeps its word, with the icon beside it.

### A new skin for the menus, and the options menu

- Added: `interface` in `settings.ini`. The menus at 320x224 in the Neo Geo's letters, from the player's `art/sprites/letras.png`, with the game's logic underneath: File Select with Difficulty, Delete and Copy and what a file has in it, Base Camp with its cards, a card's own screen, prisoners, saving, quitting and "Proceed?", Soldier Select and the title with a new back, and Mission Failed's two choices. No art of its own yet at the back: a plain one, as the player said not to worry about that for now. The texts are in English, as the game's are. Off, the game's own menus and pause.
- Added: the pause, in the middle of the screen, with Continue, Options and Back to camp.
- Added: the options menu, from the pause and from Options in File Select, with all that `settings.ini` has. Each line says when it changes: NOW, NEXT for the next mission, RESTART. What it changes is saved in `settings.ini`, which keeps its comments and the rest of its lines.
- Changed: `overclock`, `low_lag`, `cheats`, `better_sound`, `scenery`, `sprite_art`, `tank_steps` and `arcade_life` can change as the game runs. With `cheats` off, what its menu had turned on goes off.
- Measured with no window, in pictures and reading memory: every screen named above, a file saved and read, deleting and copying, the pause holds the logic (0 steps in 30 frames) and lets go (30 in 60), Back to camp, Mission Failed and its Continue, a file with all the cards and prisoners written in memory, and the changes in `CLAUDE.md`, "The interface". On the windowed path, with no window and keys from a trace, 48 changes in 6 rounds with play between them ended well. The rule cases of the arcade, again on this build: pit, tank, and the continues down to Mission Failed. Not played.
- Not done: the map, the mission's start, "You got a card" and the mission's end stay as the game has them. Soldier Select keeps its art in the middle. The window's mode and size say RESTART, as they only go in as arguments, and Alt+Return goes on changing the mode at once.

### After the player played the arcade rules

- The player played all of it and found it right, and the times natural, so they stay. Two things to change, done:
- Changed: the fall from the player's sheet is only for what is not a knife, on the ground. A knife has the game's own death, and the air its own, as the player made the sheet for projectiles. Measured with no window, reading the class of each attack from the log: in Mission 1 part 0 and the Dungeon's part 0 a knife, class 2, plays the game's frames, in place; class 9 in the Dungeon's part 0 plays the sheet; a death written in the middle of a jump plays the game's air frames, and then its frames on the ground; staying in the tank, the same.
- Fixed: `IN` over MISSION COMPLETE, with a tank left free. No signs while the mission's end plays. Seen with the state of the player's recording where it happened, in Mission 1 part 2.
- Added: a line in the log with the class of what kills: `[msa] arcade: hit by class`.
- Measured for the new interface: `ROADMAP.md`, item 10.
- The windowed path, with no window and keys from a trace, ran 9000 frames with 5 comebacks and ended well.

### The arcade's look for lives, continue, the fall and the drop

- Changed: lives are a number, `1UP=2` in place of the word LIFE, in the HUD's own layer, as the arcade's: those left after this one. The bar is empty on foot, also as the arcade's, and riding it has the vehicle's life, in the game's orange. `U`, `P` and `=` are drawn from the player's picture, in the colors of the HUD's digits, and the HUD's own digits serve for the rest. With `arcade_life` off the HUD is the game's.
- Changed: the numbers of the continue turn: each narrows around its middle for its last 10 frames, and the next widens for its first 10. `CONTINUE?` and `PUSH START` are cut from the player's picture `hud continue.png`, and the title and the number are in the places they have there.
- Added: the player's `muerte por proyectiles.png` in place of the game's death, for all deaths for now, going back along the floor and waiting in the air on a frame that flies. The player's `animacion de reaparicion.png` for coming back, dropping from the sky, with no control and no harm for its 14 steps, and the blink and `P1` after it. Tyra has both in her colors, from Walter's, with Walter's shapes.
- Changed: the numbers of the continue are in the blues of the player's picture, by their choice, and their sheet stays as it is. In a picture of the game the 8 is the same as the arcade's in all its 1683 pixels and the title in its 1389, at 5 bits a channel. The 2, the 5 and the 7 have 9 pixels of a green that the 8 does not have, whose blue is worked out from the others.
- Changed: the HUD is off the edges of the screen in levels, at the player's request, so that it breathes, in the new `[hud]` of `settings.ini`: `down`, which the player set to 7 after looking at it in play, `left` 7, and `panel_down` 4 more for the panel, beside the soldier's picture, which stays. Measured in a picture of the game: the picture's rim at 7,7 and the panel's edge from 34,11. With both at 0, at 0,7 and from 27,7. With the camera off the HUD is the game's. The pause's window, on the same layer, goes with the soldier's picture.
- Added: `msa::write32` writes VRAM too.
- Measured with no window: the count ended by frame 602, looking every 10. Pictures of a natural death in Mission 1 part 0, of a death in the air, and of staying in the tank of Mission 2 part 0, as Walter, and as Tyra, whom the same route picks with RIGHT. The HUD on foot and riding. The rule cases of before, on this build: pit, tank stay and out, parts, and the continues down to Mission Failed and its continue. Tiles 0x3A to 0x3F are empty in the first part of all six missions, with the feature off, where LIFE is as always. The windowed path, with no window and keys from a trace, ran 9000 frames in Mission 1 part 0, with 5 comebacks, and Mission 2 part 0, and ended well. Not played. A frame's time in the fall and the drop, how far back the player goes, and the time of the turn are by eye.
- Read: the player's SoundFont has instruments only, no effects and no voices: `ROADMAP.md`, item 11.

### Arcade rules: one hit kills, lives, continues and signs on the vehicles

- Added: `arcade_life` in `settings.ini`, with `lives` and `continues` in `[arcade]`, 3 and 3 for now. One hit kills. The player comes back on the floor they last stood on, blinking for 3 seconds, with the pistol and 10 grenades, and the `P1` from the player's sheet overhead. `play.cmd` keeps it off.
- Added: a continue when lives run out. The game stops and dims, CONTINUE and the player's big numbers count from 9, and START brings the player back with all the lives. When it runs out, or with no continues left, the game's own Mission Failed comes, and its continue starts lives and continues anew.
- Added: lives show in the life bar, each as a fifth of it, as the game's own bar has room for 5 of its hits. Riding, the bar has the vehicle's life as always.
- Added: the player's `IN` over a free tank or plane, and `OUT` over a vehicle with no life. The game already gave a tank with no life 96 steps, about 3 seconds, before blowing up, with the jump button to get out. Staying in used to throw the player out unhurt, and now it costs a life, as the sign says.
- Where there is no floor to go by, as falling with the parachute, the part starts again. Losing the plane is no death, as before: in the air battle the player falls to the parachute's part.
- Measured with no window: a hit from a soldier in Mission 1 part 0 kills at once. Three deaths, then the continue, START, three more, the same with START, three more and Mission Failed, and its continue gives all the lives back. A pit in Mission 2 part 1 brings the player back to the last floor before it. In the tank of Mission 2 part 0, with its life written to 0, staying in costs a life, and the jump button gets out unhurt. Lives go on from Mission 1 part 0 to part 1. The parachute's part starts again each time, counting right. Pictures show the signs, including `IN` on the plane of Mission 5 part 25, from a recording. The windowed path, with no window and keys from a trace, ran 9000 frames in Mission 1 part 0 and Mission 2 part 0 and ended well. Not played. The time of a sign's frames and the number of lives are by eye, and how the bar works as lives is for the player to judge.
- The third family of vehicle code has its `OUT` state but no known free state, as no recording has it, so no `IN`.
- `tools/rush.py` and the like need `MSA_DISABLE=arcade_life`.
- The player's choices: the normal explosion looks right, the soldiers' grenade stays gray and the flame shot stays the game's, for now. The fire bomb was played, and approved. `ROADMAP.md` has their order from here.

## 2026-11-03

### Pictures that did not reach the game

- Fixed: with a double click, `play_320x224.cmd` did not turn the pictures in `art/` into what the game reads, with nothing to show for it. On this PC `python` is not on the PATH there, as 3.14 is installed and the PATH lists only folders of older ones that are gone, so those steps failed and the game started with what the last build had left. That is why the player's new `art/scenery/level_03_layer_0.png`, for Mission 1 part 3, did not load. Until now only `tools/build.py` turned them.
- Now it asks for `py -3.14`, the version that the libraries in `.pylib` are built for, and then for `python`. If there is neither, it says so and waits for a key, and the game starts as before.
- Measured, with the PATH of a double click, read from the registry: `python` is not found and `py -3.14` is. The script, in a copy that starts the game with no window, turned that picture, and the game read it. From a new start, with no window, Mission 1 part 3 shows it. With no Python, in a copy with no game line, the message comes and the script goes on to where the game starts. Played: the player opened it and sees their art in the room.
- The fire bomb was played, and approved.

### The fire bomb, the flame shot, and an enemy out of nowhere

- Fixed: the fire bomb had the grenade's whole explosion in each of its 9 flames. Now each has the player's `art/sprites/firebomb.png`.
- Fixed: the flame shot had dark discs and smoke, from a rule of the normal explosion that took the small explosions of the shot by their palette. It is the game's again.
- Not changed: the flame shot's art. The player's new `flameshoot.png` has the same frames as the game, pixel by pixel, so it would look the same. The earlier sheet, larger and only sideways, goes in if it is saved as `art/sprites/flameshoot_grande.png`, turned for up and down. It was tried with no window, and is there for the player to decide. See `art/sprites/sin_usar`.
- Fixed: a mortar soldier in Mission 1 part 5 came out of nowhere after a few steps, on the ground in plain view. An enemy that counts in a group appeared when it did on the GBA, and the wider view shows that place first. Now, on entering a room, one that the view shows is there from the start. That changes 49 enemies in 42 of the 102 parts, all at the edge of the view. A few of them are to the left of where the room starts, where on the GBA they came out only on going back: in Mission 2 part 3 a third soldier now runs in with the other two, and in Dungeon room 3 a shield soldier stands behind the HUD.
- Measured with no window. The first hostage of Mission 2 part 1 gives the fire bomb, reached by moving the player over the pit, and it lands as a wall of fire with the new art. With `sprite_art` on and off, with fire bombs and the flame shot, the position, state and kind of every actor and the camera are the same in all 400 steps of Mission 1 part 0, and also with the larger sheet in. Pictures of a shot to the right and one up are the same pixel for pixel with it on and off. `tools/rush.py` on the 42 parts finds no fight that does not end. The soldier of Mission 1 part 5 is there on entering, at the first picture of the room. The grenades measure as before, and the windowed path, with no window, ran 9000 frames in Mission 1 part 0, Mission 2 part 0 and Mission 3 part 1, and ended well. Not played.

### The grenades' explosions, as the Neo Geo plays them

- Fixed: a hand grenade's explosion was too large. The game draws it at 175% and the cannon of the player's tank at 200%, and both took the large set, as the first look at the logs read the wrong frame's scale. Now a hand grenade takes the small one, and the cannon keeps the large one. What looks like the soldiers' grenade ends in the normal explosion, and does not change.
- Fixed: both moved a little as they played, up to 14 pixels sideways. Now each frame goes where the Neo Geo has it, measured against the player's GIF of the game, and they are mirrored, as it draws them.
- Changed: both play from their first frame with each frame for one step of the game, 2 pictures of the 60 a second, 60 in all, as the player measured in the arcade: 58 to 60, each frame held once. The small one's sheet lacks 3 of those 30 frames, so the ones next to them stay for them.
- Fixed: at the end of the small and medium normal explosions, frames that touch in the sheet were one frame.
- Measured with no window, finding each set's frames pixel by pixel in the game's picture on every step, with the camera still: the point of the explosion did not move at all in either, and the frames came in the planned order, with all of the pixels of the fire in place. The position, state and kind of every actor and the camera are the same with `sprite_art` on and off in 400 steps of Mission 1 part 0, and the windowed path, with no window, ran 9000 frames of grenades and ended well. Played afterwards, and approved. The large set's places come from the small one's, not from a picture of its own, so they are less sure in the smoke.

### Explosions from the Neo Geo

- Added: `sprite_art` in `settings.ini`. The normal explosion and the grenade's are now the Neo Geo's, from the player's sheet in `art/sprites/explosiones.png`, whole: 27 to 30 frames, about a second, where the game has 6 and 5 for a third of one. Each size of the game's takes the size of the sheet nearest it: the normal one small at the game's 100%, medium from 125%, and big at 200%, and the grenade's normal up to 149%, and big from 150%, which the cannon of the player's tank uses. They keep their colors and size, with nothing of the GBA's limits. Only how they look changes. `play.cmd` keeps it off, and with `view` off the game's are drawn.
- Added: `tools/sprite_art.py`, which cuts the sheet and places each frame, and `patches/0007-obj-paint-row.patch`, for the renderer to take sprites that are not in OAM.
- Measured with no window, from new starts, with grenades, shots and the tank's cannon: the position, state and kind of every actor and the camera are the same with it on and off in all 400 steps of Mission 1 part 0, Mission 2 part 0 and Mission 3 part 9. Seen in pictures: the grenade's in Mission 1 part 0, the cannon's in Mission 1 part 1 and Mission 2 part 0, both sizes of the normal one in Mission 3 part 9, where the boss's death puts several together. They stay in their place in the world as the camera moves, go among the sprites by the depth the game gives them, and in the pause stop and darken with the rest, behind its box. The HUD has a higher priority than sprites of the world, so it goes in front, though no picture had the two together. The windowed path, with no window and keys from a trace, ran 9000 frames of throwing grenades in Mission 1 part 0 and Mission 2 part 0 and ended well. Not played, so how fast and how large they feel is still to be judged, and both are a line in `tools/sprite_art.py`.
- Not done: the large explosions with palette `031`, not met in these runs, and the mine's and fire bomb's of the sheet. See `CLAUDE.md`, "Sprites drawn from pictures".

### Painting sprites by hand: helicopter, tank, boss tank, swimmer and mine

- Added: `art/sprites` has a sprite each of the helicopter, the tank, the boss tank, the swimmer and the mine, written by `tools/palettes_from_art.py --sprites`, which leaves those already there alone. A painted copy in `art/palettes`, with the same name, gives new colors to that object's palette, as with the levels' layers. One picture changes all its frames.
- Added: `tanque_jefe_2.png`, the boss tank from the side with its shots, as the first picture does not show two of its colors, one of them in most frames.
- Added: `own_palettes` in `settings.ini`. Tanks use the soldiers' palette, and the mine that of bullets and other small things, so they now get a copy each, and can have colors of their own. They look the same until then. `play.cmd` keeps it off.
- Measured with no window, each from a new start, with test colors in a folder apart: the tank in Mission 1 part 1 and Dungeon room 11, with the soldiers still in their green; the mine in Dungeon room 11, where other things of its old palette kept their colors; the boss tank in Mission 3 part 9, whole, with its lines; the helicopter in Mission 2 part 0, with its bombs; the swimmer in Mission 4 part 0, reached by moving the player through memory, with its palette held only by type `0A`. The tool counted no pixel that could not have its color. Played afterwards with the player's own colors, and approved.
- Read from the ROM: nothing else asks for those palettes. `CLAUDE.md` says how.
- Fixed before it was used: the tank had `016`, chosen because it was not seen in the walks, and that is the swimmer's.

### The characters' colors again, from the sheet as it should be exported

- Changed: the colors of Walter, Tyra, the tribal and the soldiers, from the player's sheet exported again. It came too strong before, because Photoshop converted it from Adobe RGB to sRGB on export. Now its numbers are the game's, and the tools read the numbers and leave the color profile alone.
- Fixed, in `tools/palettes_sheet.py`, what that showed. The sheet's background was fixed in the code. The green soldier's light skin took the uniform's color, and the blue soldier's uniform was one entry off, so the soldiers now go by the strips next to them, which are in the palette's order. Walter's gun took the clothes' colors, and it keeps its own as in the sheet.
- Fixed: colors written as rips do, with zeros in their low bits, came out a level darker in `palettes.txt`, `art/scenery` and `art/palettes`. Now they go in as they are, and what `tools/levels.py` exports stays exact, measured again.
- Added: all the ids with the same colors change together, so no soldier stays in the old colors: 7 for the green one, of which two were seen in play. And the green soldier with a shield, from the sheet.
- Measured with no window, from a new start: pictures of Mission 1 parts 0 and 1 with Walter, and Mission 3 part 0 with Tyra, with soldiers and tribals. Mission 1 part 1 has the player's far layer by palette (`L1:7`, 9 colors, no pixel that cannot have its color), and part 0 the player's level layer, exported again. Not played.

### Colors of the levels

- Added: `palettes.txt` also takes the levels' palettes, in lines like `L10:0`, with `palettes` in `settings.ini`. `tools/levels.py` now writes `art/levels/level_palettes.txt`, with all 746 ready to copy, and pictures of each level's palettes and of which palette each cell uses. `tools/palettes_sheet.py` keeps these lines when it writes the file. No level has new colors yet: choosing them is the player's. Fades and animations go on working.
- Added: `tools/palettes_from_art.py`, which takes those colors from a recolored picture of a layer in `art/palettes`, and `play_320x224.cmd` runs it. It says which levels share what changes, and what a palette cannot show, in numbers and in a picture. Measured: a picture with no changes gives no lines. One with a test color added in a block, art added in empty rows and a hole gives the exact pixels of each: 4,000, 900 and 400. A recolored far layer of Mission 1 part 0 shows in the game from a new start, under the player's art for the level layer, and fades with the pause. Taking the picture away leaves `palettes.txt` as it was. Not played.
- Measured with no window, from a new start in Mission 3 part 0: with all 746 lines as they come, no pixel of six pictures changes, on coming in and through a pause. With test colors on palette 0 of level 10, its walls change and the torches, enemies, Walter and the HUD do not, and the pause dims it all alike. Lines with no such palette go to the log. Not played.

### The tank on the steps of Mission 3 part 0, and Walter's jacket

- Fixed: the tank goes up the two steps of Mission 3 part 0 that the player reported, and the one in between when coming back, with right held, with no need to jump, and jumping there works too. Before, it stayed stuck with its rear wheel on tiles of the game's map, or leaning on the step. It comes with the game: with everything off it did the same, frame by frame. It is `tank_steps` in `settings.ini`, for the tank alone. `play.cmd` keeps it off. As a side effect, it can now jump on those upper floors, where its picture goes in front of the platform above.
- Measured with no window, from the player's recording: 192 jumps at each step, from many places and with short and long presses. Before, none of 576 went on with right held, at x 1376, x 1648 and x 1472 going left. Now none stays stuck, and the ones not past the step in 90 frames pass it with a second jump. With no jump it goes up all three, and stays level on top. Someone on foot takes the same path with it on and off, and walking 7 parts ends where it did. The picture shows the tank leaning as it goes up. Not played yet.
- Fixed: Walter's light blue, and a dark teal of the tribal, stayed as in the ROM, as `tools/palettes_sheet.py` judged them too far from the sheet's. So Walter's jacket had the ROM's light blue with the sheet's dark one, which looked turned around. Their places on the sprite were right, and agree with the sheet. Now it has both colors of the sheet, seen in a picture from a new start next to the sheet. Not played yet.
- `ROADMAP.md`, item 9, has what was measured of the levels' palettes, for getting close to the Neo Geo's colors.

### Changing the scenery with pictures

- Added: `tools/levels.py`, which exports each layer of the game's 102 levels as a picture in the world's coordinates, to `art/levels`, which stays out of the repository. `level_NN_reach.png` marks what only the new view can reach, and `levels.txt` lists it all. In 13 of 14 states, the exported level layer agrees with what the game shows, in 90 to 100% of the pixels, at the place the camera says, and the rest are sprites and the HUD.
- Added: `scenery` in `settings.ini`, with `tools/scenery.py`, which changes a level from a copy of its picture painted in `art/scenery`. What differs from the game's is drawn or, if made transparent, erased, at that layer's place: far layers stay behind it, sprites go in front as with the layer's tiles, and it fades with the game. It can draw below the art, and the view then goes down there, above the world, on far layers, and past the sides of rooms narrower than the view. It is only a picture: floors and walls stay where they are. With no pictures, nothing is installed and the game is as it was. `play.cmd` keeps it off.
- Measured with no window, with every layer of every level drawn again with blue one level off, so that a pixel out of place shows: 510 pictures from 170 recorded states in 60 levels, three for each state, walking. 88 have nothing drawn, as they should: menus, the boat scene and black screens. Of the other 422, in 333 no pixel differs by more than that level, and in 89, from 10 levels, up to 12% of the pixels do, on what the game animates or changes: the sea, water, torches, a screen's lights, a skull and patches of the final battle's back. Art drawn on those stops them there. The worst of each of those levels was looked at, and none has art out of place.
  Pictures of a test drawing: below the art in Mission 2 part 1, where the view goes down by 32 rows, above the world, on the far layer as it repeats, past the sides of two rooms, and erasing a platform, which shows the forest behind it. Changed pixels fall on the same frames with and without art in six scenes, walking and on still screens, and in the same numbers while the pause fades. The worst case costs about 1% of speed: 6,000 frames with every layer drawn take 10.5 s, and 10.4 s without. With no art, walking the same 62 parts, each walk ends where it did before, with no errors.
  Tried with the player's first picture: Mission 1 part 0, the whole level layer with new colors and 64 more rows under the world. In six pictures of the part it is in its place, and walking the part ends where it did. The camera stays as it was, so those last rows stay out of view, which the player wants, as a margin. Not played yet.

### New colors and cleaner sound, to try

- Added: `palettes` in `settings.ini`, off for now, with new colors for Walter, Tyra, the tribal and the soldiers, from the player's sheet, in `palettes.txt`. Those of the soldiers are by nearest colors and have to be judged by eye. Checked in pictures, from a new start with Walter and Tyra.
- Added: `better_sound` in `settings.ini`, off for now, the same music and sound effects rendered again without the GBA's 8 bits. Measured with no window over 67 s: it stays in step with the game and plays 79% of the time. Whether it sounds better has to be judged by ear. `play.cmd` keeps both off.
- Added: `tools/sprites.py`, which draws the game's sprite frames from the ROM, and `tools/palettes_sheet.py`.
- `ROADMAP.md` has what was found for replacing sprites, filling the scenery by hand, changing the music and a menu at 1920x1080.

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
