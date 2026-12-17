# AGENTS.md

This is `pandyssia/CubeEvil4-Shield`, a fork of `Andiweli/CubeEvil4-Android` released as **Shield of Plagas** (never call the fork's app "CubeEvil4": port/LICENSE, additional term c), focused on the NVIDIA Shield Tablet (Tegra K1, 32-bit ARM, Android 7.0).

1. The root `CLAUDE.md` (German, written for the upstream owner) is the authoritative rule set for the whole repo. Follow it, especially: do not modify `src/` or `include/`, no game files in the repo, commit messages in English, patches listed in `port/docs/whole-program-status.md`.
2. For anything about Shield or K1 performance start at [`port/docs/shield-k1/README.md`](port/docs/shield-k1/README.md). It indexes findings, the plan, decisions, profiling steps and K1 hardware facts, all tagged with evidence levels. Only what is tagged `measured-K1` there has been measured on the tablet.
3. Reply in the language the person writes in. The fork owner writes English.
4. Device tests need the owner's Windows PC; cloud sessions cannot reach the tablet. Hand over exact PowerShell/adb commands and ask for the output files.
5. **Ask the fork owner before starting a build.** A push that changes `src/`, `include/`, `port/` (not `port/docs/`) or the workflow starts one, so commit locally and ask before pushing such a change. Pushes of documentation alone start none.
