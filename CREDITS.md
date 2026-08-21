# Credits

TamaWatch is a **non-commercial, personal-use** project. It does not sell or
commercially redistribute any copyrighted material. Pokémon and all related
names, designs and characters are trademarks and © of **Nintendo / Game Freak /
The Pokémon Company**.

This project is not affiliated with or endorsed by any of those companies.

## Sprites and data

| Resource | Source | Use in the project |
|---|---|---|
| **All sprites** (idle, walk, sleep, eat, hurt, attack…) | [PMD Sprite Collaboration (PMDCollab/SpriteCollab)](https://github.com/PMDCollab/SpriteCollab) | Mystery-Dungeon-style animated sprites used everywhere: main screen, stat card, minigame, and the Pokédex grid + detail view |
| **Gen 1 base stats** | [PokéAPI](https://pokeapi.co) | Real ATK/DEF/SPD/HP for each species |

The **SpriteCollab** sprites are the work of its community of artists under their
own terms (Creative Commons Attribution-NonCommercial 4.0). Per-species/per-author
credit is in the original repository's
[tracker.json](https://github.com/PMDCollab/SpriteCollab/blob/master/tracker.json).
Huge thanks to that whole community for an enormous amount of work.

> **Important if you reuse this repo:** the packaged sprite files
> (`tools/sdcard/mons/*.bin`) are derived from the sources above. Don't
> redistribute them commercially. If you publish the project, the clean approach
> is to distribute **only the code and scripts**, and have each user download and
> package the sprites from the original sources with `tools/pack_*.py` (or the web
> installer).

## Software / hardware

| Component | Author / source |
|---|---|
| M5Unified (board init, touch, RTC, power, IMU, audio, buttons) | [M5Stack](https://github.com/m5stack/M5Unified) |
| M5GFX (CO5300 over QSPI, canvas) | [M5Stack](https://github.com/m5stack/M5GFX) |
| Board and pinout | [M5Stack StopWatch (C152)](https://docs.m5stack.com/en/core/StopWatch) |
| `tinfl` DEFLATE decoder (ESP32-S3 ROM) | [miniz](https://github.com/richgel999/miniz), public domain |
| Web installer | [ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Nabu Casa) |
| Upstream project | [TamaPoke](https://github.com/socquique/TamaPoke) — the original, for the Waveshare board |

TamaWatch's own code (firmware and tools) is original work.
