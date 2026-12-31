# PS5 Guard — Home Screen Tile

A tiny **Media-tab tile** (`PPSA99362`) for PS5 Guard. Tapping **PS5 Guard** runs a
small native launcher: it looks for a running Guard API on `127.0.0.1:8080..8089`;
otherwise it streams the bundled Guard payload (`assets/ps5-guard.elf`) to the
payload loader on `127.0.0.1:9021`, waits until the API answers, then opens the
PS5 browser on the dashboard. No separate payload install or autoload entry is
needed — the payload loader (elfldr, part of every jailbroken setup) is enough.

It is built on the public
[ps5-native-app-boilerplate](https://github.com/BlackBearRevived/ps5-native-app-boilerplate)
by BlackBearReloaded (GPL-3.0-or-later); all PS5 Guard changes are GPL-3.0-or-later
as well. The Guard payload itself lives in
[m7md301/PS5-Guard](https://github.com/m7md301/PS5-Guard).

## How it works

`sce_sys/param.json` carries two fields for the shelf and the version:

| Field | Value | Effect |
| --- | --- | --- |
| `applicationCategoryType` | `65536` | The tile is listed in the **Media** tab (وسائط), not Games |
| `contentBadgeType` | `2` | The "Other" app badge that goes with a media tile |

There is no `deeplinkUri`: the tile runs `eboot.bin` (the launcher), which starts
the bundled payload if needed and then opens the browser on the port from
`/data/ps5guard/guard.ini` (default `8081`).

## Requirements

- A jailbroken PS5 (FW 13.60) with a loader that registers folders from
  `/data/homebrew` (ShadowMountPlus or similar).
- A PS5 Guard payload loader on `127.0.0.1:9021` (elfldr, as in OnionHEN / etaHEN).
  The tile sends the bundled payload to it when no Guard API answers. If you
also want Guard to watch from boot, keep it in Payload Manager's autoload; the
tile still reuses the running API.

## Install

1. Download `PPSA99362.zip` from the release page and extract it so that
   `/data/homebrew/PPSA99362/` contains `eboot.bin` and `sce_sys/` (with
   `param.json` and `icon0.png`).
2. Let ShadowMount+ rescan (it rescans while you are on the home screen; a reboot
   also works).
3. The **PS5 Guard** tile appears in the **Media** tab. Tap it — the launcher
   starts the bundled Guard payload if it is not running, then opens the browser
   on the dashboard (it can take a few seconds; a black screen shows meanwhile).

The launcher reads the API key from `/data/ps5guard/guard.ini` when the sandbox
lets it read that file and adds the one-tap `?key=` login to the URL. If the
browser asks for the key anyway, it is the `api_key` in that file; the session
cookie is kept by the PS5 browser.

**No loader on 9021?** The launcher draws a status screen with the URL to open
and what is missing; nothing breaks. (Tapping the tile cannot start the payload
without a payload loader.)

### 1.000.064

Bundles PS5 Guard **v1.4.1** in `assets/ps5-guard.elf`: fixes the dashboard JS
syntax error (missing comma in the English bulletin jokes) that left the UI
stuck at «جارٍ الاتصال» with no cards.

### 1.000.063

Bundles PS5 Guard **v1.4.0** in `assets/ps5-guard.elf`: Brother Eye 696-feature
EMBER model (`ember696.bin`): byte/entropy histogram and 177 string features,
console-tested; model test AUC .99313 / evasive challenge 62.7% @0.30.

### 1.000.062

Bundles PS5 Guard **v1.2.0** in `assets/ps5-guard.elf`: Brother Eye — the on-console
ELF classifier (`ember` field on report entries), plus the small satellite in the
Gotham hero sky.

### 1.000.061

Bundles PS5 Guard **v1.1.7** in `assets/ps5-guard.elf`: 57 bulletin jokes per language
(13 new Gotham-noir Brother Eye lines).

### 1.000.060

Bundles PS5 Guard **v1.1.6** in `assets/ps5-guard.elf`: the bulletin now has 44 jokes
per language, four of them introducing Brother Eye (plus v1.1.5's report JSON fix).

### 1.000.059

Bundles PS5 Guard **v1.1.5** in `assets/ps5-guard.elf`: the findings' evidence list
now serializes valid JSON when a finding has several items (missing commas broke
`/api/report`). Same launcher, same tile identity.

### 1.000.058

Bundles PS5 Guard **v1.1.4** in `assets/ps5-guard.elf`: the hero skyline no longer has
the steeple cross and takes a light dusk tint. Same launcher, same tile identity.

### 1.000.057

Bundles PS5 Guard **v1.1.3** (40 bulletin jokes per language, four new Claude ones) in
`assets/ps5-guard.elf`. 1.000.056 already launches the bundled payload through the
loader on 9021, so this is an in-place update — no deeplink or tile identity change.

### Upgrading from the deeplink releases (1.000.051–1.000.055)

1.000.056 switches back to the launcher: the tile runs its `eboot.bin`, starts the
bundled payload through the loader on 9021 when needed, then opens the browser.
That removes the need to install/autoload the payload separately; a payload that
is already running is reused. The Media tab fields stay the same. Delete the old
`PPSA99362` tile once (Options → Delete) and let ShadowMount re-register it so the
new `param.json` (no `deeplinkUri`) is picked up. Guard data in `/data/ps5guard`
is not touched.

### Title ID change: `PPSA99201` → `PPSA99362` (1.000.053)

`PPSA99201` turned out to be used by another PS5 homebrew project (the Orbitals
PS5-Port). Starting with 1.000.053 the tile identity is `PPSA99362`
(content ID `UP9000-PPSA99362_00-PS5GUARD00000000`). That makes it a new tile:
install the new `PPSA99362` folder and delete the old `PPSA99201` tile/folder once.
Nothing else changes — same Guard data directory and dashboard port.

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
name `PS5 Guard`, content version `1.000.064` (`sce_sys/param.json`).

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
