# TamaWatch

[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://carlos-gf.github.io/TamaPokem5StackWatch/web/)
![Board](https://img.shields.io/badge/board-M5Stack%20StopWatch-E7352C?logo=espressif&logoColor=white)
![Firmware](https://img.shields.io/badge/firmware-v1.1.0-8A2BE2)
![Code](https://img.shields.io/badge/code-MIT-blue)
![Languages](https://img.shields.io/badge/languages-6-FFCB05)

A gen-1-Pokémon-inspired tamagotchi for the **[M5Stack StopWatch](https://shop.m5stack.com/products/m5stack-stopwatch-dev-kit-esp32-s3)**
(C152: ESP32-S3R8, round 466×466 AMOLED with the CO5300 driver over QSPI, CST820B
touch). Raise any of the 151, evolve it, train it and complete them all
(shinies included).

This is a port of **[TamaPoke](https://github.com/socquique/TamaPoke)**, which
targets the Waveshare ESP32-S3-Touch-AMOLED-1.75. Same panel, same resolution,
so the game is pixel-for-pixel identical — everything underneath changed.

> **Personal, non-commercial fan project.** Code is MIT; the sprites are from
> PMD SpriteCollab (CC BY-NC, Pokémon © Nintendo/Game Freak). See **[License](#license)** and **Credits**.

⚡ **Flash it in your browser → [web installer](https://carlos-gf.github.io/TamaPokem5StackWatch/web/)** — one click, no microSD, ~1 minute.

## What changed from TamaPoke

The StopWatch is a finished wearable rather than a bare dev board, and that drove
every decision here.

| | TamaPoke (Waveshare 1.75) | TamaWatch (M5Stack StopWatch) |
|---|---|---|
| Graphics | Arduino_GFX + `Arduino_Canvas` | **M5GFX** + `M5Canvas` via a compatibility shim (`gfx_compat.h`) |
| Touch | CST9217 (SensorLib), INT-gated | **CST820B** through `M5.Touch` |
| RTC | PCF85063 | **RX8130CE** through `M5.Rtc` |
| Power | AXP2101 (XPowersLib) | **M5PM1** through `M5.Power` |
| Audio | ES8311 driven by hand over I2S | ES8311 + AW8737A through `M5.Speaker` |
| Sprites | ~42 MB on a **microSD** | **~1.2 MB compressed in flash** — the board has no card slot |
| Install | 2 steps: flash, then 8–10 min of sprites over USB | **1 step, ~1 minute** |
| Extras | — | 2 buttons, **vibration motor**, **BMI270 IMU**, **MEMS microphone** |

### The sprites, and why the installer got so much simpler

The StopWatch has no microSD slot, so the ~42 MB of PMD sprites had nowhere to
live. It turns out they don't need 42 MB: TPK2 frames are palette indices padded
with a transparent `0xFF`, which is about the most compressible thing there is.
Raw DEFLATE takes the whole set — 151 Pokémon, all their shinies, every action,
plus the Pokédex thumbnails — down to **1.16 MB, or 2.9 % of the original**.

That fits in a flash partition with room to spare, so `tools/pack_assets.py`
builds a `TWAS` image, the firmware memory-maps the partition and inflates each
sprite into PSRAM on demand with `tinfl`, which lives in the ESP32-S3 ROM and
therefore costs nothing in code size. The whole `sdmon.cpp` SD path and the
`PUT`/`LS` USB upload protocol are gone.

The user-visible result: installing is one click and about a minute, instead of
flashing, closing the tab, reconnecting and waiting ten minutes for a card to
fill up.

### The new hardware

| Input | What it does |
|---|---|
| 🟡 **KEYA** (G2) | closes whatever is open, or opens the food menu · **hold** for the ball minigame |
| 🔵 **KEYB** (G1) | Pokédex · **hold** to turn the screen off |
| **Shake** (BMI270) | rocks the egg to hatch it, or pets your Pokémon |
| **Clap** (MEMS mic) | wakes the screen once it has dimmed |
| **Vibration motor** | fires on every event that makes a sound — hatch, evolve, medal, farewell |

Touch is still the primary way to play; the buttons are for when the watch is on
your wrist. The mic only listens while the screen is dimmed or off: the ES8311
can't record and play at the same time, so listening continuously would fight
with the sound effects. The sound switch in the settings screen mutes the
vibration too.

## Status

Ported and building clean; **not yet run on hardware** — I don't have a StopWatch
in hand. Everything the port touches is listed above; the game logic, save format
and layout are unchanged from TamaPoke, which does run on hardware. See
[Roadmap](#roadmap) for what to check first when a board shows up.

## Game manual (the actual numbers)

A quick reference to how the game really works (values straight from the code).

### Time & leveling
- **1 real minute = 1 in-game minute.** Your Pokémon gains **+1 level every hour**
  of real time. Leveling is purely time-based — caring well doesn't speed it up,
  but neglect *delays evolution*.
- It keeps **aging while powered off** (the RTC runs), catching up to **2 weeks** max.

### The four stats (0–100)
Needs: **FOOD**, **JOY**, **ENE** (energy), **HYG** (hygiene). Start 80 / 80 / 80 / 100.
While **awake**, per minute:

| Stat | Drain/min | Notes |
|---|---|---|
| FOOD | −2 | |
| ENE | −1 | −1 extra if overweight (weight > 50 → sluggish) |
| HYG | −1 | **−4 more per poop** on screen (max 3 poops) |
| JOY | −1 | **−2 extra** if FOOD < 30, **−2 extra** if HYG < 30 |

- ~**15 %/min** chance to poop (only if FOOD > 40). Poops tank hygiene fast.
- **Care slip-up** = letting any stat hit **≤ 10** (30-min cooldown so it counts once).
  Each slip-up **delays evolution by 1 level** and cools the bond.

### Actions
- 🍎 **Berry** (3 flavors): +25 FOOD. Each species has a **hidden favorite flavor**
  → +35 FOOD, +10 JOY, ♥, bond, and it gets revealed.
- 🍬 **Candy:** +10 FOOD, +12 JOY, but **+12 weight** (fattening).
- ⚽ **Play / minigame:** +JOY, −ENE; the minigame trains **SPEED** and burns weight.
- 🥊 **Training bag:** trains **STRENGTH** (~4 hits = 1 pt, cap +18/session), tires it.
- 🫧 **Bath:** clears poops, HYG → 100.
- 👆 **Pet it:** +5 JOY + bond.
- 🌙 **Sleep:** rest — ENE **+6/min**, needs drain ~**4× slower** with floors
  (FOOD 30 / JOY 35 / HYG 45). No poops, no slip-ups, can't run away while asleep.

### Eggs & who you get (spawn odds)
- **First ever pet:** you pick a starter — **Bulbasaur / Charmander / Squirtle**.
- Hatch the egg: tap it **3×** (or wait — it hatches on its own).
- Every later egg rolls a **rarity tier** (over the ~79 base forms that come from eggs):

| Tier | Base chance | After a proper goodbye | # species |
|---|---|---|---|
| ✨ Legendary | ~3 %\* | ~10 % | 5 |
| 🔵 Rare | ~27 % | ~45 % | 27 |
| ⚪ Common | the rest | the rest | 47 |

  \* Legendaries only start appearing once you've **registered ≥ 25** Pokémon.
- A daily **streak** and high **bond** push rare/legendary odds higher.
- A clean **goodbye blesses** the next egg; a **run-away curses** it (forces Common).
- Within a tier it favors species whose **evolution line you haven't finished** (so
  all 151 are completable).
- **Shiny:** base **1 / 48** (→ **1 / 24** right after a goodbye), improved by
  streak/bond down to a best of **1 / 8**. Tracked separately in the dex.
- Every hatch rolls unique **genes** (90–110 % per stat) — no two are identical.

### Evolution
- Triggers when **level ≥ its evolution level** (16 for most base forms; ~30 for
  stone-style, ~40 for trade-style) **and every stat ≥ 40** at that moment.
- **Never automatic** — a button appears and **you tap to witness it** (with a
  flicker between the old and new form). Each **slip-up delays it by 1 level**.
- You can **decline** ("keep form"); it re-offers at the next level.
- *Eevee* branches toward whichever evolution you're still missing.

### The three endings (you choose & witness each — none auto-fire)
- 💛 **Farewell** — when it's a **final form** that has lived **3 days**. A button
  appears; triggering it **blesses your next egg**. You can **postpone** ("stay
  together", re-offered in a day). The good ending.
- 💔 **Run-away** — if you let **all four stats sit at 0 for a full hour**. A single
  act of care cancels it. It **curses the next egg** (forces Common). The sad ending.
- 👋 **Release** — long-press the creature to let it go on your terms (neutral).

After any ending, a **new egg** appears.

### Bonds, streaks, medals, Pokédex
- **Streak** (player-wide, survives across pets): first care each real day; milestones
  at **3 / 7 / 30 / 100** days; skipping a day breaks it.
- **Bond** (per pet, resets on hatch): grows with affection (**cap +8/day**), cools on
  neglect. Both streak & bond improve egg/shiny odds.
- **8 medals** (Lv10/25/50, favorite berry found, 7-day streak, max bond, final form,
  "fit" = weight 0 & no slip-ups), per-pet + a global counter.
- **Pokédex:** raising a species registers it; **151 + shinies** to complete.

### Battle stats
ATK / DEF / SPD = real **Gen-1 base** × genes + level + training (STRENGTH ← bag,
SPEED ← minigame, DEFENSE ← 12 h of unbroken good care). *(Battles: on the roadmap.)*

## Hardware

- Board: **[M5Stack StopWatch Dev Kit (C152)](https://shop.m5stack.com/products/m5stack-stopwatch-dev-kit-esp32-s3)**
  — ESP32-S3R8, 16 MB flash, 8 MB OPI PSRAM
- Round 466×466 AMOLED, **CO5300** driver over QSPI (the same panel as the Waveshare board)
- Capacitive touch **CST820B** (I2C 0x15)
- **M5PM1** power management + 450 mAh battery + PWR button, **RX8130CE** RTC,
  **BMI270** IMU, **ES8311** codec → **AW8737A** amp → 1 W speaker, MEMS microphone,
  vibration motor, 2 programmable buttons
- **No microSD slot** — the sprites live in flash (see above)
- Pin map in [`board_config.h`](board_config.h), from the
  [official docs](https://docs.m5stack.com/en/core/StopWatch). In practice M5GFX
  programs all of it; the file is documentation plus the constants the game uses.

## Libraries (Arduino IDE / arduino-cli)

| Library | Author | Use |
|---|---|---|
| M5Unified | M5Stack | board init, touch, RTC, power, IMU, speaker, mic, buttons, vibration |
| M5GFX | M5Stack | CO5300 over QSPI + `M5Canvas` framebuffer in PSRAM |

Both come from the Library Manager. That's the whole list — M5Unified replaces
Arduino_GFX, SensorLib, XPowersLib and the hand-rolled ES8311/I2S driver.

## IDE setup / build

- Board: **M5StopWatch** (M5Stack board package) or **ESP32S3 Dev Module** ·
  Flash **16MB** · PSRAM **OPI PSRAM** (required: the 466×466×16-bit framebuffer
  ≈ 434 KB lives in PSRAM) · Partition Scheme **Custom** · USB CDC On Boot **Enabled**
- The partition table is [`partitions.csv`](partitions.csv), next to the sketch —
  the ESP32 core picks it up automatically. It carves out a 2 MB app and gives
  the rest to the `assets` partition at **0x210000**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=custom"
arduino-cli compile --fqbn "$FQBN" .
arduino-cli upload -p /dev/cu.usbmodemXXXX --fqbn "$FQBN" .

# the sprites are a separate image, flashed once:
python3 tools/pack_assets.py
esptool.py --chip esp32s3 write_flash 0x210000 web/firmware/assets.img
```

`bash tools/build_web.sh` does all of it and drops the two files the web
installer serves.

### Easiest install: the web installer

[`web/index.html`](web/index.html) flashes firmware **and** sprites in one go with
ESP Web Tools (the manifest lists both parts with their offsets). Serve it over
HTTPS or `localhost` and open it in **Chrome/Edge**. See [`web/README.md`](web/README.md).

### Generate the sprites yourself

All sprites come from **[PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)**
(CC BY-NC). To regenerate the whole set:

```bash
python3 tools/pack_pmd.py       # fetch + pack: the 151 + shiny -> tools/sdcard/mons/p[s]NNN.bin
python3 tools/make_thumbs.py    # Pokédex thumbnails (from the PMD sprites) -> thumbs.bin
python3 tools/pack_assets.py    # compress the lot -> web/firmware/assets.img
```

`pack_pmd.py` also takes individual dex numbers, e.g. `pack_pmd.py 7 25`. The
directory is still called `tools/sdcard/` for continuity with TamaPoke, even
though nothing here ever touches a card.

## How to play

On first run you **choose a starter** (Bulbasaur / Charmander / Squirtle). After
that you start with an **egg**. Tap it 3 times or wait and it hatches. From then
on, care for your companion:

**Four stats** that decay: **FOOD**, **JOY**, **ENE** (energy), **HYG** (hygiene).
If one bottoms out it counts as a *slip-up*.

**Buttons (bottom arc, icons):**
- 🍎 **Feed** → food menu: 3 berries (each species has a hidden favourite that
  gives a bonus) and a candy (+happiness but it fattens; weight makes it sluggish).
- ⚽ **Play** → the pokeball minigame (trains SPEED).
- 🌙 **Light** → sleep/wake (recovers energy, dims the screen). While asleep,
  needs decay much slower (rest).
- 🫧 **Bath** → a foam scene that cleans up the poops.

**Touch gestures:**
- Tap the creature = pet it (+happiness, bond).
- Horizontal swipe = open the **Pokédex / gallery**.
- Vertical swipe up = open the **stat card** (4 pages: Profile / Battle / Medals /
  Progress; swipe between them; tap the name on Profile to rename; on Battle the
  "Train strength" button opens the bag).
- Swipe down = **set the clock**, pick the **language**, and set **sound on/off + volume**
  (five steps, −/+ either side of the level bars; the confirmation beep plays at the
  new level so you can tune it by ear).
- Long press (3 s) on the creature = **release** dialog.

**Physical PWR button:** short = screen on/off · long = full power-off
(the RTC stays alive, so time passes even while it's off).

## Decisions: you choose, and you watch

The three life-cycle endings and evolution **don't happen on their own** — when
the conditions are met a button appears and you tap it (so you're present to
witness it), each opening a two-option dialog:

- **Evolution** (red button): *Evolve* (epic animation: halo, rays, sparkles and
  a **flicker between the old and new form**) or *Keep form* (re-offered next level).
- **Farewell** (gold button, final form + 3 days): *Say goodbye* (warm farewell,
  rising hearts → new egg) or *Stay together* (keep your companion; re-offered in
  a day). Tension: a maxed-out friend vs. completing the Pokédex.
- **Runaway** (dark button, total neglect for 1 h): a somber "feels abandoned"
  ending in the rain — caring for the creature cancels it.

## Sprites: PMD SpriteCollab everywhere

- **PMD SpriteCollab** (everything — main screen, stat card, minigame **and the
  Pokédex grid + detail view**): behaviour sprites — `tools/pack_pmd.py` packs
  actions (Idle, Walk L/R, Sleep, Eat, Hurt, Attack, Pose, Nod, DeepBreath) into
  the multi-action **TPK2** format. The engine in `TamaWatch.ino` makes the
  creature wander, gesture, curl up to sleep, chew and wince. Anchored by the feet
  (lowest content row), not the canvas. The Pokédex thumbnails (`thumbs.bin`,
  TPTH) are derived from these by `tools/make_thumbs.py`. `tools/pack_assets.py`
  then deflates the lot into the flash image the firmware reads.
- **In-house workshop** (`tools/sprites.py`): 9 primitive-drawn sprites as a
  fallback + the UI icons. Generates `species.h`. Preview in `tools/sheet.png`,
  emit with `python3 tools/sprites.py emit`.

## Pokédex and species data

`tools/dex_data.py` is the **single source**: name, slug, type (accent colour +
background biome), evolution line with gen-1 levels, rarities and starters.
`tools/dex_stats.py` has the real base stats (from PokéAPI). `tools/gen_names.py`
pulls the **official localized names** from PokéAPI into `tools/dex_names.py`
(only French and German differ in gen 1; Spanish, Italian and Portuguese use the
English ones). `gen_dex.py` emits `dex.h` (the `DEX_TBL[152]` table plus the
per-language name tables and the `dexName()` accessor). The pet's identity is its
Pokédex number (persisted in NVS).

- **Evolution** gen-1 style (levels 16/36/…; stones ≈30, trade ≈40; Eevee
  branches to whichever evolution you're missing). Each slip-up delays it 1
  level; it won't evolve with any stat < 40 or while asleep.

## Battle stats and training

Each creature has ATK/DEF/SPD = real gen-1 base × **genes** (90–110 %, rolled at
hatch) + level + **training**:
- SPEED ← the minigame
- DEFENSE ← sustained good care (12 h with no slip-ups)
- STRENGTH ← the training bag (whacking)

Shown on the Battle page of the stat card. The (hidden) weight goes up with candy
and burns off with training.

## Retention: streak, bond, medals, name

- **Streak** (the player's, persists across creatures): the first care of each
  real day advances the streak; 3/7/30/100 milestones are celebrated; skipping a
  day breaks it. Flame badge on the main screen.
- **Bond** (the creature's): rises slowly with care and petting, drops with slip-ups.
- **Medals** for the individual (level, berry, streak, bond, final form, fit) +
  a global counter. Medals page of the stat card.
- **Name**: touch keyboard; the nickname rules the header and the card.

High streak and bond **improve the egg roll** (rarity and shiny): caring well
always pays off.

## Life cycle, eggs by rarity, languages

The life cycle lasts **3 days** of play. Three endings (all leave a new egg):
**farewell** (final form + 3 days), **release** (long press), **runaway** (all 4
bars at zero for 1 h). Each bred species is recorded in the **bred Pokédex**
(normal and shiny separately).

The egg rolls rarity over the ~79 base forms (47 common / 27 rare / 5 legendary),
**biased towards the lines you're missing** (all 151 are completable), blessed by
a farewell and punished by a runaway. Legendaries only with 25+ registered.
**Shiny** 1/48 (better with streak/bond/farewell).

**Languages:** the UI ships in 6 languages — English (default), Spanish, French,
German, Italian, Portuguese — switchable from the settings screen (swipe down).
**Pokémon names are localized too**: French and German show the official names
(Bulbizarre, Bisasam...); the other languages use the English ones, which is what
those regions officially use for gen 1.

## Backgrounds: biome + real time

The idle screen paints the sky from the **RTC's real time** (dawn / day / dusk /
night with moon and stars) and the ground from the **type's biome** (meadow,
beach, forest, volcano, mountain, snow). Sleeping forces night.

## Layout

- `TamaWatch.ino` — init, game loop, render of every screen, gestures, buttons, motion, serial console
- `board_config.h` — StopWatch pin map, screen constants, brightness levels
- `gfx_compat.h` — Arduino_GFX → M5GFX shim (`GfxCanvas`), so the ~350 `gfx->…` calls are untouched
- `input.h` / `input.cpp` — touch shim over `M5.Touch`, KEYA/KEYB, shake detection, clap detection
- `assets.h` / `assets.cpp` — flash sprite partition: mmap, `tinfl` inflate, TPK2/TPTH parsing
- `pet.h` / `pet.cpp` — pet state and logic (stats, evolution, life cycle, streak/bond/medals, NVS)
- `rtcbat.h` / `rtcbat.cpp` — RX8130CE RTC + M5PM1 power + vibration motor
- `audio.h` / `audio.cpp` — `M5.Speaker` + Game-Boy-style tone synth (non-blocking task) + haptics
- `i18n.h` / `i18n.cpp` — the 6-language string tables
- `dex.h` — GENERATED (`gen_dex.py`): the 151 table
- `species.h` — GENERATED (`sprites.py`): fallback sprites, UI icons, colours
- `partitions.csv` — 2 MB app + the `assets` partition
- `tools/` — pipeline: `dex_data.py` (data), `dex_stats.py`, `dex_names.py` +
  `gen_names.py` (localized names), `gen_dex.py`, `sprites.py` (workshop),
  `pack_pmd.py` / `make_thumbs.py` (packers), `pack_assets.py` (flash image),
  `build_web.sh`, `touch_log.py`
- `tools/sdcard/mons/` — the generated .bin files (PMD, shiny, thumbnails)
- `web/` — the browser installer (ESP Web Tools, one click)

## Serial console (115200, debug)

`STATS` (full state) · `SPEC <dex>` (change species) · `LVL <n>` · `HATCH` ·
`SHINY` · `NICK <x>` · `BYE` / `RUN` (farewell / runaway) · `ABANDON` (force the
runaway-ready state) · `WIPE` (factory reset → new game) · `BEEP` (audio test) ·
`REG` (Pokédex) · `EGGS` (simulate 20 eggs) · `GAL` (gallery) · `CAREDAY` ·
`TIME <epoch>` / `RTCSET <epoch>` · `HEALTH` (uptime + heap for the soak test).

`LS` and `PUT` are gone with the SD card.

To test fast: lower `PET_TICK_MS`, `MINUTES_PER_LEVEL` and `FAREWELL_AGE_MIN` in `pet.h`.

## Roadmap

First run on real hardware — in rough order of what's most likely to need a nudge:

1. **Screen orientation.** The Waveshare panel was mounted upside down and the
   original mirrored the touch axes. Here M5GFX should hand over the right
   orientation; if not, `SCREEN_ROTATION` in `board_config.h` is the one knob.
2. **Shake threshold.** `shakeDetected()` triggers above 0.8 g of deviation.
   Wearing it will say whether that's twitchy or sluggish.
3. **Clap threshold and mic/speaker switching.** `CLAP_LEVEL` in `input.cpp`, and
   whether handing the ES8311 back and forth is as seamless as it looks.
4. **Haptic strengths** in the `HAPTIC` table in `audio.cpp`.
5. **Frame pacing.** The render budget (100 ms, 85 ms in minigames) was tuned for
   Arduino_GFX's DMA flush; M5GFX's `pushSprite` may want a different number.
6. **Soak test** 24–48 h (instrumentation ready: `HEALTH` command/heartbeat).

Inherited from TamaPoke: **wild encounters / battle** — designed, not implemented.

A 3D case isn't on the list: the StopWatch already comes in one, with a lanyard
hole and a magnetic back.

## Credits

All sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
(community, CC BY-NC). Base stats: [PokéAPI](https://pokeapi.co). Pokémon is a ™ of
Nintendo / Game Freak / The Pokémon Company. Non-commercial, personal-use project.
Full list in [`CREDITS.md`](CREDITS.md).

## License

- **Source code** (firmware + tooling): **[MIT](LICENSE)**.
- **Sprites & names**: © Nintendo / Game Freak / The Pokémon Company; pixel art
  from [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab) (CC BY-NC 4.0).
  **Non-commercial use only.**

This is an unofficial fan project, not affiliated with or endorsed by Nintendo.
