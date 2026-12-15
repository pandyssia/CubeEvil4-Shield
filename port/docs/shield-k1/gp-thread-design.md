# The GX layer on its own thread

On `master`, on by default on the Shield Tablet (`RE4_GX_GPTHREAD=1`, set in `CoreActivity`); off elsewhere. Code:
`port/whole/runtime/gx_decode.cpp`, `gx_fifo.cpp`, patch 0281. Measured result: findings.md section 18.

## How it works

- Off: the game thread does everything, `re4_gx_put_*` > `put` > `decode` > `command`.
- On: `put` writes into a 2 KB piece of a queue of 256 pieces. The `re4-gx-layer` thread decodes the pieces in order.
  It sleeps when there is nothing to do. A full queue stops the game thread until a piece is free.
- The thread starts at the first `VIFlush` that finds everything decoded, and then stays on.
- `re4gx::sync()` hands over what is written and waits until it is decoded; `re4gx::poll()` only hands it over.
- The game thread syncs at `GXWaitDrawDone` (patch 0281), `VIFlush`, a new CPU FIFO (display list recording),
  `re4_gx_host_order_list`, `re4_gx_mark`, `wait_jobs`, `threads` and the test readers (`stats`, `bp`, `xf`).
- Interrupt delivery (every retrace) only polls. The draw-done and token flags are atomics, raised by the layer and
  delivered on the game thread.
- `chunkBoundary` (queueing a picture for the renderer, waiting for a free slot) runs on the layer thread.
  `hintChunk` still runs on the game thread, at its next `VIFlush`.

## What limits it (`code-read`)

`Render_done` (`src/game/main_sub.cpp`) calls `GXDrawDone` twice every picture, and four effects (`esp09`, `esp0e`,
`esp45`, `espgen01`) call it before `GXPeekZ`. The two threads overlap only while the game thread is generating
commands. Deferring the frame-end waits would gain more (plan.md).

## Where faults would show

The layer now reads vertex arrays, display lists and textures later than before. The GameCube's graphics chip did
too, so the game is written for that; the port's own patches were not all written with it in mind. Suspects for a
wrong picture: a patch that changes data right after the command that refers to it, and CPU-written display lists or
arrays reused inside one picture without a wait. To rule the thread out, run with `RE4_GX_GPTHREAD=0`.

Shared state without a lock, relying on the syncs above: `gAlias` (written by the game thread before the command
that uses it is handed over), `gWide`, the peek marks.

## Code-read check of the game side (2026-12-14, `code-read`)

Fourteen small agents read the 20 patches that touch GX and the port files that call it, looking for code that changes
memory a command points at before the layer has read it, or reads a layer result without waiting. Every finding was
checked against the code. Nothing real was found. What makes it hold:

- Every picture ends with `GXDrawDone` after the display copy, so the layer has finished the whole picture before the
  next picture's logic runs. `Render_done` calls it directly; when it runs inside a scenario task (`checkCTaskRange()
  != 0`) it defers to the scheduler (`sce_sys.cpp`, `checkDrawDone`), which calls it before the next scenario step.
- The four effects that peek the depth call `GXDrawDone` first (`esp09`, `esp0e`, `esp45`, `espgen01`), and the glow
  test (patch 0213) is called from them. The peek variables are plain, but no copy for the same picture can be
  decoded while they are used.
- Matrices, colours, fog and lights are copied into the stream by value. The port's shadow and owner calls copy too.
- The flags the layer samples at the display copy (wide, still, movie, photo) are set before the picture's copy and
  read after the draw-done, so they cannot land on another picture.
- Fine as a latency only: token callbacks, which nothing sleeps on, can arrive up to one field late.

Not covered by that check: textures or palettes the game rewrites after loading them (not found, not searched for
specifically), and `aliasOf` in `gx_fifo.cpp`, which returns 0 when all 16 address windows are taken (older than the
thread; how likely it is has not been looked at).

## Not done

- Core placement and the performance hint do not include the layer thread (no effect on the K1's four equal cores).
- The log's "processor time" and `Re4GxChunk::coreCpuUs` are the layer thread's while it is on.
- No comparison of the decoded chunk bytes against the one-thread path (needs a compiler and the disc data on a PC).
- No second-reader review of the code (the owner skipped it).

## History

- 2026-12-14: design draft. A second reader expected 3-5 ms and asked for a measurement first; the overlap bound
  measured about 11 ms (findings.md section 17), so it was built.
- First test build died at the first switch: `drain()` moved the game thread's write pointer. Fixed.
