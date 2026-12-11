# Shield Tablet (Tegra K1) performance effort: index

**Audience:** AI agents (and humans) working on this fork. Read this file first, then only the files your task needs.
**Fork:** `dleer/CubeEvil4-Shield`, forked from `Andiweli/CubeEvil4-Android` at commit `dd6efc3a` (version 1.3.0).
**Goal:** make CubeEvil4 run well on the NVIDIA Shield Tablet (Tegra K1, 32-bit ARM, Android 7.0). Today it runs 10-60 fps in the first area depending on view direction and cannot hold 100% game speed (user observation, one tablet).
**Status:** analysis and planning only. No code has been changed for the K1 yet. No K1 profile exists. Every cause below is **reasoned from code and docs**, not measured on the tablet.

## Files

| File | Read it when |
|---|---|
| [findings.md](findings.md) | You need to know why the port is slow on the K1, with evidence levels and code locations |
| [plan.md](plan.md) | You are about to implement something; staged work plan, gating rules, expected gain |
| [k1-hardware.md](k1-hardware.md) | You need K1 facts (CPU, GPU, GL extensions, measured costs) condensed for this project |
| [decisions.md](decisions.md) | You wonder why something is out of scope (Vulkan, extras, exactness) or what the user decided |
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

## Open items (as of 2026-12-11)

1. Capture a simpleperf + frame-time profile on the Shield (see profiling.md). Nothing else is trustworthy until this exists.
2. Confirm whether the Shield uses the in-process 32-bit core or the fallback core process (log line: "MEM1 is taken in the app's process (by ...)").
3. Decide the first implementation step (plan.md, stage 0 or 1).
4. License check of upstream before publishing builds from the fork.
5. Decide whether to add a Shield pointer to the root `CLAUDE.md` (a rule change, so ask the owner first). The root `AGENTS.md` added with these docs already points here.
