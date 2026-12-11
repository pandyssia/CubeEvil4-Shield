# AGENTS.md

This is `dleer/CubeEvil4-Shield`, a fork of `Andiweli/CubeEvil4-Android` focused on the NVIDIA Shield Tablet (Tegra K1, 32-bit ARM, Android 7.0).

1. The root `CLAUDE.md` (German, written for the upstream owner) is the authoritative rule set for the whole repo. Follow it, especially: do not modify `src/` or `include/`, no game files in the repo, commit messages in English, patches listed in `port/docs/whole-program-status.md`.
2. For anything about Shield or K1 performance start at [`port/docs/shield-k1/README.md`](port/docs/shield-k1/README.md). It indexes findings, the staged plan, decisions, profiling steps and K1 hardware facts, all tagged with evidence levels. Nothing there has been measured on the tablet yet unless tagged `measured-K1`.
3. Reply in the language the person writes in. The fork owner writes English.
4. Device tests need the owner's Windows PC; cloud sessions cannot reach the tablet. Hand over exact PowerShell/adb commands and ask for the output files.
