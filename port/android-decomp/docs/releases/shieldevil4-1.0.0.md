# ShieldEvil4 1.0.0

A fork of [CubeEvil4 by Andiweli](https://github.com/Andiweli/CubeEvil4-Android), modified by
[pandyssia](https://github.com/pandyssia) for the NVIDIA Shield Tablet. Not the original CubeEvil4 and not an
official release. Based on CubeEvil4 1.3.5.

> Keep a copy of your saves (app menu → Management → Export Player Data (.zip)). If an official CubeEvil4 is
> installed, Android refuses this APK until you uninstall it, which deletes its data.

For 32-bit ARM with VFPv4 (Cortex-A7, A15 or newer), Android 7.0 or later. Tested on a Shield Tablet K1 only.

## Fixed

- Sound thread busy-looping on 32-bit Android 7.

## New

- The graphics-chip layer runs on its own processor core on the Shield Tablet.
- Mipmaps for the game's textures, so distant surfaces no longer shimmer.
- "Distance sharpness" and "Smooth cutout edges" picture options.
- The error log records slow moments and can be switched off.

## Changed

- Faster texture decoding, skinning, sound mixing and texture checks (NEON); the gain has not been timed.
- Menu explanations open from a ? button at the end of each option row (Y on a controller), one at a time; several labels and texts are corrected.
- The renderer choice and the Vulkan options are gone: the app uses OpenGL ES.
- No update check; links point to this fork.

Source code: the tag `shieldevil4-1.0.0` of this repository, under the licences in [LICENSE](../../../../LICENSE)
and [port/LICENSE](../../../LICENSE).

---

Unofficial fan project, not affiliated with Capcom, Nintendo or CRI Middleware. You need your own copy of the game
(both discs); no game data is included.
