# Notes on the arcade

What the player gathered on 2026-12-23 from a wiki, for what a clip does not show, in our own words. The wiki is a machine translation, so check numbers against the
game. What was measured in a clip wins over this, and what is done says so.

## The stone (done, `src/mods/stone.cpp`)

- First in Metal Slug X, Mission 3. Taking it gives 10 bombs and turns all the ones carried into stones. Hits for 10, as a grenade, with a crunch, and up to two are out at once.
- Heavier than a grenade: goes less far and does not climb slopes. Thrown while going up in a jump it goes higher and further. Its bounces are only for show, with no hit.
- It has a very small splash, rarely seen. Ours has none.
- In X, but for Mission 4, an item of common grenades comes after the stretch with stones, to go back to them. In Mission 4 it is what the Sarubia leaves, before
  the boss, and goes away if it is not taken for a while. So: where we give stones, give grenades further on.

## Food, and getting fat

In the game since 2026-12-23 (`src/mods/fat.cpp`), with their weapons, bombs and dust since 2026-12-24 (`src/mods/fat_weapons.cpp`), but for the pictures on the slugs. The diet pills are in since that day too.

Points, by the wiki: apple 100, barrel of apples 1000, banana 10 each or 100 a bunch, mushroom 1000, watermelon 300, set of fruit 1000 (10 once rotten), canned food 1000
(10 once spilt), carrot 100, cabbage 300, radish 300, dim sum 500, pear 100, meat 300, bread 200 (10 with mushrooms), whole chicken 1000, egg 10, spotted egg 0, diet
pills 1000. Some break or are lost on a long fall. Those that this game has, with their points, are in `CLAUDE.md`, "Food and its points".

- Every food has a value that adds to a count. Past some count the soldier gets fat. It goes down with time, and at zero they are thin again. More food while fat only
  makes it last longer. A jar of diet pills makes it zero at once, and thin it is only points. The values and the limit are not in the wiki.
- **The count, measured in the arcade** by the player's other project on 2026-12-23, by scripts, a tick being two pictures, 1/29.6 s:

  | | Metal Slug X (the one this port goes by) | Metal Slug 3 |
  |---|---|---|
  | Each food adds, all of those tried alike | 256 | 496 |
  | Fat as one eats and gets to | 1920 | 1920 |
  | Thin, the count | stays | down 1 a tick |
  | Fat, the count | down 1 a tick, thin at 0 | the same |
  | Foods it takes | 8, however long | 4 in 2 s, 5 in 19 s, 6 in 36 s, 7 in 52 s |
  | Lasts with no more | 2048 ticks, 69 s | 65 to 82 s |
  | Each food while fat | 8.7 s more | 16.8 s more |
  | The most | none found | none found |
  | A death, or a mission's end | thin, and 0 | the same |

  Where it is not let: in X, missions 1 and 2; in 3, mission 2, most of 3 and 5, and the start of 1. On Metal Slug 3's robot the count goes on down. Not measured there: spoiled food, the
  diet pills, and how much slower a fat one goes, which here is from the player's clip.
