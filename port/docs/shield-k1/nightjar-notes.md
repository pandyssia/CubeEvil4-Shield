# Notes on the other port: Nightjar (`st4rwhx/Resident-Evil-4-Native-Port`)

Examined as a depth-1 clone in the analysis session. Independent decomp-based native port, **CC0-licensed**. A comment in its `runtime/src/native/native_core.cpp` says it uses no CubeEvil4 code. All numbers are `nightjar` evidence (the authors' own docs), measured on a Galaxy S5+ (Krait 450, homogeneous 4 cores, 32-bit), not on a Shield.

## What it reports
- About 12-17 fps in the first village area after extensive optimization.
- About 49 Mcycles (game thread) + 74 Mcycles (render thread) per frame, against a GameCube-equivalent budget of about 16 Mcycles.
- ART's 32-bit heap measured `0x7C480000-0x91480000`, which overlaps the fixed MEM1 address `0x80000000`.

This is the best evidence that a comparable CPU class stays well below 30 fps in the same scene, even with ideas we have not implemented. Do not promise 60 fps on the K1.

## Techniques worth borrowing (ranked by expected value, `estimate`)

1. **Cross-frame decode and vertex cache** (`runtime/src/hle/gx/fifo_parser.cpp`: `deccache`, `s_vtx_cache`). About 200,000 decoded vertices per frame are mostly identical frame to frame. Additive fallback for display lists that change, plus "volatile overlay" tracking for data that is rewritten. CubeEvil4 has no such cache (`gx_decode.cpp`), so this is the largest gap. See plan.md "Remaining ideas"; the reuse tried on the K1 gave no gain (findings.md sections 10, 11).
2. **Prefetching pointer chains during decode**, in the same file. Cortex-A15 DRAM latency is 126-141 ns (`measured-K1`), so prefetch matters.
3. **A separate FIFO parse thread.** CubeEvil4 already has vertex helper threads but a different split; compare before adopting.
4. **Hard thread pinning on homogeneous 4-core devices** (`runtime/src/core/thread_place.cpp`). CubeEvil4 leaves placement to Android when all cores are alike (`KeepOffSlowCores` in `port/whole/runtime/re4_cpu_info.h`). Only worth testing if the profile shows migration costs.
5. **Removing hidden costs they found:** `thread_local` (emutls) on 32-bit Android, clock-read syscalls and mutex costs. CubeEvil4 samples its split timers (since 1.2.2) and keeps `thread_local` out of hot paths in `gx_gl_shader.cpp` (`code-read`); re-check with the profile.

## Things that look useful but are not
- `runtime/assets/tev_uber.fs` is a stub prototype in desktop GLSL 330. The real path (`runtime/src/hle/gx/tev_shader_gen.cpp`) generates per-config shaders like CubeEvil4. There is no working ubershader to copy.

## Licensing and attribution
CC0 allows reuse, but check each file before copying and keep a note of where ideas came from. Prefer re-implementing against CubeEvil4's own structures (`Re4GxChunk`, `GxCore`).
