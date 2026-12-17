# ShieldEvil4

A fork of **[CubeEvil4 by Andiweli](https://github.com/Andiweli/CubeEvil4-Android)**, modified by
[pandyssia](https://github.com/pandyssia) to run well on the **NVIDIA Shield Tablet** (Tegra K1,
32-bit ARM, Android 7.0). It is not the original CubeEvil4 and not an official release.

**Download:** [releases](https://github.com/pandyssia/CubeEvil4-Shield/releases). Current version: 1.0.0, based on
CubeEvil4 1.3.5.

ShieldEvil4 is an unofficial, non-commercial fan port that runs the original code of the GameCube
version of Resident Evil 4 natively on Android. This repository contains no game data: you need your
own images of both discs of your own copy.

## Goal and status

**Goal:** a steady 30 fps on the Shield Tablet, which also means full game speed (the game logic
runs at 30 Hz).

**Status (2026-12-16):** based on CubeEvil4 1.3.5; in progress, tested on one tablet. The layer that stands in for the GameCube's graphics
chip now runs on a processor core of its own, which frees about 8-9 ms of each 33 ms game frame on the busiest
core. In the measured views of the first area the game holds full speed standing still. Slowdowns have been
recorded while playing; how many remain with the second core has not been measured properly. Fights, crowded
scenes and long sessions have not been measured in full.

The newest changes have been played on the tablet without a reported problem; their speed has not been measured.

What this fork changes:

| Change | Effect on the tablet |
|---|---|
| Vertex ring on by default | the app's benchmark at 2x went from 24.6 to 29.4 pictures a second |
| Fixed a sound thread that ran in a busy loop on 32-bit Android 7 | freed almost a whole core |
| Two vertex helper threads instead of one | about 3.5 ms a picture off the game thread |
| 32-bit core built for VFPv4 | about 1.5 ms a picture off the game's model work |
| The graphics-chip layer on its own core (Shield Tablet only) | about 8-9 ms of each game frame off the busiest core |

The 32-bit build therefore **needs a processor with VFPv4** (Cortex-A7, A15 or newer). It no longer runs on
Cortex-A8 or A9 devices.

Further changes:

- Mipmaps for the game's textures, made off the graphics thread, against shimmering in the distance.
- Faster texture decoding, skinning, sound mixing and texture fingerprinting (NEON). Not yet timed on the tablet.
- Menu: "Distance sharpness", "Smooth cutout edges", clearer help texts, and a switch for the error log. The log
  also records slow moments.
- No update check; the source and release links point to this fork.

Also added: an APK build on GitHub Actions ([.github/workflows/android.yml](.github/workflows/android.yml))
and notes with all measurements in [port/docs/shield-k1/](port/docs/shield-k1/README.md).

## Building

[GitHub Actions](https://github.com/pandyssia/CubeEvil4-Shield/actions/workflows/android.yml) builds
the game core and a release APK on every push that changes the code, and it can be started by hand. Each
successful run offers:

| Artifact | Contents |
|---|---|
| `ShieldEvil4-<commit>` | the APK (`ShieldEvil4-<version>.apk`, a release build) |
| `symbols-<commit>` | unstripped core libraries, to read performance profiles (kept 14 days) |

By default the game core is built for `armeabi-v7a` only, which is what the Shield Tablet needs.

To sign every build with the same key, set the repository secrets `ANDROID_KEYSTORE_BASE64` (a
keystore with one key, base64-encoded) and `ANDROID_KEYSTORE_PASSWORD`. Without them, each build has a
new throwaway signature.

To build on your own PC instead, see [port/docs/lokal-bauen.md](port/docs/lokal-bauen.md) (German,
written for the upstream author's setup).

## Installing

```sh
adb install -r <file>.apk
```

This fork still uses the app ID of the original (`com.ast.cubeevil4`). If a version signed with a
different key is installed, Android refuses the update, and uninstalling **deletes the app's data**,
including imported discs and saves. Export your saves first.

On first start, import **Disc 1** and **Disc 2** (ISO, GCM or RVZ) of the same retail release:
European (`G4BP08`), US (`G4BE08`) or Japanese (`G4BJ08`).

For controls, the app menu, texture packs and other features, see the
[original project](https://github.com/Andiweli/CubeEvil4-Android) and its
[wiki](https://github.com/Andiweli/CubeEvil4-Android/wiki).

## Repository layout

| Path | Contents |
|---|---|
| `port/android-decomp/` | the Android app |
| `port/whole/` | builds the whole game: rewrites, patches and the platform layer |
| `port/tools/`, `port/docs/` | build and check scripts, plans and status |
| `src/`, `include/` | the decompiled game, left unchanged |

The decompilation underneath is by [adonis-singh](https://github.com/adonis-singh/re4). See
[docs/](docs/overview.md) and [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits and license

**CubeEvil4 by Andiweli** - https://github.com/Andiweli/CubeEvil4-Android

| What | Whose | License |
|---|---|---|
| The Android port in `port/` | Andiweli; changes in this fork by pandyssia | GPL-3.0-or-later, with an additional permission for the game code and additional terms (attribution, modified versions, the name): [port/LICENSE](port/LICENSE) |
| The decompilation's own tools, configuration and documentation (`configure.py`, `tools/`, `config/`, `docs/`) | the decompilation's authors | CC0 1.0: [LICENSE](LICENSE) |
| The game code (`src/`, `include/`) | Capcom | none of these: Capcom's property |
| The GameCube SDK and the CRI middleware (`src/lib/`) | Nintendo, CRI Middleware | none of these: their property |
| Libraries and icons from others in `port/` | their authors | their own licenses, see their notices |
| Game data | Capcom | not included: you need your own copy of the game |

## Legal

- **Unofficial fan project.** Not affiliated with, endorsed by, sponsored by or approved by Capcom
  Co., Ltd., Nintendo Co., Ltd. or CRI Middleware Co., Ltd.
- **Trademarks.** Resident Evil, Biohazard and related names, characters and logos are trademarks of
  Capcom. GameCube and Nintendo are trademarks of Nintendo. CRI, ADX and Sofdec are trademarks of CRI
  Middleware. Android is a trademark of Google LLC.
- **Copyright.** Resident Evil 4 © CAPCOM CO., LTD. 2005. The reconstructed game and SDK source in
  this repository remains the property of its owners and is published for research, interoperability
  and preservation only.
- **No game data or textures.** No game data, disc images or replacement textures are included or
  distributed.
- **No warranty.** Provided "as is". Use it at your own risk.
- **Rights holders.** If you represent Capcom, Nintendo or CRI Middleware and have concerns, please
  contact the maintainer of this fork.

If you do not own the game, please buy it, for example Capcom's
[Resident Evil 4 remake](https://www.residentevil.com/re4/).
