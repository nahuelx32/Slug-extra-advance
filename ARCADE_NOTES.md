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

In the game since 2026-12-23 (`src/mods/fat.cpp`), with their weapons, bombs and dust since 2026-12-24 (`src/mods/fat_weapons.cpp`), but for the pictures on the slugs and the diet pills.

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
- The rotor hurts: a parachutist who touches it dies, as by a blow close up, for 500 points.
- In the arcade another one comes if it is lost in the air battle. 300,000 points at a mission's end.

## Slug Mariner (SVX-17M, Metal Slug 3 and 5)

- Yellow above and red below. Its gun fires small ovals which sink in a curve as they go, more slowly than the heavy machine gun. Its bomb is a torpedo, between a rocket and an
  enemy chaser in how it turns.
- To get out it has to touch the ground or a rock, with jump. Coming up to the surface gets the soldier out of it.
- With two players there is one for each. 300,000 points at a mission's end.
