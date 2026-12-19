# Roadmap and status

Current release: **[v0.5.2](https://github.com/moodoki/graphite_picocalc_gc/releases/tag/v0.5.2)**
— prebuilt UF2s for both boards, built in CI with the pinned ARM GNU Toolchain
16.2.rel1. Both targets build clean; the host suite is 23 files / 5,864
checks, green.

## Phases

Work is organized into numbered phases. **Lettered** sub-phases (4A, 4D, 6B)
are planned parts of a phase's own goals; **dotted** sub-phases (5.1, 5.2) are
significant work that turned up outside them. See
[AGENTS.md](AGENTS.md) for the convention.

| Phase | Status | Notes |
|-------|--------|-------|
| 0: Prep | Complete | Environment, repo, vendored drivers |
| 1: HAL + calculator + basic graphing | **Complete** | HW-verified on both boards ([retro](docs/notes/phase1-retro.md)) |
| 2: Graph modes + table + split + help | **Complete** | Parametric/polar, value table, split-screen, built-in help ([retro](docs/notes/phase2-retro.md)) |
| 3: Statistics | **Complete** | Lists, regression, distributions, inference, stat plots ([retro](docs/notes/phase3-retro.md)) |
| 4A–4C: Matrices + graph analysis + complex numbers | **Complete** | HW-verified on both boards (D28/D29/D30) |
| 4D: GC completeness — **the pre-release milestone** | **Complete** | Nine batches, 2026-07-26/27. Feature-complete as a graphing calculator, independent of CAS. Tagged **v0.1.0** |
| 5: CAS (symbolic math) | **Complete** | Engine, UI integration, exact-form display, Stage 5 stack hardening. Tagged **v0.2.0** |
| 5.1: Serial line injection | **Complete** | Host-driven on-device test automation. Tagged **v0.3.0** |
| 5.2: Unified evaluator | **Complete** | One tagged-value evaluator replacing three. Tagged **v0.4.0** |
| 6: Non-calculator functions | **6A, 6B and 6C.1 code-complete** | App launcher, shared text editor, file browser, Notepad, and MicroPython running on the device with a `calc` module for expressions, variables, the CAS, complex numbers, graphing, lists, matrices, drawing, key input and files — plus SD app manifests, so a directory under `/picocalc/apps/` is its own launcher tile. [Spec](docs/phases/phase6-spec.md) |
| 6.3: Native compiled apps | **Proposed — under review, not committed** | A `.uf2` on the SD card becomes a launcher tile. The calculator chain-loads a separate flash slot it never overwrites, and refuses a wrong-board image before erasing anything. On the Pico 2, stock third-party firmware images run from that slot too, by address translation. Enables a Python-free build that keeps scripting. [Spec](docs/phases/phase6.3-spec.md) |
| 6.4: Desktop target (Linux + macOS) | **In progress — all but 6.4.5 (SDL) and 6.4.9 (close) done** | The shared `src/` tree built as a native application, in two forms: a headless renderer that writes screens to image files for the docs and for CI, and an SDL window for interactive work. Measured feasible before drafting — 98 of 101 portable sources and 136 of 136 MicroPython files already compile natively. Closes [#33](https://github.com/moodoki/graphite_picocalc_gc/issues/33) and [#42](https://github.com/moodoki/graphite_picocalc_gc/issues/42). [Spec](docs/phases/phase6.4-spec.md) |
| 6.5: Polish — efficiency, latency, latent traps | **Proposed — on-demand polish backlog (no longer gating feature work)** | 13 independently adoptable packages (4 of 68 tasks done in #88–#90; 64 remaining, organized into Tier A / Tier B on-demand adoption now that Pico 1 has 46 KB free). Covers CI budget gates, atomic and write-behind persistence, the D53 PSRAM access sweep, Pico 1 strip-render and dirty-band latency, silent-loss fixes, shared UI components that unblock #18/#21/#41/#49, and seam tests. [Spec](docs/phases/phase6.5-spec.md) |

Everything marked Complete is hardware-verified on both the Pico 1 H and the
Pico 2 H. **Phase 6.4's host target does not change that rule** — it is a
development instrument with no SRAM ceiling and no FPU difference, and a green
host build is never a substitute for verifying on the board.

## Phase specs

Each phase has a design contract written before the work, kept afterwards as
the record of what was agreed:

- [phase0-prep.md](docs/phases/phase0-prep.md) — environment and repo bootstrap
- [phase1-spec.md](docs/phases/phase1-spec.md) / [phase1-plan.md](docs/phases/phase1-plan.md) — HAL, calculator, basic graphing
- [phase2-spec.md](docs/phases/phase2-spec.md) — graph modes, table, split-screen, help
- [phase3-spec.md](docs/phases/phase3-spec.md) — statistics
- [phase4-spec.md](docs/phases/phase4-spec.md) — matrices, graph analysis, complex numbers, GC completeness
- [phase5-spec.md](docs/phases/phase5-spec.md) — CAS
- [phase5.1-spec.md](docs/phases/phase5.1-spec.md) — serial line injection
- [phase5.2-spec.md](docs/phases/phase5.2-spec.md) — unified evaluator
- [phase6-spec.md](docs/phases/phase6-spec.md) — app framework and MicroPython
- [phase6.3-spec.md](docs/phases/phase6.3-spec.md) — native compiled `.uf2` apps
- [phase6.4-spec.md](docs/phases/phase6.4-spec.md) — desktop target for Linux and macOS
- [phase6.5-spec.md](docs/phases/phase6.5-spec.md) — polish: efficiency, latency and latent traps (proposed)

## What Phase 5.2 changed, and why it mattered

5.2 replaced the three separate home-screen mini-evaluators (real, complex,
list) plus a fourth for matrices with **one tagged-value evaluator**: a
shunting-yard compiler emitting a flat RPN program, run by a stack machine.

It was motivated by two independent findings rather than by tidiness:

1. The real and complex evaluators **silently disagreed** on DEGREE-mode trig
   (D46), so the answer depended on which one happened to handle your input.
2. Four parsers each needed a separately-discovered stack budget on a 4 KB
   stack — three of them found by a crash (D48).

As built it deleted 3,903 lines and three of those four depth caps, returned
~6.9 KB of static RAM, and turned up a *second* live disagreement between the
two shipped evaluators along the way (`(-2)^2`, D50 → fixed in v0.3.2). Every
behaviour that changed is recorded in
[unified-evaluator-changes.md](docs/notes/unified-evaluator-changes.md), and
the before/after measurements — including the regressions — in
[docs/notes/measurements/phase5.2/](docs/notes/measurements/phase5.2/).

## Phase 6: non-calculator functions

**Phase 6 is complete, merged and hardware-verified on both boards** —
`v0.5.0`, 2026-08-23. The calculator has an app launcher reached from the home
screen by an `F6` softkey or an `apps` command, a shared line-numbered text
editor, a file browser with directory navigation and file management, Notepad,
and **a working MicroPython interpreter that can reach the calculator**: write
a script on the device, press RUN, read its output, save it, power-cycle,
reload it. `ESC` stops a runaway loop — and, if a script asks for it with
`calc.capture_esc`, arrives as an ordinary key so the script can use it for
"back one level" instead. A script that stops responding is still always
killable: two unread presses interrupt it regardless.

At the close, 22 host suites / **3,386 checks**, free SRAM **15.2 KB**
(Pico 1) / **32.6 KB** (Pico 2), core-0 stack high-water **2,432 of 4,096**.

Two open questions were settled by measurement rather than argument at the
close, and both overturned the estimate they were meant to confirm:

- **#38 — no Python-free build is needed.** 6B left more SRAM free than the
  issue's own threshold, so restoring D70 lever C's 16 px render strip was
  affordable. Built, flashed, measured at **3.4%, not the ~6.3%** the issue
  assumed — that figure predated 6B. Reverted: two thirds of the Pico 1's
  remaining headroom for 4.8 ms on a 140 ms frame is the wrong trade.
- **§4.4's Python heap estimate was right.** The periodic table's 118-element
  dataset costs **11,536 bytes** against an estimate of 11,504, measured on
  the Pico 1's 40 KB heap through the real app-launch path.

- **6B.1, 6B.2, 6B.11-6B.14 are done.** MicroPython enters as a git submodule
  pinned to v1.28.0 (D71) — the first dependency here that is not a vendored
  copy, and the rule for large upstream projects from now on. `json` is
  compiled in. `py <statement>` on the home screen runs a single line.
- **6B.3-6B.5 are done.** `import calc` gives a script `eval`, `store`,
  `recall`, the six CAS operations and the complex helpers. `calc.eval` runs
  the same four-stage pipeline the home screen does, so anything you can type
  a script can evaluate, and it returns a float, a Python complex or a string
  by result kind (D75).
- **6B.6 is done.** A script can `plot()` into the Y= slots, set the
  `window()` and `show_graph()`, and run the numeric CALC operations —
  `graph_zero`, `graph_min`/`max`, `graph_integral`, `graph_deriv`,
  `graph_value`. Plotting **destroys the user's own Y= functions** and the
  loss is persisted, which is D68's deliberate cost and is documented
  user-facing.
- **6B.7 and 6B.17 are done.** A script reaches the six lists and the ten
  matrices. The number that justified them: 400 `calc.list_append` calls cost
  **16 bytes** of Python heap, where the same loop into a Python list
  exhausted all 40 KB (D77/D84).
- **6B.8-6B.10 are done, and the `calc` module is complete.** A script can
  draw on its own canvas, read keys, and read and write SD files. Drawing
  takes the panel until the script ends (D80/D85), and `ESC` both stops the
  script and gives the screen back.
- **Both boards are verified.** The Pico 2 ran Phase 6B for the first time on
  2026-08-16 and found a two-core SPI race the Pico 1 could not show: its
  async full-frame push returns while core 1 is still transferring, so a
  script drawing from a key handler shared the bus and the conversion buffer
  with core 1 (issue #39, fixed). Nothing outside the render loop may touch
  the panel without `gfx::display_wait_idle()`.
- **6B.15-6B.16 are done, and 6B is code-complete.** A directory under
  `/picocalc/apps/` with an `app.txt` in it is its own launcher tile, on the
  tier-2 registry hook that had existed unused since 6A.1. The number worth
  keeping: `exec_file` streams its source through MicroPython's lexer reader,
  so it costs **128 bytes**, not the 4 KB staging buffer §4.1 had assumed when
  it deferred the work (D86). Examples in `examples/apps/`.

What the 6A and 6B work established that matters for scoping the rest:

- **The SRAM tooling was wrong, and fixing it changed the picture.**
  `size-report.sh` computed headroom from Berkeley `size`'s `bss + data`
  columns, which bin this target's `.data` under *text* and report `data 0` —
  omitting ~44 KB of live SRAM from every reading it had ever produced. Real
  free SRAM was **14.3 KB**, not the ~58 KB reported, so the MicroPython heap
  never fit on either board (D69).
- **54 KB was then recovered** (D70): one-shot persistence buffers folded into
  a shared region, the ArrayStore slab pool cut behind a new PSRAM fallback,
  and the render strip height halved. Pico 1 free SRAM is now **61 KB** and
  Pico 2 **126 KB**, against the 48 KB and 104 KB the two heap budgets need.
- **6B's `calc` bindings were re-verified** against the unified evaluator
  (D60, closing issue #27) — no dead entry points, and a concrete
  `calc.eval()` shape recorded for 6B.3 to build against.
- **Embedding MicroPython then spent 44 KB of that**, leaving **17 KB** free
  on the Pico 1 and 26 KB on the Pico 2. Its static cost beyond the 40 KB heap
  turned out to be under 1 KB — the figure the spec had never estimated. 17 KB
  is the budget the `calc` module has to fit inside.
- **The stack risk closed without new machinery** (D73). MicroPython runs
  inside core 0's existing 4 KB stack; deep recursion raises a catchable
  `RuntimeError` at 3,224 of 4,096 bytes instead of walking into core 1's
  stack. The planned stack-switching fallback was measured out of existence.
- **...and then reopened from the other side** (D76). The bindings showed that
  MicroPython was never the deep part: the calculator's own evaluator frames
  are, and `MICROPY_STACK_CHECK` cannot see them. `calc.eval` of an inline
  `solve()` hung the board on the first flash. Fixed by moving 1 KB of
  `solveexpr::substitute`'s frame to bss and adding a measured headroom check
  to every binding, so a call that will not fit raises instead. **Every
  binding added in 6B.6-6B.10 has to be measured the same way** —
  `-DPICOCALC_STACK_PROBE=ON` exists for it.

## Beyond the plan

- [wishlist.md](docs/notes/wishlist.md) — wanted but unplanned, with what would
  have to be true to schedule each item
- [ti-parity.md](docs/notes/ti-parity.md) — feature stocktake against the
  TI-83/84+ and the TI-Nspire CX II CAS
- [design-departures-matrix-complex.md](docs/notes/design-departures-matrix-complex.md)
  — first-class matrix/vector/complex ideas that were considered and not built
- [docs-site-plan.md](docs/notes/docs-site-plan.md) — the public documentation
  plan
