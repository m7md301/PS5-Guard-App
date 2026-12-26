# PS5 Guard — Home Screen Tile

A tiny **Media-tab tile** (`PPSA99362`) that opens the PS5 Guard dashboard in the
console's web browser. The tile is a deeplink: tapping **PS5 Guard** does not run an
app — the system opens the built-in browser straight at
`http://127.0.0.1:8081/`, so there is no black screen and no app sandbox.

It is built on the public
[ps5-native-app-boilerplate](https://github.com/BlackBearRevived/ps5-native-app-boilerplate)
by BlackBearReloaded (GPL-3.0-or-later); all PS5 Guard changes are GPL-3.0-or-later
as well. The Guard payload itself lives in
[m7md301/PS5-Guard](https://github.com/m7md301/PS5-Guard).

## How it works

`sce_sys/param.json` carries three fields that decide everything:

| Field | Value | Effect |
| --- | --- | --- |
| `applicationCategoryType` | `65536` | The tile is listed in the **Media** tab (وسائط), not Games |
| `contentBadgeType` | `2` | The "Other" app badge that goes with a media tile |
| `deeplinkUri` | `http://127.0.0.1:8081/` | What the tile opens: the console browser at the Guard dashboard |

When `deeplinkUri` is present the console opens the browser instead of running
`eboot.bin`. The payload is **not** started by the tile — run PS5 Guard through
Payload Manager's autoload (or any payload loader) so its API is listening on the
port from `guard.ini` (default `8081`).

## Requirements

- A jailbroken PS5 (FW 13.60) with a loader that registers folders from
  `/data/homebrew` (ShadowMountPlus or similar).
- PS5 Guard payload installed and running (e.g. added to pldmgr autoload). It
  listens on `127.0.0.1:8081` by default; if you changed `port` in
  `/data/ps5guard/guard.ini`, use that port in `deeplinkUri` too.

## Install

1. Download `PPSA99362.zip` from the release page and extract it so that
   `/data/homebrew/PPSA99362/` contains `eboot.bin` and `sce_sys/` (with
   `param.json` and `icon0.png`).
2. Let ShadowMount+ rescan (it rescans while you are on the home screen; a reboot
   also works).
3. The **PS5 Guard** tile appears in the **Media** tab. Tap it — the browser opens
   the Guard dashboard.

First time in the browser you may be asked for the API key: it is the `api_key`
in `/data/ps5guard/guard.ini`. Enter it once; the session cookie is kept by the
PS5 browser.

**One-tap login (optional):** append your own key to the deeplink in
`sce_sys/param.json`:

```json
"deeplinkUri": "http://127.0.0.1:8081/?key=YOUR_API_KEY"
```

After editing the deeplink or the category, delete the tile on the console
(Options → Delete) and let ShadowMount re-register it — the home screen keeps a
tile's category and deeplink from its first registration.

### Upgrading from the older app release (1.000.040 / 1.000.050)

Older releases ran a native app that started the payload itself. If your tile is
still under **Games**, delete that tile once (Options → Delete), wait for
ShadowMount to re-register it (or reboot) — it now shows up under **Media** and
opens the browser directly. Your Guard data and settings in `/data/ps5guard` are
not touched.

### Title ID change: `PPSA99201` → `PPSA99362` (1.000.053)

`PPSA99201` turned out to be used by another PS5 homebrew project (the Orbitals
PS5-Port). Starting with 1.000.053 the tile identity is `PPSA99362`
(content ID `UP9000-PPSA99362_00-PS5GUARD00000000`). That makes it a new tile:
install the new `PPSA99362` folder and delete the old `PPSA99201` tile/folder once.
Nothing else changes — same deeplink `http://127.0.0.1:8081/` and the same Guard
data directory.

## Build

```sh
make            # fetch pinned public SDK/runtime deps, build, package dist/PPSA99362(.zip)
make test       # host tests
make assets-check
```

CI (`.github/workflows/tooling.yml`) runs lint, host tests, builds the title folder
and ZIP, and publishes the release for the version in `sce_sys/param.json`.
Update `assets/ps5-guard.elf` from a new PS5-Guard release and push to rebuild.

App identity: `PPSA99362`, content ID `UP9000-PPSA99362_00-PS5GUARD00000000`,
name `PS5 Guard`, content version `1.000.053` (`sce_sys/param.json`).

## Notes and limits

- The tile is only a shortcut to `http://127.0.0.1:8081/`; it does not include or
  run the guard code. If the Guard payload is not running, the browser shows a
  connection error — start the payload (or check the autoload) and open the tile
  again.
- Home screen keeps the category and deeplink from a tile's first registration:
  after changing `applicationCategoryType`, `contentBadgeType` or `deeplinkUri`,
  delete the tile and let it be registered again.
- This is a homebrew title for personal use; it is not affiliated with Sony or
  PlayStation. Use at your own risk.
