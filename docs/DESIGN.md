# Retrosama — Design Doc

## Aurou's core concept (2026-12-29)

- **Genre:** RPG for Wii U (homebrew, SDL2/WUT). It must be a
  **massive open world** (Aurou, 2026-12-29).
- **Hero:** Ninth (he/him), who wakes up in an unknown dimension. He is
  called Ninth because he is the 9th person to eventually seal the evil —
  eight came before him.
- **Ninth's description:** Black hair with tiny white streaks. His weapon
  is a stylus. He is 12 years old at the start and 16 by the end — the
  journey spans years as he grows up.
- **Drawing weapons:** In a fight, Ninth can draw a weapon with his
  stylus once it is unlocked. Weapons unlock simply by upgrading
  mastery. Known drawable weapons:
  - **Sword of Bane** — the weapon that can damage the Rift King.
  - **Bow and arrows.**
  - **Basic Shield** → **Shield of Spirits** → **Shield of Sorrow**
    (the finale shield).
  - **Scythe** — he can make one if he wants to.
- **Goal:** Find a way back up (home / to his own dimension), seal the
  evil, and defeat the Rift King.
- **Antagonist:** The Rift King, who brought people from other dimensions
  to turn them into nightmares.
- **The Rifters:** People who rift between dimensions. Ninth must bring
  peace to them.
- **Nightmares:** People pulled from other dimensions and transformed by
  the Rift King — presumably many of the enemies Ninth fights.
- **The ancient beings:** First, Second, Third, Fourth, Fifth, Sixth,
  Seventh and Eighth were brought into a new world, a new dimension.
  With the world corrupting, they tried to beat the Rift King — only to
  die. Ninth is their successor.
- **Battle system:** When you run into an enemy, the game tells you what
  attack to use, and which enemy to use it on if there is more than one.
- **Progression:** You can upgrade your skill mastery and your class.

## Concept mockups (Muse, 2026-12-29 — proposals, not canon)

In `concept/`:

1. `exploration.webp` — Ninth wakes on a floating island above a Rifter
   village; objective HUD reads "Find a way back up".
2. `battle.webp` — Turn-based battle; instruction banner reads
   "Use Rift Slash on Rift Hound!" with the target highlighted, a second
   enemy (Rift Wisp) present, and a command menu below.
3. `class-mastery.webp` — Class + skill mastery upgrade screen.
4. `rift-king.webp` — Rift King throne cutscene: statues of the eight
   previous sealers (I–VIII), an empty IX pedestal, people transforming
   into nightmares, dialogue "Eight came before you, Ninth. All of them
   became my nightmares." (dialogue/statues are Muse proposals)
5. `ancient-beings.webp` — First–Eighth arriving through rift portals
   into the corrupting dimension, Rift King watching.
6. `ninth-stylus.webp` — Ninth with black hair/white streaks drawing a
   rift slash with his stylus weapon; banner "Draw Rift Slash on
   Nightmare!" (drawing attacks was a Muse proposal; drawing weapons
   is Aurou canon)
7. `sword-of-bane.webp` — 12-year-old Ninth drawing the Sword of Bane
   with his stylus against the Rift King; weapon menu with bow/stylus.
8. `shield-of-sorrow.webp` — 16-year-old Ninth drawing the Shield of
   Sorrow in the final battle; weapon mastery menu with all known
   drawable weapons.

Visual proposals in the mockups that Aurou has not confirmed yet: Ninth's
hooded-cloak look with a glowing "9" emblem, the purple rift-dimension art
direction, skill names (Rift Slash / Rift Bolt / Phase Step), enemy names
(Rift Hound / Rift Wisp), and class names (Rifter / Bladewalker / Voidseer).

## Open design questions

- First–Eighth died trying to beat the Rift King. Did they leave anything
  behind (graves, weapons, skills, classes, spirits) for Ninth to find?
  Did they arrive together or one after another?
- What is "the evil" Ninth must seal — the Rift King himself, or something
  behind/above him?
- Can nightmares be turned back into people, or only defeated?
- What does "back up" mean — up to a higher dimension, or literally upward
  through layered dimensions?
- Battle prompts: is following the told attack/target always correct, or
  can the prompt ever be wrong / a trap? What happens if you disobey?
- Classes: what classes exist, and does class change Ninth's look/skills?
- Skill mastery: earned by using skills, bought with points, or both?
- Party members, or Ninth solo the whole game?
- Test target: real Wii U with Aroma, or Cemu first?

## Implementation status (2026-12-29)

Playable prototype in `src/main.cpp` (~1,085 lines, host syntax check
passed; Wii U CI build not yet run):

- Title screen, intro dialogue, HUD (HP/MP/level/age/mastery), objective
  tracker, whole-world minimap.
- Massive open world: 1024x1024 tiles (~49k x 49k px), procedural
  biomes (meadow/crystal/ash/snow/corrupt/void gaps), rift roads,
  Rifter village with 5 talking NPCs, 8 shrines (heal + mastery,
  age 12->16 as shrines are visited), 6 rift portals, roaming
  nightmares, Rift King throne + boss fight + victory screen.
- Prompted turn-based battles (1-3 nightmares): banner tells the
  attack and target; following it gives bonus damage/mastery.
  Drawable weapons with mastery unlocks: Stylus (1), Basic Shield (1),
  Bow and Arrows (2), Scythe (3), Shield of Spirits (5),
  Sword of Bane (8, only weapon that damages the Rift King),
  Shield of Sorrow (12). Shields reduce enemy-turn damage.
- Mastery/class menu (X/Y): weapon unlock list, class rank upgrade
  with class points from level-ups.
- Placeholder art is drawn with SDL shapes (no sprite assets yet);
  Ninth has black hair with white streaks and a glowing stylus.

Next steps: push to GitHub and get the first Actions `.wuhb` build,
test in Cemu/on hardware, then sprites, music, saving, GamePad
touch-drawing for weapons, more towns/quests/story chapters.
