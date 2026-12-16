# Shield Tablet (Tegra K1) performance effort: index

**Audience:** AI agents (and humans) working on this fork. Read this file first, then only the files your task needs.
**Fork:** `pandyssia/CubeEvil4-Shield`, forked from `Andiweli/CubeEvil4-Android` at commit `dd6efc3a` (version 1.3.0).
**Goal:** make CubeEvil4 run well on the NVIDIA Shield Tablet (Tegra K1, 32-bit ARM, Android 7.0). Today it runs 10-60 fps in the first area depending on view direction and cannot hold 100% game speed (user observation, one tablet).
**Status (2026-12-15):** the GX layer runs on its own thread on the Shield Tablet (findings.md section 18), on top of four smaller changes (sections 7-15). `master` is the working state. A 23-minute session with the thread always on had no crash; the village arrival ran below full speed for about 40 s (section 19). Sections tagged `code-read` or `estimate` that predate the measurements are superseded where a `measured-K1` section disagrees.

## Files

| File | Read it when |
|---|---|
| [findings.md](findings.md) | You need to know why the port is slow on the K1, with evidence levels and code locations |
| [plan.md](plan.md) | You are about to implement something; what is done, what is next, the ground rules |
| [gp-thread-design.md](gp-thread-design.md) | You touch `gx_decode.cpp` or `gx_fifo.cpp`: how the layer thread works and what can go wrong |
| [k1-hardware.md](k1-hardware.md) | You need K1 facts (CPU, GPU, GL extensions, measured costs) condensed for this project |
| [decisions.md](decisions.md) | You wonder why something is out of scope (Vulkan, extras, exactness) or what the user decided |
| [agent-review.md](agent-review.md) | You want to use many small agents for code review: what worked, what did not |
| [profiling.md](profiling.md) | You want to capture a profile on the tablet or check a hypothesis |
| [nightjar-notes.md](nightjar-notes.md) | You want ideas from the other port (`st4rwhx/Resident-Evil-4-Native-Port`) |
| [reference/k1-reference.md](reference/k1-reference.md) | Full K1 measurement reference supplied by the user (K1Bench app, 36 KB; open one section at a time) |
| [reference/k1-agent-rules.md](reference/k1-agent-rules.md) | Review rules and evidence levels from the user's K1 guideline set |
| [reference/k1_lint.py](reference/k1_lint.py) | Static linter for K1 pitfalls: `python3 port/docs/shield-k1/reference/k1_lint.py --root . --format text` |

## Rules that still apply (from the root `CLAUDE.md`, which is authoritative)

- Do not modify `src/` or `include/`. Port changes go through `port/tools/whole_prepare.py`, replacement headers in `port/whole/include/`, or small checked patches in `port/whole/patches/` (each patch is listed in `port/docs/whole-program-status.md`).
- No game files or disc images in the repo.
- Commit messages in English. In-app text, error reports and file names in English.
- The project owner of upstream does not program and answers in German; the fork owner writes English. Reply in the language the person writes in.
- Device tests use the existing scripts (`port/scripts/test-core-app.ps1`, `port/tools/android_profile.py`) and the ADB lock in `port/docs/adb-coordination.md`. Those scripts were written for a Windows PC plus a Retroid, not a Shield; expect to adapt them.
- A milestone counts as done only when its test actually ran. Say plainly what was not tested.

## Evidence levels used in these notes

| Tag | Meaning |
|---|---|
| `measured-K1` | Measured on a Shield Tablet (user's K1Bench data in `reference/`) |
| `measured-other` | Measured on another device by upstream (numbers in `port/docs/whole-program-status.md`, `leistungsprofil-plan.md`) |
| `code-read` | Read in the source; behavior inferred, not run |
| `nightjar` | Reported by the Nightjar port's own docs, on a Galaxy S5+ |
| `estimate` | Reasoned arithmetic or heuristic |
| `unverified` | Needs a measurement on the K1 before anyone relies on it |

## Open items (as of 2026-12-15)

1. Confirm on the `master` build what the session in section 19 does not show in its analysis: a video, inventory and map, saving at a typewriter.
2. Measure play with the thread on: how many late pictures are left, and what the slow ones cost.
3. The village fight's limit is the render thread (section 19, from log lines only): profile it. Still open: a session of 30 minutes or more (heat, clocks).
4. A profile of a build with matching symbols: most of `libre4_platform.so`'s time is still unnamed.
5. Before the thread is used on any other device: core placement and the performance hint do not know about it, and `coreCpuUs` (the app's benchmark) now times it instead of the game thread.
6. Branch `shield-slow-log` adds a `slow:` line to the error log (2 s windows under 28.5 new pictures a second: busy share of each thread, draws, GPU, loading, clocks) and the build's commit to `device.txt`. Not yet run on the tablet. Off with the app menu's "Record the error log".
7. License check of upstream (the app's name among other terms) before publishing builds from the fork.

## Branches

| Branch | What it holds |
|---|---|
| `master` | the working state |
| `shield-gp-thread` | the layer thread's test build (switches every 30 s, logs each half) |
| `shield-gx-putpath` | the overlap measurement (`RE4_GX_MEASURE`) |
| `shield-gx-null-test` | the layer switched off on a timer (`RE4_GX_NULL`) |
| `shield-k1-docs` | early notes, all merged |

The three test branches are records of how the numbers were taken and are not to be merged.
