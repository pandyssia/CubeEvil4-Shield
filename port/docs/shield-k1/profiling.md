# Profiling on the Shield Tablet

The first K1 profiles were taken on 2026-12-12 (findings.md sections 12, 13). What worked is under "Recipe that works on the Shield"; the parts below it describe the upstream tooling, which was not used.

## Recipe that works on the Shield

From the owner's PC with `adb`, game running at the spot to measure.

- Test switches: `am force-stop com.ast.cubeevil4`, then `am start -n com.ast.cubeevil4/com.ast.re4decomp.MainActivity --es coreSettings 'NAME=1'`. They last until the app is closed. Useful: `RE4_GX_THREADS`, `RE4_GX_REUSE` (0 off, 1 on, 2 check).
- Log: `/sdcard/Android/data/com.ast.cubeevil4/files/logs/core-log.txt`; every 600 pictures it gives the game thread's time, the render thread's split and the ring copy.
- Thread load: read `/proc/<pid>/task/*/stat` twice, 40 s apart.
- Profiler: the 32-bit ARM `simpleperf` from AOSP, copied to `/data/local/tmp`, then into the app's folder with `run-as com.ast.cubeevil4 cp`. First `adb shell setprop security.perf_harden 0` (lasts until reboot).
- Record with `-e cpu-clock -f 2000` for 30 s; DWARF call chains do not work on this device. Report: `run-as com.ast.cubeevil4 ./simpleperf report -i perf.data --tids <tid> --sort dso,symbol`.
- Function names need the unstripped libraries of the same build (artifact `symbols-<commit>`, kept 14 days).
- Afterwards: delete both copies of `simpleperf` and `perf.data`, and set `security.perf_harden` back to 1.

## Without `adb`

- The app keeps its own log: **SELECT > Management > Error log > Save report** gives a zip with `logs/core-log.txt` (this run) and `logs/previous/`. Save it before closing the game, or take the previous run from the next one.
- Test switches cannot be set from the menu. A test build has to turn them on itself (`CoreActivity`, gated on `Build.DEVICE` `shieldtablet`) on its own branch, as `shield-gx-null-test` does with `RE4_GX_NULL`.
- When comparing halves or runs, compare cycles (ms x MHz): a lighter load lowers the clock and inflates the milliseconds.

## What to capture (Stage 0 of plan.md)

For each of two fixed scenes (worst view direction and a light direction in the first village area; room r10f in the upstream status doc is the known worst case):
1. Frame pacing: achieved fps and whether game speed holds 100%.
2. Per-thread CPU: game thread, vertex helper, render thread, audio. Use simpleperf.
3. Counts per frame: draws, triangles, converted vertices (the port prints "GX core" log lines and has a debug HUD, `RE4_DEBUG_HUD`).
4. CPU clock during the run (`/sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq`) to confirm the clock sag seen in K1Bench.
5. Core mode: search logcat for `MEM1 is taken in the app's process` (core process fallback) versus none (in-process core).
6. Repeat with `RE4_GX_THREADS=0`, `1`, `2` and with view distance Short and None (settings key `RE4_GX_THREADS` in `test-core-app.ps1:515`, option `-GxThreads`).

## Reading the result

```
python3 port/tools/android_profile.py RAW.txt THREADS.txt [symbol dirs...]
```
- `RAW.txt`: `simpleperf report --sort tid,dso,vaddr_in_file -n`
- `THREADS.txt`: `simpleperf report --sort tid,comm -n`
- Needs the NDK (`ANDROID_NDK_HOME`, default `/opt/android-ndk-r28c`) for `llvm-symbolizer`, and unstripped ARM32 libraries from the core build (`port/tools/whole_build_android.sh`).

## Hypotheses to confirm or refute with the profile

| Hypothesis | Confirming signal |
|---|---|
| Decode dominates (findings cause 1) | `convertVertices` and FIFO parse top the game or helper thread |
| Per-draw port overhead dominates (cause 2) | render thread time per draw far above 1 us; time in `gx_gl.cpp`/`gx_core.cpp` state and uniform code, not in the GL driver (`libGLES_*`/`libnvrm*`) |
| Too few helpers (cause 4) | game thread waits on vertex jobs; changing `RE4_GX_THREADS` moves frame time |
| Software math (cause 5) | `sqrtf`, `sinf`, `cosf`, fdlibm functions or vector-assembly replacements show in hot functions |
| CPU clock sag (cause 7) | `scaling_cur_freq` far below 2218 MHz during the run |
| GPU-bound at the chosen scale | frame time scales with the resolution scale setting; use `EXT_disjoint_timer_query` (present on K1) |

If the GPU turns out to be the limit at a given scale, revisit stages 1 (scale/MSAA defaults) before the CPU stages.

## Static check

```
python3 port/docs/shield-k1/reference/k1_lint.py --root . --format text
```
Last run on upstream `dd6efc3a`: 0 errors, 164 warnings, 2,226 notices (mostly `double` noise). Only a handful of render-path hits are real candidates; see findings.md section 4.

## Handoff convention

Because only the fork owner can run the tablet: give exact PowerShell and adb commands to copy, say where results land (the upstream scripts write to the Desktop folders `RE4-Kern-App` / `RE4-Kern-Pruefung`), and ask for the files back. In the cloud workspace the files can be read after the owner attaches them.
