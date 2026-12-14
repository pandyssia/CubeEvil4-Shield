# Plan: K1 performance work

Findings and evidence: [findings.md](findings.md). Scope decisions: [decisions.md](decisions.md). Status (2026-12-14): parts of stages 0, 1, 2 and 4 are done, see "Results"; what is proposed now is at the end, "Proposal after the layer test", and takes the place of the order of stages 3-5. The user's stated direction: get culling in place, build a GameCube-like efficient CPU/GPU relationship, drop Vulkan and extras on the K1.

## Ground rules

1. **Measure first.** No K1 profile exists. Stage 0 comes before anything else. Do not claim gains without before/after numbers from the tablet.
2. **Gate on the K1.** Every K1-specific path is keyed on device detection (GL renderer string containing "Tegra K1" / `NVIDIA Tegra K1`, ARM32, API 24) so other devices behave exactly as upstream. This keeps rebasing on upstream easy and allows upstreaming generic parts.
3. **Exactness may be relaxed on the K1 only** (user decision), but not by a blanket `-ffast-math`: it changes NaN handling and float-to-int clamp behavior the game relies on (see decisions.md). Prefer targeted changes (hardware sqrt, NEON on named hot loops).
4. **Do not touch `src/` or `include/`.** Use `port/tools/whole_prepare.py`, `port/whole/include/`, `port/whole/patches/`; record each patch in `port/docs/whole-program-status.md`.
5. Keep a one-line before/after table in this file for every stage (add a "Results" section; do not rewrite history).
6. Small, separately revertible commits. Branch per stage. Push after each step (root `CLAUDE.md`).

## Stage 0: baseline (no code risk)

- Capture frame time and simpleperf on the Shield at fixed spots: first area looking toward the worst direction, and a light direction (profiling.md). Record: game-thread ms, render-thread ms, draws per frame, vertices per frame, CPU clock, which core mode (in-process or core process).
- Try `RE4_GX_THREADS=0,1,2` and the existing view-distance setting ("Sichtweite": Short/None) and note the effect.
- Output: a table in `findings.md` replacing `estimate` tags with `measured-K1` where the profile confirms.

## Stage 1: configuration, no engine change

| Item | Where | Notes |
|---|---|---|
| Classify Tegra K1 | `PerfProfile.java` (`WEAK_GPU`, `cpuWeak`, `benchTop`, `guess`) | Treat K1 as weak GPU and tight CPU. Avoid the Low-profile side effect of `lowMemory` if it hurts. Generic fix; candidate for an upstream PR. |
| K1 default view distance | existing "Sichtweite" option | Stricter default on K1. Cheapest culling win (65% fewer draws in r10f worst case "None"). |
| K1 default worker count | `gx_decode.cpp:1560` `defaultWorkers()` | Set from stage 0 result. Generic 4-core fix; candidate for upstream. |
| Drop Vulkan path for K1 | renderer selection | Force GLES on K1. |
| Disable optional extras on K1 | graphics options | Keep MSAA, resolution scale, anisotropic filtering optional. |
| Compiler flags for the K1 build | `port/whole/CMakeLists.txt`, `port/tools/whole_build_android.sh` | `-mcpu=cortex-a15` first (hardware `sdiv`). `-mfpu=neon-vfpv4` only with a plan for `-ffp-contract`: `vfma` is blocked while it is `off`. Verify game output is unchanged on a scripted room walk before accepting. |

## Stage 2: cheap CPU hotspots (after stage 0 shows them)

- Hardware `sqrtf` and friends instead of fdlibm software versions in hot paths.
- NEON for the scalar-C replacements of the SDK paired-singles vector assembly, and for `convertVertices` in `gx_decode.cpp`. Optimize only what simpleperf shows.
- Persistent-mapped vertex ring on K1 (`vertexRing`; `GL_EXT_buffer_storage` is present).
- Reduce program switches by sorting only where draw order is not semantically fixed; consider a TEV ubershader for the simplest state keys (note the Nightjar ubershader is a stub, so there is no reference to copy).

## Stage 3: culling

1. **Distance culling per display list** using a cached bounding volume (computed once from decoded vertices). Cull before decode and state work so the CPU saves time, not just the GPU.
2. **Occlusion culling** against a small depth map from the previous frame. An async PBO depth readback already exists (`SnapshotDepth`/`DeliverDepth` in `gx_gl.cpp`). Risk: one frame of delay causes pop-in; mitigate with conservative bounds and a "recently visible" grace period.
3. Keep frustum culling in the game as is (`geometry.cpp`, `trans_ot.cpp`).
- **Open question the user has not answered:** scope the bounding-volume and occlusion test against the existing depth readback first?

## Stage 4: decode cache

Cache decoded geometry across frames (key on display-list address plus a content hash, with an additive fallback for display lists that change). Nightjar reports roughly 200,000 decoded vertices per frame, mostly identical frame to frame, and a "volatile overlay" mechanism for data that changes (nightjar-notes.md). Expect the biggest single CPU win here (`estimate`).

## Stage 5: GPU-driven submission (largest rewrite; only if the profile still shows submission as dominant)

