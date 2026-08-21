# TamaWatch web installer

A one-click page that flashes firmware **and** sprites from the browser
(Chrome/Edge), with no Arduino and no drivers. It uses
[ESP Web Tools](https://esphome.github.io/esp-web-tools/).

TamaPoke needed two steps here — flash, then push ~40 MB of sprites to a microSD
over Web Serial for eight to ten minutes. The StopWatch has no card slot, so the
sprites ride along inside the flash image (compressed to ~1.2 MB), and the whole
install is one button and about a minute.

## Contents

- `index.html` — the page.
- `manifest.json` — ESP Web Tools config: **two parts**, the firmware at `0x0`
  and the sprite image at `0x210000` (2162688 decimal — the offset of the
  `assets` partition in [`../partitions.csv`](../partitions.csv)).
- `firmware/tamawatch.bin` — bootloader + partition table + app, flashable at `0x0`.
- `firmware/assets.img` — all the sprites, DEFLATE-compressed (`TWAS` format).

> If you ever change the `assets` offset in `partitions.csv`, change it in
> `manifest.json` and `tools/build_web.sh` too. Nothing checks it for you.

## Regenerate

```bash
bash tools/build_web.sh        # recompiles -> tamawatch.bin AND rebuilds assets.img
```

Or the sprite image alone, when only the sprites changed:

```bash
python3 tools/pack_assets.py
```

## Test locally

ESP Web Tools needs a **secure context**: `https://` or `http://localhost`.

```bash
cd web && python3 -m http.server 8000
# open http://localhost:8000 in Chrome/Edge
```

## End-user flow

1. Plug the StopWatch in over USB-C.
2. **Install TamaWatch** → pick the port, wait ~1 minute.
3. Restart → choose your starter and play.

Updating later: install **without** erasing and the save survives. A full erase
wipes the saved pet (the sprites get rewritten either way).

## Repo size

`assets.img` is ~1.2 MB and **is committed** — it has to be there for the
installer to work, and at that size it's not worth the indirection of a release
asset. `tools/sdcard/mons/` (the ~40 MB of uncompressed sprites it's built from)
is kept too, so the image can be rebuilt without re-downloading from SpriteCollab.

All sprites are from PMD SpriteCollab, CC BY-NC (non-commercial sharing with
attribution is allowed); see [`../CREDITS.md`](../CREDITS.md).

## Deploy (GitHub Pages)

1. Repo settings → Pages → serve from `main`, folder `/web` (or move `web/` to
   `docs/`). Pages gives you HTTPS automatically.
2. The URL ends up at `https://<user>.github.io/<repo>/`.

## Limitations

- Desktop **Chrome/Edge** only (Web Serial isn't in Firefox/Safari).
