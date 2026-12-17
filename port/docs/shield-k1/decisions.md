# Decisions and scope (fork owner, December 2026)

Source: the fork owner's messages in the analysis session of 2026-12-11. These apply to **this fork and the Shield Tablet only**. Upstream decisions in the root `CLAUDE.md` still govern everything else.

| # | Decision | Detail |
|---|---|---|
| D1 | Exact-match float behavior may be relaxed on the K1 | The owner wants much more performance. Still not a blanket `-ffast-math`: the project compiles with `-ffp-contract=off`, `-fno-strict-float-cast-overflow` and similar flags because the game depends on NaN and float-to-int clamp behavior. Relax per hot loop or per flag, verify with a scripted room walk. |
| D2 | No Vulkan on the Shield | The K1 Vulkan driver is 1.0.24 with four device extensions and shader ALU about 35% slower than GL (`measured-K1`). Force GLES on the K1. Do not spend effort on `gx_vk.cpp` (including the `timestampPeriod` bug). Since 2026-12-17 the menu offers no renderer choice and the app always uses OpenGL ES. |
| D3 | Visual extras are optional; keep only MSAA, higher resolution, anisotropic filtering | Other modern enhancements are not needed on the K1. They may be switched off by default or removed from the K1 path. MSAA, resolution scale and anisotropy stay as options. Costs: 4x MSAA about +2.9 ms at native resolution; 16x anisotropy about 4.2x trilinear cost (`measured-K1`). |
| D4 | Move load to the GPU where possible; tune CPU hotspots with NEON | Direction, not a commitment to a design. See plan.md "Remaining ideas". |
| D5 | Get culling in place | Occlusion and distance culling (the game already frustum-culls). plan.md "Remaining ideas". |
| D6 | Build a GameCube-like efficient CPU/GPU relationship | Interpreted as GPU-driven rendering with resident geometry plus compute culling (plan.md "Remaining ideas"). The K1's 128 KB L2, local/shared memory and compression do not behave like GameCube eDRAM (findings.md, plan.md). |
| D7 | Work in the fork `pandyssia/ShieldEvil4` | Keep K1 paths gated on device detection. Send generic fixes (K1 classification, 4-core worker default, `timestampPeriod`) upstream as small PRs when it makes sense. |
| D8 | Docs for agents live in `port/docs/shield-k1/` | English, agent-optimized, evidence-tagged. The root `AGENTS.md` points here. |
| D9 | Build with GitHub Actions | `.github/workflows/android.yml` builds the `core` release APK (a debug APK until 2026-12-17; a release APK is not debuggable, so no `run-as` and no simpleperf) and the unstripped core libraries; no local WSL or Android Studio needed. Installing on the tablet still needs `adb` on the owner's PC. |
| D10 | Build the 32-bit core for VFPv4 | Owner's choice (2026-12-12). `-mfpu=neon-vfpv4` for `armeabi-v7a` in `port/whole/CMakeLists.txt`; `-ffp-contract=off` stays. Such a build does not run on Cortex-A8/A9, so it is not for upstream as it stands. |
| D11 | Target a steady 30 fps | Full game speed; 60 fps is not a goal (2026-12-12). |
| D12 | The GX layer on its own thread, permanently, on the Shield Tablet | Approved after the test run (2026-12-14). Other devices need the open items in gp-thread-design.md first. |
| D13 | The error log can be switched off in the app menu | Owner's request: logging costs speed (2026-12-16). |
| D14 | No update check; source and release links point to the fork | Owner's request (2026-12-16). |
| D15 | Picture options stay optional and plainly named | "Smooth cutout edges" (off by default), "2x anisotropic" to "16x anisotropic", "Distance sharpness" (Normal, Sharp, Sharpest); the "GameCube look" button was removed (2026-12-16). |
| D16 | Documentation cleanup is limited to the fork's own files | Upstream's documents are left as they are (2026-12-16). |
| D17 | Ask before starting a build | Includes a push that triggers the GitHub workflow (2026-12-16). |
| D18 | The fork is released as "ShieldEvil4", versions from 1.0.0 | Upstream’s licence reserves the name "CubeEvil4" for modified versions; the app credits "CubeEvil4 by Andiweli" with the address. The app ID `com.ast.cubeevil4` is kept, so installed data stays. Release tags: `shieldevil4-<version>` (2026-12-17). |

## Constraints inherited from upstream (still binding)

- Do not modify `src/` or `include/`; the GameCube build must keep hitting the SHA1 checksums. Port changes go through `whole_prepare.py`, `port/whole/include/`, or patches in `port/whole/patches/` listed in `port/docs/whole-program-status.md`.
- No game files or disc images in the repo.
- Ask before changing the rules of the root `CLAUDE.md`. Small technical decisions may be made without asking.
- Disc data is big-endian; convert on load.
- Device tests use the existing scripts and the ADB lock (`port/docs/adb-coordination.md`).

## Environment notes

- Cloud sessions have no route to the tablet. `adb` is on the owner's Windows PC (`platform-tools/` in the repo folder, not committed) and is not available every day; then the app's saved error report is the way (profiling.md).
- The owner's PC has no compiler, NDK or WSL: GitHub Actions is the first compile check.
- The root `CLAUDE.md` asks for exact PowerShell commands, a `git pull` + WSL core build + Android Studio sequence (`port/docs/lokal-bauen.md`) after app-relevant changes, and a start prompt for the next milestone. These conventions were written for the upstream owner; follow them where they help the fork owner.