- The change plays only on the ground: eaten in the air, it comes on landing. There are a few seconds with no harm during it and after it.
- Fat: a bit slower, lower jumps (not so in the player's clip of Fio: 57 pixels, as thin) and a larger box to be hit. The same damage. Rides slugs, with pictures of its own to get in and out, and comes out of them still fat.
- Little things: burps on eating, dust on landing, the belly shakes on shooting, out of breath after a long run, a donut and a handkerchief when left alone.
- Any death is the same one, the belly bursting.
- Close up it is a fork, and crouched a belt, the slowest of all. Bombs: a round one with a fuse; the fire bomb is a large lamp that burns the floor for some seconds;
  the stone is as large as the body. They are thrown a bit more slowly.
- Weapons, all in the same trumpet-shaped gun: pistol, another bullet and slow; heavy machine gun, round bullets that spread a lot up and down; rocket launcher, slow
  rockets that turn towards the enemy with a lot of inertia, two at once; flame shot, a ball of fire, wider and longer; shotgun, large and very long, the big one all
  across the screen; laser, wide and in a spiral; enemy chaser, turns better, faster and with a larger blast; drop shot, much larger with a larger splash; iron
  lizard, another thing altogether, yellow; super grenade, a bit larger.

## Mummy (for Mission 3 alone, the player's word)

- By the breath of a mummy or a bat's poison. Everything is slow: walking, the pistol, throwing. It jumps a bit higher, after a short wait, and also waits to crouch.
- Only the pistol, and no blow close up: any other weapon is lost as it changes. Now and then it throws its own head, which is a common grenade whatever the bombs are.
- It dies in a purple mist, and any common hit kills it. Holy water, found on the way, cures it.
- Poison on a mummy is its death, by its own pictures.

## Slug Copter (SVH-03, Metal Slug 3's last mission)

- Its gun turns all the way around, with oval bullets, as the camel's. Its bombs fall a bit forward, not straight down, and look like the R-Shobu's.
- The rotor hurts: a parachutist who touches it dies, as by a blow close up, for 500 points. The player wants the soldiers on foot cut to pieces by it too, as by the knife.
- Measured in the player's two clips of 2026-12-24 (04.14 and 04.19), in steps of two pictures: 4.95 pixels a step, 3.5 each way at an angle. It leans at once, more after 8 or 9 steps, and goes back in 8. The rotor has 12 pictures, one a step. Five bullets a press, one every 2 steps, at 16 a step, the first one seen at 46 from the gun's middle, a size larger each step up to the sixth. A bomb goes ahead 7.6 a step and 15% less each one, and down 1, 1.5, 2, 2.8, 3.6 and then 4.9 and 0.28 more each step, whatever the copter's own speed.
- With L the pilot jumps out in a seat, the gun is left tumbling, and it goes ahead alone blinking red for about 16 steps before it blows up.
- Measured in the player's third clip of that day (11.32). Getting in: a ball of light and the copter lit by turns, three times, as the glass shuts, seven steps, and the rotor's sound two steps later. A hit: lit by turns for 44 steps. Lost: lit once, then redder in five shades with an orange one every third step; the seat leaves 14 steps before the end, up at about 14 a step and 0.75 less each one, some 130 pixels; white for two steps; the golden large explosion, and from the fifth step a row of 8 small ones to each side, one every two steps. After it the pilot flies on with a jetpack. Its bomb makes the normal small explosion.
- The Slug Flyer's end (the clip of 2026-12-22, 20.33), left to go off by itself, is much the same: the seat, held by the top of the view and let go of at about 18 steps; red at once, but for one step of every three, when a light goes through its own colors from the darkest to the lightest, four of them; white from the 17th step for two; the golden explosion, and with it two rows of small ones, one every two steps, one back in an arc and the other falling; and its gun tumbling.
- In the arcade another one comes if it is lost in the air battle. 300,000 points at a mission's end.

## Slug Mariner (SVX-17M, Metal Slug 3 and 5)

- Yellow above and red below. Its gun fires small ovals which sink in a curve as they go, more slowly than the heavy machine gun. Its bomb is a torpedo, between a rocket and an
  enemy chaser in how it turns.
- To get out it has to touch the ground or a rock, with jump. Coming up to the surface gets the soldier out of it.
- With two players there is one for each. 300,000 points at a mission's end.

## Under water: the Mini-Sub 88, the U25U and the sea mines (Metal Slug 3)

Measured in the player's three clips of 2026-12-24 (16.22 the mines, 16.24 and 16.25 the other two), in steps of two pictures.

- The mines: two or three bullets, and they follow whoever is near, by the player's word and the clip: about 40 pixels each time, with a rest in between.
- The Mini-Sub 88: 11 bullets of the Slug Mariner's gun or one torpedo. Three torpedoes a volley, 11 steps apart. It stays about 130 ahead, and goes past the player and turns around, 30 steps.
- The U25U: 37 bullets and three torpedoes. An attack every 119 steps, and every 74 near its end. Its first spread attack has five balls, and its first one over the player too; all the later ones have four. The player says four, always.
- The rock covers the ends of its hull. It lets go of a doll, an object, which the player does not want here.

## The count of prisoners (Metal Slug X)

From the player's video `sonidos/02.mp4`, 304 by 224, one player: the window of the count at 19,51, 130 by 155, a second player's 135 further on. A prisoner every 16 steps, and the corner's little prisoner takes about 8 of them to fly to the number. The names are thin, 8 rows apart, and the numbers yellow.
