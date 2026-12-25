# PS5 Guard — Home Screen App

A native PS5 homebrew title (`PPSA99201`) that puts **PS5 Guard** on the console’s
home screen with the guard logo, and takes the pain out of launching it:

1. Tap **PS5 Guard** on the home screen.
2. If Guard is already running (the API answers on `127.0.0.1:8080..8089`) it is
   reused; otherwise the app streams the bundled payload
   `/app0/assets/ps5-guard.elf` to the payload loader on `127.0.0.1:9021` and waits
   for the API to come up.
3. When `/data/ps5guard/guard.ini` is readable from the app sandbox, the API key is
   passed to the built-in browser as `/?key=…`; the Guard UI exchanges it for a
   session cookie and strips it from the address bar — **one tap, dashboard open**.
4. If the browser cannot be opened, the app stays on a status screen with the URL
   (`HTTP://127.0.0.1:<port>`) and where to find the API key.

It is built on the public
[ps5-native-app-boilerplate](https://github.com/BlackBearRevived/ps5-native-app-boilerplate)
by BlackBearReloaded (GPL-3.0-or-later); all PS5 Guard changes are GPL-3.0-or-later
as well. The Guard payload itself lives in
[m7md301/PS5-Guard](https://github.com/m7md301/PS5-Guard) and is bundled at build
time under `assets/ps5-guard.elf`.

## Requirements

- A jailbroken PS5 whose payload loader listens on TCP 9021 after boot (Y2JB →
  kstuff / OnionHEN / etaHEN chain on FW 13.60).
- `ShadowMountPlus` (or another title loader) that registers folders from
  `/data/homebrew`.
- PS5 Guard v1.0.2 or newer (bundled; `/?key=` one-click login).

## Install

1. Download the release ZIP (`PPSA99201.zip` / release asset) and extract it so that
   `/data/homebrew/PPSA99201/` contains `eboot.bin`, `sce_sys/`, `sce_module/`,
   `assets/ps5-guard.elf`, etc.
2. Let ShadowMount+/the loader rescan (or reboot the console). The **PS5 Guard** tile
   appears on the home screen with its logo.
3. Launch it. The first launch starts the Guard payload and opens the PS5 web
   browser on the dashboard. Later launches reuse the running guard.

If the payload loader (9021) is not up yet, the app shows a short instruction
screen (“START Y2JB FIRST, THEN OPEN PS5 GUARD AGAIN”).

## Build

The repository is the native app boilerplate with a custom `src/main.cpp`, a custom
`sce_sys/icon0.png`, and PS5 Guard embedded in `assets/ps5-guard.elf`.

```sh
make            # fetch pinned public SDK/runtime deps, build, package dist/PPSA99201(.zip)
make test       # host tests
make assets-check
```

CI (`.github/workflows/tooling.yml`) runs lint, host tests, builds the title folder
and ZIP, and uploads it as an artifact on every push. Update
`assets/ps5-guard.elf` from a new PS5-Guard release and push to rebuild.

App identity: `PPSA99201`, content ID `UP9000-PPSA99201_00-PS5GUARD00000000`,
name `PS5 Guard`, content version `1.000.050` (`sce_sys/param.json`).
The title is a media-area app (`applicationCategoryType` `65536`, `contentBadgeType` 2), so
the tile lists under Media on the home screen.

## Notes and limits

- The app does not include or run the guard code in-process; it starts the bundled
  payload (which runs outside the app sandbox, with full `/data` access). If
  `guard.ini` cannot be read from the app sandbox, the browser opens at the guard
  login screen instead; enter the `api_key` from `/data/ps5guard/guard.ini` once —
  the session cookie persists in the PS5 browser.
- If the browser call returns an error, the app displays the dashboard URL so it can
  be opened manually from the PS5 web browser or a phone on the same network.
- The Guard HTTP port must be the one from the payload’s `guard.ini` (probed
  8080..8089). If old guard instances occupy these ports, reboot the console.
- This is a homebrew title for personal use; it is not affiliated with Sony or
  PlayStation. Use at your own risk.
