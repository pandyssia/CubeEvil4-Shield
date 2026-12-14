# Design: the GX layer on its own thread (draft, 2026-12-14)

Plan.md "Proposal after the layer test", phase 2. Built on `shield-gp-thread`;
results in findings.md section 18.

## Today

The game thread does everything: `re4_gx_put_*` > `put` > `feed` > `drain` > `command` (state, textures, display
lists, draws). Helpers only convert vertices. Cost above byte reading: 9-11 ms of about 25 (findings.md section 16).

## The waits limit the gain (`code-read`)

`Render_done` (`src/game/main_sub.cpp`) calls `GXDrawDone` twice every picture: before `after_render_proc` and after
`GXCopyDisp`. `GXDrawDone` sleeps until the "draw done" signal. Four effects (`esp09`, `esp0e`, `esp45`, `espgen01`)
also call it before `GXPeekZ`. So with strict waits the two threads overlap only while the game thread is still
generating commands. The gain is at most that generating time, perhaps 5 ms (`estimate`, not measured), not the 10 ms
first expected. More needs the frame-end waits to be deferred into the next picture's logic, which lets the layer read
memory the game is already rewriting. That is a second, separate step with its own switch.

## Step A: a thread with strict waits

Switch `RE4_GX_GPTHREAD=1`, off by default. Off means today's code path.

- **Queue:** one producer (game thread), one consumer (GP thread): a byte ring. `put` writes into it when the CPU
  FIFO is linked to the GP; the GP thread runs `drain`/`command` on it. The producer publishes in blocks and at every
  command that is waited for, not per byte. A full ring blocks the producer.
- **Wake and sleep:** the GP thread blocks when the ring is empty; no spinning.
- **Draw done:** BP 0x45 is processed by the GP thread (`finishJobs`, then `peFinish`, atomic). When the game thread
  is about to idle with a draw-done outstanding (`os_thread.cpp:556`), it blocks until the GP thread has passed it,
  then delivers the interrupt. Tokens (0x47/0x48) stay asynchronous.
- **Everything else the game thread does to GP state** must first drain the queue (`gpSync`), or travel in the queue
  as a port command:
  - `re4_gx_vi_flush`, `vi_next`, `vi_black`: in the queue, so their order against the display copy holds.
  - `re4_gx_host_order_list` (hashes the list, writes `gHostLists`): `gpSync`.
  - `toMemory` when a new FIFO is attached (recording a display list over memory the GP may read): `gpSync`.
  - `re4_gx_mark`, `still`, `movie`, `photo`, `wide`: flags, already atomic or made so.
  - `re4_gx_bp`, `xf`, `stats`, `threads`, `wait_jobs` (tests, menus): `gpSync`.
  - `aliasOf` / `gAlias` (written by the game thread, read by `memory()`): publish with release order.
  - peek marks (`re4_gx_peek_new_frame` on the GP thread, `GXPeekZ` on the game thread): atomics or `gpSync`.
  - app leaving the picture (`re4_core_gx_detach`), shutdown and the soft reset: drain, then stop.
- **Chunks and waiting for the renderer** move to the GP thread (`chunkBoundary`). `coreCpuUs`, the performance
  hint and the log line must report both threads.

## Risk: reading later

The GameCube's GP also read memory later, so the game is written for it. The port's own code may not be: it has
decoded synchronously until now. Suspects: the port's patches that write data a command refers to right after the
command, CPU-written display lists and arrays reused within one picture without a wait, and TLUT or indexed XF
loads, which are read at once today. `RE4_GX_JOB_CHECK` already compares memory the vertex jobs read late; it should
be extended to whole commands for one test build.

## Checks

No compiler on the owner's PC; CI compiles. No `adb` some days; the app's error report carries `core-log.txt`.

1. Switch off: same behaviour as today.
2. Switch on, test build: log pictures over 40 ms, game thread and GP thread time, the number of waits and the time
   waited per picture, and any "memory changed" reports.
3. Go on to deferred waits only if the strict thread shows no visual faults and the measured wait time says there is
   enough left to gain.

## Review (2026-12-14, second reader, `code-read`)

Verdict: the wait analysis holds (the waits are conditional on the scenario task, and the token, the four effects and
the copy marker are further sync points). Expected gain of step A: 3-5 ms of game-thread wall time, low to medium
confidence. **Do first:** measure the game thread's command generating time, take a profile with matching symbols,
do the cheap put path and fix costs inside the layer (for example `callDisplayList` hashes every host-order list on
every call). Build the thread only if more than 4 ms of overlap is measured.

Measuring the overlap, without touching game code: timestamp the first put after the display copy, the 0xADEB token
and each BP 0x45, subtract the time inside `feed`/`drain`, and count the sync points per picture.

Missing from the design above, to be fixed before any test:

- `vi.cpp` `deliver()` > `re4_gx_deliver_interrupts` calls `re4gx::drain()` on every retrace: a second consumer.
- `re4_os_idle` (`vi.cpp`) and `VIWaitForRetrace` can sleep a whole field while the GP thread is behind.
- `gPendingFinish`, `gPendingToken`, `gToken`, `gPe[7]` (`gx_fifo.cpp`) need atomics or a hand-over.
- `chunkBoundary`/`hintChunk` assume the game thread (core pinning, `coreCpuUs`, performance hint).
- `gWide` is set by the decoder and read by `picture.cpp` in the same picture: the aspect could flicker.
- `toMemory` reads `gPi`, which the game thread changes; it needs the drain and `finishJobs`.
- The ring should hold at least a picture's FIFO bytes.
- Deferring the frame-end waits: skinned and shadow buffers are double-buffered (`pPosBuf[pG->DblBufIdx]`), the
  water grids (`Espgen42`, `Espgen43`, `espgen45`) are not.