Design sketch for the "GameCube-like CPU/GPU relationship":
- Decode static geometry once; keep it resident in GPU buffers.
- Each frame the CPU writes small draw records (object, matrix slot, state id) into a persistent mapped buffer (`GL_EXT_buffer_storage`).
- A compute shader culls (distance, view, occlusion vs previous depth) and emits draws through `glMultiDrawElementsIndirectEXT` (`EXT_multi_draw_indirect`, `EXT_base_instance` are present on K1).
- Limits to resolve: transparency needs fixed draw order (batch only runs with identical state); up to 8 textures per GameCube draw and bindless textures are not in the K1 extension list (batch by material or use texture arrays); skinned characters, mirror/water passes and EFB copies need special paths.
- What K1 hardware features do **not** give: the 128 KB GPU L2 is an ordinary cache, there is no tile memory or eDRAM framebuffer, 48 KB shared memory exists only inside compute shaders, and framebuffer compression plus hierarchical-Z are automatic (they save GPU bandwidth, not CPU time). Front-to-back order made hierarchical-Z 15x faster in the K1 test, but the game's draw order is fixed.

## What would it take to reach 60 fps

Game logic is locked at 30 Hz, so 60 fps means interpolated frames (existing 60 fps mode) with the render path fitting 16.7 ms. Today's measured costs on other devices (game thread 8-9.5 ms on Retroid, 25-34 ms on weak phones, 28-30 ms in busy scenes) show that on the K1 even 33 ms is at risk in busy scenes. 60 fps needs the render-thread and decode cost cut by roughly 3x or more in busy scenes (`estimate`): stages 3, 4 and likely 5 together. Treat as a stretch goal.

## Results (fill in as stages complete)

| Stage | Change | Scene | Before | After | Date | Commit |
|---|---|---|---|---|---|---|
| 1 | Vertex ring on by default (`CoreMenu.vertexRing`, gated on `Build.DEVICE` = `shieldtablet`) | r11b benchmark, 2x | 24.6 fps (ring off) | 29.4 fps (ring on) | 2026-12-12 | `fcd0df86` |
| 0 | Sound thread busy loop on 32-bit Android 7 fixed (`CoreAudio.track`) | r100 | `AudioTrack` thread about 95 % of a core | 0.1 % | 2026-12-12 | `54bdbb24` |
| 1 | Two vertex helpers by default (`CoreActivity`) | r100, 145k vertices, 2x | game thread 28.3 ms | 24.7 ms | 2026-12-12 | `e2586769` |
| 4 | Reuse of converted vertices (`RE4_GX_REUSE=1`) | r100, 153k vertices | about 26 ms (scaled from 24.7 ms) | 27.2 ms, no gain, left off | 2026-12-12 | `57e77a51` |
| 1 | 32-bit core built for VFPv4, so `fmaf` is in hardware | r100, lighter view | game "models" 3.0-3.1 ms | 1.4 ms | 2026-12-12 | `24c9d505` |
| 2 | Ring mapped without the coherent bit | r100 | copy 4.4 ms for 5.0 MB | 4.6 ms for 5.3 MB, no gain, removed | 2026-12-12 | `08004d82` |
| 0 | Cost of the GX layer above command reading (`RE4_GX_NULL`, test branch) | r100, 150k vertices | game thread 58-60 M cycles a picture | 34-35 M with it off: 9-11 ms at 2.2 GHz | 2026-12-14 | `db950a36` |

## Proposal after the layer test (2026-12-14, not yet approved)

Order suggested by a second review and agreed with here. Savings are estimates for the game thread, not measurements.

| Phase | What | Game thread | Visual risk |
|---|---|---|---|
| 0 | Measure the layer's cost by switching it off | done: 9-11 ms, above the 6 ms condition | none |
| 1 | Cheap command put path: inline store into a fixed buffer instead of `put` > `feed` > `vector::insert`; `memcpy` in `toMemory` (`gx_fifo.cpp`, `re4_gx_fifo.h`, `gx_decode.cpp`) | 1.5-2.5 ms | none expected (same bytes) |
| 2 | GP thread: the game thread only writes the command bytes into a ring; decode, display lists, state and textures run on their own thread. It must catch up at PE_DONE, the tokens and the retrace | 5-10 ms | medium: the layer reads game memory later than now |
| 3 | Keep static display-list geometry converted and in graphics memory | 1-3 ms; much less helper and render work | high: stale geometry if a change is missed |
| 4 | Vertex conversion in the vertex shader, only if still limited | little | not rated |

Phase 2 behind a switch, so both ways can be compared and the old one kept. Check: the same chunk bytes as today over
the PC room tour (needs a compiler and the disc data; the owner's PC has no compiler), then fewer slow pictures on the
tablet. Dropped for now: replacing the SDK's GX functions, packing the vertex format, more work on vertex reuse.

**Result (2026-12-14):** step 2 built on `shield-gp-thread` and measured on the K1: about 8-9 ms of the game thread's
33 ms freed, no crash after one fix (findings.md section 18). On `master`, on by default for the Shield Tablet.
