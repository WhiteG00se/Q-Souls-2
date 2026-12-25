# Q-Souls-2

> **Archived fullscreen experiment.** This branch preserves the DSR, ultrawide and refresh-rate changes for future troubleshooting. On the test monitor, artifacts disappeared at 120 Hz even without the fix and persisted at 240 Hz with it enabled. The cause remains unconfirmed.

1. Download and extract this repository's GitHub ZIP, or clone the repo.
2. Open `_launch-Q-Souls-2.exe`, the rest is self-explanatory.
3. The launcher can keep the mod up to date.

# Features
- Language support: English, French, German, Italian, Spanish (Spain & Latin America), Portuguese, Polish, Russian, Japanese, Korean, Chinese (Traditional)
- Startup intro is skipped
- King’s Field IV Title Theme at reduced volume
- Mod name and version on the title screen
- Optional controller detection helper
- Elden Ring Inputs for XInput controllers (launcher toggle, on by default):
  - Tap Y: Interact (A only confirms in menus)
  - Hold Y + RB / LB: Two-hand the right / left weapon
  - Hold Y + RB + LB: Power stance
  - D-pad left / right: Switch between overlapping prompts
- Custom save extensions, even without Seamless Co-op
- All starting classes: SL 1 with every stat at 6
- Level Up & Respec at every bonfire in the level up screen, down to 5 per stat
- Heal, Med Heal, Great Heal and Great Heal Excerpt heal allies within 40 m for the same amount; Soothing & Bountiful Sunlight reach 60 m
- Ripostes and guard-break criticals (not backstabs) restore 10% of each attuned spell's combined maximum uses (rounded down) plus 1 use
- Reworked blocking (physical block, stability from +0 to max upgrade):
  - 70%, 40–44: Staves, chimes, pyromancy flames
  - 85%, 50–55: Daggers, straight swords, curved swords, katanas, axes, whips, twinblades, torch, small shields, Shield Crossbow
  - 88%, 60–66: Greatswords, curved greatswords, thrusting swords, hammers, spears, halberds, scythes, fists, claws, medium shields
  - 91%, 70–77: Ultra greatswords, greataxes, great hammers, lances, greatshields
- Sell Items at every bonfire, with the merchants' sell menu
- Sell Duplicates at every bonfire: after a confirmation, sells extra copies of armor and shields, and weapons beyond two of each. The most upgraded copies and equipped items are kept
- All shop prices reduced to 10%, except for lifegems. Items sold more than 10 times by one merchant never resell for more than they cost
- Hollowing max HP loss caps 50% => 20%. While Ring of Binding is equipped: no max HP loss
- Fall damage never exceeds 5% of max HP; bottomless pits still kill
- Bonfire Q Souls menu to change: FPS Cap, FOV (Y axis), Camera Distance, Damage number size and New Game cycle (NG to NG+7; keeps world progress, reload the area to fully apply)
- Proper Fullscreen Support (optional) keeps the desktop refresh rate, enables ultrawide and minimizes on Alt-Tab. Select DSR resolutions in-game. Resolutions unavailable at that refresh rate fall back to desktop resolution. This overrides Seamless Co-op borderless mode.
- FPS timing fixes: [DS2 FPS Unlock by zofrea1](https://github.com/zofrea1/DS2-FPS-Unlock-Vanilla-Scholar), [MIT license](third_party/ds2-fps-unlock/LICENSE).
