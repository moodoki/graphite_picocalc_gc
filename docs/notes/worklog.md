# Worklog

Running log of build sessions. Newest entries at the top of each section. This file is the
session-surviving source of truth for "where are we and what's next" — read it first when
resuming work. Task status checkboxes live in `docs/phases/phase1-plan.md` (and the Phase 0
checklist in `docs/phases/phase0-prep.md`); this file carries the narrative: what was done,
what was decided, what's blocked, and what to pick up next.

Conventions:

- One entry per work session or checkpoint, headed by date + summary.
- `HW-PENDING`: implemented and building, but acceptance requires real PicoCalc hardware
  that automated sessions don't have. These accumulate in the table below and get cleared
  manually by the developer.
- Decisions go to `docs/notes/decisions.md`; this log only references them.

---

## Current status

> ⚠️ **Frozen at the Phase 1/2 era — do not trust as current.** The live
> "where are we / what's next" handoff moved to
> [`next-session.md`](next-session.md); the dated entries below carry the
> running narrative (newest first). Kept here as a historical snapshot.

- **Phase**: 1 code complete; **Pico 1 fully HW-verified** (2026-07-11) and **Pico 2
  brought up** (2026-07-11/12): full-framebuffer display path works, cold-boot
  PSRAM/SD failure root-caused to a ~5-8 s peripheral rail settle and fixed with
  deferred late-init (D14, verified on a cold power-on). STM32 keyboard fw v1.6;
  battery, dirty-band rendering (D13), SD persistence, store op, pretty math (D2
  revised), trace/presets, mode, bootloader reboot all verified on Pico 1.
- **Open HW items (small)**: none on the Pico 2 — charging decode verified
  2026-07-18 (Session 9); the Session 8 test drive covered the functional
  spot-check. Remaining HW work is the deferred Pico 1 pass (D18).
- **Phase 1 declared done 2026-07-12** (retro: `docs/notes/phase1-retro.md`).
- **Phase 2 started 2026-07-12** (Session 7): lint baseline is clean and gating
  (clang-tidy installed + config fixed, `WarningsAsErrors: '*'`), and **task 2.1 is
  done** — `src/graph/` now holds `Viewport` + `Plotter`/`PointSource`, GraphScreen
  routes through them, behavior-preserving (viewport formulas locked by host test).
- **Tasks 2.2–2.4 also done** (same session): `graph::Mode` + `GraphState`
  (apps::graph_model delegates into `graph::state()`); `FunctionSource` feeds
  GraphScreen's recompute; `Engine::eval_compiled` got a slot-indexed overload
  and `ParametricSource` sweeps t (host-tested with a unit circle).
- **Tasks 2.5–2.7 done** (same session): editors per D15 (`SlotEditorScreen`
  base + Y=/parametric subclasses); mode-aware WindowScreen (Tmin/Tmax/Tstep
  rows); parametric plotting with a 340-point/pair pixel cache + mode-aware
  `graph::TraceCursor` (the §14 trace extraction). Graph F5 routes to the
  right editor per mode. **The whole parametric path is code-complete but
  unreachable until the mode selector (2.22) and unpersisted until 2.23.**
- **Minimal 2.22 pull also done**: MODE screen gained a "Graph mode" row
  (FUNC<->PARAM) so the parametric path is reachable on-device; polar joins the
  cycle with 2.8–2.11.
- **Built-in help done (2.26–2.28, pulled from week 16)**: `math::catalog`
  drives both `build_lookup` and the FUNC tab; `HelpScreen` (FUNC/KEYS/SYNTAX)
  on Home F5. Addresses the 07-11 test-drive discoverability pain (§10).
- **Polar week done (2.8–2.11)**: `PolarSource` (theta-slot sweep, angle-mode
  aware conversion), `PolarEditorScreen` (D15 subclass), THmin/THmax/THstep
  window rows, GraphScreen polar branch sharing the parametric point cache,
  MODE cycles FUNC/PARAM/POLAR. **All of weeks 11–13 is code-complete.**
- **2.23 done (pulled from week 16)**: unified `graphstate.dat` (magic-tagged
  binary image) persists everything — mode, all three modes' slots, window,
  t/theta ranges, table config; one-time migration from yfuncs.txt/window.dat;
  parametric/polar editors + mode row now save. **No unpersisted state left.**
- **Table view done (2.12–2.18)**: host-testable `table_model`
  (mode-aware columns + `evaluate_table_row`), `TableSetupScreen`
  (Start/Step/AUTO-ASK, persists via 2.23), `TableScreen` (auto infinite
  scroll, ask accumulation, horizontal column scroll, cached visible
  window). Entry: Graph F4 "TBL".
- **Split-screen done (2.19–2.21, D16)**: framebuffer pane clip rect;
  horizontal split reusing the live graph/table singletons with runtime
  pane geometry; nearest-row trace sync (all modes); F4 = pane focus,
  F9 = split toggle. Spec §13 open questions P2-1..P2-6 all resolved.
- **2.24 test drive DONE on Pico 2 (Session 8, 2026-07-17/18)**: all
  checklist steps pass; found-bug fixes + quick features implemented,
  built, linted, flashed same session (see Session 8 entry). 2.25 perf
  baseline captured (`docs/notes/testdrive-phase2-observations.md`).
- **Session 9 (2026-07-18)**: all ten Session 8 fixes verified on the
  Pico 2 (offline spin passed 8/10; items 8+9 re-root-caused, re-fixed,
  re-verified same session — see Session 9 entry). Charging-bit decode
  confirmed. Six-item usage-feedback batch shipped and HW-verified
  (D19 case-sensitive input, D20 keymap + typed commands, graph chrome,
  square ZStandard, DEL/SPACE). The full Pico 1 pass is **deferred to
  post-Phase 3** (D18) — folds into task 3D.14 to save a board swap.
- **Phase 2 declared done 2026-07-18** (retro:
  `docs/notes/phase2-retro.md`). Close-out: 2.24 closed on the Pico 2
  passes (Pico 1 leg → 3D.14 per D18); 2.25 closed on the baseline —
  recompute ≪ frame push, the scroll symptom was event backlog (fixed),
  compile-once lever not needed; 2.22 closed — MODE row + D20 made mode
  fully integrated (F3 everywhere, mode-aware F1/WINDOW/labels).
- **Session 10 (2026-07-18)**: pre-Phase-3 deferred-item batch, all four
  items code-complete, lint-clean, flashed to the Pico 2 (HW eval
  pending): **D9 done** — Spleen 8x16 main + 5x8 small font (BSD-2,
  `drivers/spleen/`, `scripts/bdf_to_utft.py` converter), Coyote `font1`
  no longer compiled (D17 step 3, NOTICE updated); **rand() seeded**
  (xorshift64* in math::fn, `get_rand_64()` at boot, host-deterministic);
  **ZoomFit** (`F` on graph); **numeric axis tick labels** in the small
  font (`L` toggles — evaluation feature).
- **Session 10 later rounds (same day)**: round-1 eval passed (labels
  kept → persisted, PCG3); **D10 bulk PSRAM root-caused, fixed,
  HW-verified** (~6.8 MB/s); **D21 amended — Array cap 10000 with the
  PSRAM tier**; D14 parked as the NEXT BENCH SESSION (non-blocking,
  scope plan + schematic findings in next-session.md).
- **Session 11 (2026-07-19): Phase 3 sub-phase 3A code-complete and
  flashed** — `Array` (dtype-tagged, SRAM slab / PSRAM region tiers per
  D21) + `ArrayStore`, `ListStore` l1-l6 with `lists.dat` persistence
  (+ `Storage::read_file_range`), list ops incl. external merge sort
  for PSRAM-tier lists, the `math::listexpr` home-screen layer
  (literals, `->lk` store, reductions, vector lift — see **D22**), and
  the list editor screen (typed `lists` command). 106 new host checks;
  lint clean; **Pico 2 flashed, boot verified over serial (HW eval
  pending — see HW-PENDING)**.
- **Session 12 (2026-07-19): Phase 3 sub-phase 3B code-complete and
  flashed** — `math::stats`: 1-var (incl. freq-weighted) / 2-var
  descriptive stats with **rank-selection quartiles** (streaming binary
  search over the double bit space — no sort, no temp copy), all ten
  regression models (polynomial via standardized normal equations,
  linearized ln/exp/pwr, **LM** for logistic/sinusoidal per **D23**
  which resolves P3-3, Tukey median-median via filtered selection),
  `format_model` → Y-slot store (3B.8, DEGREE-converted SinReg), and
  the **typed `stats` command** → form + results screen (3B.9). 122 new
  host checks (every model string engine-compile-checked); lint clean;
  **Pico 2 flashed, boot verified over serial (HW eval pending — see
  HW-PENDING)**.
- **Session 12 addendum: 3C.1 done** — cephes `cprob` subset vendored
  to `drivers/cephes/` (12 files; `incbet`/`incbi`/`igam`/`igami`/
  `ndtr`/`ndtri` + deps; integer-df wrappers deliberately skipped —
  `math::dist` will build on the real-df primitives). CMake `cephes`
  static lib with `gamma`/`erf`/`erfc` → `cephes_*` renames (no libm
  collisions), linked into the firmware; both boards compile it.
  `docs/dependencies.md` + `NOTICE.md` updated; provenance in
  `drivers/cephes/README.md` + `readme-netlib.txt`.
- **Next up**: on-device eval of the 3A+3B batches; then continue 3C
  (spec §5): `math::dist` wrappers (3C.2-3C.6) on the vendored
  primitives, P3-4 naming call at 3C.2, catalog registration (3C.7 —
  needs fp3/fp4 helpers, a `kMaxCatalogEntries` bump past 43, and a
  help FUNC-tab tweak: long signatures like `normal_cdf(lo,hi,mu,sd)`
  overflow the fixed 19-char summary column), `dist` helper screen
  (3C.8). Note the §8 strip-safety rule and the 3D.14 combined Pico 1
  pass.
- KIV: F-key layout rethink (feedback item 7) — Session 8 shipped the
  uncontroversial part (home F1 mode-dependent); F3/F4 consistency and
  WINDOW-from-graph still open, help KEYS must move with them.
- **Phase 3 declared done 2026-07-22** (retro: `docs/notes/phase3-retro.md`).
  Task 3D.14 — the deferred Pico 1 combined pass (D18) — ran today: reflashed
  to current HEAD (Session 19 build), the full Phase 2 sweep + Session 8/9 fix
  list + Phase 3 acceptance all passed. Two non-blocking findings carried to
  backlog, neither root-caused yet: `!` (factorial) throws a syntax error on
  this board, and the list editor / large scatter plots feel sluggish. D18
  resolved.
- **Both boards build**: yes (`./scripts/build-all.sh`). Diagnostic target: `picocalc_diag`.
- **Host tests**: `./scripts/host-tests.sh` → 136 math + 37 layout + 72 graph + 106 lists + 122 stats = 473 checks, 0 failures

### Hardware bring-up debugging kit (learned 2026-07-10)

- Flash without touching the board: from running firmware, `stty -f /dev/cu.usbmodem* 1200`
  triggers the RP2040 1200-baud reset into BOOTSEL, then `cp build/pico/*.uf2 /Volumes/RPI-RP2/`.
- USB serial: `cat /dev/cu.usbmodem*` (pico_enable_stdio_usb is on). printf boot-tracing
  was how the boot hang was located.
- `picocalc_diag` (src/diag_main.cpp) is a vendored-only display test — the bisection tool
  that proved the panel/driver work, isolating bugs to our code.

## HW-PENDING verification queue

> ⚠️ **Frozen at the Session 14 era — do not trust as current.** Later
> HW-verification status lives in [`next-session.md`](next-session.md) and the
> dated worklog entries below. Kept here as a historical snapshot.

Firmware now boots to the **home screen**; the diagnostics screen is the F6 overlay.

**Verified on Pico 1 hardware 2026-07-10:** display (home screen renders, text + colors
correct), keyboard (keys read with correct ASCII over I2C), PSRAM word r/w, backlight,
boot to a usable home screen. Bugs found & fixed: bulk-PSRAM boot hang, dual-core
display stall, keyboard I2C timeout — all in D10.

**Verified on Pico 1 hardware 2026-07-11 (round 1, Session 5):** evaluation + history,
input-history walk (UP/DOWN) and Alt/Ctrl+UP/DOWN view scroll (D12 revised), `e`
constant + E-reserved error (D11), HOME-pops-to-root, ESC exits diagnostics, graph
grid/palette colors, scientific-literal display (`1e10`), shifted F-keys F6-F9,
graphing with zoom, **graph recompute 15.3-17.1 ms for 2 functions (<50 ms target —
task 5.6 profiling done)**. Battery indicator: this unit's STM32 fw lacks the battery
register — shows "--" by design (see Session 5 entry).

**Verified on Pico 1 hardware 2026-07-11 (rounds 2-3, Session 6):** dirty-band
rendering (D13), battery % + cold-boot grace fix, SD card r/w self-test +
persistence, store op `2->A`, pretty math incl. the D2 revision (`1/sqrt(2)`,
`x^2/2` stack), trace + S/T presets, mode toggles, reboot-to-bootloader, full
exit test. **Pico 1 verification is complete.**

**Verified on Pico 2 hardware 2026-07-17/18 (Session 8 test drive):** everything in
the 2.24 checklist — function-mode parity post-refactors, Y= editor feel, home
basics, parametric acceptance (circle/Lissajous, editor auto-focus + pair
behavior), polar acceptance in both angle modes (cardioid/rose), tables (auto
infinite scroll, ASK add/delete/hint, setup + F2-to-Step, column scroll +
markers, detail precision), split-screen + trace sync, help tabs, keymap, cold
power cycle persistence. Bugs found were fixed the same session (commit 079a8b2).

**Verified on Pico 2 hardware 2026-07-19 (Session 14 batch, developer eval):**
new distribution features and functions spot-check OK; docs/catalogue OK. The
same eval produced a new observation batch — **logged, not yet fixed**
(`session14-observations-verbatim.md`): Y=-editor long-expression/selection
overlap (truncate with `...`), SD "no card" after an extended power-off
(root cause: late-init retries stop at 30 s — analysis in the file), proposed
red `SD`/`PSRAM` top-bar health indicators, and runtime SD eject/insert being
unhandled (DET pin never polled after boot).

**Verified on Pico 2 hardware 2026-07-19 (Session 13 batch, developer eval):**
the D24 bug fixes (brace-literal broadcast, HOME-nav root replacement, list-editor
negative color) and new implementations work correctly on device; large-array
regressions feel OK in the stats screen; the "Computing..." indicator shows; the
`?`/`list`/`stat` aliases work. The Session 13 HW-PENDING row is cleared; the
Session 12 row's timing-feel question is resolved by the same eval.

**Verified on Pico 2 hardware 2026-07-18 (Session 9 — offline spin + re-fix
verification):** all ten Session 8 fixes, in two rounds, **plus the Session 9
six-item improvement batch (D19/D20 keymap, typed commands, graph chrome,
square ZStandard, DEL/SPACE) — all verified on-device same day** (minor
polish rounds: diag text, hint color/wording, diag line wrap). The offline
spin passed 8/10 on 079a8b2 (including the split-F1 watch-item and
MODE/graphstate persistence across reboots — which also closes the PCG2
one-time-reset check).
The two failures (held-key scroll overrun; battery staleness) were
re-root-caused, re-fixed, flashed, and **verified on-device same session**.
Item 9's verification (charger plug → status bar follows within ~5-6 s, battery
at 84%) also **confirms the charging-bit decode** (`raw & 0x8000`, value-byte
bit 7) — the last open battery question from Session 6.

**Verified on Pico 1 hardware 2026-07-22 (task 3D.14 — the deferred combined
pass, D18):** reflashed to current HEAD (Session 19 font/glyph build) after
three days on Session 7 firmware; serial confirmed a healthy boot (PSRAM OK,
battery telemetry sane, graph recompute running, no crashes/hangs across three
capture windows). Everything in the Phase 2 sweep (headline: split-pane
clipping on the strip renderer — no bleed across the divider), the full
Session 8+9 fix list (screen-stack leak, held-key scroll overrun, status-bar
overdraw/staleness, charging-bit decode, DEG/RAD persistence, wording fixes,
ZStandard, typed commands, F-key remap, case-sensitivity, DEL/SPACE, polar-gap
fix, split-trace activation), and the Phase 3 acceptance checklist (list
editor 3A, stats 3B, distributions 3C, inference 3D, StatPlot layer incl.
box-plot-outlier and normal-vs-skewed contrast tests) passed. Two
non-blocking findings: `!` (factorial) throws a syntax error on this board
(pre-Phase-3 feature, not a regression — **root-caused 2026-07-22 by code
scan, not a hardware/keyboard quirk**, see the Phase 4A-4C paragraph below);
the list editor and a 5000-point scatter plot both feel sluggish (not
profiled). Full verbatim record: `session3D14-pico1-observations-verbatim.md`.
**This closes Phase 3** (retro: `phase3-retro.md`) and resolves **D18**.

**Verified on Pico 1 hardware 2026-07-22 (Phase 4A-4C pass, same session as
3D.14, same build):** first-ever on-device eval of Phase 4A (matrices +
solver), 4B (CALC menu / graph analysis), and 4C (complex numbers) on any
board with a human actually working through the checklists (Pico 2 was
flashed at the time but never hands-on walked for these three — see the
table rows below). Matrix editor, arithmetic, stores, persistence, solver
(form + inline), and big-matrix PSRAM-tier perf all passed (big-matrix ops
feel fine, unlike the list/scatter sluggishness above); CALC menu passed in
full across function/parametric/polar and both angle modes including the
strip-render-risky tangent-line and shaded-fnInt draws; complex numbers
passed in full (mode cycling, arithmetic, store rules, polar glyph,
eigenvalue text display). Two reports cross-checked against `decisions.md`
as intentional, not bugs (matrix+scalar addition dim mismatch — only
scalar-*multiply* is defined, D28; case-insensitive matrix names — deliberate
D28 exception to D19). One real UX gap: no typeable `MatAns` home-screen
token (the last matrix result is editor-only, unlike scalar `ans`). One
feature request: fnInt shading should follow the curve's own color
(alpha-blend or hatching). Full verbatim record:
`phase4abc-pico1-observations-verbatim.md`.

**`!` (factorial) syntax-error root cause, found by code scan (no hardware
needed) 2026-07-22:** `math::complexexpr::evaluate` (`src/math/complex_expr.cpp`)
has no equivalent of `math::engine`'s `preprocess()` postfix-`!`-to-`fac()`
rewrite. In `kReal` number mode (default), `HomeScreen::evaluate_input`
(`src/apps/home_screen.cpp`) only uses `complexexpr` as a discardable probe
and falls through to `math::engine()` (which has the rewrite) on failure —
`5!` works. In `kRectangular`/`kPolar` mode, `complexexpr`'s result is
authoritative and its "Syntax error" (no `!` handling) is shown directly —
`math::engine()` is never called. **Reproduces on any board**, in any
non-REAL Number mode (MODE screen F3 "Number" row) — not a per-unit
keyboard/hardware quirk as originally speculated in the 3D.14 paragraph
above. Fix candidate: add the same `!`-postfix rewrite to `complexexpr`'s
input (or share `engine::preprocess`), or route bare-`!` expressions through
`math::engine()` when they don't otherwise need complex support. Not yet
fixed — logged as a backlog item (see next-session.md).

Still to verify on hardware:

| Item | What to check on hardware |
|------|---------------------------|
| Session 10 round 2 — **CLOSED 2026-07-22** | `L` toggle survives a reboot: confirmed. `rand()` shows a sensible, varying value each call: confirmed. ZTrig tick labels short (`1.571`-style): confirmed. `F` ZoomFit auto-fits the y-range correctly: confirmed. (The original PCG3 one-time-reset transition itself isn't re-testable at this point — both boards are long past it, now on PCG5 — but steady-state persistence is what actually matters going forward, and that's confirmed.) |
| Session 10 round 3 (bulk PSRAM) — **CLOSED, both legs done** | Pico 2 verified 2026-07-18 (`psram-bulk: OK`, 150/156 us); Pico 1 leg verified 2026-07-22 (3D.14): `psram-bulk:` heartbeat and diag `PSRAM: word OK, bulk OK` both clean there too. Nothing further to check |
| Session 11 — Phase 3A lists (flashed 2026-07-19, boot + psram-bulk heartbeat verified over serial) | Home: `{1,2,3}->l1`, `l1+l2`, `l1*2`, `sum(l1)`, `sort_asc(l1)`, `seq(x^2,x,1,10,1)->l2`, error cases (`l1+l6` length mismatch, `5->l1`); results render in history (short lists + `,...` truncation). Editor (`lists` cmd): navigation, type-to-edit, append advance, DEL row shift, F6/F7 sort, F8 clear, horizontal scroll to l4-l6. Persistence: lists survive a reboot; big-list path: `seq(x,x,1,1000,1)->l1` (PSRAM tier) then sort + reboot. Cold power-on: lists appear after late-init (D14 wait, `late-init: lists loaded` if late). Regression: normal scalar eval, history recall, help tabs (new LISTS sections, wider FUNC summary column). Pico 1 leg: the list-editor and list-acceptance ground was covered by the 3D.14 pass (2026-07-22) — see the Pico 1 hardware paragraph above (note: perf feel flagged sluggish there, not yet profiled). **Pico 2 leg closed as a formality (2026-07-22):** same rationale as the Session 16-18 rows — board-independent logic, and the harder rendering case (Pico 1) passed this exact checklist the same day |
| Session 15 — 3D inference + stat plots (D27; flashed 2026-07-20) | **First boot: PCG4 one-time graph-state reset** (window/mode/plots back to defaults — re-set once, then persistence resumes). `test` cmd: T-Test on `{12.9,13.5,12.8,15.6,17.2,19.2,12.6,15.3,14.4,11.3}->l1` vs mu0=14 → t≈.634, p≈.542; same data 2-SampT vs l2, Welch df≈17.65; Stats source entry; 1-PropZ x=57 n=100 p0=.5 (>) → z=1.4 p≈.0808; ANOVA over l1..l3; T-Interval C=.95; error paths (n non-integer, conf=1). `plot` cmd: scatter l1 vs l2 + `Z` ZoomStat on graph; histogram (auto + manual bin width); box plot with an outlier (e.g. append 99); NormProb of a normal-ish list ≈ straight line; three plots at once + a Y= function overlay. Help: COMMANDS test/plot rows, KEYS TEST + STAT PLOTS sections, graph Z row. Regression: trace/table/split unaffected; stats/dist screens fine. Pico 1 leg: covered by the 3D.14 pass (2026-07-22, incl. box-plot-outlier and normal-vs-skewed contrast) — see the Pico 1 hardware paragraph above. **Pico 2 leg closed as a formality (2026-07-22):** same rationale as the Session 16-18 rows |
| Session 15 — storage health (D26) + editor truncation — **CLOSED 2026-07-22, both legs confirmed** | Hot-plug/retry-forever confirmed on both boards (Pico 2 originally, Pico 1 via the 3D.14 pass). Y=-editor truncation (`...` before the checkbox, no overlap) also directly observed incidentally during other on-device testing. Nothing further to check |
| Session 12 — Phase 3B stats (flashed 2026-07-19, boot + psram-bulk heartbeat verified over serial) | `stats` command opens the form; row set follows the analysis (Freq row for 1-Var, Y list + Store for regressions). 1-Var on a small list (`{2,4,4,4,5,5,7,9}->l1` → mean 5, sigx 2, med 4.5, Q1 4, Q3 6), then with a freq list; 2-Var; LinReg on l1,l2 (check r, r², model line); QuadReg exact parabola; SinReg on `seq(2*sin(1.5*x+0.5)+3, x, 0, 12.5, 0.5)->l2` (converged, b≈1.5); Med-Med. **Store to y1** → F5 graph shows the fit; SinReg store in DEGREE mode plots correctly (D23/§10). Error paths on-screen: empty list, length mismatch, LnReg on negative x, non-integer freq. ~~PSRAM-tier timing feel~~ **verified 2026-07-19 (Session 13 eval): large-array regressions feel OK, "Computing..." indicator shows** (D23 revisit closed). Results scroll (2-Var = 17 lines). Help: KEYS commands list + STATS sections. Regression: `lists` editor unaffected, home eval fine. Pico 1 leg: the stats-screen ground was covered by the 3D.14 pass (2026-07-22) — see the Pico 1 hardware paragraph above. **Pico 2 leg closed as a formality (2026-07-22):** same rationale as the Session 16-18 rows |
| Session 16 — Phase 4A matrices + numeric solver (D28; flashed 2026-07-20, boot + psram-bulk heartbeat verified over serial) | `matrix`/`mat` editor: TAB cycles [A]-[J]+Ans(RO), F7 DIM reshape, F8 clear, cell edit/advance feel; bracket typing (`[`/`]`) on the physical keyboard. Home: `[A]*[B]`, `2*[A]`, `[A]^-1`, `[A]^T`, `[A](2,3)` element read, `det([A])`/`rank([A])` inline scalars, `inverse`/`rref`/`ref`/`augment`/`identity`, `dim([A])`/`eigenvals([A])` (list results into l1-l6), `-> [C]`/`-> lk`/`-> a` stores, MatAns re-use. `matrices.dat` first save + a power cycle (magic PCM1). `solve` form screen (Lower/Upper/optional Guess, residual + iterations) and inline `solve(f,x,lo,hi)` / `solve(f,x,guess)` / `solve(lhs=rhs,...)`. Big-matrix (>16x16, PSRAM tier) edit/op timing feel. Help: COMMANDS matrix/solve rows, catalog entries. Regression: lists/stats/dist/infer/graph unaffected, home eval fine. **Pico 2 leg closed as a formality (2026-07-22):** logic is board-independent (no `#ifdef` branches), and the harder strip-render case (Pico 1) passed this checklist in full the same day — see the Phase 4A-4C paragraph above. Only genuinely board-specific gap: perf feel hasn't been re-measured on the Pico 2 against current code (only the pre-Phase-3 2.25 baseline exists) |
| Session 17 — Phase 4B graph analysis / CALC menu (D29; flashed to the Pico 2 as part of Session 19's build 2026-07-21, though not hands-on walked there — the "NOT flashed" note in the original entry below only describes the state as of Session 17 itself) | F6 "CALC" softkey on the graph screen (all three modes) and typed `calc`/`analyze`: menu feel, cursor-riding curve pick, the TI-style step prompts ("Left Bound?"/"Right Bound?"/"Guess?", "First curve?"/"Second curve?" for intersect). Value/Zero/Min/Max/dy-dx/fnInt on a function (e.g. `4-x^2`), a parametric pair (unit circle slope), and a polar curve (cardioid/circle area) in both angle modes. Tangent-line draw for dy/dx; shaded fnInt region (function mode) for strip artifacts; result readout + Ans/independent-variable store. Intersect on two curves, and the same-curve-refusal case. Judge whether the min/max "Guess?" step feels wrong given it doesn't feed Brent's bracket (D29 judgment call). Regression: existing trace/table/split/matrix/stats/dist/infer screens unaffected. **Pico 2 leg closed as a formality (2026-07-22)** — same rationale as the Session 16 row above; the full CALC-menu checklist, including the strip-render-risky tangent-line/shaded-fnInt draws, passed on the Pico 1 the same day |
| Session 18 — Phase 4C complex numbers (D30; flashed to the Pico 2 as part of Session 19's build 2026-07-21, though not hands-on walked there — the "NOT flashed" note in the original entry below only describes the state as of Session 18 itself) | MODE screen "Number" row cycles REAL/a+bi/r<t and persists (first boot after upgrade: **PCG5 one-time graph-state reset**). Home screen in REAL mode: `3+2i`, `sqrt(-4)`, `(1+i)^2` etc. now say "Non-real result" instead of showing `NaN` — judge whether that read is clear. Switch to a+bi: `3+2i`, `sqrt(-4)`->`2i`, `(1+i)^2`->`2i`, `e^(i*pi)`->`-1`, `abs(3+4i)`->5, `conj`/`real`/`imag`, store `5->a` works, `2i->a` errors "Complex results can't be stored". Switch to r<t (polar) mode: same expressions display as `r<theta` (ASCII `<` stand-in for ∠ — judge if that reads OK or needs a real glyph). Non-REAL mode should still reach the rest of the real catalog (`ncr(5,2)`, `round(3.456,1)`, distributions) as long as their own arguments aren't complex — spot check a few. Matrix: `eigenvals([A])` on a rotation-like 2x2 (`[[0,-1][1,0]]`) now shows `{i,-i}` as text instead of erroring; storing it (`-> l1`) still errors. Regression: existing REAL-mode home eval, matrices, lists, stats, dist, infer, graph analysis all unaffected — this was the largest single-session diff yet (7 new/changed math source files) so a broad sanity pass is worth it, not just the new surface. **Pico 2 leg closed as a formality (2026-07-22)** — same rationale; full complex-number checklist passed on the Pico 1 the same day (note: this checklist's own `r∠θ` description is stale — superseded by the real ∠ glyph, D31; and its "spot check the real catalog" item is now known to have one gap, the `!` postfix-factorial bug root-caused the same day, see the paragraph above) |
| 4D Batch 1 — complex variables/Ans (4D.15) + complex lists (4D.24) — **CLEARED 2026-07-26, same day** | Developer ran the full checklist on the Pico 1 (complex var store/recall/errors, complex list literals/arithmetic/reductions, editor entry + migration, PCV1 one-time reset + persistence, graph sanity with a complex x) — all passed. One finding: complex display in the list editor was weird under polar mode (complex elements fell back to a+bi; real-valued elements showed `r∠0`) — **root-caused and FIXED the same day** (see the 2026-07-26 addendum below), reflashed, and developer-confirmed working as intended |
| 4D Batch 9 — device polish (4D.19-20; flashed 2026-07-26, boot + temp/psram-bulk heartbeats verified over serial). **The interactive half of this batch is exactly what needs the board in hand** | Typed `settings` (alias `setup`): LCD brightness LEFT/RIGHT visibly changes the panel (16 steps + 100%); Kbd backlight row lights the keys (vendored STM32 reg 0x0A — first-ever use, watch for I2C weirdness); Auto power-down cycles OFF/1/2/5/10/30 min. **APD (default 5 min)**: leave the unit idle → screen dims to black (backlight 0, kbd light off); ANY key wakes it and that key must NOT type into the input line; verify the unit never wedges across several sleep/wake cycles (STM32 writes are paced 250 ms + bus-idle-gated — but this is the first new STM32 write path since battery). Settings survive a power cycle (`settings.dat`, PCS1); a fresh card keeps STM32 boot-default brightness. Cold boot: settings load may arrive via late-init (serial `late-init: settings loaded`). Regression: keyboard feel unchanged (polling untouched), battery indicator still updates ~5 s, no I2C errors on serial during sleep/wake. DISPOFF deferred (backlight-only sleep, v1) |
| 4D Batch 8 — matrix eigenvectors (4D.23; flashed 2026-07-26, boot + temp/psram-bulk heartbeats verified over serial) | Home: `[[2,1][1,2]]->[A]` then `eigenvec([A])` → columns `[.707,.707]` and `[.707,-.707]` (order matches `eigenvals([A])` = {3,1}); `2*eigenvec([A])` composes; `eigenvec([A])->[B]` stores. Defective/repeated: `[[2,1][0,2]]` and `identity(2)` error "No unique eigenvector"; rotation `[[0,-1][1,0]]` errors "Complex eigenvalues"; a complex-valued `[A]` errors "Non-real matrix". Help FUNC tab shows the eigenvec row. Regression: eigenvals/eig unchanged |
| 4D Batch 7 — display & formatting (4D.1-5; flashed 2026-07-26, boot + temp/psram-bulk heartbeats verified over serial) | MODE > Display now cycles FLOAT/FIX/SCI/**ENG**: in ENG, 12345 shows `12.345e3`, 0.005 shows `5e-3`, exponents always multiples of 3. Home: `0.75>frac` → `3/4`, `1/3+1/6>frac` → `1/2`, `ans>frac`, negative and integer cases; irrational values (e.g. `sqrt(2)>frac`) fall back to decimal; `>dec` evaluates plain. Graph: ZTrig ('T') then 'L' labels — x ticks read `π/2`, `π`, `3π/2`, `2π` with the real `π` glyph (y ticks stay numeric); non-`π` windows unchanged — **first eval found the `π` blank (small font lacked slot 127); fixed + reflashed same day, re-check on the current build**. Stats 1-Var results show true subscripts `Sₓ`/`σₓ` (2-Var keeps Sx/Sy pairs plain — no subscript-y glyph exists); check the subscript-x glyph shape in situ (all five fonts regenerated with slot 141). Pretty print: `1/2+3` — the fraction bar now centers on the text midline instead of hanging the stack low; check `1/sqrt(2)`, `x^2/2` still stack correctly. Regression: FLOAT/FIX/SCI displays, existing pretty-print layouts, stats output otherwise unchanged |
| 4D Batch 6 — named lists (4D.13; flashed 2026-07-26, boot + temp/psram-bulk heartbeats verified over serial) | Home: `{1,2,3}->costs` creates a named list (2-5 chars, letter-first; reserved/function/constant names and `l7`-style rejected); `costs`, `costs*2`, `l1+costs`, `sum(costs)`, `dot(costs,qty)`, `sort_asc(costs)` (in place), `costs->l2` all work; result suffix shows the name with the store glyph; 21st list errors "Too many named lists". Editor (`lists`): LEFT/RIGHT scrolls past l6 into named columns (header shows `costs:3`); cell entry/append/delete/sort/F8 work there; **Alt+N** prompts for a new list name (jumps to its column), **Alt+R** renames (named only; l1-l6 refuse), **Alt+X** deletes (column disappears, file removed). Stats: List/X/Y/Freq rows cycle past l6 into named lists, result header shows the name. Plot config: X/Y list rows cycle named lists too; a scatter over named lists draws; deleting a named list a plot references leaves that plot silently empty. Persistence: named lists + directory survive a power cycle (`listdir.dat` + `nlist<idx>.dat`); complex named lists work (PSRAM tier). **Sort-persistence fix**: home-screen `sort_asc(l1)` (no store) now persists across a reboot — pre-4D.13 it silently didn't (D35 gap) and could write a bogus file from an out-of-bounds read. Regression: l1-l6 flows unchanged |
| 4D Batch 5 — data & catalog glue (4D.12/14/17/18/22; flashed 2026-07-26, boot + temp/psram-bulk heartbeats verified over serial). **2026-07-27: one bug found — `MatAns` does not survive a power cycle** (unlike named matrix variables `[A]` etc., confirmed persistent under Batch 2). Briefly reclassified 2026-08-02 as by-design (a transient global never written to SD); **reversed the same day (D39): MatAns now persists to `/picocalc/matans.dat`, HW-verified surviving a cold boot on the Pico 2 — see the "MatAns now persists" 2026-08-02 worklog entry** | Home: `[[1,2][3,4]]` literal evaluates (and `det([[1,2][3,4]])`, `[[1,2][3,4]]->[E]`, ragged rows error); `matans` recalls the last matrix result (`2*matans`, `matans->[F]`); `list2mat(l1,l2)` packs columns (shorter list zero-pads) and `mat2list([A],l1,l2)` unpacks + persists the lists ("Done" text); `dot({1,2,3},{4,5,6})`=32, `cross` of 3-elem lists (storable), `norm({3,4})`=5, `norm([A])` Frobenius (complex too); `clight`, `navo`, `rgas` etc. evaluate as identifiers; typed `const` opens the constants picker — ENTER inserts the name into the input line; `convert(1,"mi","km")`≈1.609 with or without quotes, case-insensitive, composes inline (`2*convert(1,hr,min)`), temp conversions (`convert(100,c,f)`=212), cross-family errors "Units don't match". Help FUNC tab shows the new rows. Regression: existing matrix/list expressions, solve() inline, complex paths unaffected |
| 4D Batch 4 — zoom + shading (4D.9-11) — **CLEARED 2026-07-27** | ZDecimal, ZSquare, ZBox (crosshair/rubber-band/Alt-move/ESC-cancel), per-function shade toggle (none/above/below) with persistence, two-curve `H` band shading, and fnInt shaded-region color all verified on the Pico 1 — no findings. Full checklist as originally logged: Graph keys: 'D' ZDecimal (trace x lands on clean 0.1 steps, origin-centered), 'Q' ZSquare (a drawn circle looks round after it), 'B' ZBox (crosshair, ENTER first corner, rubber-band rect, ENTER zooms into the box; Alt+arrows move 10 px; ESC cancels; double-ENTER on the same spot does nothing). Y= editor: 'S' on a slot cycles shade none→above→below ('^'/'v' marker beside the checkbox, persists across reboot via PCG6 shade_mode); graph shades above/below the curve in the slot's own color, dimmed, curve on top. 'H' on the graph (function mode): pick lower curve (UP/DOWN, candidate draws thick), ENTER, pick upper, ENTER → band between the curves shades; 'H' again clears. fnInt (F6 CALC) shaded region now follows the curve's palette color darkened instead of fixed blue (2026-07-22 feature request). Split-pane: ZBox/shades render inside the pane. Regression: existing zoom keys (S/T/F/Z/-/=), trace, CALC ops unaffected; PARAM/POLAR/SEQ unaffected by shading keys |
| 4D Batch 3 — sequence graphing (4D.6-8) — **CLEARED 2026-07-27, two minor bugs found (not blocking, not yet fixed)** | Verified on the Pico 1: MODE cycling, basic ramp, Fibonacci table, cross-referenced sequences, window/ZoomFit, WEB-mode cobweb convergence, bad-form error cases, F6 CALC no-op — all passed. Two findings: (1) SEQ-mode trace (F4) doesn't snap to exact n/u(n) values — shows float noise instead of the exact integers the table shows for the same points; (2) the sequence color swatch in the editor list tracks recursive-vs-explicit form, not the assigned plot color — recursive definitions (reference u(n-1)/u(n-2)) always show red, explicit ones (computed directly from n) always show white, regardless of the actually-assigned color (the graph itself still plots in the correct color). See `testdrive-2026-07-27-observations.md` for the raw report. Full checklist as originally logged: **First boot: PCG6 one-time graph-state reset** (window/mode/plots to defaults, then persistence resumes). MODE > Graph mode now cycles FUNC/PARAM/POLAR/SEQ; new "Seq plot" row (TIME/WEB). F1 in SEQ mode opens the sequence editor: enter `u(n)=u(n-1)+1`, seed `u(nMin)=1`, check enable → F5 graph plots the ramp; trace (F4) reads `u  n=… x=… y=…` and steps by PlotStep. Fibonacci: `u(n)=u(n-1)+u(n-2)` with seed `{1,1}` → 1,1,2,3,5,8… in the table (F5 TBL, integer n column; non-integer TblStart rows show NaN by design). Cross-ref: `v(n)=2*u(n-1)`. Window (F2) shows nMin/nMax/PlotStart/PlotStep + X/Y (10 rows). ZoomFit ('F') fits the time series. WEB mode: `u(n)=0.5*u(n-1)+2`, seed 1 → map line + y=x diagonal + cobweb stair converging to 4; non-eligible seqs (cross-ref/lag-2/explicit-n) don't draw in WEB. F6 CALC is a no-op in SEQ mode (v1). Bad forms error out (slot inactive): `u(n)` circular, `u(n-3)`, `u(3)`. Regression: FUNC/PARAM/POLAR plotting, trace, table, split, stat plots unaffected; persistence of all modes' slots across a power cycle (post-PCG6-reset) |
| 4D Batch 2 — complex matrices (4D.25) — **CLEARED 2026-07-27** | Editor a+bi/polar migration, REAL-mode "Non-real result" guard, `det`/`rref`/`ref`/`[A]^-1`/`rank`/`transpose`/`augment`/`[A]^2`, scalar `i*[B]` multiplication, mixed-matrix add, element read, complex scalar store, and power-cycle persistence all verified on the Pico 1 — no findings (one result that looked wrong mid-session turned out to be a data-entry mistake, not a bug). Full checklist as originally logged: Editor: type `1+i` into a real matrix cell in a+bi mode → whole matrix migrates to the complex tier, cells show short complex forms, entry line shows the full form; polar mode shows `r∠θ` cells; REAL mode entry of `2i` errors "Non-real result"; F8 clear reverts the matrix to real. Home: `det([A])` on a complex `[A]` (e.g. `[[1+i,2][3,4-i]]` → `-1+3i`), `[A]^-1` then `[A]*Ans`-style check by hand, `rref`/`ref`/`rank`/`transpose`/`augment`/`[A]^2`, `i*[B]` and `2i*[B]` on a real `[B]`, mixed `[A]+[B]`, element read `[A](1,1)`, complex scalar store `det([A])->z`. REAL mode: any expression touching a complex matrix errors "Non-real result". `eigenvals([A])` on a complex matrix errors "Non-real matrix". Persistence: complex matrix survives a power cycle (PCM2 header unchanged, 16 B/elem payload); old firmware would skip it as corrupt. Regression: real-matrix arithmetic/editor/persistence unchanged; big real matrix ops still fine |
| Session 19 — font system + real math glyphs, `eig` alias, list UX (D31; flashed 2026-07-21, **Terminus** default build, boots healthy, PSRAM/storage/battery telemetry clean) | This session's own on-device font comparison across all five builds is already done (D31: Terminus picked as the shipped default; Unifont good with the 2px lift; Spleen best if a thicker font is wanted; JuliaMono worst, Iosevka a bit unbalanced) — remaining is a **glyph-correctness sweep on the Terminus build in situ**: home-screen complex results (`3+2i`, polar `2∠60`, store `⇒`), MODE Number row (`a+bi`/`r∠θ`), pretty-printed expressions (`π`, `θ`, inline `√(x)`, `3+2i` via the plain-text fallback), stats `σx`/`σy`/`Σx`/`Σx²`/`Σy`/`Σy²`/`Σxy`/`r²`, inference `≠`/`μ`/`σ`, distribution `μ`/`λ`, graph-trace + table polar label `θ`, and `…` truncation in list/matrix/complex history + slot editor. Also: `eig` as a drop-in alias for `eigenvals([A])` (whole-expression only, same as `eigenvals`/`dim`); list history LEFT/RIGHT horizontal scroll on the newest result when the input line is empty, using the new compact (4-sig-fig) number format so more list elements fit per screen. Regression: existing REAL-mode home eval, matrices, lists, stats, dist, infer, graph analysis, table all unaffected. **Informally spot-checked 2026-07-22** during the Phase 4A-4C Pico 1 pass — complex/MODE-row/pretty-print/stats glyphs incidentally seen and reported looking correct — but not a dedicated sweep against this row's own full list (still worth doing properly if time allows) |

---

## 2026-12-19/20 — code review, v0.5.2, 32 KB SRAM reclaim, Phase 6.5 re-evaluation, and bug-hygiene sweep

Full codebase review followed by three structured remediation PRs, a patch
release (`v0.5.2`), a roadmap re-evaluation of Phase 6.5, and a bug-hygiene
sweep closing four long-standing issues. Everything merged cleanly into `main`
(`6440eda`) with green CI; Pico 1 H hardware checks passed throughout (Pico 2
remains out of service, build-only).

- **Code review (`642cea0`, [#88](https://github.com/moodoki/graphite_picocalc_gc/issues/88)–[#90](https://github.com/moodoki/graphite_picocalc_gc/issues/90)):**
  saved report in `docs/codereview_2026-12-19.md` covering parallel logic,
  Pico 1 SRAM/stack pressure, code smells, and bug-prone regions; filed the
  three prioritized action items as #88, #89, and #90.
- **Task 1 / `v0.5.2` (PR #91, `998ba75`, closes #88):** bugfixes across
  math, render, scripting, UI, and platform — including poly exponent overflow,
  parser power depth, complex infer lists, matrix persist dims, layout-pool
  nullptr guard, `calc_matrix_out` bounds + `calc.eval` commits +
  `g_mat_scratch` slab leak, `DistScreen` `snprintf` overflow, `ProgramScreen`
  output/app state, `ModeScreen` hint, `GraphScreen` up/down, `stat_plot` slab
  leak, Core 1 display RAM entry with barriers, boot watchdog preservation, and
  honoring global `HOME` while a Python script is running. Tagged and published
  `v0.5.2` (Pico 1 H verified).
- **Task 2 — SRAM & stack recovery (PR #92, `fe23a95`, closes #89):** fixed
  `scripts/size-report.sh`'s `.data` symbol listing blind spot, eliminated
  `libm.a` `.data` (~5.7 KB), moved `kCatalog` to `.rodata`, unioned
  mutually exclusive `GraphScreen` plot caches, overlaid render pool /
  `stat_plot` / `sinusoid_fit` / PSRAM-test buffers onto scratch arenas with
  debug-checked `ComputeLease`, set `FF_FS_TINY=1` (576 B -> 64 B `FIL`
  frames), moved `eigen_core` scratch off the stack (1,248 B -> 416 B), and
  added D76 `stack_room` guards. Reclaimed ~32.9 KB on Pico 1 (`247,184 B` ->
  `214,296 B`, 46 KB free) and ~33 KB on Pico 2 (`499,368 B` -> `466,296 B`,
  56 KB free).
- **Task 3 — consolidation & cleanup (PR #93, `1912c00`, closes #90):**
  unified hint bar, chrome constants, F1..F5 nav, `InferScreen` named lists,
  `key_from_char`, PCL2 list I/O, load latches/mounted checks, `GraphState`
  validation, and `split_args` (fixing `units.cpp` nesting and parenthesized
  splicing); aligned `0^0`, added Euler's `e` to CAS, synced reserved list
  names, removed dead code, wrapped `ModeScreen` reboot in `platform::`, and
  cleaned up stale comments.
- **Phase 6.5 re-evaluation (PR #68, `2cb80a3`):** refreshed
  `docs/phases/phase6.5-spec.md` and `ROADMAP.md` against the `1912c00`
  baseline (4 of 68 tasks already done in #88–#90) and downgraded Phase 6.5
  from a gating prerequisite to an on-demand Tier A / Tier B polish backlog.
- **Bug & hygiene sweep (PR #94, `6440eda`, closes #54, #71, #77, #81; #72 left open):**
  - `#71`: restored clean `scripts/lint.sh` (126/126 clang-tidy under LLVM 23)
    and aligned `host/platform_host.cpp` `power::{save,load}` stubs to
    `const platform::Storage&`.
  - `#77`: suppressed `"No functions"` hint when a stat plot has valid data
    (`graph::any_stat_plot_valid()`, new `tests/host/test_stat_plot.cpp`,
    regenerated `docs-site/images/graph-scatter.png`).
  - `#54`: treated `ESC` interrupt in Python apps as a clean stop without
    traceback (`OutputLog::empty()` fix verified on Pico 1 H); manual
    `raise KeyboardInterrupt` still prints a traceback.
  - `#81`: moved the top status bar into `ScreenManager` (removed 23
    per-screen `draw_status_bar()` calls; clip gate `kStatusBarH + 2` for
    16 px font descenders; `SplitScreen` Option A layout; `DiagScreen` opts
    out of permanent top bar with a 3-second temporary chrome peek on
    `Alt+M`).
  - `#72`: added `platform::Display::clear(Color)` and blanked the backlight
    before `display().init()`. Brief power-on snow remains before the STM32
    south bridge responds over I2C (vendored `pico_lcd_init()` never clears
    ST7365P GRAM before `TFT_DISPON`); left open as a minor cosmetic quirk
    with findings posted on #72.
  - Hardware & size check on Pico 1 H (`f79e69b` flashed): clean serial
    heartbeat (`psram-bulk: OK step=-1 (1KB write 231 us, read 200 us)`,
    `stack: peak 1436 of 4096`, `slabs: peak 12 of 14, live 12, miss 0`);
    static SRAM `214,304 B` / 46 KB free (Pico 1), `466,304 B` / 56 KB free
    (Pico 2); 24/24 host suites (5,923 checks), 39/39 doc images match.
    `Alt+M` peek on `diag` is flashed and ready for a quick keypad check.
- **Backlog:** filed Smith Chart app feature request (Z/Y/dual grids,
  cursor & live HUD, L-network/stub matching, `.s1p` Touchstone viewer
  stretch) as [#95](https://github.com/moodoki/graphite_picocalc_gc/issues/95).

## 2026-12-18 — UART for MicroPython scoped, filed as #86 (no code)

A research-only session. The question was whether MicroPython on the
calculator could already talk serial; it cannot. The embed config
(`drivers/micropython_port/mpconfigport.h`) has no `machine` module, the
exposed modules are `calc`, `math`, `gc` and `json`, and the `calc.gpio_*` /
`calc.i2c_*` primitives sketched in D63 were never bound.

Findings, read from the code (not checked against the schematic):
- GP0/GP1 (UART0) and GP4/GP5 (UART1) are unused by the firmware; GP28 is free
  too. LCD, keyboard I2C, SD, PSRAM and audio account for every other pin.
- Which of those the PicoCalc brings out to its header is **unverified**.
- Proposed shape: a small `calc.uart_*` binding, not `machine`, with an
  interrupt-filled RX ring buffer (the GC can pause a script mid-read) and
  non-blocking reads so ESC still interrupts.

Decisions: both UART0 and UART1 are wanted; the first target device is a
Flipper Zero. Filed as
[#86](https://github.com/moodoki/graphite_picocalc_gc/issues/86) because
`wishlist.md` is closed to new entries. No code changed.

## 2026-12-17 — soak closed, v0.5.1 released, homepage caught up

- **Boot-wedge soak closed, not reproduced** (~15 trigger attempts on
  16.2.rel1, 2026-12-14 → 17). Recorded in D101 as cause unattributed, not a
  fix; the diagnostics stay. Merged as #79.
- **CI pinned to ARM GNU Toolchain 16.2.rel1** (#80, closes #70):
  `scripts/arm-toolchain.env` holds version + Arm's sha256; CI downloads,
  verifies, caches; `build-all.sh` warns on a local mismatch. Verified in the
  CI log: firmware compiled by GNU 16.2.1.
- **#76 screenshots** rebased (D101/D102 both kept), tested on the Pico 1 with
  a reconnecting serial logger. Found and fixed: `Alt+P` in the split screen
  saved silently, because the split has no status bar (13230b9; locked in by
  `screenshot-saved-split`). The general problem is filed as #81, design
  first.
- **v0.5.1 released** (#82): patch version, no phase closes. Release notes
  carry highlights and a "Tested on" section (Pico 1 only). #69 closed.
- **Homepage** was stale since v0.4.0: badge, Phase 6 missing, a false "no
  screenshot capture", "every release verified on both", `F4 MODE` (really
  F3, also wrong in README and the build guide), 133 MHz (really 125, the
  SDK default; #83). `scripts/check-release-version.py` now gates releases on
  the hand-written versions matching `CMakeLists.txt`.
- **Pages deploy** broke under `deploy-pages@v4`; fixed by the v5/v6 actions
  (#84), first-attempt deploy confirmed.

## 2026-12-14 — toolchain to GCC 16.2, boot-wedge soak restarted

No source changes. Homebrew had replaced ARM GNU Toolchain 15.3.rel1 with
16.2.rel1, which left both build directories pointing at a compiler that no
longer existed. Both boards build from scratch on 16.2; host suites pass and
all 31 doc images match. Static SRAM +288 bytes on the Pico 1, -64 on the
Pico 2.

Staying on 15.3 for the soak was considered and declined: the wedge had not
been seen again, so the developer chose to upgrade and start the soak over.
Quiet time on 15.3 does not carry across.

Pico 1 flashed with `1320862` and verified over USB. The known trigger (off
shortly after on, short gap, on again) was exercised about five times with no
wedge; the last boot read `watchdog_caused_reboot=0`. The D101 backlight change
is confirmed by eye.

**Two filename display bugs fixed and merged (PR #75: #73, #74).** Found while
checking #69 in the host renderer. The renderer had missed them because no
reference image used a long name or a full battery reading, and it only drew
whole frames. It now has `--battery`, and CI draws every image in Pico 1 strips
too.

**The Pico 2 turned out to have a hardware fault.** Flashed to check those
fixes, it had no keyboard and no PSRAM, and after a reseat no SD either. The
first theory, that forced restarts had stuck the keyboard controller, was
wrong: a full power cycle did not clear it. The August 15.3 build failed the
same way, and the Pico 1 works in the same socket, so it is the module or its
header joints. Not GCC 16.2, and not #75. Reflow pending.

**Screenshots to SD built (PR #76, draft; #19).** `Alt+P` draws the screen
again through a streaming PNG encoder, with no PSRAM and 28 bytes of static
SRAM on the Pico 1. `Alt+S` was the first choice and was dropped as awkward to
press. Python graphics cannot be captured. The saved PNG matches all 36
reference screens on the host; **not run on a board.**

**A Pico 1 drawing bug found on the way (fixed in #76).** Scatter marks lost
pixels at strip boundaries, because points were sorted into strips by centre
row. Building that test image also showed "No functions" drawn across stat
plots (#77, open).

Splitting board-specific notes into their own repo was discussed and filed as
#78. Nothing decided.

Left open: `lint.sh` fails under LLVM 23, CI builds with an unpinned compiler,
and the power-on screen noise is logged as low-priority polish. Details in
`next-session.md`.

## 2026-08-30 (later still) — the wedge recurred, and the instrumentation was watching the wrong side of one line

**Second occurrence, with a new trigger: powered off shortly after power on.**
The instrumentation from earlier the same day reported nothing, and the reason
it reported nothing is the finding.

**The state, measured before disturbing it: no USB device of any kind.** Not
BOOTSEL, not CDC. That is decisive, because `stdio_init_all()` is the first
line of `main()` and TinyUSB is serviced from a timer IRQ — a board wedged
anywhere *past* that point still enumerates as a serial port and merely goes
silent. And the hardware watchdog is immune to hung code, so if
`boot_trace_begin()` had run, the board would have been rebooting every 5 s,
which in the injected-hang test made USB visibly appear and disappear each
cycle. Neither happened. **The wedge was before the watchdog was armed** — and
`boot_trace_begin()` sat *after* `stdio_init_all()`.

**Both earlier candidates are retired, because each predicted a USB device.** A
bootrom that rejected boot2 would have dropped to USB mode and shown `RPI-RP2`
unprompted; a wedge past stdio would have enumerated as CDC. The developer's
BOOTSEL probe closed it: hold BOOTSEL, reconnect, and `RPI-RP2` mounts — so the
Pico has power and the bootrom is healthy. The PMIC/STM32 power-sequencing
theory, which had just been promoted to leading candidate, is wrong.

**"Backlight seems on" turned out to carry no information.** The backlight is
STM32 register 0x05, and the STM32 runs off `MCU_3V3`, a rail a normal
power-off does not drop — so it holds the last level we wrote across a
completely dead Pico. The backlight change from earlier the same day is much
weaker as a signal than it was written up to be. Recorded rather than quietly
dropped, because the next person will reach for it too.

Three changes, amending **D101**: `boot_trace_begin()` runs first in `main()`,
ahead of `stdio_init_all()`; a new `kStdio` stage with its own skip escape; and
`show_wedge_banner()`, which paints the stage and streak on the panel for 5 s
before any UI. That last one exists because **the stage most worth reporting is
the one that takes the serial console away** — on a stdio wedge the panel is
the only channel left.

**Pre-`main()` is still uncovered, on purpose and now documented.** Runtime init
and static constructors run before anything can arm a watchdog. If a future
wedge hangs with no reboot and no banner, that silence localizes it there.

**Verified end to end** with a hang injected before `stdio_init_all()`: no USB
at any point, three ~5 s reboot cycles, then the escape booted and the panel
read `BOOT WEDGED AT: stdio` with the calculator usable afterwards. The test
reproduced the reported signature exactly — which is the part worth trusting,
since it means the mechanism was exercised in the configuration that actually
failed, not a convenient one.

Banner text goes through `render_frame`'s `ctx` rather than statics, so the
whole second round costs **no additional SRAM**: 246,864 bytes, unchanged from
the first cut and +28 on the pre-D101 baseline. Core-0 stack high-water 1,692 →
1,836 of 4,096 — the banner frame is reserved in `main()` whether or not the
branch is taken. Both boards build, lint and format pass, 22 host suites / 0
failures.

**Also learned, and easy to misread:** a Pico running on USB power with the
calculator switched off boots fine but shows no battery line, no PSRAM and no
SD. It looks like a triple hardware failure and is just an unpowered mainboard.

## 2026-08-30 (later) — the Pico 1 that would not boot: not a brick, and the reflash was never the fix

A hardware session, no feature work. The Pico 1 had twice powered off and then
refused to come back, recovered each time by a BOOTSEL reflash. **Nothing
non-volatile was ever wrong.** The firmware cannot corrupt its own image —
there is no `flash_range_erase`, `flash_range_program` or
`flash_safe_execute` anywhere in `src/`, and MicroPython has no flash VFS in
this build — the SD block layer is deadline-guarded at every wait
(`sd_card.cpp:54,178,225`), and the persisted-state loaders validate magic,
dtype and count and truncate on short reads (`lists_persist.cpp:99-145`). No
native-app bootstrap exists yet either, so there is no boot slot to jump into.

**The decisive measurement was the developer's**: leave the unit long enough
to drain, and it boots normally with no reflash. That kills every persistent
cause at once and reframes the axis. The question was never "power cycle vs.
reflash" — it is **short power-off vs. long one**. Whatever was stuck was
volatile, with a decay time longer than a normal power-off. `3V3_OUT` is the
Pico module's own regulator output and feeds the flash, the PSRAM and the SD
card; a chip on it left un-reset while the RP2040 does reset fits all three
observations, and it self-perpetuates, because every retry power-cycle is also
a short one.

**Why it could not be attributed: bring-up is silent.** A wedge inside
`platform::init()` looks exactly like a board that never started — dark panel,
dead keys, no serial. The backlight was not set until after the self-tests, so
nothing distinguished "hung in init" from "never ran", and boot printfs race
USB enumeration by ~2 s and are lost on precisely the boot worth seeing. The
one stretch that can block forever is `psram_spi_init()`'s PIO and DMA waits,
which have no timeout at all; the bulk test's watchdog arms *later*, inside
`run_self_tests()`, so nothing covered them.

Three changes, **D101**: backlight on inside `platform::init()` right after
`display().init()`; a new firmware-only `platform/boot_trace.{hpp,cpp}` that
records the bring-up stage in `__uninitialized_ram` (fault.cpp's mechanism)
and reports a previous boot's wedge on the 30 s heartbeat; and a 5 s watchdog
armed across `platform::init()` and `run_self_tests()`, disarmed at
`kStateLoad` because the state loads go through FatFs where a slow card
legitimately takes seconds.

**Hardware found a bug in the escape hatch, which is the point of testing
one.** The watchdog turns a permanent hang into a reboot loop, so it needed an
escape: after 3 consecutive wedges at `kPsram`, skip PSRAM and come up with a
red indicator. Proving that with a temporary injected hang exposed that
skipping `psram().init()` leaves the PIO/DMA instance unconfigured — and
`main()`'s late-init loop then calls `reinit()` on it, driving DMA channel 0
through a null PIO and spinning forever in the wait. The signature was a live
USB device with a main loop that never turned over: **enumerated, stable, and
completely silent.** `Psram::reinit()` now refuses an instance `init()` never
configured. That hole predates this session — `reinit()` has always assumed
`init()` ran — but the skip made it live.

Re-tested after the fix: the USB node trace shows exactly three ~5 s wedge
cycles (gone at 0.4 s, 6.0 s, 11.7 s), then the escape fires and the next boot
prints `boot: previous boot wedged at stage psram, streak 3`. Temporary hang
removed, real build reflashed, normal boot confirmed — PSRAM up, bulk test OK,
no wedge report, stack peak unchanged at 1,692 of 4,096.

Both boards build, lint and format pass, **22 host suites / 0 failures**.
Static SRAM **246,864 bytes, +28** over the documented 246,836 baseline (the
12-byte record plus three capture globals). One behavioural note worth
carrying: `boot: watchdog_caused_reboot=1` now has a new source and reads 1
after a wedge reboot too, so read it alongside the wedge line above it rather
than as a power-cycle test on its own (D65 still holds for what it measures).

**Not verified: the backlight change visually.** Serial cannot see the panel,
and the board was driven over USB all session. It wants one glance on a
physical power-on.

## 2026-08-30 — the sweep's six bugs fixed, Phase 6.4 merged, and a regression that was never there

**Everything is on `main`.** PR #60 (Phase 6.4, 28 commits) and PR #66 (the
chrome fixes, 3 commits) both merged. No new tag; `v0.5.0` is still the
release. The ROADMAP row was two tasks stale on the way in and now names what
is *left* rather than what is done, so it stops going stale every time a task
lands.

**All six sweep issues fixed and closed** — #52, #61, #62, #63, #64, #65.

The one worth remembering is **#62**, because of how it was found. Eight
screens hand-rolled the first two lines of `draw_status_bar` and so could not
show D26's `SD`/`PSRAM` indicators at all — a failing card was invisible on
the Y= editor, the table, window settings and help. **No reading of
`draw_status_bar`'s call sites could have produced it**, because the finding
is in the screens that do not call it. It took photographing every bar and
looking at what was missing.

Two of the eight needed a decision rather than a substitution, exactly as the
issue predicted. `table_screen` converts only in full screen — `draw_status_bar`
draws at `y=0` and the split pane starts at `top_`, so the plain strip stays
there, the same guard `graph_screen` already had. `help_screen` genuinely
could not fit tabs, the right-hand block and the health indicators in one bar,
so the tabs and the scroll counter moved to their own row. `kTopY` 24 → 36 and
**no help line was lost**: 36 + 16*16 = 292, still clear of the softkey band.

For **#61** the ordering is the fix: measure the battery, the mode block and
the health indicators first, then give the title what is left. The health
block is subtracted from the title's budget rather than the other way round —
a truncated title costs a user characters they can usually infer, a missing SD
indicator costs them the reason their files stopped saving.

`gfx::fit_text` was promoted out of `const_screen.cpp`, which held the only
copy. `slot_editor.cpp` has a third variant; left alone, since it clamps to a
checkbox rather than a computed budget. Three copies of "make this text fit"
is how one of them ends up being the one that does not.

**#63 was not a defect, and D100 says why.** `StatusFlags` was never a
half-built feature. 2nd and ALPHA are a TI keyboard convention solving a
hardware problem this calculator does not have: TI overloads ~50 keys to reach
several hundred functions and must show which layer is live, while the PicoCalc
has a full QWERTY keyboard, so there is no second layer for an indicator to
report. Removed as inherited shape, relabelled `type:chore`, and the reasoning
written down so the absence reads as a choice rather than a gap.

**Firmware, measured with the build id pinned rather than estimated.** Phase
6.4 added **+112 bytes** (Pico 1) / **+48** (Pico 2), which reconciles exactly
with §4.2's accounting for the two `platform::` seams taken instead of guards.
The chrome fixes gave back **−664** / **−632**. Both together against pre-6.4
`main`: **−552 / −584 bytes of flash, SRAM unchanged on both boards.**

**And a regression that never existed.** "Free SRAM has dropped 1.2 KB since
v0.5.0" was raised twice and is **false**. Building `v0.5.0` and `main` side by
side with `PICOCALC_BUILD_ID` pinned gives **byte-identical** static SRAM —
246,836 (Pico 1) and 499,404 (Pico 2). What differed was the arithmetic, and
it is worth knowing because it will happen again: `scripts/size-report.sh`
measures against the **main bank** and **truncates**, so Pico 1's 15,308 free
bytes = 14.95 KB print as "14 KB", while older notes say 15.2 KB. The Pico 2
figure is the sharper lesson — notes say 32.6 KB, the report says 24 KB, and
the difference is entirely the denominator: the RP2350's full **520 KB**
against its **512 KB main bank**, 8 KB apart, quoted in the same sentence as
the Pico 1 number that used the other convention. **Compare used-bytes. It is
the only figure with a single meaning.**

The cost of not having done that: a session's chosen work item turned out to
be a measurement artifact. The check that settled it took two builds.

---

## 2026-08-29 — Phase 6.4: the calculator runs on a desktop, and #52 is not just photographed but explained

**`phase-6.4`, 18 commits, PR #60 open and green — nothing merged.** Two
sessions' work on one branch; this entry covers both. No firmware behaviour
changed: the guiding constraint was that the host target must cost the
device nothing, and the byte-identity gate says it cost exactly nothing.

**D92-D98 accepted (2026-08-28), two of them amended by reading the source
before writing any code.** Both amendments made the decisions smaller:

- **D94** — the guard count is **two, not three**. `graph_screen.cpp` never
  needed one; its only Pico use was two `time_us_64()` calls, and
  `platform::uptime_us()` already existed and was already used this way
  elsewhere. A guard would have been house-style drift dressed as porting
  work. `grep -rn PICOCALC_HOST src/ | wc -l` is the coupling metric and it
  reads 2.
- **D95** — **the premise was wrong.** D95 said we would "carry anyway" the
  fork's sound abstraction. There is no `platform::Sound`. `drivers/pwm_sound`
  is compiled and linked into every release (`CMakeLists.txt:47,401`) with
  **zero callers in `src/`**. So 6.4.5 does not port a seam, it builds one
  first — which is why its estimate went 8 -> 10 hrs.

**Done: 6.4.0-6.4.4, 6.4.7, most of 6.4.6 and 6.4.9.** `graphite-shot` renders
the shared tree headless to a PPM on macOS and Linux, with POSIX storage,
MicroPython, key scripts, and a committed set of doc images that CI
regenerates and diffs. **6.4.1's hard gate held**: both `.uf2`s are
byte-identical across the source-list extraction, on both boards.

**Two ways a byte-identical comparison lies**, both found the hard way. The
git short hash is baked in at configure time (`PICOCALC_BUILD_ID`), and the
SDK bakes `__DATE__` via `pico_standard_binary_info` — the latter surfaced as
a false alarm when the date rolled over at midnight mid-comparison. Both are
now overridable knobs, which is what makes the gate trustworthy rather than
lucky.

**The bug haul, and the pattern in it.** Three of four host-side bugs were
**a stub returning a tidy answer instead of a true one**: `stack_total()`
returned 0, which made MicroPython raise a recursion-depth error at the first
call; `stack_top()` was captured lazily from a lambda frame that had already
returned, so the GC would have scanned upward from an address below the live
stack; a script's output was doubled because the MicroPython hook already
printed and the added callback printed again. A stub that fails loudly would
have cost minutes; each of these cost an hour.

**One real bug, in the firmware's own test suite.** CI ran `host-tests.sh`
for the first time in this phase — 22 suites, ~3,400 checks that nothing had
ever executed automatically — and 20 matrix checks failed on GCC only.
`check_err(matops::add(..., &err), err, ...)` relies on **unspecified
argument evaluation order**: clang happened to evaluate left-to-right, GCC did
not, so the tests had been passing by luck. The firmware was never affected.
Fixed by sequencing (`f6634b4`).

**#52 is now diagnosed, not just photographed.** `draw_softkeys` computes
`max_chars = (320/6 - 2) / 8 = 6` and then truncates the string it has
already prefixed with `"%d:"` — so the **label** budget is 4, not 6. `CUT`,
`MOVE` and `REN` fit; `MKDIR` never could. The comment at
`files_screen.cpp:589` asserting both labels are "within `draw_softkeys`'
6-character cell" counts the label and forgets the prefix it does not
control. **The fix belongs to the sweep, not here** — 6.4.8 files, it does
not fix.

**Left:** 6.4.8 (the chrome sweep, unblocked, plan already in the spec),
6.4.5 (SDL, now including the sound seam), and clang-tidy, still not in CI
and still unable to see `host/` because it replays the arm-none-eabi
compile database. Three items are held for the developer on purpose:
commenting the #52 image onto the issue, whether `host-shot` joins the
release gate, and a go-ahead before 6.4.8 opens several `area:ui` issues on
a public repo.

**Worth its own issue, unrelated to 6.4:** `drivers/pwm_sound` has shipped in
every release with no callers.

**Two of the three came back the same day.** The #52 image is now a comment on
the issue, carrying the 4-character finding — and correcting the issue's own
Option 1, which states the label budget as 6 when 6 is the budget for the whole
cell string and `"%d:"` spends two of it. Same off-by-prefix slip as the
caller's comment; the issue and the code were wrong in the same direction.

The gate question was answered by **splitting the job rather than choosing**.
`host-shot` did two unrelated things: steps 1-5 prove the shared tree renders
and renders deterministically, which is a firmware check, and the D98 drift
check fails when a screenshot is stale, which is a docs one. Now `host-render`
(gated) and `host-images` (not). Two facts that made the call easy: the job
takes 127s against the pico2 build's 224s, so joining the gate is free in
wall-clock; and on a tag push the whole workflow already runs, so today a
broken render path ships with a red badge nobody has to look at — the same
shape as the 2026-08-15 wiki outage the drift check exists to prevent. Both
jobs build `graphite-shot` rather than passing one, which costs a duplicated
build and buys independent reporting plus no exec-bit games through
`upload-artifact`. `--parallel` is safe here because
`cmake/graphite-micropython.cmake` generates the embed tree with
`execute_process` at *configure* time, so nothing races in the build graph.

**Then 6.4.8 ran, and the sweep's value was not where the plan put it.** The
static scan in the spec predicted a pile of truncated softkey labels and
found none beyond #52 — every other label in `src/` fits the 4-character
budget. What the images found instead, five issues' worth:

- **#61** confirmed the one prediction that held. A 23-character SD app name
  — the most `SdAppManifest::name` holds, written by hand in `app.txt` —
  overdraws the mode block and takes D26's `SD`/`PSRAM` indicators with it.
- **#62** is the one no static reading could have produced, because it is
  about the screens that *do not* call `draw_status_bar`. Eight of them
  hand-roll the first two lines of it: the four `SlotEditorScreen`
  subclasses, `table_screen`, `table_setup`, `window_screen`, `help_screen`.
  They therefore cannot show D26's health indicators. A failing card is
  invisible on the Y= editor.
- **#63**: `StatusFlags` has exactly one occurrence in `src/` — its own
  definition. `Key::kSecond` and `Key::kAlpha` have none. The `[2nd] [A]`
  indicators cannot appear, and the right block is always 7 characters, not
  the 13 the spec's own arithmetic assumed.
- **#64**: the graph's empty-plot hint is drawn at a hardcoded `x=40` on the
  axis with no background fill, so gridlines and axis labels print through
  the glyphs; the parametric variant is 5 characters longer and reaches the
  last pixel column. Invisible to `check-text-fits.py` for the same reason
  #52 is — nothing lands out of bounds.
- **#65**, cosmetic: softkey dividers sit below the empty-label `continue`,
  so the bar's grid changes shape between modal states.

**CI added a rule nobody had written down.** #61's evidence was originally
the program screen with a long SD app name, and `host-images` failed on
Linux — that screen prints the MicroPython heap figure, and macOS and Linux
do not agree on it. No UI defect; the number is a property of the build. So:
**a screen showing an interpreter's heap cannot be in a byte-identical drift
set**, and the same goes for anything the host and the board may legitimately
disagree about. Swapped to the file manager, which is the better
demonstration anyway — `char[40]` of title against `char[24]`, no
interpreter, and all it takes is a folder. Note which job caught it:
`host-images`, the half deliberately kept out of the release gate, failing
on an unreproducible docs image with no firmware defect behind it. The split
was tested the same day it was made.

**Two things the sweep taught about the instrument.** It needed exactly one
new lever, `graphite-shot --unhealthy`, because D26's state means a hardware
fault and no key sequence reaches it — everything else was navigation, which
is D97 paying off. And *generating* the set found a flaw in the generator
that reading it had not: one fixture per run, but the calculator persists
`history.txt` and `variables.dat` into that root as it goes, so every image
inherited what the images before it had typed. `chrome-unhealthy` was showing
`natural-math`'s radicals. It stayed reproducible only while nobody reordered
`IMAGES`. Rebuilt per image now. Looking at the pictures beat reading the
script, again.

**6.4.6 closed too, and mostly by inventory.** Three of its four pieces had
already landed under other task numbers: the Linux build and render came
forward into 6.4.0, the drift check is `host-images`, and `host-tests.sh` has
been a CI job since the split. The row's fourth piece was a macOS runner that
has never existed — settled as **D99**, Linux in CI and macOS on the
developer's machine, which is the right way round because the platform with
automated coverage should be the one nobody is watching.

That left §7's two deliberate tests, and both are now satisfied by having been
watched rather than by being asserted. The drift one happened without being
staged: `host-images` went red during 6.4.8 on the MicroPython heap figure.
The host-suite one was staged — `one_var n` changed from 8 to 9, pushed to a
throwaway branch, dispatched, `FAIL: one_var n` / `122 checks, 1 failures` /
exit 1, **six other jobs green**, branch deleted without ever touching PR #60.
The isolation is half the point: a red job that takes the whole workflow with
it teaches nothing about which gate fired.

**And 6.4.5's sound work was scoped**: the seam and the desktop backend are the
deliverable; the firmware half is written and reviewed, not flashed and
listened to. It follows from the zero callers above — verifying it means
writing a caller that exists only to make a beep, which is scaffolding that
outlives its reason. The first feature that genuinely wants audio brings a real
caller and verifies it then.

---

## 2026-08-23 (later) — a desktop target scoped from measurement, and the docs caught up with v0.5.0

**PR #58 (docs) merged the same day; `phase-6.4` (spec + D92-D96) is still
open and unmerged.** No firmware code changed this session. The Pico 1 was
reflashed from HEAD at the start so everything below was checked against the
firmware it describes.

**Docs CI has been red since the Phase 6 merge, and the wiki stopped
publishing.** Four consecutive failures, one cause: `help_screen.cpp` gained the
file manager's keys (ENTER opening a file in its app, LEFT/ESC and HOME for
leaving, F2 CUT, F3 MOVE) and `docs-site/reference/` was never regenerated.
`publish-wiki` needs `[validate-docs, check-reference]`, so **the published wiki
has served a calculator with no apps since 2026-08-15**. One `gen-doc-reference.py`
run fixed both, and `Publish wiki` went green on `main` once #58 merged. Worth
noting the shape of the failure: the drift check did its job, nobody read it,
and the visible symptom was somewhere else entirely.

**#42 answered by measurement before the spec was written.** The question was
whether the downstream Luckfox fork (`beapig/graphite_picocalc_gc_luckfox_lyra`,
MIT, same copyright holder) is a viable route to a desktop target and to #33's
host renderer. Compiled the current tree natively on macOS arm64 with
`-DPICOCALC_HOST=1`, no shims, no source edits:

- **98 of 101 portable sources build clean.** The three failures are one include
  each — `framebuffer.cpp` (`pico/multicore.h`), `mode_screen.cpp`
  (`pico/bootrom.h`), `graph_screen.cpp` (`pico/time.h`). The fork already
  solved the first two.
- **All 29 files of Phase 6 drift are host-clean at the include level**,
  `scripting/` included. The `platform::` seam held through 6A/6B/6C without
  anyone checking that it had — so the port's cost did not grow during Phase 6.
  This is the number that decided the phase.
- **MicroPython builds natively**, which the fork could not tell us since it
  forked at v0.4.1. Generated with `CC=clang`, 135 of 136 files compile; the
  holdout is `gchelper_generic.c`, whose aarch64 register scan uses a GCC-only
  extension clang rejects. `MICROPY_GCREGS_SETJMP=1` — MicroPython's own escape
  hatch — takes it to 136/136 (D96).

Scoped as **Phase 6.4**, dotted. D92 keeps the fork's separate-CMake-project
shape but adds a shared source list, because that fork is **29 files stale after
one phase** and a copied source list is why. D93 lands a dependency-free headless
PPM renderer before SDL, so #33 closes without CI needing a package. D94 uses
`#if !PICOCALC_HOST` guards rather than shim headers — the guard count is the
coupling metric, and three is reviewable. D95 replaces the fork's one
Linux-bound file (`sound_alsa.cpp`) with SDL_audio.

The spec says plainly that this is a development instrument and not a fidelity
emulator: no SRAM ceiling, no FPU difference, no strip pipeline. Given the Pico
1's 15.2 KB is the constraint that has bitten hardest here, false confidence is
a bigger risk than drift.

**The guide said the flagship feature did not exist.** `guide/15-programming.md`
read *"Not yet implemented ... Neither has started as of this writing"*, and
`index.md` agreed. Rewrote 15 as the apps chapter and added **chapter 16, a
MicroPython guide**, leading with the design guideline the developer stated: the
firmware owns the maths, Python owns the shape around it.

Two factual errors found by reading source rather than prose, which is exactly
the failure mode `docs-drift-lesson` warns about:

- `architecture.md` put the MicroPython heap in **PSRAM**. It is a static SRAM
  array (`g_heap`, `config::kPythonHeapSize`), 40 KB Pico 1 / 96 KB Pico 2. It
  also dated MicroPython to Phase 4.
- `dependencies.md` listed it under "Source dependencies (Phase 4 - planned)"
  while the file's own rule said dependencies are vendored, not submodules. D71
  made it the first submodule, pinned v1.28.0.

`FEATURES.md` had no apps or scripting section at all; README's download link
said v0.4.1 beside a v0.5.0 status blurb; ROADMAP's header said v0.4.1 and
17 files / 2,632 checks (fixed on `phase-6.4`, which now needs a
rebase onto the merged #58).

**Probing the board beat reading the config, twice.**

1. Module availability was probed on hardware rather than derived from
   `mpconfigport.h` — and the config's ROM level enables `time`, but importing
   it fails on the device. **There is no `time.sleep()`.** Available: `calc`,
   `math`, `json`, `gc`, `array`. Absent: `sys`, `os`, `time`, `random`,
   `cmath`. I had also read the config as disabling `math` and was wrong;
   CORE_FEATURES enables it.
2. The chapter's thesis is demonstrated, not asserted: in DEG,
   `calc.eval("sin(90)")` is **1.0** and `math.sin(90)` is
   **0.8939966636005579**; in RAD they agree. `calc.eval` runs the same
   four-stage pipeline the home screen runs (`eval_impl`, `calc_api.cpp:252`)
   and its trig goes through `fn::sin_am` = `std::sin(to_rad(x))`. Both
   ultimately call libm — the whole difference is one `to_rad()` consulting a
   global.

**The worked example in that chapter was wrong, and running it is what caught
it.** A follow-up asked how `math` differs from `calc`, which surfaced a cost
asymmetry the guide had not stated — `math.sin` is a libm wrapper,
`calc.eval` parses a string and runs a compile-plus-VM every call — so the
"use `calc`" rule needed qualifying for loops. The rewrite I wrote to
illustrate hoisting (`step = calc.eval("pi/180")`, then `math.sin(i*step)`)
**only reproduces `calc.eval("sin(i)")` in DEG.** Measured at i=30: DEG gives
0.49999999999999992 both ways, RAD gives -0.9880316240928618 from `calc.eval`.
Shipping it unqualified would have walked readers into the exact trap the
chapter opens with. *A code sample in a chapter about a silent mode-dependent
trap is a bad place to trust arithmetic done in your head.*

**Device state changed by the verification** — none of it firmware, all of it
the developer's data: `calc.plot("x^2-4")` **overwrote Y1** (persisted; the
documented behaviour of D68), and the angle mode was flipped DEG/RAD several
times and **left in RAD** (the firmware default, `functions.cpp:10`, but not
necessarily what it was before).

## 2026-08-23 — Phase 6 CLOSES: the Pico 1 pass, ten issues, and two measurements that overturned their own premises

**Phase 6 is merged and tagged `v0.5.0`** (PR #56, 58 commits). 22 host suites /
**3,386 checks**, clang-tidy clean, both targets building. Free SRAM **15.2 KB**
(Pico 1) / **32.6 KB** (Pico 2); core-0 stack high-water 2,432 of 4,096.

Thirteen commits, ten issues closed, four filed. The two things worth reading
first are the measurements, because both contradicted the estimate they were
meant to confirm — in opposite directions.

**§4.4's heap estimate held; its headroom claim did not, and then did.** The
periodic dataset was "computed, not measured" on the Pico 1's 40 KB heap. The
app's own instrumentation, through the real `exec_file` path: **11,536 B** for
118 elements against an estimate of 11,504, and the app's bytecode **8,624 B**
against ~8,500. Both essentially exact. The first run said otherwise — 11,376 B
and only 17,104 free, which I wrote up as the estimate being optimistic — and
that was **my own REPL globals still holding ~2.7 KB**. Runs 2 and 3 were
byte-identical on a clean interpreter. *An absolute `mem_free` reading is only
meaningful on a clean interpreter; the delta across load is the robust number.*

**#38 closed by measurement, and the premise was stale.** 6B left 15.2 KB free,
above the ~12 KB the issue set as the point where a Python-free build would be
the only way to get D70 lever C back. So restoring the 16 px strip was
affordable — it was built, flashed, and measured at **3.4%, not the ~6.3%** the
issue was built on (that figure predates 6B). Reverted: 10,008 bytes, two
thirds of the board's remaining headroom, for 4.8 ms on a 140 ms frame. The
issue closes as it predicted but for a better reason — not "we can afford to
give lever C back" but "lever C costs less than we thought". The record lives in
`kStripHeight`'s own comment so it is not run a third time.

**The Pico 1 pass earned its keep by finding my own regression.** Bisecting the
stack by workload after a clean reboot: arithmetic 2,116, CAS 2,432, matrix and
999-element list work no new high — then **`calc.list_files` at 3,004**, the
deepest frame in the firmware and one morning old. The window is paid for
*twice* on the way down (the glue's `CalcDirEntry win[8]` and the adapter's
`Storage::DirEntry buf[8]`, both live at the leaf), so 576 bytes was really
1,152. Halved both: it no longer sets a high-water mark at all.

**D53's fix re-verified, 30/30.** Reproduced #24's exact shape —
`seq(x,x,1,999,1)/249750`, a 999-element evaluator temporary from the pool —
thirty times. Element 1 correct every run; it was ~8/30 corrupt before the
block-read fix. Root cause still unknown, #24 stays open.

**Two new bindings.** `calc.list_files` (#53) closed a gap that had blocked its
own diagnosis: two scratch scripts were throwing tracebacks and there was no way
to enumerate `/picocalc/programs` to find out which. With it: `loop.py`, a
`while True:` labelled "ESC to stop" with no handler — **stopping it the way it
says to is what printed the traceback**. D74 decided the implementation, ruling
out the obvious callback iterator: it would build Python objects with an open
`FF_DIR` on a C++ frame below, and allocation there is a non-local exit.

`calc.capture_esc` (#55) fixed a capability gap, not an app bug: `poll_interrupt`
latched on ESC and **never delivered it to a script at all**, so no app could
implement "ESC goes back one level". The backstop needs no timer and no
heuristic — count the presses the script has not read; one that reads keys
resets it, one that has stopped never does. Measured on hardware with a
self-narrating runaway script: metronomic beats to 0.09 s before the interrupt,
**two presses required**.

**Testdrive friction, both sessions.** 2026-08-22's Pico 2 soak gave #43-#51;
2026-08-23's Pico 1 pass gave the ESC theme (#55). Closed this session: #40,
#43, #44, #45, #46, #47, #48, #53, #55, #38. Filed: #52 (softkey labels
truncate, `MKDIR` renders `MKDI`), #54 (ESC out of an app reports the run as
`raised`, extended to cover the force-quit unwind), #55 (closed same day).

**A new lint gate.** `scripts/check-text-fits.py` measures every literal string
drawn at a literal x against `kScreenW`, after the Y= hint row was found running
2 px off a 320 px panel. It reads the panel width and glyph width from source
rather than hardcoding either, and reports its own reach (38 checked, 107
skipped as runtime text). Verified by reverting the string and watching it fail.

**HW-PENDING**: none new. The Pico 1 board-swap pass is done, which was the last
thing gating the close besides the merge.

---

## 2026-08-16 (last) — a design for §3.4's native `.uf2` apps, left open on purpose (D88-D91)

Docs only; no firmware changed, nothing built. §3.4 (compiled `.uf2` launcher
entries) has been a stretch goal since 2026-07-21. This session worked it up
into a full draft contract — `docs/phases/phase6.3-spec.md`, a candidate dotted
sub-phase **6.3** — and then **left every decision in it open at the developer's
call**. D88, D89, D90 and D91 are all marked **PROPOSED, not accepted**; §3.4 is
still a stretch goal; D59 and D66 still stand as written, each carrying a note
naming the open challenge rather than a withdrawal. The set can be dropped
whole without touching anything else, which is why the amendments were written
that way.

**Why it was worth working up at all**: issue #38. D78 deferred the
Python-free build until Phase 6's SRAM numbers were final — they now are — and
as framed it is a straight loss: give up scripting entirely for D70 lever C's
~6.3% render cost. The draft's route out (D90) is a Python-free calculator plus
a `Python` tile that chain-loads a MicroPython build of this same repo. That
only works because **no user state lives in flash** — everything persists to SD
through `platform::Storage`, so the hop between two firmware images is
invisible to the data. Nothing designed that; it falls out of every persistence
decision already made.

**The structural argument (D88)**: D66 required a standalone permanent
bootstrap at the reset vector, because the calculator cannot make the boot
decision when an app has overwritten it. True — but only for the
one-payload-region layout §3.4 assumed. Give the app its own non-overlapping
slot and the calculator is always what the boot ROM starts, so the chain-load
is ~15 lines in `main()`, returning writes no flash at all, and D59/P6-6's
`/picocalc/firmware.uf2` self-snapshot stops being needed. The safety property
§3.4 calls non-negotiable would become structural rather than a property of
correct re-flash code: the only image the boot ROM can start is the one the
loader never writes to.

**The developer's upfront requirement (D89)**: one SD card moves between both
boards, so a wrong-board `.uf2` on the card is the normal case, not an edge
case. Three independent gates, none of which guess — UF2 family ID (absent →
refuse; foreign-family blocks skipped *but counted*, so a universal `.uf2`
serves both boards and "wrong board" stays distinguishable from "not a UF2"),
target-address range (independent by construction, since the slot base differs
per board), and our own header. Nothing erased until all three pass, and the
parser is pure in 6B.15's shape, so the requirement is provable on the host
with no hardware at all.

**Then the third-party question was investigated (D91), and two of its three
answers were already in this repo unread.** The RP2350 has eight XIP
address-translation apertures (`QMI_ATRANS0..7`) documented for exactly this
use — a stock image runs from the app slot with the calculator untouched, and
`ATRANS0.SIZE` bounds it in hardware. The RP2040 has no equivalent. And
"impossible with a resident chooser" was wrong: `uf2loader` already does it on
RP2040, with the loader in the top 16 KB and stock UF2s at flash start. So the
draft takes the Pico 2 path and delegates the Pico 1.

**The finding worth carrying regardless of how this is decided**: §3.4's
original bootstrap-at-flash-start layout would not have delivered third-party
support either, because it collides with a stock image's link address exactly
as the calculator does. **The layout choice and third-party support are
independent.** It looks like a trade and is not one — worth checking for that
shape before paying for a constraint.

Two claims written earlier in the session had to be narrowed the same day, and
both are marked in place rather than quietly edited: "a stock `.uf2` cannot
run" (false on the Pico 2) and "gate 3 refuses" (it classifies, or
"third-party images never run" would have been baked into the design).

Issue #38 carries a comment recording the native-app route as a possibility
under review. Phase 6's close is untouched: the Pico 1 pass, the merge, and #38
are exactly as they were.

---

## 2026-08-16 (earlier) — the periodic table app, and the key field it was missing (D87)

`examples/apps/periodic/` — a TI-83-shaped periodic table: an 18-column grid
walked with the arrow keys, coloured by element series, with a detail panel
and an `F1` legend. Data lives in an editable CSV beside it. This is §4.6
entry 1, the app that list has been holding open since 2026-08-13 as the
pressure test for the `calc` module.

**It found the gap it existed to find.** A key event reported `code` — a
`platform::Key` enumerator a script has no names for — and `ch`, which is
`None` for every arrow. `key_held("up")` resolves a name but asks a different
question, and by the time a blocking `wait_key()` has returned the key may be
up again. **So a script could not tell which arrow had been pressed**: the
most basic thing a navigable app does, missing from an API whose keyboard
half had already passed its own hardware check. Events now carry `name`, from
the same table `key_held` reads, so the two cannot drift (D87). The function
keys are in the table too — nothing needed them yet, but they have the
identical problem and would have been a second decision about the same thing.

**Three predictions in §4.6 entry 1 were wrong, all in the cheap direction:**

- **The small font was not needed.** The entry assumed ~17 px cells with the
  5x8 font; a 16 px cell holds a two-character symbol exactly in the ordinary
  8x16 font, and 18 columns come to 288 of 320. A `calc` binding avoided
  rather than deferred.
- **JSON was the wrong data format.** The entry specified it for
  user-editability. CSV parsed with `split` is *more* hand-editable, and
  avoids holding the source string and an object tree live at the same
  moment — which on the Pico 1's 40 KB heap is the difference between working
  and not.
- **No layout helper was needed**, because the grid is drawn once and an
  arrow press repaints only the two cells that changed plus the panel.
  Redrawing 118 cells per keypress would have been the slow version the entry
  worried about; not doing it makes the question moot.

**The measurement §4.4 has wanted since before 6B.1 exists now**, and it is
the reason to build reference-data apps this way:

```
periodic: start, heap 87760 free
periodic: 118 elements loaded, heap 76256 free
```

**11,504 bytes for a 118-element dataset** — ~97 bytes an element for a
symbol, name, mass, series and grid position, held as parallel lists indexed
by atomic number. About 3x §4.4's "low single-digit KB" estimate, and still
leaves ~21 KB of the Pico 1's 40 KB free (the interpreter's own overhead
measures at ~8.5 KB, with the app already compiled).

**Layout and navigation were verified on the host before the board saw them** —
a stubbed `calc` module checking that all 118 cells land in unique in-range
positions, that no arrow leaves the table, and that every element is reachable
from hydrogen. That last one caught the real trap while it was still cheap:
straight up from a lanthanide is **column 3, which is empty in every row of
the main block** — it is the column the f-block was pulled out of — so a naive
column scan strands the cursor in the strip. Vertical movement falls back to
the nearest occupied cell in the target row.

**Verified on the Pico 2**: tile appears, table draws, `Ba` -> RIGHT jumps the
f-block notch to `Hf`, UP escapes the lanthanide strip, `F1` shows the legend
and returns, `ESC` exits. Stack peak **1,988 of 4,096** (1,396 before) — an
app that touches gfx and Storage rather than the evaluator, as expected.

**Verified**: 21 host suites / **3,277 checks**, lint clean, 52 markdown
files. Free SRAM unchanged at **15 KB** (Pico 1) / **24 KB** (Pico 2) — the
firmware change is one pointer per queued event.

## 2026-08-16 (6B close) — 6B.15 + 6B.16: SD app manifests, and 6B closes (D86)

A directory under `/picocalc/apps/` with an `app.txt` in it is now its own
launcher tile. That is the last committed Phase 6B work, on the tier-2
`AppRegistry` hook that had existed unused since 6A.1, and it needed
`exec_file`, which 6B.1 deferred to exactly here.

**The deferral's premise was wrong by a factor of 28.** §4.1 put `exec_file`
off on the grounds that reading a script would cost "a second 4 KB staging
buffer". MicroPython's lexer pulls source through an `mp_reader_t` a byte at a
time, so it is a **128-byte window** over the file: an SD app's length is
bounded by the card, not by SRAM. What is still heap-bound is the parse tree
and the bytecode, which is what the RUN key already costs.

**An SD app is `ProgramScreen` in a second mode, not a new screen.** It
already had the output pane, canvas mode, the `show_graph` hand-off and ESC.
App mode removes the editor: no `configure()`, so **an app never touches the
buffer the user was editing**, and ESC pops to the launcher (§3.3). The script
runs from `on_activate` rather than the launch thunk, so the screen is already
on top when it draws or pushes a graph — verified end to end, including
`calc.show_graph()` pushing the graph screen from inside the outer `push()`.

One singleton in two modes needs both doors explicit: `queue_app()` enters,
`open_editor()` leaves, both called three lines apart in `main.cpp`. Without
the second, `HOME` — which pops to the root from anywhere, bypassing the ESC
path — would leave the screen stuck in app mode and the next visit to the
editor would come up as a stale app's output pane.

**The parser is a pure function, split into its own translation unit** and
linked into `test_apps`. 29 host checks cover defaults, CRLF, comments,
trimming, case, repeated keys, absolute entries, `type=native` refusal,
truncation and the over-long path — none of which is worth learning one bad
`app.txt` at a time, on a board, with a card that has to come out to be
edited.

**Two defects the board found, both in code 6B.8-6B.10 had already shipped:**

- **A file is a module, not a REPL.** `is_repl` was `true`, copied from
  `exec_str`, so top-level expression statements printed their own values — an
  app calling `calc.draw_text` five times emitted `176 192 168 168 216` into
  its output pane. `exec_str` keeps REPL semantics on purpose; that is what
  makes `py 1+1` show `2`.
- **`KeyEvent::ch` is printable ASCII only**, so ENTER, BACKSPACE, TAB and DEL
  reached a script as `0`. **`calc.input()` had been waiting since 6B.9 for a
  `'\r'` the driver never produces — ENTER did nothing.** The queue now
  normalises the four, where `platform::Key` is visible.

The second is the one to remember: 6B.9's hardware pass exercised `wait_key`,
`key_pressed` and `key_held`, all of which report `code`, and never typed a
line into `calc.input`. **A binding can be verified and still be unusable
through the one entry point nobody drove.**

**Verified on the Pico 2**: both example apps scanned and registered at boot
(`sd-apps: Hello -> /picocalc/apps/hello/main.py`), both tiles in the
launcher, `Hello` drew and its canvas survived with ESC returning to the
launcher, `Quadratic` took three `calc.input` values, printed both roots,
plotted, showed the graph, and ESC walked back graph → output pane (green
`done`) → launcher. Stack peaked at **2,004 of 4,096**. 21 host suites /
**3,275 checks**, lint clean, 51 markdown files.

**Sizes**: flash 651,532 → 654,852 (+3,320). Free SRAM **15 KB** (Pico 1, down
1) and **24 KB** (Pico 2, down 2). The cost is the manifest table's 1,536
permanent bytes — `AppEntry` stores pointers into it, so it cannot be scratch.
Everything transient (the directory listing, the manifest text) comes out of
`io_scratch`, costing nothing.

**Still open**: the Pico 1 has not run 6B.15/16 — deferred to the Phase 6 close
pass under the board-swap policy, and the sizes above are already recorded for
it. Then the close: merge `phase-6`, and issue #38 (the Python-free build,
D78) unblocks now that both SRAM numbers are final.

## 2026-08-16 (Pico 2 bring-up) — first 6B run on the RP2350, and a two-core SPI race (issue #39)

**The Pico 2 has now run Phase 6B**, for the first time. Everything passed —
after a real bug that only this board could show.

**The bug.** One `calc.draw_rect` left the panel with visibly fewer shades
(greys collapsing to black) **globally and until reboot**, on every screen.
The drawing itself came out correct, which is what made it hard to see.

**The cause**: the core-1 display service runs on **both** boards (D10 leg A),
and strip mode ends `render_frame` with `drain_acks()` — but the Pico 2's
async full-frame push *deliberately returns while core 1 is still
transferring*, draining at the start of the next frame instead. So a 6B.8
binding, running from `on_key`, drove the same SPI peripheral and the same
`staging` conversion buffer as core 1, concurrently.

**D85 asserted the opposite** — "render_frame drains its pushes before
returning" — which is true on the Pico 1 and false on the Pico 2. Corrected in
place. Fixed with `gfx::display_wait_idle()` at the top of every canvas entry
point, and the rule now stated at the function: nothing outside the render
loop may touch the panel or the scratch buffers without waiting for core 1.

**Three hypotheses were built, flashed and disproved first** — a `staging`
overrun, the Pico 2 composing in the live `frame_buf`, and a stale address
window. Each cost a hardware check. What broke the deadlock was a *negative*
result: a full-width push degraded the panel identically to a narrow one, so
geometry was irrelevant and the difference had to be context, not shape. Worth
remembering — the misleading part was that width looked relevant.

Two corrections came from the user rather than from me: the degradation
appeared **after the draw**, not after flashing (my first issue write-up blamed
the reset path and was wrong), and the Pico 1 had **never been checked** for
it, so "Pico 2 only" was an assumption. It does turn out to be Pico 2 only,
for the drain reason above — but that was luck, not evidence, at the time.

**Also fixed**: drawing from the home screen's `py` left the softkey bar
showing script pixels forever, because the home screen tracks dirty bands and
`submit_input` invalidates rows 0..kSoftkeyY only. The `py` path now
`invalidate_all()`s when a script took the panel — unlike ProgramScreen there
is no canvas mode at the home screen, since a REPL drawing is transient by
definition.

**Verified on the Pico 2**: boot, PSRAM, `sqrt(8)` symbolic; the whole calc
module — eval/CAS/solve/complex, graph analysis, 10x10 Hilbert
det/inverse/eigenvalues, 400 `list_append` calls costing **32 bytes** of a
96 KB heap, 5,000-byte chunked file read, canvas, keys, and both demo scripts
including ESC stopping an infinite drawing loop.

**Two board differences worth recording**, both benign:

- The **stack guard adapts correctly**. The M33's hardware FPU removes
  softfloat frames, so the same requirements in bytes permit deeper nesting
  here: `calc.eval("solve(...)")` peaks at 3,228 vs 3,544 on the Pico 1, and a
  10x10 eigen call four Python frames deep peaks at 3,440 of 4,096 and is
  *allowed*, where the Pico 1 refuses it two frames down. That is the point of
  checking free bytes at runtime rather than hardcoding a depth.
- The **96 KB heap changes D77's behaviour**: the 400-iteration string-churn
  loop that exhausted the Pico 1's 40 KB heap and triggered the fragmentation
  reset simply completes here, with 80 KB still free.

---

## 2026-08-16 (later still) — 6B.8-6B.10: the calc module is complete (D85)

**Done: 6B.8, 6B.9, 6B.10.** A script can draw on its own canvas, read keys
and read and write SD files. Verified on the panel, which this chunk needed —
it is the first that could not be checked over serial alone.

**Three things D80 could not have known, found by building it:**

**The canvas is span-exact, and `read_buffer_spi` is the recorded upgrade
path.** No framebuffer to read back into on the Pico 1, so each primitive
pushes only its own pixels: `draw_text` takes a **background colour** and a
diagonal line goes out as horizontal runs. The vendored driver *does* expose
`read_buffer_spi()`, so real compositing is available and additive if a script
ever needs it — deliberately not built.

**Nothing new was allocated**, but that needed a board split. Composition
borrows the render loop's own buffers, idle whenever a key handler is on the
stack. The Pico 1 lends `strip_buf`; the **Pico 2 lends the full
framebuffer** — because in full-framebuffer mode nothing else references
`strip_buf`, so `--gc-sections` drops it, and referencing it from the scratch
accessor **resurrected 10 KB on a board with 26 KB free**. Measured, reverted,
`#if`-split.

**The bug only hardware could show.** A script's pixels survive because
`render_frame` skips a frame whose dirty band is empty. But while tracking was
*off*, `take_dirty()` reset the band to the **full screen** every frame — so a
screen that switched tracking on and then marked nothing still inherited one
last full repaint. On the device the canvas appeared and was instantly painted
over by the editor, and because canvas mode was correctly on underneath, keys
stayed dead until `ESC`. Two symptoms, one cause. `set_dirty_tracking(true)`
now clears the band.

That took **two attempts**. The first fix — `ProgramScreen::on_key` skipping
`invalidate_all()` when the run took the panel — was necessary and not
sufficient; the RUN key is consumed by the editor, so it did repaint, but the
stale band repainted too. Worth remembering: a symptom with two causes looks
like a fix that did not work.

**D81 needed a refinement too.** It said "one poller"; a blocking
`calc.wait_key()` sits inside a binding where the VM hook never runs, so the
rule is **one drain routine and one queue**. `ESC` is recognised inside the
drain, so it works on both paths — verified by stopping an infinite drawing
loop. Key *names* resolve where `platform::Key` is visible; a table of
enumerator values in `calc_api.cpp` would have gone quietly wrong the first
time the enum gained a member.

**Stack**: nothing here needed a guard. The canvas, key and file bindings
peaked at 1,748-2,156 of 4,096, against 2,848 for a plain `calc.eval` — they
are shallow by nature, reaching gfx and Storage rather than the evaluator.

**Verified**: 21 host suites / 3,241 checks (`test_calc_api` 306 → 344, with a
recording canvas stub so geometry is testable without a panel), both boards,
lint clean, 52 markdown files. On hardware: the canvas draws and survives;
`ESC` stops an infinite drawing loop and the canvas stays up; `wait_key`
returns the pressed character; file round-trip including a **5,000-byte
chunked read**; a missing file raises `ValueError('No such file')`.

**Sizes**: flash 644,876 → 651,532 (+6,656). Free SRAM **16 KB** on the Pico 1
(down 1 KB) and 26 KB on the Pico 2 (unchanged, after the gc-sections fix).

**Still not done**: the Pico 2 has never run any 6B code, and 6B.15/16 (SD app
manifests) are the last committed Phase 6 work.

---

## 2026-08-16 (later) — 6B.7 + 6B.17: lists and matrices, and the number that justifies them (D84)

**Done: 6B.7 and 6B.17.** A script can read and write the six lists and the
ten matrices. Verified on the Pico 1.

**The measurement this task existed for.** D77 had shown a 400-iteration loop
accumulating samples in a Python list exhausting the 40 KB heap and
fragmenting it badly enough that the interpreter had to be rebuilt. The same
400 iterations through `calc.list_append`:

| | free heap |
|---|---|
| before | 32,432 |
| after 400 appends | 32,416 |

**16 bytes.** `math::Array` moves to PSRAM above ~256 elements, so the samples
never enter the heap. §4.6 entry 1's data-logging app is now possible, and the
claim is demonstrated rather than argued.

**Persistence is deferred and it works.** D82 said a run's lists save once at
the end rather than per append — otherwise a logging loop is one SD write per
sample, the exact pattern the 2026-07-22 fix split `lists.dat` into six files
to avoid. The persist hook grew an index, `calc_api_flush_run()` walks a dirty
mask, and the 400 elements plus `[A]` both survived a reflash.

**Matrices cross as nested Python lists, not handles** (D84). `math::Array` is
non-copyable and PSRAM-backed with ten named slots, so a value-returning
`calc.matrix()` would exhaust them. One file-static scratch Array, `clear()`ed
per call so its slab returns immediately. `calc.eigenvalues` returns a **flat**
list, because `matops::eigenvalues` produces a 1-D Array on purpose so results
can flow into l1-l6 — the host test caught that assumption before hardware did.

**The eigen guard is set by margin, not by what survives.** Measured against a
$10\times10$ Hilbert matrix (`kMaxEigen` is the cap; ill-conditioning makes the
shifted QR work hardest):

| call site | peak of 4,096 | spare at peak |
|---|---|---|
| top level | 3,192 | 904 |
| two Python functions deep | 3,864 | **232** |

The two-deep call **worked** — and is still refused. `fault.cpp`'s
`kLiveMargin` assumes a TinyUSB IRQ frame can exceed 256 bytes, and the
paint-and-scan instrument only records an ISR that actually fired, so 232
bytes is a run that looks fine while being one interrupt from D48's overrun.
`kEigenStackNeed = 1900` keeps ~400 spare whenever the call proceeds, which
makes eigenvalues top-level-only like the `solve()` path.

Unlike D79's integrator this genuinely is the worst case: the QR iteration is
iterative rather than recursive and `eigen_core`'s frame is already sized for
`kMaxEigen`, so depth does not grow with the input.

**Verified**: 21 host suites / 3,203 checks (test_calc_api 177 → 306), both
boards, lint clean, 52 markdown files. On hardware: list round-trip, the 400
append heap check, stats against a known dataset, reboot persistence,
det/inverse/rref/eigenvalues on a 10x10 Hilbert matrix, the `[A]` round-trip,
and the guard refusing two frames deep rather than hanging.

**Sizes**: flash 639,452 → 644,876 (+5,424). Free SRAM 17 KB (Pico 1) and
26 KB (Pico 2) — the Pico 2 lost 1 KB to the scratch Array's slab accounting.

**Lint note worth keeping**: a `CALC_GUARDED` macro wrapping the eleven
reentrancy guards was rejected by `cppcoreguidelines-macro-usage`, and
expanding it was right anyway — the file's own comment argues the guard should
be "checkable by looking at one line", which a macro undoes.

---

## 2026-08-16 — 6B.6: a script can plot and analyse graphs (D79)

**Done: 6B.6.** `calc.plot`, `window`, `show_graph`, and the six numeric
analysis bindings (`graph_zero`, `graph_min`, `graph_max`, `graph_integral`,
`graph_deriv`, `graph_value`). All verified on the Pico 1.

**D76's discipline earned itself back immediately.** `analyze_integral`
recurses through `integrate_panel` — 136 bytes a frame, depth cap 12, so
1,632 bytes of recursion before the expression evaluator underneath it, against
the 2,239 a binding has. The first measurement was reassuring and **wrong to
trust**: integrating `x^2-4` peaked at 2,488 of 4,096, because a smooth
integrand never subdivides. Integrating `sin(1/x)` over 0.01..1 — which does —
peaked at **3,532, leaving 564 bytes**. `kAnalysisStackNeed = 2000` comes from
that, not from the first number. **Measure new bindings against a hostile
input, not a convenient one.**

**Three things D68 did not cover, now D79:**

- **`show_graph()` is deferred.** A binding runs inside the VM inside the
  screen's `on_key`; pushing a screen there nests screen management inside
  itself and renders nothing until the script returns anyway. It sets a
  request and the screen switches once `exec()` ends — the same shape as
  6B.12 buffering output. Only on a clean run, so a traceback is never hidden
  behind a graph.
- **No per-plot colour.** §4.2 shows `color="blue"`; `GraphState` has no field
  for one, and adding it means a persistence bump and a one-time graph reset
  for every user, to make a script's curve differ from what the same slot
  shows when typed. `plot()` returns the slot number instead — which *is* the
  colour.
- **Plotting forces FUNC mode**, or a script's graph comes up blank in POLAR.

**A behaviour worth knowing about**: D68's latch resets at each top-level
`exec()`, and each `py` line is one. Two `py calc.plot(...)` lines leave one
curve; `py calc.plot("sin(x)"); calc.plot("cos(x)")` gives slots 1 and 2, and
a script run from the editor is a single exec throughout. Verified both ways
(`1 2 3` from one line). Spec-conformant, not guessable, so it is documented
user-facing.

**Verified on hardware**: `plot` returns its slot; `graph_zero("Y1",0,5)` on
`x^2-4` gives `(2.0, 0.0)`; `graph_deriv` at 2 gives 3.9999999999995;
`graph_integral` 0..3 gives `-3.0`; and `show_graph()` switched screens,
confirmed by the next injection reporting `popped to home`. Host suite gained
53 checks (124 → 177) covering D68's clear/append/eighth-fails, the latch
reset, window validation, the show-graph latch and every analysis op.

One test of my own was wrong and worth noting: I held the minimum of `x^2-4`
to 1e-9 and Brent returned 1.35e-8. That is correct — a minimiser locates the
*argument* of a smooth minimum to about sqrt(eps), because the function is
flat there. The tolerance was the bug.

**Sizes**: flash 637,260 → 639,452 (+2,192). **Free SRAM unchanged at 17 KB**
— the graph bindings write into state that already exists.

**Not verified**: the graph itself has not been looked at on the screen, only
proven to switch to it; and the Pico 2 still has never run any 6B code.

---

## 2026-08-15 — measuring the Python heap found a wedge, not a sizing answer (D77, D78)

Follow-on from the session below. The question was whether the 40 KB Python
heap could be cut to fund D70 lever C's ~6.3% render cost — the one price
MicroPython makes every user pay. The measurement said no, and turned up a
worse bug on the way.

**The heap cannot be shrunk.** MicroPython's own baseline after init is
**544 bytes**; a realistic mixed workload (500 samples, string building, json
dumps/loads, 40 CAS results) has a live working set of **~8 KB** and peaks at
**22 KB** with garbage. But the live set is not what the 40 KB buys — it buys
churn headroom, and a 400-iteration loop building expression strings already
exhausts it. 400 `calc.eval` calls cost 9.4 KB and returned every byte, so
**the binding does not leak**; the churn is three throwaway strings per
iteration. Cutting to 30 KB would make ordinary loops fail sooner. **D78**,
and [issue #38](https://github.com/moodoki/graphite_picocalc_gc/issues/38) for
the Python-free build that follows from it.

Also settled, because it removes a tempting option: **D70 lever B costs
nothing in normal use** — instrumented peak was 12 live slabs of 14, `miss 0`.
Lever C is the only one of the three levers with a general price.

**The bug (D77): one heap exhaustion wedged the `py` path until a power
cycle.** Every statement afterwards failed with `MemoryError` — including
`gc.collect()` and `import gc`. Two things were wrong with the obvious
diagnosis:

- **It was not exhaustion.** Instrumenting showed **31.5 KB free** when a
  **512-byte** allocation failed. The GC is mark-and-sweep with no
  compaction; 400 surviving floats scattered among 1,200 freed strings left
  no run long enough to compile another statement.
- **`gc.collect()` cannot be the escape hatch** — every statement is compiled
  before it runs, and compiling allocates, so the call dies while being
  parsed.

Fixed by collecting from C after every exec (no compiler, no allocation, so
it works exactly when Python cannot — measured recovering 6.3 KB), and by
checking the largest *contiguous* free run and rebuilding the runtime when it
falls below 1 KB, announced through the script's own output rather than done
silently. The loop that used to wedge the board now prints the message and the
next statement runs, no reboot.

The first attempt — collect only — was **flashed and did not work**, which is
what produced the 31.5 KB number and the correct diagnosis. Worth recording:
the fix that looks obviously sufficient was not.

**Also corrected: D76 overstated the usable call depth.** Measured directly —
`calc.eval` works at top level (peak 2,828) and inside one function (peak
3,412, 684 B spare), and is refused inside two. The rule is one level of
nesting, not "a couple of frames"; the `solve()` path is effectively
top-level only. D76, §4.2, USAGE.md and the binding comment all corrected.

**Verified**: 21 host suites / 3,021 checks, both boards build, lint clean,
52 markdown files validated, and the wedge repro plus recovery on the Pico 1.
Flash +664 B, free SRAM unchanged at 17 KB.

**Also this session**: CI ran against `phase-6` for the first time
(`workflow_dispatch`, run 31891363753) — all four jobs green, so the Linux
side of the MicroPython generation works. Worth knowing that `build.yml`
triggers only on `main`, tags and PRs into `main`, and that **CI runs neither
the host tests nor clang-tidy** — both are local-only gates.

---

## 2026-08-15 — the `calc` module: Python reaches the calculator (D74-D76)

Third session of the day, continuing directly from the one below.

**Done: 6B.3, 6B.4, 6B.5.** `import calc` now gives a script `eval`,
`store`, `recall`, `simplify`, `expand`, `factor`, `diff`, `integ`,
`solve`, `complex`, `c_abs`, `c_arg`, `c_conj`. All of it verified on
the Pico 1 over serial. What is left of 6B is 6B.6-6B.10 (graphing,
matrices, display, keyboard, file I/O) and the SD app manifests
(6B.15-6B.16).

**The module reaches MicroPython's build without being part of it.** Our
`.c` has to be seen by the generator (for `MP_QSTR_*` and
`MP_REGISTER_MODULE`) while being compiled by CMake as ordinary firmware
source. Two lines in `micropython_embed.mk` do it — `CFLAGS += -I../../src`
and `SRC_QSTR +=` the file. `makeqstrdefs.py` sanitizes `..` and `/` out
of its fragment names, so an out-of-tree source is fine, and
`builtinimport.c`'s reduced `__import__` still finds builtin modules with
external import off. It worked first try.

**Three files, and the split is the safety property (D74).** The glue
converts arguments and builds objects; the C++ leaves call `math::` and
never call back. It is not only `mp_raise_*` that longjmps — `mp_obj_new_*`
can trigger a GC, a `__del__` finalizer can run arbitrary Python during
it, and a `MemoryError` leaves from there. The split also made
`calc_api.cpp` depend on `math/` alone, which is why **124 of this
session's checks run on the host** rather than needing a board.

**Then hardware found what static analysis had not (D76).**
`calc.eval("solve(x^2-4,x,0,10)")` hung the board on the first flash:
`sp=0x20040ff0`, sixteen bytes below `__StackBottom` — D48's failure
mode, reached from a direction D48 never considered. D73 had measured
MicroPython's stack use and been right about it; the deep frames turned
out to belong to the **calculator**, which `MICROPY_STACK_CHECK` cannot
see. `solveexpr::substitute` alone was 1,672 bytes — the largest frame in
the binary — called from a VM already 1,857 bytes deep.

Fixed twice over: 1 KB of `substitute`'s frame moved to bss (1,672 → 696,
which helps the home screen too), and every binding now checks headroom
first and raises rather than running. The thresholds came off hardware
via a new `-DPICOCALC_STACK_PROBE=ON`, because `stack: peak` is a
high-water mark since boot and cannot answer "how much was free at *this*
call":

| path | free at binding | peak of 4,096 | consumed below |
|---|---|---|---|
| `calc.eval("1+1")` | 2,239 | 2,848 | 991 |
| `calc.diff` / `factor` / `solve` | 2,135 | 3,240 | 1,279 |
| `calc.eval("solve(f,x,lo,hi)")` | 2,239 | 3,544 | **1,687** |

Verified both ways on the board: at a script's top level the solve path
returns `2.0` with 552 bytes to spare; six Python frames down it returns
`ValueError('Not enough stack for eval')` and the machine stays up.
**Every binding added in 6B.6-6B.10 must be measured this way.**

**Sizes**, exact bytes rather than the mixed-unit KB the entry below used:

| | before | after |
|---|---|---|
| Flash text, Pico 1 | 632,828 | 636,596 (+3,768) |
| Flash text, Pico 2 | 615,300 | 619,164 (+3,864) |
| Free SRAM, Pico 1 | 17 KB | 17 KB |
| Free SRAM, Pico 2 | 27 KB | 27 KB |

The module's own SRAM cost is **zero** — its tables are const, in flash.
bss moved twice and cancelled: −452 bytes from extracting
`HomeScreen::save_variables` into `math::save_variables` (two 456-byte
statics became one), +1,024 from `substitute`'s buffers.

**Verified**: 21 host suites / 3,021 checks, both boards build, lint
clean, 51 markdown files validated. On hardware: eval through all four
pipeline stages, a real vs complex scalar, list results as text, every
rejected variable name, store/recall surviving a reboot, all six CAS
ops, mode-dependent `solve`, the complex helpers, and 50 `calc.eval` +
20 `calc.diff` calls in loops.

**Not done**: the Pico 2 still has not been run — it builds and fits but
only the Pico 1 is on the desk. The `calc` module is **not** exercised
through the ProgramScreen's RUN key yet, only through `py` over serial;
the binding path is identical, but the screen path is unverified.

**Spec gap recorded, not fixed**: §4.2 specifies `calc.set_list`,
`calc.stat_mean` and `calc.list_append` — the last load-bearing for
§4.6's data-logging walkthrough — but §5's task table has no list-bindings
task at all. Noted in the spec; needs a task before §4.6 entry 1 can be
built.

---

## 2026-08-15 — 6B first half: MicroPython embedded and running on hardware (D71-D73)

Second session of the day. The first one shipped 6A + 6C.1 and rebuilt
the SRAM accounting (D69/D70) — its narrative is in
[next-session.md](next-session.md); it never got a worklog entry of its
own.

**Done: 6B.1, 6B.2, 6B.11, 6B.12, 6B.13, 6B.14.** A Python script can be
written on the device, run, saved, power-cycled and reloaded. Three
commits on `phase-6`. What is left of 6B is the `calc` module
(6B.3-6B.10) and the SD app manifests (6B.15-6B.16) — a script today can
print, loop and compute in pure Python but cannot reach the calculator.

**MicroPython is a git submodule** at `drivers/micropython`, pinned to
**v1.28.0** (**D71**, direct user instruction). That is a departure from
every other dependency here, and it generalizes into a rule
`drivers/README.md` now states: small single-purpose C drivers stay
vendored, large actively-maintained upstream projects come in as
submodules pinned to a tag. The submodule is never edited;
`drivers/micropython_port/` is the whole local configuration.

Three consequences worth knowing before touching the build:

- **A fresh clone needs `git submodule update --init --recursive`**, and
  CMake stops with a pointed error rather than failing later on a
  missing header. CI already checked out with `submodules: recursive`,
  so nothing there changed.
- **The build needs `make` and a HOST compiler.** MicroPython has no
  build system we can call; its embed port *generates* the C tree we
  compile, at CMake configure time, because CMake needs the source list
  before it can define a target.
- **Generation is a clean rebuild every time.** The generator's
  incremental path leaves stale per-module fragments in
  `genhdr/module/`, so turning `MICROPY_PY_IO` off still emitted its
  `MP_REGISTER_MODULE` entry and the link failed on a symbol nothing
  compiled any more. Configure is rare; a silently wrong qstr/module
  table is not worth the seconds.

**Every line that touches a MicroPython header is in C**
(`src/scripting/mp_port.c`), not C++. MicroPython raises by `longjmp`,
straight past every intervening frame, with no compiler diagnostic when
that frame was C++ holding something with a destructor. Keeping the seam
in C makes that structural rather than something to remember — which is
what will matter in 6B.3, when `calc` bindings start calling back the
other way. **Every binding must be an `extern "C"` leaf.**

**The measurements — this is the part that changes future planning:**

| | before | after |
|---|---|---|
| Free SRAM, Pico 1 | 61 KB | **17 KB** |
| Free SRAM, Pico 2 | 126 KB | **26 KB** |
| Flash text, Pico 1 | 473 KB | 633 KB (of 2 MB) |

41,916 bytes of SRAM went to a 40,960-byte heap, so **MicroPython's own
static footprint beyond the heap is under 1 KB** — the single figure
§4.4 had no estimate for at any point. `json` and the `io` module it
drags in cost 4 KB of flash and **zero** SRAM. **17 KB is the real
budget for the whole `calc` module**, not the 61 KB D70's recovery
banked; re-measure at every step.

**The stack risk closed cheaply, and the contingency was not built**
(**D73**). §4.4 had budgeted "8 KB C stack for Python calls" and there
is no 8 KB to give — core 0 has 4 KB, hard-capped by SCRATCH_Y, and
`PICO_STACK_SIZE=4096` is already the maximum the bank allows (D47).
Rather than reason about it, it was measured with the paint-and-scan
instrument D47 left behind:

| Workload | `stack: peak` of 4,096 | Outcome |
|---|---|---|
| one-liners | 1,832 | fine |
| 15-line script (two functions, nested loop, conditional, comprehension) | no new mark | fine |
| Python recursion to depth 40 | **3,224** | `RuntimeError` |
| recursion to depth 60, caught in Python | **3,288** | caught |
| 400,000-iteration busy loop | 2,208 | fine |

`RuntimeError: maximum recursion depth exceeded`, catchable, **808 bytes
still unused**. D48's failure mode — SP crosses `__StackBottom` into
core 1's stack and the machine hangs with a garbage PC — is now a Python
exception. The planned fallback (a dedicated bss stack entered by
switching to PSP, real assembly on two different cores) is not needed
and was not written. Repeating D47/D48's lesson a third time: measure.

**The heap is a static bss array, not an allocation** (**D72**, amending
D57). D57 said "lazily allocated ... not reserved at boot"; there is no
allocator, so that sentence could not be implemented as written. What is
lazy is `mp_embed_init`/`deinit` on entering and leaving the program
screen. D70 had already reached the same conclusion from the other side.

**`py <statement>` at the home screen** is both a one-liner REPL and the
harness that makes the interpreter drivable from
`scripts/serial-console.py` — every measurement above was taken that way
without touching the keyboard. It immediately exposed
`submit_input()`'s `char cmd[16]`, ample while `mode <keyword>` was the
only command with an argument, which silently dropped
`py print(2**0.5)` into the math evaluator as "Syntax error". Widened to
a whole input line.

**`ui::OutputLog`** (6B.12) is pure and host-tested like `TextBuffer`.
It keeps the **tail** — when a run outruns the 2 KB buffer the *oldest*
whole lines go, because the failing case (a traceback) is the one where
the user cannot get the information any other way. Byte buffer and
128-entry line index overflow independently (2048 bytes of
one-character lines is 1024 of them), so both are capped and
`truncated()` says so on screen. 164 host checks; suite 2,733 → 2,897.

**Hardware, Pico 1, all six developer checks passed**: launcher with
three apps; write-and-run with auto-indent after `:`; a red `raised`
header with the traceback scrolled into view; **`ESC` breaking a
`while True:` via `KeyboardInterrupt`**; save → power-cycle → reload →
run; and ten enter/leave cycles with no heap drift. **More extensive
testing deferred to a soak session** (developer's call).

**HW-PENDING**: the Pico 2 builds and fits (26 KB free) but has not been
run — only the Pico 1 is connected and board swaps happen at stage
closures.

---

## 2026-08-14 — Phase 6 spec-completion continued: §0 pre-flight checklist fully cleared (D61-D66), one hardware-verified firmware diagnostic

Continuation of 2026-08-13's brainstorm. Docs-only except one small,
verified firmware diagnostic (`src/main.cpp`, ~21 lines). Six new
decisions, **D61 through D66**, all dated 2026-08-14, all Accepted, all
in `docs/notes/decisions.md` and cross-referenced in
`docs/phases/phase6-spec.md`.

**D61 — Pico 1 MicroPython heap pre-committed to 40 KB (was 48 KB).**
§0.1's pre-flight checklist called for a fresh `size-report.sh`
measurement before sizing 6B's heap, since the two existing numbers
(`pre-phase5-review.md`'s ~12 KB, the `picocalc-phase5.2-state`
memory's ~5-10 KB) were stale and from different points in the
codebase's history. Measured on current `main` (`564406f`, pre-6A):
bss+data = 210,764 B → **58.2 KB nominal headroom** on the Pico 1 —
only **2.2 KB** above the 56 KB threshold (48 KB heap + 8 KB C-stack)
§0.1 named, with zero 6A code written yet. Rather than gamble that 6A's
own static footprint (`AppRegistry`, launcher, `TextEditorWidget`'s
line buffer, the generalized `FileBrowserScreen`'s directory-entry
state — all the class of fixed-size static array that costs
low-single-digit KB apiece elsewhere in this codebase) fits in 2.2 KB,
took the heap-size lever proactively rather than discover a shortfall
mid-6B. §4.4's memory table and Risk 6 (§7) updated to state 40 KB as
the shipped number, not a conditional. A post-6A `size-report.sh`
re-run is still owed once 6A actually lands.

**D62 — P6-13 resolved: editing vendored `pwm_sound.h`/`.c` is
acceptable.** The sound-demo tone extension needs one new public entry
point in the vendored driver (the tone state is file-private to
`pwm_sound.c`, so D7's usual "reimplement in the wrapper" answer isn't
available). `drivers/README.md`'s own policy already covers this
exact shape as its documented exception process — matches the existing
D51/tinyexpr precedent. §4.6 entry 4 updated.

**D63 — P6-12 resolved: the sensor catalog splits into two tiers,**
against the user's actual sensor box (DHT11, DS18B20, assorted
LM393-comparator breakout boards). LM393 boards need only the existing
generic `calc.gpio_*` primitives plus one new addition,
`calc.adc_read(pin)` — confirms the "generic primitives, Python glue"
model holds for that whole class. DHT11 and DS18B20 get **dedicated
C++ bindings** (`calc.dht11_read`/`calc.ds18b20_read`), a narrow,
reasoned exception to "no per-sensor drivers": both are timing-critical
single-wire protocols a MicroPython bytecode loop can't reliably time,
and this project's GC can pause mid-bit-bang at an arbitrary point — a
sharper risk than "Python is slow" generically. DS18B20 v1 is scoped
single-device-per-bus (skip-ROM); multi-device ROM search is a stretch.
§4.2 and §4.6 entry 2 updated.

**D64 — build order: Notepad (6C) ships before MicroPython (6B),** per
direct user instruction — build the text editor as the first real app,
with MicroPython's editor wrapping it rather than being a second
untested consumer of the shared widget. New recommended sequence:
6A.1-6A.4 → 6A.6 (file browser, moved ahead of the widget so
`F3:LOAD` is wired for real instead of stubbed) → 6A.5 (shared
`TextEditorWidget`) → 6C.1 (Notepad — proves the widget end-to-end) →
6A.7 (file management, can trail) → 6B (Python; 6B.11's editor now
explicitly wraps the already-proven widget). No task hours moved
between sub-phases, only build order — supersedes the previous
session's "stub `F3:LOAD` then wire it" note. §1 and §5 updated.

**D65 — P6-14 hardware-confirmed on the connected Pico 1.** Added a
small permanent diagnostic to `src/main.cpp`: captures
`watchdog_caused_reboot()` at boot, at the same point/ordering as the
existing `g_prior_fault` capture (before anything else can re-arm the
watchdog), and reports it on the existing 30 s heartbeat cadence
(`"boot: watchdog_caused_reboot=%d\n"`, matching the existing
`fault:`/`stack:` pattern). Flashed via `picotool load -f -x
build/pico/picocalc_graphcalc.uf2` and measured two cases over serial
(`scripts/serial-capture.py`): a non-power reboot (picotool's own
flash-and-relaunch) read `=1`; a genuine physical power-cycle via the
case's power button (USB device observably dropped and reappeared
~13 s later) read `=0`. Confirms the AXP2101/`PICO_EN` schematic
prediction from 2026-08-13 directly — §3.4's planned mechanism
(distinguish "deliberate app-launch handoff" from "user power-cycled")
is sound. Both boards rebuilt after this change and build clean;
`lint.sh`/`format.sh` pass.

**D66 — P6-5 resolved: self-sufficient bootstrap, not
`uf2loader`-dependent,** per direct user instruction. `uf2loader`
demoted from "either/or" to a purely optional, user-installed,
manually-invoked recovery tool — never part of the automatic boot
path. Working through what "self-sufficient" requires surfaced two
real corrections to §3.4: **(1)** bare `watchdog_caused_reboot()` is
ambiguous — already shared by D47's hard-fault recovery reboot, the
bulk-PSRAM self-test's watchdog guard, and (per D65's own measurement)
an ordinary `picotool` flash-and-relaunch — so the app-launch handoff
needs a **dedicated scratch-register marker**, matching this
codebase's existing pattern (`fault.cpp`'s `g_crash.magic`,
`main.cpp`'s `kBulkTestMarker`), not the bare flag. **(2)** the
bootstrap must be a genuinely **separate, permanent firmware
component** (own linker script, own flash placement, its own one-time
install step) — not a few lines inside the calculator's own `main()`
— because the "power-cycle always recovers to the calculator, even
from a hung foreign app" guarantee can't be checked from code that
isn't currently resident when a foreign app is what's booted. §3.4's
existing ~25-35 hr estimate is flagged as likely understated as a
result, to revisit when §3.4 is actually scoped for implementation
(§3.4 remains a stretch item, not core 6A/6B scope).

**Net effect: §0's pre-flight checklist is now fully clear.** Every
item that was open at the start of this session (§0.1 SRAM headroom,
§0.5 open policy calls P6-12/P6-13, §0.3 hardware spike P6-5/P6-14) is
resolved. Nothing blocks starting 6A implementation. Phase 6 itself is
still **specced, not started** — no app-framework/MicroPython/Notepad
code was written this session. The one piece of firmware code
(`main.cpp`'s reset-reason diagnostic) is small, generically useful,
unrelated to 6A/6B/6C's own implementation, and already verified on
both boards plus real hardware.

Also this session, folded into §4.6 without new decision numbers: two
more candidate apps walked through against §4.2's speculative
bindings — a **real-time game** (entry 5), which found a real gap
(every existing input primitive blocks; added non-blocking
`calc.key_pressed()`/`calc.key_held()`, direct wrappers over existing
HAL surface, no estimate change), and a **graph-analysis combo app**
(entry 6), which surfaced a new open question, **P6-15** (§8): does
`calc.plot()` clear Y1-Y7 first, take an explicit slot argument, or
append-with-error-on-full? Unresolved, needed before 6B.6.

**Verification**: `./scripts/lint.sh` (101 files) and
`./scripts/format.sh` both passed, no changes needed to `main.cpp`;
`cmake --build build/pico` and `cmake --build build/pico2` both link
clean; `python3 scripts/validate_md.py docs/phases/phase6-spec.md
docs/notes/decisions.md` both OK. Host test suite not re-run —
`main.cpp` isn't part of the host-testable logic surface and nothing
under `src/math`, `src/apps`, etc. changed.

Landed on a new `phase-6` branch (not `main`), per explicit user
request this session — a deliberate departure from how the two
previous Phase 6 docs sessions were committed straight to `main`.

---

## 2026-08-13 — Phase 6 spec-completion brainstorm: editor/notepad generalized (D54), file management scoped in (D55), launcher + return-to-calculator UX resolved (D58/D59), hardware pin map researched, two new candidate sub-phases opened

Docs/brainstorm-only session, no firmware changed. Everything landed in
`docs/phases/phase6-spec.md` and `docs/notes/decisions.md` — six new
decisions, **D54 through D59**, all dated 2026-08-13, all Accepted.

**D54 — the editor generalizes, Notepad becomes a committed app.** §4.3's
Python program editor was written Python-specific. Pulled the editing
behavior out of 6B and into 6A as a new task (§3.5/6A.5): a config-driven
`TextEditorWidget` (softkey row, file extension/save dir, optional RUN
action, optional auto-indent trigger). 6B.11 becomes a thin wrapper around
it (RUN wiring to `PythonInterpreter::exec_file()`, `.py` ext/dir, syntax
highlighting stretch unchanged) — 6B.11 dropped from an estimated 10 hrs to
3. Notepad, previously an unscoped §9.2 candidate, is promoted to a
committed first 6C app (new §3.6) — a second thin wrapper, `.txt` ext, no
RUN key, depending only on 6A, not 6B, so it isn't blocked by issue #27's
open `calc`-bindings re-verification. 6A subtotal 14 → 21 hrs; new 6C
subtotal 3 hrs; net +3 hrs to the committed total.

**D55 — file management scoped in; `FilesScreen` generalized in place.**
§3.5's `F3:LOAD` and the existing read-only, single-level,
`/picocalc`-only diagnostic `FilesScreen` (`src/apps/files_screen.cpp`)
were headed toward duplicating listing/navigation code. Generalized
`FilesScreen` in place into a `FileBrowserScreen` (new §3.7) with
`kBrowse`/`kPick` modes, plus delete (confirm-gated)/rename/new-folder
management backed by new `Storage::rename_file`/`delete_dir` primitives —
`delete_dir` is **non-recursive by design**, refusing on a non-empty
directory rather than deleting its contents. New tasks 6A.6 (5 hrs) and
6A.7 (5 hrs). 6A subtotal 21 → 31 hrs. **Committed total across 6A/6B/6C is
now ~100 hrs, up from 87 before this session** (6A 31 + 6B 66 + 6C 3).

**D56 — home-screen convenience scripts (new candidate 6.1, §9.3,
unscoped).** Raised mid-session: reuse Phase 5.1's `submit_line()` to
replay saved sequences of ordinary Home-screen lines from SD, one line at
a time — deliberately **not** full programmability (no loops/conditionals,
that's what 6B is for), just convenience replay of a multi-step
calculation a user would otherwise retype by hand. D56 resolved its two
open questions: a line that errors **aborts the rest of the script**
(later lines typically depend on earlier results); script files live under
**`/picocalc/scripts/`**, parallel to `/picocalc/programs/` and
`/picocalc/notes/`. Still no task breakdown or hour estimate — candidate
only. Named **6.1** (dotted, not lettered) per this project's
letters-are-planned/dots-are-discovered convention, since it wasn't part
of the original 6A/6B/6C plan.

**New §4.6 — "candidate apps used to pressure-test the `calc` module,"
four entries walked through against §4.2's speculative bindings:**

- **Periodic table** (SD-discovered app): found the `calc.draw_*` color
  parameter needs RGB tuples, not just the ~6-entry named palette (~10
  category colors needed); confirmed the MicroPython embed build must
  include `json` (6B.1's acceptance criteria updated to match).
- **Sensor / GPIO+I2C data-logging app**: found `calc.list_append` is
  needed (O(1) Python-heap cost per logged sample, not "grow a Python
  list then one `set_list` call"), and added raw I2C primitives
  (`calc.i2c_writeto`/`readfrom`, matching MicroPython's own
  `machine.I2C` naming) alongside the register-addressed pair, for
  command/config-loop sensors that don't use a separate register field —
  an explicit mid-session user request. This entry also carries the
  hardware pin-map research below.
- **TVM (time-value-of-money) solver**: needs **nothing new** — the
  right tool is already in the expression language and reachable through
  `calc.eval()`: `solve(f,x,lo,hi)` (D28's numeric root-finder), not
  `calc.solve` (§4.2's CAS/symbolic binding), since the TVM equation is
  transcendental in `I%` for `N > 1`. §9.2's stale framing ("might warrant
  a compiled app... for speed/polish") corrected — no performance case
  exists for this example.
- **Sound demo**: found `drivers/pwm_sound` is vendored but **completely
  unused anywhere in `src/` today** — no `sound_init`/`sound_play` call at
  all. Scoped the demo to a minimal `calc.tone(freq_hz, duration_ms)`
  extension (needs one new public entry point in the vendored driver,
  P6-13, unresolved — the tone state is file-private to `pwm_sound.c`).
  Researching the driver's real ceiling turned up a much bigger
  opportunity — a separate MIT-licensed PicoCalc project
  (LofiFren's `picosampler`) ships a DMA-paced, fixed-point PWM sampler
  mixing up to 8 voices of 8-bit PCM from SD — spun off as new **candidate
  sub-phase 6.2** (§9.4, unscoped: real driver work, tens of hours, own
  design pass, Pico-2-only in the reference implementation with no stated
  Pico 1 support) per an explicit user ask ("create a dotted numeral
  subphase candidate for it").

**Real hardware research, primary sources.** Downloaded and read the
official `clockwork_Mainboard_V2.0_Schematic.pdf` and
`Clockwork_PicoCalc_Assembly_Guidelines.pdf` (both from
github.com/clockworkpi/PicoCalc — session-scratchpad inputs only, not
committed to the repo) to build this project's first-ever full Pico GPIO
pin map. Findings folded into §4.6 entry 2: only **GP28** is
unconditionally free; **GP2-5/GP20/21** are hard-committed to PSRAM;
**GP0/1 (UART0), GP8/9 (UART1)** are unclaimed by this firmware (verified
via `CMakeLists.txt`'s stdio config and a `src`/`drivers` grep — no
`uart_init` anywhere) but physically wired to on-board debug/reflash
circuitry, so repurposing isn't risk-free even though the calculator
itself never touches them. No second I2C bus exists on the chip at all —
any I2C sensor shares the keyboard's I2C1 bus. This also surfaced the
AXP2101 PMIC's `PICO_EN`/`PICO_VSYS` topology, feeding a new mechanism:
using `watchdog_caused_reboot()` to make §3.4's compiled-app slot get
bypassed automatically on any real power-cycle (not just the calculator's
own "return" binding) — works for third-party apps too, since it's a
bootstrap decision rather than app cooperation. Recorded as new open
question **P6-14**, resolved to "needs hardware confirmation" (schematic
evidence points the right way, but the actual off-sequencing lives in the
STM32 keyboard MCU's firmware).

**D58 — launcher UX.** P6-3: **both** a dedicated softkey and the
`apps`/`app` typed command ship — not either/or. P6-4: only `ESC` routes
through the launcher; `HOME` keeps its existing system-wide
short-circuit-to-Home behavior unchanged, same as every other screen —
no special case for apps.

**D59 — "return to calculator" fetches fresh, self-snapshotted lazily.**
§3.4's compiled-app return step fetches fresh from a new
`/picocalc/firmware.uf2` (not a per-app bundled resource), kept in sync by
the firmware self-snapshotting its own running XIP flash image there —
checked on every app-launcher entry (`on_activate`, not at boot), gated on
a version-stamp comparison, and only written on a mismatch. Needs two
prerequisites this codebase doesn't have yet — an exposed build-size
symbol and a version/build identifier (`pico_set_program_version`,
confirmed zero hits in `CMakeLists.txt` today).

**New §0 "Pre-flight checklist"** consolidates all of the above plus
pre-existing items: most importantly, `pre-phase5-review.md`
(2026-08-02, pre-CAS, pre-5.2) warned the 48 KB MicroPython heap fit on
the Pico 1 by only ~12 KB of spare SRAM — that number is now **stale**
(CAS, 5.2, and this session's own new 6A tasks have all landed/been added
since), and the `picocalc-phase5.2-state` memory's separate ~5-10 KB
estimate disagrees with it. **A fresh `size-report.sh` measurement on
current `main`, taken with 6A's static footprint in place, is flagged as
a precondition for sizing 6B — not yet done.** §0 also surfaces GitHub
issue #27 (6B's `calc` bindings need re-verifying against the post-5.2
evaluator, already tracked as blocking 6B) and a combined
hardware-verification spike bundling P6-5/P6-14.

**No phase or sub-phase closed this session** — Phase 6 is still specced,
not started, per README. No code changed, nothing to build or test.

### Addendum (later, same day): issue #27 re-verified and closed — new §4.7, D60

Follow-on to the §0.2 pre-flight item above: "can issue #27 be addressed
without hardware?" — yes, source-reading only. Read `src/math/unified_eval.hpp`,
`src/math/unified_home.hpp`, and `HomeScreen::evaluate_input`'s actual call
sequence (`src/apps/home_screen.cpp:398-499`) rather than re-reading the
spec's own assumptions.

**D60 — `calc.eval()`'s binding shape, recorded against 6B.3.** The real
pipeline `HomeScreen::evaluate_input` runs is three steps, not one:
`math::cas::evaluate_home` (tried first) → `math::solveexpr::contains_solve`/
`substitute` (inline `solve(f,x,lo,hi)` rewriting, if the CAS step declines)
→ `math::unified::evaluate_home` (formats the result) — not raw
`compile()`/`run()`, and not the narrower `evaluate_scalar()` built for the
list/matrix cell editors. All three are already standalone `math::`
functions, not trapped in the UI layer, so replicating the pipeline is a
6B.3 wiring task, not a missing capability. Two binding requirements follow
from the lifetime/reentrancy read: list/matrix results must be eagerly
copied into native Python objects inside the same call that produced them
(never held as a `Value` reference across a call boundary, per the lifetime
contract at `unified_eval.hpp:340`); and the binding needs an explicit
reentrancy guard, since `compile()`/`run()` share bss-resident singleton
state and a MicroPython GC finalizer could in principle re-enter mid-call.
Everything else in §4.2 (matrix/list/complex/store bindings) calls
`math::Matrix`/list-store/`Variables` directly and is unaffected by the
Phase 5.2 evaluator swap.

Written up as new **§4.7** in `docs/phases/phase6-spec.md` (after §4.6,
before §5's task breakdown); 6B.3's task row now references the concrete
implementation shape; §0.2's checklist entry marked resolved.
**Issue #27 commented and closed on GitHub** — 6B's `calc`-bindings
re-verification is no longer an open blocker on 6B's scoping.

Docs-tooling only; no firmware changed.

**Root cause.** `scripts/gen-wiki.sh` flattens `docs-site/**/*.md` into
single-file GitHub-wiki page names (e.g. `Getting-Started-Build-and-Flash.md`)
— correct as the on-disk filename for the wiki git repo, but the script was
also reusing that same `.md`-suffixed string as the **link target** inside
`[text](target)` links, both in `rewrite_links()`'s in-page cross-links and in
the generated `_Sidebar.md`. GitHub wikis are served by Gollum at
extension-less URLs (`/wiki/Page-Name`); a link ending in `.md` resolves to
the raw file blob instead of the rendered page — exactly the reported
symptom (wiki nav going to raw markdown).

**Fix.** `rewrite_links()`'s `repl()` closure and the `_Sidebar.md` generator
loop both now call `.removesuffix(".md")` on the link target before writing
it; the on-disk output filename (`out_path`, `flat_map` values) is untouched
and still carries `.md`. `docs-site/README.md`'s "Wiki flattening rule"
section corrected to match — it previously said "same rule applied to the
link target," which was no longer true.

**Verified locally**: regenerated `build/wiki/` — `_Sidebar.md` and in-page
links now read `[Home](Home)`, `[Build and flash](Getting-Started-Build-and-Flash)`
etc., no `.md` suffix; on-disk filenames unchanged; external URLs
(screenshots, GitHub issue links) untouched by the rewrite, since the regex
only rewrites targets found in `flat_map`. `python3 scripts/validate_md.py
docs-site/ docs/ AGENTS.md README.md` still reports 0 issues — that validator
only checks `docs-site/` source, not generated `build/wiki/`, so it was never
going to catch this class of bug.

**Not yet closed — the published wiki still needs to be checked.** This fixes
the generator only. The wiki pages published earlier today (see the entry
below) still carry the broken links until the next push to `main` re-runs
`publish-wiki`. That job has no path filter on its trigger and rebuilds
`build/wiki/` from scratch every run, so this commit's push should still fire
it and overwrite the previously-published pages — but there is no local way
to verify a `WIKI_TOKEN`-gated push. Follow-up: confirm a live wiki page in
the browser once this reaches `main`.

## 2026-08-10 — Housekeeping for a public repo: the README split, the backlog moved to Issues, the docs got written — and four documents disagreed with the firmware

No firmware changed. The repo went **public**, and everything below is what that
took.

**Privacy and security pass.** All 229 commits scanned with `git log -p`, plus
every tracked file and the CI config. No credentials, no keys, no oversized or
deleted blobs, and nothing gitignored was ever committed. One real finding: the
generated bitmap headers in `src/gfx/fonts/` are derived works of the fonts they
were rasterized from but sat inside a tree `NOTICE.md` declared MIT wholesale.
They now carry their own table and their own licences — which matters because the
*default* build ships Terminus, so that is OFL 1.1 with a Reserved Font Name on
the default firmware. CI got `permissions: contents: read` at workflow level,
since fork pull requests start running the moment a repo is public.

**History rewritten.** 204 `Co-Authored-By` trailers and **116 `Claude-Session:`
URLs** removed across 238 commits — the session URLs were the user's catch, not
something the first pass looked for. Run on a mirror clone first and validated
there; the check that mattered was that **every commit's tree hash is identical
before and after**, across all refs, so only messages changed. All 6 annotated
tags and 12 branches preserved, and all 6 releases survived with their 12 `.uf2`
assets intact — later confirmed by downloading v0.4.0's binaries and diffing them
byte-for-byte against pre-rewrite backups.

**README 357 -> 132 lines**, with the detail moved out to `FEATURES.md`,
`USAGE.md`, `ROADMAP.md` and `CONTRIBUTING.md` rather than deleted.

**The backlog moved to GitHub Issues** (`docs/notes/issue-tracking.md`), framed
as *record versus queue* with one test: could someone close this? The ten
`wishlist.md` Active items were migrated **by hand**, because each carried a line
saying when it was raised and what raised it, and a bulk import drops exactly
that. Four more issues cover work that had nowhere to live, including D53's root
cause. `scripts/gh-issues.py` mirrors it all back into a gitignored local file in
the wishlist's own shape. Labels were chosen from how this project has actually
failed — `hw-pending` because D48 and D53 were both correct on the host and wrong
on hardware.

**The guide got written.** All fifteen `docs-site/guide/` stubs replaced with real
prose, plus a real `reference/error-messages.md` from the error strings in `src/`,
and the study guide's first chapter — `internals/13-what-went-wrong.md`, four bugs
start to finish, wrong explanations included. A landing page, GitHub Pages, and
the wiki are all live and auto-publishing.

### The part worth keeping: four documents disagreed with the firmware

Writing user docs meant checking every claim, and the checking kept failing.

**A single commit on 2026-07-18 changed two things** — the F-key layout
(`home_screen.cpp:941`, "Global F-key scheme, TI-84-shaped") and case-sensitivity
of identifiers (`engine.cpp:24`, "was blanket-lowercased before"). The README was
never updated for either. `USAGE.md` was then written *from the README*, so it
inherited both: `F3` documented as graph when it is mode, `F4` as mode when it is
trace, `F5` as help when it is graph, and a `F9` that **does not exist in this
firmware**. Variables were documented as `A-Z` when they are lowercase `a-z`, so
the store example `2->A` could not work.

Four files carried it — README, `FEATURES.md`, `USAGE.md`, and
`homepage/index.html`, the last found two days later while adding a screenshot.

**The generated reference pages were right the whole time.** They come from
`src/apps/help_screen.cpp` and `src/math/catalog.cpp` and are drift-checked in
CI, which is exactly the property the prose lacked. The lesson is not "check your
work" — it is that **a derived document is not a source**, and the guide is now
written against the generated pages rather than against prose.

Two more found the same way: the on-device help lists a *subset* of the typed
commands the home screen accepts (missing `mat`, `cas`, `solve`, `const`,
`settings`, `plots`, `analyze`), and `gen-doc-reference.py` was leaking octal
escapes into published pages — the help text reaches the font's math glyphs
through escapes like `\214`, so a wiki page literally read `2\2142` where it
should read `2√2`.

The confirmation arrived by accident: the screenshot added at the end of the
session shows the device's own softkey bar reading
`1:Y= 2:WIN 3:MODE 4:TRC 5:TBL 6:CALC` — the corrected map, attested by the
hardware rather than by reading source.

**Verification discipline note.** The first automated wiki publish reported
success while logging "Wiki already up to date" — it had cloned, found identical
content from an earlier manual sync, and never exercised a push, and a public
wiki clones without auth. A green check proved nothing. It was re-tested with a
real content change and confirmed by the wiki HEAD moving under a
`github-actions[bot]` commit.


## 2026-08-09 (last) — Phase 5.2 task 5.2.12: on-device verification, both boards. **The measurement plan was wrong and the tighter board found two bugs** (D52, D53)

The phase's last task, and it did what a hardware pass is for: it invalidated the
method it was given, then found a hard fault in *shipped* firmware and an
intermittent wrong-looking answer that ten thousand host checks could not.

**§9's method does not work, and the failure is instructive** (D52). It
specified host-side round-trip timing against a released binary, arguing "the
same overhead sits on both sides, so enough repetitions cancel it". On hardware
the round trip has a **~113 ms floor and ~80 ms spread** — a submit triggers a
full-frame push — against an evaluator cost of 0.5-17 ms. The clinching
observation was not the ratio but the **ordering**: the 999-element M2 row had a
*lower minimum* (80 ms) than `2+3*4` (104 ms). And the cancellation argument
fails specifically, because the push cost depends on the result being rendered,
so it is correlated with the thing under test. Timing the whole `submit_line`
fails too — it contains the SD history write, and `2+3*4` measured 19.0 ms of
which **0.63 ms** was evaluation. Replaced with a firmware probe around
evaluation only, and **the baseline rebuilt from the v0.3.2 tag carrying the same
probe**, applied to both trees by one script so the instrumentation is provably
identical rather than hand-matched twice. New tool: `scripts/ab-measure.py`.

**The numbers, median of 15, per-sample spread 0.02-0.18 ms** so every delta is
10-100x its own noise. Pico 2 then Pico 1: **M1 -29%/-32%** (the guardrail row is
*better*, not merely unchanged — REAL mode no longer evaluates twice, D4's probe
pair); **M3 -17%/-9%** (§3's loop-invariant hoist, confirmed); **M4 -32%/-14%**;
**M5 +0.15/+0.17 ms** (dispatch: compiling a `Program` first); **M2 +52%/+36%**
and **M6 +54%/+80%**, the two regressions. M2 is the one §3 promised to report
either way and it is the *predicted* cost: +5.66 ms over 999 elements is
5.7 us/element, and two extra streaming passes x 8 KB x read+write at D10's
~6.8 MB/s predicts ~4.8 ms.

**Depth had never been tested on hardware, and the claim needed a caveat.** The
falsifiable form of "depth moved off the call stack" is *stack peak must not grow
with nesting depth*. For scalars/parens/unary it holds outright — the ladder
plateaued at 2,756 and depths 32 through 63 registered no new mark at all;
`kMaxStack = 64` is exact, with 65 returning "Too deeply nested" and no fault.
**Matrix nesting is the exception at ~104 B/level**, and it is not input length
(2 to 30 flat terms, zero new marks) nor the CAS exact-form probe (`>dec`
suppresses that; peaks still climb). Bounded by the 128-char line cap, mechanism
unexplained. Before/after: paren nesting **16 -> 62+**, matrix nesting
**3 -> 14+**, worst peak **3,972 -> 2,344** (Pico 2). `.bss` **-5,360 B** (Pico 1),
**-5,348** (Pico 2) — which does **not** match the phase's claimed -6,888 and is
recorded as measured rather than reconciled.

**Also corrected: nothing moved to PSRAM.** D48's design note said the explicit
stack would be "PSRAM-friendly" and that this is "what makes much larger depth
reachable at all". 5.2 put the operand stack in **bss** (`unified_vm.cpp:39`,
64 x 24 = 1,536 B) and never needed PSRAM — 1.5 KB of SRAM bought 64 levels
against `matexpr`'s 3.

**Bug 1 — the shipped firmware hard-faults on the Pico 1** (D48 amendment).
`det((([A]*[A])+[A])*[A])`, depth 4, reboots v0.3.2. `lr` resolves to
`matexpr::parse_unary` — **D48's own guarded function** — with `sp` 160 bytes
below `__StackBottom`, inside core 1's stack. The cause is structural: `DepthGuard`
is RAII *inside* `parse_unary`, so depth 4 allocates its frame before the guard
can refuse it, and the Pico 1 has 144 B of margin against a ~600 B frame. D48 had
written "containment, not a fix" and was righter than it knew. The Pico 2
survives identical code purely on smaller frames, which is why 2026-08-08's
pass missed it. Phase 5.2 returns `8` correctly at a 2,104 peak — but **v0.3.2
and every release back to v0.2.0 carry the fault** until 5.2 merges.

**Bug 2 — per-element PSRAM reads are intermittently wrong** (D53), and the
first attribution of it was mine and wrong. `l1/499500` renders one element as
`4.004007642e-6` instead of `4.004004004e-6` on **8 runs in 30**. It looked like
a 5.2 regression because `l1/sum(l1)` corrupts on 5.2 (5/30) and never on the
baseline (0/30) — but widening the battery showed `l1/499500` corrupts at an
**identical 8/30 on both builds**. It is shipped behaviour; 5.2 only widens which
expressions reach it, because one evaluator means one path. **The values are
correct** — `sum(l1/499500)` is exactly `1` on 25/25, and that fold is sensitive
where the first one tried, `sum(l1*1)`, was not: a 1.8e-6 error in one element of
a 499,500 sum formats identically to the right answer. So it is the *rendering*:
`format_list` reads one element at a time through `Array::get`, which for a
PSRAM-backed array is an 8-byte PIO/SPI transfer, 999 of them. The compute path
streams in chunks and is clean. `kSlabBytes = 2048` (256 doubles, D21) is the
SRAM/PSRAM threshold, so a 100-element list never corrupts — which also means
M4's 256/257 pair straddles *that*, not a streaming chunk boundary as this
session first assumed.

**M7 register replay** clean on both boards (31 inputs, 36 lines, no faults).
`.bss` "confirmed on the board" has no mechanism — the diag screen shows PSRAM,
die temp, SD and keys, but no static-RAM figure.

Full detail: `decisions.md` **D52**, **D53**, and D48's amendment;
`phase5.2-spec.md` §9's amendment.

## 2026-08-09 (later still) — tinyexpr's unary minus binds to its own operand (D51). **HW-verified on the Pico 2**

Bugfix on `fix/tinyexpr-pow-negation`, off `main`. **Deliberately not part of Phase
5.2**: the unified evaluator fixes `(-2)^2` on the home screen only and has no
hardware verification yet (5.2.12), while patching the vendored parser fixes it on
**graphing, tables, stats and the solver** too and is not gated on that phase.
D50 had already scoped this out; this is the shipping half of that decision.

**Two defects, one mistake** — both in `drivers/tinyexpr/tinyexpr.c`'s
`TE_POW_FROM_RIGHT` `factor()`, both from letting a negation and a `^` swap places:

- **B1**: `factor()` stripped any `negate` node off the first `<power>` and
  re-applied it after the `^` chain. Once the parentheses are gone, `-2` and
  `(-2)` are the *same node*, so `(-2)^2` compiled as `-(2^2)`. Upstream reports
  the same defect as [#52](https://github.com/codeplea/tinyexpr/issues/52),
  `(-1)^0 == -1`.
- **B2**, found while probing the blast radius of B1 and not previously recorded:
  the right-associative insertion loop took `insertion->parameters[1]` as the base
  of the next `^`, descending *through* a negate node, so `2^-3^2` built
  `2^((-3)^2)` = 512 instead of `2^(-(3^2))`.

**Why nothing caught them.** `(-2)^3` = -8 and `(0-2)^2` = 4 are right *by
accident* — an odd exponent absorbs the misplaced sign, and the second spelling
never reaches the hoist. The suite had sampled the accidents. A 42-expression
probe run against the unified evaluator is what separated them.

**The fix scans the sign in `factor()` at each level** and builds the chain
through an insertion point, so a negation always stays outside the sub-chain it
introduced. **Iterative on purpose**: the obvious recursive `factor()` is shorter
but costs a frame per caret, and a `^` chain has no parentheses, so
`too_deeply_nested()` (`engine.cpp:262`, a paren-count pre-scan capped at 7)
cannot bound it — that is D45/D47/D48's failure mode, and a bugfix is a bad place
to reintroduce it. A 500-caret chain parses fine; malformed input
(`2^`, `(-2)^`, `2^-3^`, `((-2)^2`) errors cleanly under ASan/UBSan.

**Measured before/after on the same Pico 2**, flashing each build and replaying
one corpus through Phase 5.1's serial injection — the first time that tooling has
been used to *prove* a fix rather than find one. REAL mode, i.e. the tinyexpr
path: `(-2)^2` **-4 → 4**, `(-1)^0` **-1 → 1**, `sqrt((-2)^2)` **NaN → 2**,
`(-3)^2+1` **-8 → 10**, `2^-3^2` **512 → 1/512**; 14 rows flip and the
"must not move" half (`-2^2`, `-3^2`, `2^3^2`, `2^2^3`, `(0-2)^2`, `-2^2^2`,
`3--2`) is byte-identical. **The board must be in REAL mode for this to mean
anything** — the first pass ran in `a+bi`, where `complexexpr` answers and was
already correct; that pass proved nothing and was re-run.

**The compiled path is covered too**: `seq((-2)^n,n,1,4,1)` goes
`{-2,-4,-8,-16}` → `{-2,4,-8,16}` while `seq(-2^n,…)` stays `{-2,-4,-8,-16}`.
That is `Engine::compile`/`eval_compiled` — the same API graphing and tables use —
and the two expressions are now distinguishable, which they were not.

**Costs**: `text` **459,848 → 459,744 (-104 B)**, `.bss` **flat at 215,856**
(Pico 1) — parse-time only, and the new `factor()` is slightly smaller than the
one it replaces. `test_math` **242 → 272**, `test_graph` **72 → 74**; all 15 host
suites green and every pre-existing check passes unchanged under the new parser.
Both boards build clean; lint/format clean.

**Two answers get worse-looking and are right to**: `(-2)^0.5` was `-1.4142`
(i.e. `-(2^0.5)`, not a root of -2) and `(-8)^(1/3)` was `-2` — the one place the
bug produced something useful. Both are NaN now, matching TI's `ERR:NONREAL ANS`
in REAL mode. On the home screen neither changes (the mode probe already said
"Non-real result"); on graphing the points go undefined. There is no `cbrt` in the
catalog, so REAL mode has no spelling for a negative cube root — noted in D51 so a
bench session does not file it as a regression.

**One improvement not asked for**: `exact.cpp`'s gate 5 requires the CAS and
numeric results to agree to 1e-9, so exact forms were being silently suppressed on
these inputs. `1/(-2)^2` displayed `-0.25`; it now displays an amber `1/4`.

**Environment note, not a code change**: the host's ArmGNUToolchain moved to
**15.3.rel1**, while `docs/dev-environment.md:83` and `scripts/lint.sh`'s fallback
still name `15.2.rel1`. With the stale path, `lint.sh` silently loses the
toolchain's system include paths and reports a wall of bogus
`'cstddef' file not found` / `misc-const-correctness` errors across `src/`. Export
`PICO_TOOLCHAIN_PATH=/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi` and it
passes. Left for a separate de-stale commit.

Full detail: `decisions.md` **D51**, `drivers/README.md` "Local modifications".

## 2026-08-09 (later) — Phase 5.2 tasks 5.2.6-5.2.11: the unified evaluator replaces the three home-screen evaluators. **All HW-PENDING**

Six tasks in one session, ending with `matexpr`, `complexexpr` and `listexpr`
deleted. The home screen now runs on one evaluator: a shunting-yard compiler
emitting a flat RPN program, executed by a stack machine, neither of which
recurses on the C++ call stack (D48's constraint).

**5.2.6 list tier** — and a design reversal. The committed element-slot lift
(re-run the whole program per element) is wrong on *correctness* before
performance: `l1/sum(l1)` would recompute an O(N) reduction N times, quadratic
on exactly the expression `listexpr` handles linearly today. Replaced with
**broadcast dispatch**: a list operand broadcasts at the instruction consuming
it, 256-element chunks into one temporary. Every node is evaluated once per
element by construction. Cost: extra streaming passes, deferred to §9/M2 to
settle on hardware.

**5.2.7 matrix tier.** Lists broadcast, matrices do not — `[A]*[B]` is the
matrix product — and that asymmetry is why `matexpr` was ever a separate parser.
`norm` was Frobenius in one file and Euclidean in another; one entry now,
dispatched on the argument. `dot`/`cross` came too: 5.2.6 missed them because
they live in `listexpr`'s whole-expression block, not its function table.

**5.2.8 store grammar.** Five target forms in one grammar, replacing four copies
of a rightmost-`->` string search that disagreed about what counts as a target.
The interesting half is the layering question it settles: the three evaluators
split commit responsibility three ways, so **the gate is on the MODE, not the
layer** — `kCommit` applies REAL mode's rule and writes, `kProbe` computes and
writes nothing. Both narrowings 5.2.7 left open closed on that.

**5.2.9 differential harness — three bugs on its first run.** 259 expressions
harvested from the suites that pin the retired evaluators, both number modes,
both pipelines from the same seeded state: 518 comparisons, 494 exact. It found
postfix `!` missing outright (shipped syntax both old scalar paths reached by
*rewriting* the input, so there was no grammar rule to port); the REAL-mode
commit gate testing `im == 0` exactly, rejecting `e^(i*pi)`; and the store-
mismatch strings splitting by target kind when today they split by which
evaluator claimed the line — correcting a `test_unified` assertion written by
hand two tasks earlier. **And one bug that is not ours**: `(-2)^2` is `-4` from
tinyexpr and `4` from `complexexpr` — the two shipped evaluators disagree today,
the second instance of the class that justified this phase (D46 was the first).
D50 splits that fix out as a separate bugfix and defers "replace tinyexpr
entirely" past 5.2 closure.

**5.2.10 the flip.** `PICOCALC_UNIFIED_EVAL` defaults ON. The dispatcher lives
in `math/`, not the screen, so the harness could compare **display strings**
too — which caught a bare `sort_asc(l1)` echoing `{1,2,3}=>l1` where the screen
prints `{1,2,3}`. All ~40 register rows signed off with a TI-parity rationale;
W14 nearly went the other way. The REAL-mode probe is *gone*: it existed only
because tinyexpr cannot see complex values.

**5.2.11 deletion.** 3,903 lines, three of four depth caps, and the ~770 checks
in `test_lists`/`test_matrix`/`test_complex_expr` **kept** — ported through
`tests/host/eval_shim.hpp` rather than deleted, since §6 calls those checks the
specification. The port immediately found a real defect the harness could not:
`sum(l1)` over a complex list in REAL mode returned 3 instead of erroring,
because complex *list* reads were ungated where matrix reads were (4D.25, the
register's P1). The differential harness retired with the evaluators it
compared against.

**Sizes, and a claim corrected twice.** §5 predicted "deletion is what banks
it". Measured on the Pico 1:

    before the flip   text 461,852   bss 217,396
    5.2.10 flipped    text 466,068   bss 210,676
    5.2.11 deleted    text 463,352   bss 210,508
    net                    +1,500        -6,888

`--gc-sections` banks the bss as soon as the call sites disappear; deletion adds
almost nothing, because by then the linker had already dropped it and the
remainder (formatters, MatAns) *moved* rather than vanished. Deletion's real
return is the lines, the caps, and a bug class that is now unrepresentable.

**Byproduct deliverable**:
[unified-evaluator-changes.md](unified-evaluator-changes.md), the behaviour
change register — every widening, narrowing, fix, grammar and error-text change,
each pinned to a host check and replayable on device.

Suites 1,930 checks green, both boards build, lint/format/docs clean. **Nothing
is hardware-verified**: 5.2.12 owes stack peak, the A/B latency pass against the
v0.3.1 release binary (§9), and the register replay on both boards.

## 2026-08-09 — Phase 5.1 built: serial line injection. **HW-verified on the Pico 2**

All six tasks (5.1.1-5.1.6) in one session, on branch `phase-5.1`.

**The correctness hinge was 5.1.1**, the `submit_line()` extraction. The Enter
body (trim -> `handle_command()` -> else `evaluate_input()`) moved verbatim into
`HomeScreen::submit_input()`, called by both the key handler and the new
`submit_line()`. One copy, so a typed Enter and an injected line cannot drift —
that is the entire reason an injected result can be trusted as equivalent. The
spec's warning proved right: calling `handle_command()` directly, as the
original wishlist entry suggested, would have skipped math evaluation and
reported success on `cls` while returning nothing for `2+2`.

**Three things differed from the spec, all found while building:**

1. **The line cap is 128, not 256.** The spec cited `config::kMaxExprLen`; the
   real bound is `ui::InputLine::kCapacity` = 128, and `set_text()` is
   `strncpy`-based, so it **truncates silently**. `submit_line()` now rejects at
   128. Truncation is the dangerous failure for a harness — it returns a
   plausible answer to an expression nobody sent.
2. **Results carry firmware glyph bytes, not UTF-8** — `\x86` imaginary unit,
   `\x87` store arrow, `\x8c` radical (`src/gfx/font.hpp:40-54`). The first cut
   of the host script decoded with `errors="replace"`, which collapsed every one
   to `U+FFFD` and would have made `2i` and `2∠` **compare equal**. Fixed to
   decode latin-1 (bijective over bytes) with a `GLYPHS` render table.
3. **The echo reports the serialized form**, not the typeset glyphs: `sqrt(8)`
   comes back `2*sqrt(2)`, which renders on screen as `2√2`. This does not
   weaken the `ResultKind` finding — `kind=symbolic` vs `plain` **is** the
   amber/white answer, which was the capability claimed.

**5.1.6 is the payoff.** The D48 det ladder — the sequence that cost ~15 manual
round-trips two days ago — now runs from a file in one command:

```
det([A])                   = -2
det([A]*[B]+[C])           = -8
det([[1,2][3,4]])          = -2                  stack: peak 3708 of 4096
det(identity(2))           = 1
det(([A]*([B]+[C]))+[C])   = Too deeply nested   [error]
```

Matrix setup (`[[1,2][3,4]]->[A]` ...) went over the same channel. Also verified:
`kind=error` on a syntax error, `(command)` on `cls`, over-long lines rejected
before transmission, and pop-to-home (inject `diag`, then `6*7` -> 42).

Firmware side is a non-blocking `getchar_timeout_us(0)` loop in the core-0 main
loop behind `PICOCALC_SERIAL_INJECT` (CMake option, default ON), with a
**static** line buffer — core 0's stack is 4 KB and D47/D48 were both about
buffers on it. Bounded at 512 chars/frame, the same reflex as the key drain's
`kMaxEventsPerFrame`. Host side is `scripts/serial-console.py`, which asserts
DTR/RTS on the **write** path and reconnects across reboots — `serial-capture.py`
does neither, and its dead-fd spin silently lost a whole test pass on 2026-08-08.

`PICOCALC_PHASE` bumped `"5"` -> `"5.1"`. Host suite green (2,111 checks across
15 binaries), both boards build, lint/format clean. **Pico 1 not re-flashed** —
the code is board-independent and swaps are batched to stage closures.

**Then the tool immediately earned its keep: the Pico 2's whole outstanding
checklist went from hand-only to scripted, in two passes.**

*First pass, 53 expressions in one command.* All 21 CAS exact forms returned
`symbolic` with correct values; all 9 "unchanged white decimals" returned
`plain`; the D45 ladder ran rungs 1-6 (rung 6 = `1.173498585e32`, matching the
recorded figure); matrix and list guards were clean with no new stack peak.
**Rung 4 = `104080805`, `kind=plain` — white.** That was the single
highest-value outstanding item in the project, the FPU-sensitive case where the
Pico 2 could have diverged from the Pico 1: **D46's `c_pow` fix holds on
hardware FPU.** It had needed a human reading screen colour until now.

*Then 5.1.7, unplanned.* Angle and number mode were the last wall — they live on
the MODE screen behind arrow keys, and none of the sixteen typed commands
touched them, so the DEGREE-folding and RECT/POLAR checklists stayed hand-only
while everything around them became scriptable. A `mode [keyword]` command fixed
that in ~1.5 hrs. *Second pass:* `sin(30)`->`1/2`, `sin(45)`->`sqrt(2)/2`,
`sin(60)`/`cos(30)`->`sqrt(3)/2`, `tan(60)`->`sqrt(3)` all `symbolic`;
`sin(37)`->`0.601815023` correctly `plain`; in POLAR, `sqrt(2)` and `1/3` keep
their exact forms while `3+4i`->`5∠0.927295218` and `sqrt(-4)`->`2∠1.570796327`
go decimal; RECT restores `3 + 4i`. All verified on the Pico 2.

**A real bug fell out of the first pass, recorded not fixed.** `(1+i)^2` returns
`1.224646799e-16 + 2i` where it should return `2i` — `real((1+i)^2)` gives the
epsilon and `(1+i)^2-2i` propagates it, so the value reaches the formatter, but
the formatter is where the two axes disagree. `format_complex_impl` is
**asymmetric about zero**: `format.cpp:184` tests `z.is_real()`, which is
*tolerant* (`eps = 1e-12`), so a negligible imaginary part is snapped away and
`(1+i)^4` prints a clean `-4`; `format.cpp:203` tests `z.re == 0.0`, which is
*exact*, so a negligible real part survives. Underneath, `c_pow` still uses
`exp(ln)` for **complex** bases — D46 fixed only the real-base case — and
`1.2246e-16` is exactly `2*cos(pi/2)` in double. A fix means matching
`is_real`'s tolerance on the real axis, which is a behaviour change (a genuine
`1e-15 + 2i` would then display as `2i`) — the same trade the imaginary axis
already makes, newly applied to the other one. Deferred for a decision.

**Still not reachable by injection**: Alt+Enter (a modifier chord — Phase 5.1
§7, option 1 territory), graph pan/zoom, the editor screens, and the
reboot-reload *display* check.

**The `(1+i)^2` bug was then fixed — D49, camp 1.** `c_pow` gained a binary
exponentiation branch for real integer exponents of a complex base, mirroring
D46's real-base branch. `(1+i)^2` is now exactly `2i`, **and so is the value**:
`real((1+i)^2)` -> `0` and `(1+i)^2-2i` -> `0` on hardware, where both used to
carry the epsilon. That is the whole argument for fixing the value rather than
the display — a formatter-only fix would have printed `2i` while `real()` still
returned `1.2e-16`, which is a worse lie than the original.

Confirmed against CPython: `cmath.exp(2*cmath.log(1+1j))` reproduces our old
wrong answer bit for bit, while `(1+1j)**2` is exactly `2j` — it special-cases
small integer exponents for precisely this reason. True CAS systems reach the
same place structurally, by expanding `(1+i)^2` symbolically so no float is
involved.

**Why the suite missed it, which is the transferable part.**
`test_complex.cpp:82` already asserted `(1+i)^2 == 2i` — with `tol = 1e-9`,
which cannot tell an exact zero from a 1e-16 one. The assertion was right and
the tolerance hid the defect. **A tolerance chosen for "close enough" cannot
test exactness.** The new `test_integer_powers()` asserts with `tol = 0`;
`test_complex` 66 -> **98** checks.

**Camp 2 recorded, not implemented** (D49 has the full notes): camp 1 only helps
where an exact algorithm exists — `(1+i)^2.5`, `(1+i)^i` and transcendental
compositions still go through `exp(ln)`. If those ever produce visible
artifacts, the display-tolerance approach is the remaining lever, and D49
records how to do it properly: fix `format_complex_impl`'s existing asymmetry
(`format.cpp:184` tolerant `is_real()` vs `:203` exact `z.re == 0.0`), use a
*relative* test `|re| <= eps*|z|` rather than the scale-blind absolute 1e-12,
and keep the tolerance at display only so it never leaks into `real()`/`imag()`
or arithmetic. **Also flagged for user-facing docs** — the exact-vs-approximate
distinction is something a calculator user should be told plainly.

---

## 2026-08-08 — Phase 5 merged and tagged v0.2.0; Phases 5.1 and 5.2 defined

**PR #2 merged to `main`** as a merge commit (`cd6a8b7`), deliberately not a
squash: `decisions.md` and this worklog cite commit hashes directly
(`a0939bf`, `3153868`, `b437039`, `fcc82fd`), and squash or rebase would have
invalidated every one. Verified post-merge that all cited hashes remain
reachable. CI was green on all four jobs; the **2,111-check host suite was run
locally first**, because CI has no host-test job — `build.yml` runs build, lint
and validate-docs only, a gap worth closing separately.

**Tagged v0.2.0**, `CMakeLists.txt` `VERSION` 0.1.0 → 0.2.0 alongside. Version
policy settled: **each phase is a minor bump** (Phase 4 → v0.1.0, Phase 5 →
v0.2.0, so 5.1 → v0.3.0, 5.2 → v0.4.0). `PICOCALC_PHASE` deliberately left at
`"5"` — it tracks the code-complete phase on the diag screen and moves only when
5.1 is actually code-complete. No `ti-parity.md` pass: the phase-close checklist
calls for it at the end of a phase, and Phase 5's sweep already happened at its
close (`f472ed4`). Merging is not a phase close.

**Two homeless work items got phase numbers and specs.** Both had been floating
as bullets in `next-session.md` with "no phase home" attached:

- **[Phase 5.1](../phases/phase5.1-spec.md) — serial line injection**, promoted
  from `serial-injection-plan.md` (now a stub pointing at the spec). ~8 hrs,
  tasks 5.1.1-5.1.6.
- **[Phase 5.2](../phases/phase5.2-spec.md) — the unified evaluator (idea F)**,
  new spec. Provisionally ~73 hrs, tasks 5.2.1-5.2.9, with the D48 design
  constraint (explicit evaluation stack, not the call stack) and the §2 scope
  boundary (four parsers become **two**, not one — `evaluate_real()`/tinyexpr is
  never touched, per `phase4-spec.md` §5.2's performance guardrail) written in
  rather than left to be rediscovered.

5.1 is sequenced first because its tooling is the main practical mitigation for
5.2's regression risk — a rewrite of three working evaluators against ~1,200
host checks that pin their separate behaviours, on a surface that is largely
on-device.

**The dotted-vs-lettered naming is now a stated convention, recorded in
`AGENTS.md`** (developer, this session): **letters** (`4A`, `6A`) are planned
work a phase's completion depends on; **dots** (`5.1`, `5.2`) are significant
units that *turned up*, sit outside the parent phase's goals, and don't gate it.
Phase 5 closed and merged before either existed. Size is not the criterion —
5.2 is ~73 hrs and still dotted, because it is a consequence of earlier phases
rather than a new goal. Its spec records the converse too: if 5.2.1's sizing
pass pushes it materially past estimate, promoting it to a full phase number is
the honest move.

Also updated: README (status callout, Features bullets, status table, doc
index), `next-session.md` (a sequencing header — 5.1 → 5.2 → Phase 6 — and item
3 repointed at the spec), `wishlist.md` (serial injection moved to
**Graduated**), and `phase6-spec.md`'s front matter, which now notes that 5.2's
tagged-`Value` sizing competes for the same Pico 1 headroom 6B's 48 KB
MicroPython heap needs.

---

## 2026-08-08 (later) — post-D47 group-5 bench sweep: four paths clean, `matexpr` crashes, D48 caps it. **HW-verified on the Pico 1**

Ran groups 5-6 of the post-D47 plan on the Pico 1 with stack guards live,
watching `stack: peak` on serial rather than the screen — the whole point of
D45's warning that some paths may have been working *because* nothing trapped.

**Four of five paths were clean**, and two of those are results in their own
right. Idle baseline 1,540 of 4,096; graph redraw with several slots plus
pan/zoom 2,360. **The list editor, 1-Var stats and inference on a large list
never registered a new high-water mark at all** — that path was D47's worst
offender (`eval_list_into`, 2,248 B and recursive, 4,312 B at depth 1), so its
silence is the first hardware confirmation of the `noinline` + bss +
depth-indexed-buffer rework. **The D45 ladder in REAL and a+bi reached 3,588,
which is by design**: D45 predicted 3,728 with 368 margin for the home-screen
entry at cap 7, so a static model derived by inspection agreed with a live
high-water mark to within ~140 B. Rung 6 computing correctly is also correct —
rung N needs depth N+1 and the cap is 7 — and rung 4 rendering white in *both*
number modes confirms D46's `c_pow` fix holding on hardware.

**Matrix was not clean.** `det(([a]*([c]+[d]))+[d])` hard-faulted, twice.
`pc`/`lr` in the fault record were garbage (both `??` under addr2line) because
the overflow corrupted exception stacking, but `sp=0x20040ff8` settled it
alone: 8 bytes below core 0's `__StackBottom`, i.e. inside core 1's stack.
`matexpr` was the last uncapped parser. **D48** adds `kMaxParseDepth = 3` with
an RAII `DepthGuard` in `parse_unary`.

**The cap took two attempts, and the first one was wrong in an instructive
way.** Frame arithmetic (1,028 prefix + 848 entry + 808/level) predicted depth
3 at 4,300 B — unreachable — so the cap was set to 2. That broke two shipped
behaviours `test_matrix` already pinned: `det(identity(2))` and matrix literals
inside a function argument are both depth 3, since `parse_matrix_fn` and
`parse_matrix_literal` each re-enter `parse_expr`. Probing on hardware showed
depth 3 actually fits at **3,940 of 4,096** — the arithmetic was 360 B
pessimistic, the four frames are not all live at once. Had it been trusted, the
cap would have shipped a level too tight. Same lesson as D47's three wrong
attributions: measure the board, don't reason about frames.

**Measured, before -> after**: `det([[1,2][3,4]])` (depth 3) 3,940 -> **4,012**;
`det(identity(2))` (depth 3) 3,540; `det(([a]*([c]+[d]))+[d])` (depth 4) **hard
fault -> "Too deeply nested"**. The +72 B is the guard's own cost and is exactly
what the static tooling predicts (cycle 808 -> 832 B/level, +24 over three
levels) — the two methods agree precisely here. **So the fix trades a reachable
crash for an 84-byte margin**: strictly better than faulting, and not
comfortable. Recorded as containment, not a fix.

Pico 2 checked statically: identical 4 KB stack layout (the RP2350's extra SRAM
does not reach the stack, which sits in a 4 KB scratch bank on both chips) and
frames only ~8% cheaper, worth ~290 B against the ~768 B another level costs.
One constant serves both boards. PSRAM cannot host a stack at all — PIO-driven
SPI, not memory mapped (`psram.hpp` hands out offsets, not pointers).

**Decision taken (D48, and folded into idea F):** live with the caps; the
explicit-stack iterative parser that would actually lift the depth belongs to
**F, the unified evaluator**, which retires `matexpr` outright — building it
here would be thrown away. F now has two independent arguments rather than one:
D46's correctness case, and four parsers with four separately-discovered stack
budgets, three found by a crash. F should be built on an explicit,
PSRAM-capable evaluation stack from the start.

`test_matrix` 381 -> **397**; full host suite green (13 binaries); both boards
build clean; lint/format clean; **`.bss` unchanged at 211,100** (the cap lives
in the stack-local `P`). Flashed to the Pico 1 and all three checks verified.

**Also this session**: the `5!` / `abs(3+4i)` item from
`testdrive-2026-08-08-observations.md` closed as **not a bug** — the tester had
read two separate entries as one expression and expected an improper-fraction
exact form; the displayed values were correct and plain white is right for real
integers. And the graph screen has **no pan**, confirmed in source
(`graph_screen.cpp:1307` binds all four arrows only when `trace_.active`);
logged as a feature request with an implementation sketch, not fixed.

**Then the Pico 2 was flashed (first time on this branch) and the cap turned
out not to be enough.** `det([[1,2][3,4]])` and `det(identity(2))` — both depth
3, both *allowed* — hard-faulted, while `det([a]*[c]+[d])` was fine. This
board's reporter gave a **real PC** where the Pico 1's had given garbage:
`parse_power` prologue (`mat_expr.cpp:625`) from `parse_unary`,
`sp = __StackBottom + 160`. The discriminator is a **numeric literal at maximum
depth**: `parse_scalar_span` put a `char span[256]` on the stack and handed it
to `eval_field` -> the whole tinyexpr engine, at the *leaf* of the recursion.
**D47's bug verbatim** — `a0939bf` fixed it in `complexexpr`, but `matexpr` has
its own copy of that function and never got it. Fixed the same way (strtod fast
path + static buffer): **cycle 832 -> 600 B/level (Pico 1), 768 -> 536 (Pico 2),
-232 both, for +256 B `.bss`** (211,100 -> 211,356). Pico 2 re-verified: all
five correct, no fault, worst case **3,860 of 4,096 (236 margin)**.

**Two things the Pico 2 taught that the Pico 1 could not.** (1) It is not simply
the roomier board — it faulted where the Pico 1 survived, despite every
statically-reported frame being smaller and its idle baseline 304 B lower.
(2) **`size-report.sh` does not count FP register saves**: the Pico 1 image has
zero `vpush`, the Pico 2 has 19, including inside `math::eval_field` on the
crash path. Every Pico 2 frame number is low by an unquantified amount; teaching
the tool to count `vpush` is now a real todo.

**Method note.** Three attempts to derive a peak from frame sizes were wrong
this session, always optimistic — depth 3 called unreachable (fit, 360 B error),
Pico 2 predicted ~3,500 (crashed), post-fix Pico 2 predicted ~3,300 (measured
3,860). Static frame sums bound a single frame, not a peak. Where a board is not
on the bench, prefer **monotonic arguments** to predictions: the leaf fix only
ever removes stack, and the Pico 1 already passed at 4,012 without faulting, so
it cannot have got worse — no re-measure needed for safety.

`picotool load -f -x <uf2>` reflashes the connected board over USB with no
BOOTSEL button, which is how the Pico 2 was re-flashed mid-session.

**Not done**: the **Pico 1 has not been re-measured since the leaf fix** (board
swaps are batched to major stage closures) — its 4,012 figure is stale though
the safety case holds. Groups 1-6 on the Pico 2 beyond the D48 checks were not
run. `size-report.sh` still misses `vpush`.

---

## 2026-08-08 — Y= editor lockup + ZTrig in DEGREE: the D45 bug class, three times over (D47). **HW-verified on the Pico 1**

Both items from `testdrive-2026-08-05-observations.md`.

**The Y= freeze was a core-0 stack overrun into core 1's stack.**
`SlotEditorScreen::render()` coloured each row by calling
`math::engine().compile()` — **inside the renderer** — and that frame measured
**2,232 B** on the linked Pico 1 ELF, almost all of it
`te_variable lookup[122]` (1,952 B) rebuilt on the stack every compile. Core 0
has 4 KB before `__StackOneTop`. Strip mode renders 16-px bands and the header
bar is exactly 16 px, so strip 0 pushed fine, then core 0 rendered strip 1
**while core 1 was mid-DMA on strip 0**, overran into its stack and killed it;
core 0 then blocked forever in `wait_one_ack()`, taking key polling with it.
That is the reported "first few pixel rows of the header, then dead, every
time, power cycle only", exactly. The graph screen survived the same stored
expressions because `recompute_function` sits ~200 B shallower and runs
outside `render_frame` with core 1 parked.

**A second, deeper instance turned up while fixing it.** The new frame report
(below) found `HomeScreen::evaluate_input` (872) → `listexpr::evaluate`
(1,192) → `eval_list_into` (**2,248 and recursive**) = 4,312 B at depth 1 —
so a plain `{1,2,3}` on the home screen was already overrunning, silently, on
a path HW-verified since Phase 3A.

Fixes, per **D47**:

- **`render()` only draws.** Validity is cached in a `valid_mask_` bitfield,
  refreshed from `on_activate()`/`on_key` — the contract `list_editor.hpp` has
  documented since Phase 3A and the slot editors never got. Also removes ~140
  `te_compile` calls (with mallocs) per frame.
- **tinyexpr's binding table moved to bss**, built once (it is stable after
  startup). `Engine::compile` **2,232 → 280 B**, `eval_internal` the same,
  `compile_with` 2,368 → 288 — firmware-wide, so graph recompute, table, seq
  and home eval all benefit.
- **List path:** `noinline` on the four leaf evaluators (inlined, their
  `kMaxLen` locals — `eval_seq`'s `arg[5][256]` worst — were charged once per
  recursion level), non-reentrant buffers to bss, genuinely-per-level buffers
  **depth-indexed** like the file's existing `g_temp[kMaxDepth]`, and a hard
  `RecGuard`/`kMaxRec = 3` cap in `eval_list_into` itself (the old `ctx.depth`
  never covered the sort or lift paths). `eval_list_into` **2,248 → 32 B**.
- **`PICO_USE_STACK_GUARDS=1` + `PICO_STACK_SIZE=4096`** — the top deferred
  item from the last handoff — putting an MPU trap at
  `__StackBottom == __StackOneTop`, with a new `src/platform/fault.cpp`
  recording the faulting PC in a watchdog scratch register and rebooting.
  Next boot prints `fault: previous boot hard-faulted at pc=0x...` on the 30 s
  heartbeat. Without that handler the guard would turn silent corruption into
  an indistinguishable lockup (the SDK default handler is an infinite loop).
- **`scripts/size-report.sh` gained a stack-frame listing** — walks prologues
  out of the ELF and reports anything over a threshold. This is the
  measurement that root-caused the bug and then found the list-path instance;
  it is also the deterministic half of the guard, which on RP2040 is only a
  32-byte MPU subregion a large frame can step over.

**ZTrig now follows the Angle mode** (`zoom_trig`): DEGREE gives
x -360..360 / Xscl 90, RADIAN unchanged at $\pm 2\pi$ / $\pi/2$. `tick_label` needs no
change — `pi_multiple(90,…)` does not match, so degree ticks label
numerically.

**Measured** (Pico 1): Y= render path ~3,200+ and overrunning → **424 B**;
worst home-screen list expression ~4,300+ and overrunning → **3,152 of 4,096**
(944 B margin). Host suite green, 12 suites — `test_math` 230 → **235**
(compile_with/compile shared-table aliasing), `test_lists` 239 → **241**
(recursion cap). Both boards build clean; `lint.sh`/`format.sh` clean.

**Cost, and it is not small:** Pico 1 `.bss` **198,836 → 209,120 (+10,284)`,
headroom 61.8 → 51.8 KB. That comes straight out of the **Phase 6 margin** —
with a 48 KB MicroPython heap the spare drops from ~14 KB to ~4 KB, so the
levers in `pre-phase5-review.md` (heap 48→40 KB, ArrayStore slab cut,
`g_chunk` fold) are now likely rather than optional. Note also that `size`'s
total jumps a further **4,096 B that is not real**: `PICO_STACK_SIZE`
2048 → 4096 doubles both `.stack_dummy` sections, which live in the dedicated
`SCRATCH_X`/`SCRATCH_Y` banks and were never allocatable. **Compare `.bss`
alone across this change, not `size`'s total.**

**Flashed to the Pico 1 — and the pass found a third instance of the same
class, which is the interesting part.** Boot was clean and the guard did not
trip through init, but F1/F4/F5 still failed — now as "black screen, then back
to the home screen" instead of dead keys. That is the new fault handler
working. Serial on the next boot:

```
fault: previous boot hard-faulted at pc=0x100551da
```

→ `factor+0xa` in `tinyexpr.c`, the `push {r5, r6, r7, lr}` **prologue**
instruction. A fault on the prologue push is unambiguous stack overflow, and
it named the gap this session had missed: **D45 capped the CAS parser's depth;
tinyexpr's parser never had a cap.** Its recursion costs **200 B/level**
(measured), so depth is whatever the input says — and the input was Y1, still
holding one of the "up to 20 nested trig calls" perf stress probes from
`testdrive-2026-08-02`. The Y= path allows 16. Hence "every time", and hence
F4/F5 failing too (`recompute_function` compiles the same slot).

Added **`kMaxParseDepth = 8`** in `eval_internal`/`compile`/`compile_with`,
sized to the tightest caller (the list-lift path leaves ~1,696 B → eight
levels; the Y= path alone would allow sixteen, but one cap has to hold
everywhere). Over-deep input is a parse error now: the row draws red and stays
editable. `test_math` 235 → **242** (depths 9/20/40 through both `compile` and
`evaluate`).

**Verified on the Pico 1 after the reflash:** Y= opens and renders, **Y1 draws
red** (the stress probe, correctly rejected), the graph works, and three
consecutive `graph recompute:` lines came in at 103,163 / 103,107 / 103,019 us
with no fault — the same path that had been faulting deterministically.

The sequencing is the lesson: guard + fault reporter turned a second unknown
instance of this bug class into a PC and a one-line diagnosis on the first
flash. Shipping the guard *without* the handler would have produced another
indistinguishable lockup.

**ZTrig in DEGREE confirmed working on the same pass**, closing the second
item from the 2026-08-05 testdrive.

**Follow-on, same session: `math::complexexpr` capped too (D47).** Flagged
above as the next uncapped parser, and it is — but it needed a different
treatment. Two recursion cycles, both through `parse_unary`: paren/function
nesting, and right-associative `^` (`parse_power` -> `parse_unary`) which has
**no parentheses at all**, so `2^2^2^...` nests once per caret and a
paren-depth pre-scan like tinyexpr's would miss it entirely. At 360 B/level
one cap could not serve both entry points — the home screen enters ~1,208 B
in, list/matrix evaluation ~2,400 B in — and a single conservative 4 would
have broken `test_real_pow_exact`'s D45 rung-4 ladder case. So the cap belongs
to the entry point: `kMaxParseDepth = 7` / `kMaxParseDepthNested = 4`. Home
3,728 / list 3,840 / matrix 3,496, all of 4,096. Getting the list prefix down
needed the same bss treatment on `listexpr::evaluate` (720 -> 280 B) and
`eval_clift` (360 -> 176 B) — **and one of those was wrong**: making
`eval_clift`'s `CTerm terms[]` static segfaulted `2i*l1`, because only `.sign`
is assigned per use and the rest comes from default member initializers that
run per call for a stack local but once for a static. `test_lists` caught it;
reverted to the stack. `test_complex_expr` 113 -> **122**; `.bss` 209,120 ->
209,888.

**`math::matexpr` is now the last uncapped parser and the worst of the three**
— 808 B/level, ~2 levels of headroom. Left alone: it needs its own measurement
and probably frame reduction first.

**Then the bench showed the Y= fix had not fixed the *other* crash**: four
nested parens hard-faulted, in every number mode. Three attributions were
wrong before the right instrument existed — matexpr (ruled out by reading),
`build_layout` in `render()` (real defect, wrong culprit: the measured
+376 B/level step was complexexpr's 368, not the layout parser's 476, and
cutting layout to 96 B/level moved the peak not at all), and complexexpr's
depth. A **crash record in `.uninitialized_data`** finally settled it:
`sp` 32 B below `__StackBottom` (a clean guard trap) and `pc` =
`preprocess+0x12`. **The leaf, not the recursion**: `parse_scalar_span` ran
every numeric literal through `eval_field` -> the whole tinyexpr engine
(~1,220 B) at the deepest point of a 360 B/level recursion, and the
home screen runs complexexpr as a probe on *every* input, hence
mode-independence. Fixed with a `strtod` fast path plus statics for the leaf
buffers: `preprocess` 560 -> 48, `Engine::evaluate` 316 -> 64,
`eval_internal` 280 -> 32, per level 360 -> 240, leaf 1,220 -> 208; worst
case 3,128 of 4,096. Re-deriving the caps also caught `kMaxParseDepth = 8`
overshooting the list-lift budget; both parsers now stop at 7 parens, equal
across number modes. Two byproducts kept: the fault handler drops to BOOTSEL
after 3 consecutive faults (a first cut of `paint_stack()` wrote into the
guard region and boot-looped the board, recoverable only with the physical
button), and a stack high-water mark on the serial heartbeat.

**HW-verified on the Pico 1** (`3153868`): Y= opens, ZTrig DEG correct,
`2^2^2^2` renders as a stepped tower, four-plus nested parens evaluate,
7 parens is the limit in both modes with a clean "Too deeply nested", and
test-plan groups 1-4 (typeset display, list expressions, a+bi and numeric
literals) all reported correct. Two observations logged, not fixed —
`testdrive-2026-08-08-observations.md`.

**Still unverified on hardware:** the wider guards-are-live sweep (matrix ops, large-list editor, stats, the D45 nesting
ladder) — plus the whole Phase 5 CAS on-device checklist this bug had been
blocking. Pico 2 not flashed. See `next-session.md`.

---

## 2026-08-05 — Phase 5 Stage 5: CAS hardening (4D.22, D45) + two complex-evaluator bugfixes (D46). **PHASE 5 CLOSED, HW-verified on both boards.**

Stage 5's brief was "stress testing + edge cases". The audit found a live
memory-corruption bug first, and the bench pass found two more in Phase 4C.

**D45 — the headline.** `simplify_sum` and `simplify_product` each held four
`kMaxOperands = 64` arrays on the stack: **1,144 B and ~1,140 B frames**,
measured on the linked Pico 1 object. They nest through `simplify_rec` once
per level of ADD-inside-POW-inside-ADD. Core 0 has 2 KB declared
(`__StackBottom 0x20041800`) and only **4 KB before `__StackOneTop`** — core
1's stack, running the display service on both boards since D10 leg A.
`PICO_USE_STACK_GUARDS` is not set, so nothing traps. Reach is wider than CAS
calls: `exact_form()` runs parse + two simplify passes on *every* home-screen
input whose literals are all integers.

**Reproduced on the Pico 2, and the repro is the interesting part.** The
ladder `(2+1)^2+1` → … out to rung 6 (six nested levels, ~6.9 KB) **returned
the correct answer** (1.173e32) with 46 `temp:` and 46 `psram-bulk:`
heartbeats, no gap, no fault, no reboot. It overran past core 1's stack top
*and* its declared bottom into the unused gap above the heap; core 1's
display loop only occupies the top few hundred bytes of its region, so
nothing live was hit. **Silent memory corruption whose blast radius depends
on what core 1 is doing at that instant — not a deterministic fault**, and
structurally invisible to the host suite (8 MB stack).

Fixes: the `ExprPool` arena is now **two-ended** (nodes bump up, pass scratch
bumps down under LIFO mark/release via `ScratchScope`) — scratch cannot share
the node end because `simplify()` runs its fixed-point loop up to 50 times
without resetting; **stated depth caps** replace bounds that fell out of input
length (parser 12, simplifier 8), sized to the measurement now that the
deepest-recursing frame is `integrate_rec` at 172 B; **Risk 2 implemented**
(sticky `overflowed()` + `near_capacity()`, `evaluate_home` reports "Too
complex", `exact_form` leaves the decimal standing) instead of `simplify()`'s
"last good form" masquerading as converged; and **`expand()` no longer
simplifies twice** (~5.4 KB of a 22.5 KB arena spent re-canonicalising an
already-canonical tree — enough alone to push `expand((x+1)^10)` over).

Largest recursive CAS frame **1,144 B → 172 B**; worst-case CAS stack ~2.6 KB,
bounded. Pico 1 bss **201,096 → 198,836**. `test_cas` **272 → 368** checks.
The new `test_stress_edge_cases()` earned itself immediately by catching a
defect in the first cut of this very change: `alloc_raw` bounded the node end
against the arena end rather than the scratch end, so nodes bumped through
live scratch arrays and a pass read back overwritten `Expr` pointers.

**D46 — two Phase 4C defects found on the bench** (not Phase 5 regressions;
both have shipped since Session 18, and surfaced only because the Stage 4
script sends the tester into RECT/POLAR). (1) **DEGREE mode was silently
ignored** in non-REAL Number modes: `c_sin(z)` calls `std::sin` on the raw
value with no `rad()` conversion, so the complex evaluator answered every
trig call in radians — `sin(30)` gave `0.5` from the real path and
`-0.9880316241` from the complex one. Fixed with angle wrappers in
`complex_expr.cpp`'s `kFns` table (the only caller of the `c_*` trig
functions, so the wrapper layer is complete by construction); `complex.cpp`
stays pure math because `Complex` is shared with matrices/lists/stats.
(2) **`c_pow` was not exact for real powers** — unconditional
`c_exp(c_ln(base) * exp)`, so `10202^2` came back a hair off `104080804`,
failing `format_number`'s `x == floor(x)` test, dropping from `"%.0f"` to
`"%.10g"`, printing a fractional digit, and rendering amber where REAL mode
rendered white. Only rung 4 of the ladder showed it: rungs 1-3 are too small
for the drift to reach ten significant digits and rungs 5-6 take the
scientific branch — **104080805 is nine digits, the only value whose tenth
significant digit lands in the fraction.** The amber itself was *not* a bug;
the exact-form feature was working as designed and the defect was upstream in
the arithmetic. `test_complex_expr` **75 → 113** checks.

**Hardware.** Pico 2 reflashed and verified. **The Pico 1 was flashed with
Phase 5 for the first time** and passed: the ladder computes clean, CAS ops
are perceptibly slower but well inside budget (no FPU), the D46 fixes hold,
and — uniquely testable on this board, since it was still on Phase 4D — the
**legacy two-field `history.txt` migrated correctly** (old lines reload as
plain, new symbolic results reload amber), closing the 2026-08-03 fix's
outstanding on-device confirmation.

**Deliberately deferred, recorded rather than fixed**: (a)
`PICO_USE_STACK_GUARDS=1` + `PICO_STACK_SIZE=4096` would trap this whole bug
class, but it is a whole-firmware change — this session proved one path
overran silently and others may currently work *because* nothing traps; it
needs its own soak. (b) **A latent MODE-clobber confirmed by code reading but
not observed on hardware**: `main.cpp:432` re-runs `load_graph_state()` when
storage arrives late (D14 rail settle), and `graph_persist.cpp:56` is
`*this = g_image.state` — a whole-struct overwrite — so a MODE toggle made
before storage mounts is silently reverted (its `save_graph_state()` also
failed). Needs a genuine cold power-on plus a toggle inside the window.
(c) **Inverse-trig exact forms** (`asin(1)` → $\pi/2$) — a missing feature,
not a bug; on the wishlist.

`PICOCALC_PHASE` bumped `"4D"` → `"5"`. Full host suite green (14 suites),
both boards build clean, lint/format clean. Commits `b39ae3e` (D45),
`5ef025f` (D46).

---

## 2026-08-03 — Stage 4 follow-ups: Alt+Enter decimal escape, exact trig, non-REAL modes (flashed to Pico 2)

Three gaps that surfaced on the first Pico 2 flash of the Stage 4 work below.
Decision **D44**. (Session ran past midnight — the Alt+Enter rebind landed
2026-08-04 as commit `fd61849`; kept in this entry since it is the same piece
of work.)

**Alt+Enter is the decimal escape.** With an expression entered it evaluates
with the exact-form probe suppressed, identically to a trailing `>dec`. With the
input line empty and the newest result being an exact form, it re-runs *that*
expression as a decimal — so an amber `√2` becomes `1.414213562` without
retyping. **Alt, not Shift**: the first cut bound Shift+Enter, but the diag
screen showed that chord arriving as key code 59 (`kInsert`) rather than 52
(`kEnter`) with `shift_held` — the STM32 *translates* Shift chords into their
own scan codes (Shift+Enter -> 0xD1, the same family as Shift+F1..F4 ->
F6..F9) instead of reporting base-key + modifier, so a Shift binding would
never have fired. Rebound to Alt, which passes its flag through intact the
way Alt+UP/DOWN already does, and which leaves the real Insert key free; the
translation behavior is now recorded in `platform/keyboard.hpp` beside the D12
arrow note. Implemented as `evaluate_input(bool force_decimal)` feeding the
existing `to_dec` flag, so it is one parameter, not a new display path. Commands (`cls`, `help`, ...) are unaffected. Documented in
the on-device HELP `#HOME` block and a new `#EXACT FORMS` block on the SYNTAX
tab.

**Exact trig at special angles.** `sin`/`cos`/`tan` of a rational multiple of $\pi$
with denominator in {1,2,3,4,6} now fold: `sin(pi/3)` → `√3/2`, `tan(pi/6)` →
`sqrt(3)/3`, `cos(pi/3)` to `1/2`. A table indexed in *twelfths of $\pi$* covers
both the $\pi/6$ and $\pi/4$ families in one lookup, and `cos(x) = sin(x + pi/2)` is an
index shift so only sine and tangent tables exist. **Angle-mode aware**: in
DEGREE mode the argument is read as degrees, so `sin(60)` folds exactly as
`sin(pi/3)` does in RADIAN — which is where a user most naturally types it.
Recognition is `math::frac::pi_multiple`, finally used for what the Stage 4 plan
originally expected it to be used for.

**Non-REAL number modes now get exact forms** for real-valued results — the D43
v1 limitation, which was a scoping decision with no technical reason behind it.
The probe moved into a shared `apply_exact_form` helper called from both the
REAL and the complex dispatch branches. Genuinely complex values stay decimal
(the CAS reserves `i` as a variable, which the no-variables gate rejects).

**"Interesting" now compares formatted strings rather than doubles.** A bare
integer is still normally not upgraded — the numeric path already shows it — but
it *is* when the numeric path would display something else. That is what lets
`sin(pi)` show `0` instead of `1.224646799e-16` and `cos(pi/2)` show `0` instead
of `6.123233996e-17`: float noise the numeric path cannot avoid and the exact
path knows the answer to. Comparing doubles would also have caught `tan(pi/4)`,
whose `0.9999999999999999` already formats as `1`; comparing `format_number`
output is the precise test, because the display is what the gate is about.

**Verification**: host suite green, `test_cas` **238 → 272** checks (new
`test_exact_trig` covers both angle modes, the undefined `tan(pi/2)`, non-special
angles, and the float-noise cases), 0 failures across all 15 suites. Both boards
build clean; Pico 1 bss **201,096, still exactly flat**; flash +5.3 KB (the trig
table and helpers). `lint.sh`/`format.sh` clean. **Flashed to the Pico 2**
(`picotool load -f -x`), clean boot confirmed over serial — psram-bulk healthy,
die temp 39 C. Interactive confirmation is the user's next pass.

Files: `src/math/cas/exact.cpp` (trig table, `eval_numeric`, `fold_exact_trig`,
formatted-string "interesting" test); `src/apps/home_screen.{hpp,cpp}`
(`apply_exact_form` helper, `evaluate_input(bool)`, Alt+Enter handling);
`src/platform/keyboard.hpp` (documents the Shift-chord translation);
`src/apps/help_screen.cpp` (HELP text); `tests/host/test_cas.cpp`.

---

## 2026-08-03 — Phase 5 Stage 4: exact-form (surd) display, source changes, host-verified

Stage 4 of Phase 5 (`phase5-spec.md` §10.1, tasks **4D.23** + **4D.24**), on the
`phase-5` branch. Home-screen results that have a clean closed form now display
that form instead of a truncated decimal: `sqrt(2)` → `√2`, `sqrt(8)` → `2√2`,
`1/sqrt(2)` → `√2/2`, `pi*2` → `2π`, `pi/2` → `π/2`, `1/3` → `1/3`. Decision
**D43**, which also resolves the two open questions the spec left on this
feature: **P5-5 → always-on** (no MODE toggle; `>dec` is the per-result opt-out)
and **P5-6 → yes, `pi` is included**.

**Recognition (4D.23)** lives in a new `src/math/cas/exact.cpp`, deliberately
**not** in `simplify()`: `simplify()` runs inside `integrate()`, `solve()`,
`factor()` and the derivative fixed-point loops, so a `POW(NUM, 1/2)` rewrite
there would change node shape mid-loop for passes that pattern-match on `POW`
(§13 Risk 1) for zero Stage-4 benefit. Keeping it probe-path-only held the blast
radius to one call site — proved by the 199 pre-existing `test_cas` checks coming
through unchanged. The implementation works in `POW(u, 1/2)` space rather than
`FUNC sqrt(u)` space so the existing simplifier does the factor collection for
free: `sqrt(2)*sqrt(2)` collapses to `2` via the like-base merge in
`simplify_product`, `sqrt(2)+sqrt(8)` combines to `3*sqrt(2)` via `split_term`,
and `1/sqrt(2)` becomes `POW(2,-1/2)` so denominator- and radicand-
rationalization are one code path. Perfect-square extraction is trial division to
$d = 1000$ (radicands capped at $10^6$, ~0.5 ms worst case on the M0+), reusing
`math::frac::decimal_to_fraction` rather than new rational recognition.

**The probe (4D.24)** is a second side-effect-free pass in `HomeScreen::
evaluate_input`, mirroring the D30 `complexexpr` pattern: it runs *after*
`engine().evaluate()` has committed `Ans`/store/variables and can only change the
string handed to `push_entry`. Five gates decide whether the decimal is replaced —
(1) a finite, non-store numeric result and no `>dec` suffix; (2) every literal in
the *parsed* input is an integer; (3) no variables anywhere; (4) a whitelist
grammar of rational coefficients + square-free `sqrt` + `pi`, and "interesting"
(a bare integer is never upgraded); (5) agreement with the numeric result to
$10^{-9}$ relative. Gate 2 is what makes always-on safe (`2.5` stays `2.5` rather
than becoming `5/2`; `0.1+0.2` stays `0.3` rather than `3/10`; and the decimals
`convert()`/`solve()` substitution splices into the expression buffer are
rejected). Gate 3 is not optional — the CAS parser has no `ans` or `e`, so `ans`
parses as `a*n*s` and `e` as a variable while the numeric engine gives both real
values. Gate 5 makes CAS-vs-`tinyexpr` parser divergence unable to alter a
displayed answer by construction. Rendering reuses the D42 path unchanged
(serialize → `render::build_layout`, amber `kSymbolic`, right-aligned), and the
2026-08-03 history fix earlier the same day means exact forms reload as symbolic
across a reboot with no extra work.

**Layout builder** got the two changes the spec's acceptance text implies: a
single-atom radicand drops its parens (`√2`, not `√(2)`) except before a `^`
(there is no vinculum, so parens are the only grouping and `√x^2` must not read
as `sqrt(x^2)`), and a coefficient before a radical or a symbol glyph multiplies
implicitly (`2√2`, `2π`). `is_call()` was relaxed to accept the bare-radicand
HBox shape — without that, `sqrt(2)/2` stops stacking as a fraction, which is
the 2026-07-11 ASan-caught regression that made `sqrt` stay an identifier in the
first place; there is now an explicit anti-regression test for it.

**Behavior changes to watch on device**: `1/3` now shows as an amber stacked
fraction where it used to show `0.3333333333`, and `pi` shows as `π`. Both are
deliberate but visible. `>frac` results stay white flat text, so `1/3` and
`1/3>frac` look different despite meaning the same thing. Expressions naming a
variable or `Ans` never get an exact form, and non-REAL number modes get none at
all in v1 (the `force_complex` branch is not wired — a ~6-line follow-up).

**Verification**: full host suite green — `test_cas` **199 → 238** checks,
`test_layout` **44 → 54**, 0 failures across all 15 suites, and the 199
pre-existing CAS checks unchanged. Both boards build clean; Pico 1 bss
**201,096 bytes, exactly flat** (the CAS pool overlays the existing kCompute
arena, and `exact.cpp` has no statics — the only new storage is a 48-byte stack
buffer). `lint.sh` and `format.sh` clean. **Not yet flashed to either board** —
on-device confirmation folds into Stage 5, which already has both boards on the
bench for the history-persistence fix and the Pico 1's first Phase 5 build.

Files: new `src/math/cas/exact.{hpp,cpp}`; `src/apps/home_screen.cpp`
(`to_dec` flag, `rkind` threading, probe call); `src/render/layout_builder.cpp`
(`is_call`/`is_radical`/`is_symbol_glyph`, bare radicand, implicit multiply);
`tests/host/test_cas.cpp` (`test_exact_form`), `tests/host/test_layout.cpp`;
build wiring in `CMakeLists.txt` and `scripts/host-tests.sh`. Docs:
`phase5-spec.md` §10.1 amended + P5-5/P5-6 resolved + 4D.23/4D.24 ticked,
`decisions.md` D43.

---

## 2026-08-03 — bugfix: home-screen history persistence — symbolic kind lost on reload, plus two latent I/O bugs found and fixed

Root-caused and fixed the "BUG to investigate" flagged at the end of the
2026-08-02 Stage 3 session. On the `phase-5` branch.

**Root cause (the flagged bug): symbolic CAS results lost their `ResultKind`
on reboot.** `history.txt` stored only `expr<TAB>result`, and `load_state`
hardcoded `ResultKind::kPlain` for every reloaded line. `kind` drives how a
history entry *renders* (`kSymbolic` typesets 2D via `render::build_layout`
in the amber accent color; `kPlain` is one flat white text line), so a CAS
result like `x^4 / 4` or `2/3` displayed correctly as a typeset amber
fraction when entered but reverted to flat white text after a reboot — a
genuine Stage 3 regression (there were no symbolic results before Stage 3,
so plain-on-reload was previously always correct). Ruled out two scarier
theories first: the CAS serializer (`src/math/cas/serialize.cpp`) emits
only tab-free ASCII, so no delimiter corruption is possible, and the
late-init `load_state` retry (`main.cpp:431`) is guarded against
double-loading by `state_loaded`.

**Fix**: `history.txt` lines gained a third tab-separated column —
`expr<TAB>result<TAB>S|P\n` — backward compatible (a legacy two-field line
still reloads as `kPlain`). `persist_history_line` now takes a `ResultKind`
parameter; all five `evaluate_input` call sites updated (the CAS path
passes `rkind`, the four numeric paths pass `kPlain`). `load_state` parses
the optional trailing kind column and restores `kSymbolic` when present.
Also fixed a max-length boundary bug in the same function: `snprintf`'s
return value can exceed the buffer size, and using it unclamped as the
write length could drop the trailing newline on a long line — now clamped
with `std::min`, buffer bumped 256 -> 288 bytes.

**Two pre-existing latent I/O bugs found during the investigation (not
Stage 3 regressions — both predate CAS):**
- **Head read instead of tail.** `Storage::read_file` reads from offset 0,
  despite `load_state`'s own comment saying "Load the tail." Once
  `history.txt` grew past the 8 KB read window, a reboot restored the
  *oldest* 50 entries instead of the newest. Added `long
  Storage::file_size(const char*)` (via `f_stat`) to
  `src/platform/storage.{hpp,cpp}`; `load_state` now seeks to `fsize -
  8191` via the existing `read_file_range` and skips the partial first
  line so a reboot keeps the newest lines.
- **Unbounded growth.** `history.txt` was append-only and never trimmed
  (only the `clrhist` command deleted it outright). Added
  `HomeScreen::compact_history()`, called after every append: once the
  file exceeds 24576 bytes (3x the 8 KB tail) it rewrites the file down to
  its last 8 KB, line-aligned. Appends are human-paced, so the rare O(file)
  rewrite is cheap.
- Both paths now share one file-scope `g_hist_io[8192]` buffer (replacing
  `load_state`'s old function-local `static tail[8192]`), so bss stays
  flat.

**Decision**: persist the kind and restore typeset display on reload
(rather than not persisting symbolic results at all, or leaving them
permanently plain after a reboot) — user-approved during the session. This
directly satisfies **D4**'s own "Revisit when" clause ("History file size
becomes a concern, or results need structured metadata" — both fired this
session); D4 updated in place with a resolution note rather than opening a
new decision number, matching the D9 precedent for in-place resolution.

Files: `src/apps/home_screen.{hpp,cpp}`, `src/platform/storage.{hpp,cpp}`.

Verification: both boards build clean; Pico 1 bss **201,096 bytes** — flat
vs. the prior baseline (the shared buffer replaced the old static, no new
statics added). `scripts/lint.sh`/`scripts/format.sh` clean. Full host
suite green (15 suites, 0 failures; `test_cas` 199, unchanged — this path
isn't in host coverage, same as other firmware-only persistence). A
standalone host logic check of the round-trip (tail read + partial-line
skip, kind-column parse, compaction line-alignment, legacy-format
survival, missing-final-newline survival) ran 600 checks, 0 failures.

Known limitations / deferred:
- This is a firmware-only path (history persistence isn't exercised by the
  host suite), so on-device confirmation that history now survives a
  reboot correctly is still open — folds into Stage 5's Pico 1/Pico 2
  flashing rather than a dedicated bench pass.
- No decision number consumed (bugfix + latent-issue cleanup, not a new
  design call) — D4 amended in place instead (see above).

## 2026-08-02 — Phase 5 Stages 0–3: CAS engine + home-screen UI integration, HW-verified on the Pico 2

Two sessions on the `phase-5` branch (not yet merged to `main`). The first
built the full symbolic engine (Stages 0–2, host-only, no UI contact); the
second wired it into the home screen and flashed/tested it on-device
(Stage 3). Twelve commits total, `403c205`..`6c1c6c2`.

**Stage 0 — Expr tree, pool, parser, serializer (4D.1–4D.3, `403c205`).**
`src/math/cas/expr.{hpp,cpp}`: an `Expr` tree (NUM/VAR/ADD/MUL/POW/NEG/FUNC/
EQ) over an `ExprPool` bump allocator (modeled on `render::pool.hpp`,
`std::align`, reset-to-reclaim, `nullptr` on exhaustion). **D41**: the pool
is an SRAM raw-pointer arena overlaying the shared scratch `kCompute` region
(pre-Phase-5 review's arena) rather than the spec's sketched PSRAM plan —
PSRAM is offset-addressed and unusable for a pointer-native rewrite tree.
`src/math/cas/parser.{hpp,cpp}`: recursive-descent parser with CAS-mode
implicit multiplication (`2x`, `xy`, `(x+1)(x-1)`), `i` reserved as a
variable, `pi` as a nullary constant function. `src/math/cas/serialize.cpp`:
`expr_to_string` with precedence parenthesization, round-trips structurally.
`test_cas.cpp` new, 51 checks.

**Stage 1 — simplify core (4D.5–4D.7, `e5bb2f8`).** The canonical-form
simplifier every later pass depends on: bottom-up normalization in a
fixed-point loop (hard 50-pass cap, spec §13 Risk 1). Identity/annihilation
+ constant folding, like-term/like-factor collection with canonical
ordering and `i^2=-1`, fraction reduction (`2x/(4x^2)` → `1/(2x)`). Tests
98.

**Stage 2 — calculus & algebra (4D.8–4D.19, `b7c1b80`..`d7f80c0`, 5 commits).**
- **2a diff** (`derivative.{hpp,cpp}`): sum/product/power/chain rules,
  `differentiate_n` for higher orders; unknown functions return `nullptr`
  ("can't differentiate"). Tests 114.
- **2b expand**: binomial-theorem shortcut for two-term bases (the naive
  iterative multiply exhausted the ~560-node pool at `(x+1)^5`); multi-term
  bases fall back to iterative multiply-and-simplify. Tests 123.
- **2c solve + poly helper**: `poly_coeffs()` (shared with factoring);
  linear, quadratic (exact rational roots on a perfect-square discriminant,
  symbolic `sqrt` otherwise, complex roots via symbolic `i` when
  `allow_complex`), and inverse-function isolation with a small exact-value
  table (`sin(x)=1/2` → `pi/6`). `allow_complex` is a parameter, not a read
  of the global number mode, keeping the CAS engine decoupled from the UI.
  Tests 133.
- **2d factor**: rational-root theorem + synthetic division over degree
  3–4, content/lowest-power extraction; irreducible inputs return the
  expanded original. Tests 140.
- **2e integrate**: table-based with linearity, linear substitution, and
  one-level integration-by-parts (LIATE pick); `definite_integrate` uses
  the symbolic antiderivative when found, else falls back to the Phase 4B
  Gauss-Kronrod quadrature. Tests 153. (Also: portable `kPi` constant —
  newlib/arm doesn't define `M_PI`.)

**Stage 3 — UI integration (4D.4/4D.20/4D.21, `5984d2e`..`2eb0f16`, this
session).**
- **3a** (`cas_eval.{hpp,cpp}`): `math::cas::evaluate_home` recognizes a
  single inline call — `simplify()`/`expand()`/`factor()`/`diff()`/
  `integ()`/`solve()` — and dispatches to the Stage 0–2 engine; returns
  `kNone` for everything else, including `solve()` carrying a numeric
  guess/bounds (>=3 args), so `math::solveexpr` (D28) keeps owning the
  numeric-solver shape (the P5-4 shape split). Tests 196.
- **3b**: wired into `HomeScreen::evaluate_input` as the first dispatch.
  CAS is display-only — no `Ans`/store/variable commit (P5-1/P5-2), same
  precedent as complex/`MatAns`. `Entry` gained a `ResultKind`
  (plain/error/symbolic) replacing the old bool error flag; symbolic
  results typeset via `serialize` → `render::build_layout` (2D fractions/
  superscripts/`√`/`π`) in an accent color. **D42**: reuses `build_layout` on
  the serialized string instead of a dedicated `expr_to_layout`
  tree-walker (spec 4D.4) — identical visual output, no duplicate layout
  code; the one case a tree-walker could win (a big radical spanning its
  argument) is explicitly KIV.
- **3c** (`cas_menu.{hpp,cpp}`): a 6-row CAS menu (Simplify/Expand/Factor/
  d/dx/Integral/Solve) on F6 (home-screen slot 6, previously empty) and the
  typed `cas` command; selecting a row inserts the call opener into the
  input line (same insert-back pattern as `const_screen`).

**Device-testing fixes, same session (`08ebfff`, `6c1c6c2`).** Flashed to
the Pico 2 and interactively tested; three issues found and fixed in place:
1. Decimal coefficients were showing as `0.25*x^4` instead of exact
   fractions — `serialize.cpp` now renders tight rational coefficients via
   `math::frac` and splits `MUL` into numerator/denominator so
   `integ(x^3)` prints `x^4 / 4`, typeset as a real stacked fraction by the
   existing layout builder.
2. Symbolic results now right-align like numeric results (were
   left-anchored at x=4, reading as another input line).
3. Accent color changed teal → warm amber (`255,190,40`) — teal read too
   close to the gray input line.
4. Sum terms now display highest-degree-first (TI convention: `expand
   ((x+1)^3)` → `x^3 + 3x^2 + 3x + 1`, was ascending) — new
   `term_degree`/`sum_term_less` in `simplify.cpp`; only the sum-term sort
   changed, equals-based tests unaffected.
5. Long results (plain or symbolic) that overflow the line now render as a
   one-line pannable window (leading/trailing ellipses, LEFT/RIGHT scroll,
   shared `draw_result_window` helper) instead of clipping/overflowing.

Host tests: `test_cas` grew 153 → **199 checks**, 0 failures; full host
suite green. Both boards build clean; `scripts/lint.sh`/`scripts/format.sh`
clean. Pico 1 static RAM **201,096 bytes** (~67 KB headroom, essentially
unchanged from the pre-Phase-5 arena baseline — the CAS pool overlays the
shared scratch arena; the pool becoming reachable in Stage 3a only cost
+388 B). Flashed onto the Pico 2 (RP2350) and confirmed working
interactively on-device: inline CAS ops, F6 menu, fraction display,
descending sum order, amber accent, and scrollable long results all
reported "looks good."

Known limitations / deferred (per `phase5-spec.md` §11):
- **Stage 4 — exact-form display (4D.23/4D.24) not started**: `sqrt(2)`
  still shows as a decimal on the home screen, not `√2`.
- **Stage 5 — hardening (4D.22) not started**: no stress/edge-case pass
  yet, no pool-capacity abort guard (spec Risk 2, >80% capacity), Risk-1
  cycle set only exercised at the unit-test level, not at scale. Pico 1
  device flash/verification for this branch's CAS work is also still
  pending (only the Pico 2 has been flashed and tested so far).
- `PICOCALC_PHASE` in `CMakeLists.txt` stays `"4D"` — not bumped to `"5"`
  yet; that's a Stage 5 close-out task.

Decisions: D41 (ExprPool placement), D42 (result-rendering reuse) — both in
`decisions.md`. No phase/sub-phase status flip in README/ti-parity this
session (Phase 5 is in progress, not closed).

## 2026-08-02 — CI fix: red Lint/Validate-docs jobs, pinned clang-format, first release (v0.1.0)

Infra/CI session, no firmware source changed, no decision number consumed.
The GitHub Actions "Build" workflow (`.github/workflows/build.yml`) had been
failing on every push in two of its four jobs — the pico/pico2 build jobs
themselves always passed. Root-caused and fixed both, plus published the
project's first tagged release. Landed via PR #1 (squash-merged to main,
branch deleted); merge commit `e4b53ab`.

- **Lint (clang-format) — pinned tool version.** CI installed Ubuntu apt's
  `clang-format 18`; local dev uses Homebrew's `22`, so the two disagreed on
  `src/math/seq_expr.cpp:115` and `:263` (no actual source reformatting
  needed — style was already consistent with the local tool). Fix: pinned
  **`clang-format==22.1.8`** in `requirements-dev.txt` (available on PyPI,
  matches local exactly) and changed the CI Lint job to `pip install` that
  pinned version, sourced from `requirements-dev.txt` via `grep` so there's
  one place to bump it. Also changed `scripts/lint.sh` and
  `scripts/format.sh` to prefer `.venv/bin/clang-format` when present, so
  local and CI stay byte-for-byte identical even if Homebrew drifts ahead.
- **Validate docs — loose unicode math.** `docs/notes/pre-phase5-review.md`
  used `×` (U+00D7) outside math mode in 6 dimension multipliers;
  `scripts/validate_md.py` rejects that (house style: wrap math symbols in
  backticks or reword). Fixed by replacing those 6 `×` with ASCII `x`.
- **Workflow modernization + release job (not a lint/docs fix, bundled in
  the same PR):** bumped all actions to current majors (`checkout@v7`,
  `setup-python@v7`, `cache@v6`, `upload-artifact@v7`,
  `download-artifact@v8`), clearing the Node 20 deprecation warnings. Build
  now stages board-named UF2s (`picocalc_graphcalc-pico.uf2`,
  `-pico2.uf2`); a new `release` job (gated on `v*` tags, `needs: [build,
  lint, validate-docs]`, `permissions: contents: write`) downloads both and
  publishes a GitHub Release via `gh release create --generate-notes`.

**Verification:** CI fully green on the PR and on the tag run — Build
(pico), Build (pico2), Lint, and Validate docs all passing. **v0.1.0
published** (first tagged release):
<https://github.com/moodoki/graphite_picocalc_gc/releases/tag/v0.1.0>, both
UF2 assets attached (pico 826,880 bytes; pico2 788,480 bytes). This sits
during the pre-Phase-5 window (Phase 4D closed; Phase 5 CAS is next) and
doesn't change either phase's status.

## 2026-08-02 — Pre-Phase-5 review pass: shared scratch arena (−21.8 KB SRAM) + near-zero matrix chop, HW-verified

Opened the pre-Phase-5 code-review/size-optimization pass (next-session.md
"The next job" #1). Full write-up: `docs/notes/pre-phase5-review.md`.
Three commits landed:

- **`1073f4f` docs** — de-staled `AGENTS.md` (claimed "Phase 0 → Phase 1";
  now Phase 4 complete / Phase 5 next) and added "frozen, don't trust as
  current" pointers to worklog.md's two era-frozen top blocks.
- **`5f76851` perf(size): shared math scratch arena** — the headline. A
  per-symbol SRAM audit (new `scripts/size-report.sh`) showed the rough map
  under-counted: alongside ArrayStore's 57.5 KB, ~40 KB sat in per-module
  256-element PSRAM-streaming scratch buffers, one private set per module,
  never simultaneously live (single-threaded on core 0). Collapsed the
  verified-mutually-exclusive ones onto one arena (`src/math/scratch.{hpp,
  cpp}`), two disjoint regions: **kCompute** (list_expr | stats | infer |
  matops — none calls another) and **kListops** (listops, disjoint because
  list_expr calls it). Rebound by reference-aliasing so all call sites are
  unchanged; matops' RowBufs via placement-new. **Pico 1 bss 222,528 →
  200,704 (−21,824 B; headroom ~46 → ~68 KB)**; Pico 2 same. Host 1627
  green, both boards clean, lint/format clean, device-verified on Pico 2.
- **`4edba81` fix(matrix): near-zero chop** — found during the arena
  device spot-check. `[A]^-1*[A]` showed FP roundoff (2.22e-16 off-diagonals)
  as scientific noise instead of a clean identity. NOT an arithmetic bug and
  NOT the arena (all matrix ops compute correctly on-device). `format_matrix`
  now snaps a cell >~12 orders below the matrix's largest cell to `0`
  (relative, real+complex). test_matrix +6 (381), device-verified.

**Measurements banked (no code change):**
- **`-Os`/MinSizeRel: not a lever for this pass.** Pico 1 text 419,680 →
  293,488 (−126 KB, −30% flash) but **bss flat** (−32 B) — this pass targets
  SRAM, so `-Os` buys nothing here; the win is flash, which isn't
  constrained. Hot-path host bench (2M expr evals) `-O3`≈`-Os` within noise
  (dominated by double soft-float/libm). **Keep `-O3`.**
- **Phase 6 MicroPython budget re-verified — the arena makes Phase 6 fit on
  Pico 1.** Free SRAM: pre-arena 46.7 KB < the 56 KB lazy heap needs (Phase 6
  was infeasible on Pico 1); post-arena 68 KB → fits with ~12 KB spare. That
  ~12 KB must still absorb Phase 5 CAS + 6A framework static growth.

**Levers still on the table** (documented in `pre-phase5-review.md`, all
deferred — Phase 6 already fits so none is urgent): (a) reduce the MicroPython
heap 48→40 KB if the ~12 KB spare gets eaten (spec Risk 6); (b) ArrayStore
slab cut — ~12-16 KB safe (needs a device high-water-mark measure first),
~24-32 KB if a **PSRAM-fallback-on-slab-exhaustion** prerequisite lands (today
`slab_alloc` hard-fails, no fallback); (c) fold the persistence `g_chunk`s
(~6 KB, minor); (d) the arena's debug owner-guard (deferred — placement risk
> value given host coverage). No decision number consumed (measurement/trim,
not a design call).

## 2026-08-02 — UI-friction polish: matrix precision/`>Frac`, constants-picker relayout + description scroll, HW-verified

Addressed the two UI-friction feature requests logged in the 2026-07-27 eval
(matrix decimal precision, constants-picker readability) and two follow-ups
raised during this session's on-device testing (`>Frac` on matrices, a
constants-picker description-scroll gap left by the relayout). All four
HW-verified on the Pico 2 (flashed `build/pico2` at each step; clean
sustained boots, no faults). Both boards build clean; host suite green;
`clang-format`/`clang-tidy` clean. **No decision number consumed** — these
are UI polish inside the already-closed Phase 4D, not new design calls
(tracked as "The next job" #1's two feature requests, not a phase item).

**1. Matrix result precision (home-screen inline).** `format_matrix`
(`src/math/mat_expr.cpp`) now formats cells with the compact formatter —
real cells via `format_number_compact` (4 sig figs; integers/sci
unchanged), complex cells via a new `format_complex_compact`
(`src/math/format.cpp`/`.hpp`). `format_complex`/`format_complex_compact`
share one `format_complex_impl` taking a per-component formatter, so the
layout logic isn't duplicated. `[[1.4142135624,...]]` now shows
`[[1.414,...]]`.

**2. Constants picker readability (`src/apps/const_screen.cpp`).** The old
two-column layout (value + right-aligned summary) overprinted for long
values like `hbar`. Replaced with four fixed non-overlapping columns:
symbol (green) | engine id (the ENTER-insert token) | short value |
summary (truncated with `math::kEllipsisGlyph`). Added a local
`format_value_short` (~5 sig figs incl. the sci range, e.g. `1.0546e-34` —
`format_number_compact` wasn't usable here because it keeps full precision
in the sci range, exactly where the picker's longest values live) and a
`fit_text` truncate-to-width helper. Surfaced the previously-unused
`symbol` field from `ConstDescriptor` (`math::catalog`).

**3. Follow-up: `>Frac` now works on matrices.** In `src/apps/home_screen.cpp`
the `>frac`/`>dec` suffix detection was hoisted into a `to_frac` flag so the
matrix path formats cells as fractions via a new
`math::matexpr::format_matrix_frac` (`mat_expr.cpp`/`.hpp`) when set; the
scalar `>frac` handling was relocated after the list path (fires only when
the expr wasn't matrix/list syntax). `format_matrix` was refactored into a
shared `format_matrix_impl` taking per-cell formatters (compact vs.
fraction). Real matrix cells become `p/q` (den `<= 10000`) with a
compact-decimal fallback; complex cells keep the compact form. `mat_expr.cpp`
now includes `math/frac.hpp`; `scripts/host-tests.sh` gained
`src/math/frac.cpp` on the `test_matrix` link line.

**4. Follow-up: constants picker left/right description scroll.** Added a
`desc_scroll_` field (`const_screen.hpp`) so LEFT/RIGHT horizontally scroll
the selected row's (truncated) summary; resets on up/down and
`on_activate`. Right-scroll stops as soon as the remaining tail fits fully
in the column (`font.text_width` vs. the column's pixel width — not "until
the last char is left-aligned"). Hint bar updated to
`ENTER:INSERT <>:DESC ESC:BACK`.

**Tests**: host suite green — `test_math` now **230 checks** (added
`format_number_compact` cases), `test_matrix` now **375 checks** (added
compact real+complex cell checks and a `format_matrix_frac` check), 0
failures across all 12 suites.

**Build**: both boards build clean; Pico 1 bss **222,528 bytes** (was
222,520 baseline — +8 from the `desc_scroll_` field, alignment included).
`scripts/lint.sh` and `scripts/format.sh` both clean.

Files touched: `src/math/format.cpp`, `src/math/format.hpp`,
`src/math/mat_expr.cpp`, `src/math/mat_expr.hpp`,
`src/apps/home_screen.cpp`, `src/apps/const_screen.cpp`,
`src/apps/const_screen.hpp`, `scripts/host-tests.sh`,
`tests/host/test_math.cpp`, `tests/host/test_matrix.cpp`.

---

## 2026-08-02 — Phase 4D CLOSED: F sequencing + idea H disposition, ti-parity/README flip (D40)

Docs-only session, no source changes. Resolved the three-item Phase 4D
close checklist carried in `next-session.md`:

1. **F-evaluator follow-on check (D37): trigger fired.** Idea B (complex
   variables/Ans, 4D.15), C (complex lists, 4D.24), D (complex matrices,
   4D.25), E (vector ops, 4D.22 + the list↔matrix bridge 4D.12), and G
   (eigenvectors, 4D.23) have all shipped and are HW-verified within Phase
   4D. F itself remains committed per D37, but its sequencing is now
   decided (**D40**): F happens **after** Phase 5 (CAS) — pre-Phase-5
   code-review/size-optimization pass → Phase 5 (CAS) → F.
2. **Idea H (polymorphic variables): deferred again (D40).** TI's three
   separate namespaces (`A`-`Z` scalars, `[A]`-`[J]` matrices,
   `l1`-`l6`/named lists) stay as-is; H remains unscheduled, revisit only
   if real usage demands it, re-checkpointing after F.
3. **`ti-parity.md` and `README.md` flipped to reflect Phase 4D as shipped
   and HW-verified.** All nine 4D batches are HW-verified on the Pico 1
   (2026-07-26/27); the Pico 2 leg is closed as a formality (board-
   independent logic, same precedent as the earlier Phase 3/4A-4C rows).
   Flipped the rows previously marked "🟡 planned: Phase 4D" (scientific
   constants 4D.17, unit conversions 4D.18, `▶Frac` 4D.2, sequence graphing
   4D.6-8, list↔matrix conversion 4D.12, home-screen matrix literals
   4D.14, complex-valued variables 4D.15) plus several additional stale
   rows found during the sweep: ENG display mode (4D.1), zoom
   ZBox/ZDecimal/ZSquare (4D.9-10), curve/band shading (4D.11), named
   lists (4D.13), complex-valued lists (4D.24), complex-valued matrices
   (4D.25), matrix eigenvectors (4D.23), and the xyLine/normal-probability
   stat plots row (already shipped pre-4D per D38's zero-work 4D.16
   closure, but the ti-parity row itself hadn't been updated until now).
   README's Status blurb, the Phase 4 Features bullet, and the
   Project-status table row all now describe 4D as complete and
   HW-verified rather than "code-complete, evals pending".

**Phase 4D is now CLOSED.** The forward path: (1) a pre-Phase-5 code-review
+ size-optimization pass (`size-optimization-ideas.md`), (2) Phase 5 (CAS)
per D32/D33, (3) F (unified evaluator) after CAS, (4) idea H
revisit-after-F. Full detail: `decisions.md` D40 (cross-refs D37,
`design-departures-matrix-complex.md` §H).

---

## 2026-08-02 — D10 leg A: dual-core display pipeline extended to the Pico 2, HW-verified

Closes the non-blocking D10 follow-up item "extend the display pipeline to
Pico 2" (open since the 2026-07-25 D10 root-cause/fix session). Only
`src/gfx/framebuffer.cpp` touched.

**What changed**: `start_display_service()` now launches the core-1
display service on both boards — was gated Pico-1-only via
`if constexpr (!config::kUseFullFramebuffer)`; the existing
`service_running` latch still prevents a double launch. The Pico 2
full-framebuffer path in `render_frame()` now hands its band push to core
1 **asynchronously** through the existing `submit`/`drain_acks` machinery
instead of a blocking synchronous `push_rect` on core 0. `frame_buf` is a
single buffer, so each frame calls `drain_acks()` first to wait for the
previous frame's push to finish before reusing it; a synchronous
`push_rect` fallback remains for the pre-service boot window
(`service_running == false`). No new static state (bss unchanged);
`push_rect_dma` already chunks internally (4 scanlines/staging buffer), so
a full 320x320 band needs no large allocation, and core 1 was otherwise
idle on both boards.

**Why**: on the Pico 2 the ~146 ms full-frame SPI push was blocking core
0; routing it to core 1 lets core 0 return to the event loop, so input
polling and the *next* frame's compute overlap the push — the same win
the Pico 1 strip pipeline already had, plus the Pico 1 pipeline can't hide
a full-frame compute-bound redraw the way this can when compute overlaps
the previous push.

**HW verification (RP2350, on top of `e5f2a10-dev`)**: the D10 root cause
this leg carried over from the Pico 1 fix — core 1 hard-faulting from XIP
while core 0's USB stack is active (chip wedge, USB drop) — had never
been exercised on the RP2350 before this session. Flashed and confirmed
sustained boot with USB enumerated the whole window, steady core-0
heartbeats, and `graph recompute:`-triggered core-1 pushes with no
wedge/fault/USB-drop. Developer then did an interactive pass — rapid
screen navigation, fast typing, graph pan/zoom under key-repeat — and
reported it clean: no tearing, no corruption, no freeze.

**Tests / build**: both `build/pico` and `build/pico2` build clean; full
host test suite green (`./scripts/host-tests.sh`, 12 suites, 0 failures —
the multicore TU isn't in the host build, so host-side behavior is
unchanged). `scripts/lint.sh`/`scripts/format.sh` clean.

**Known limitation, explicitly deferred**: D10 leg B — parallelizing
`GraphScreen::recompute_function` onto a second engine/vars context for
compute-bound screens (render > ~146 ms push budget) — remains open; this
session only addressed the push-offload leg (A). See `decisions.md` D10
for the updated leg A/B breakdown.

Files touched: `src/gfx/framebuffer.cpp`.

## 2026-08-02 — feature follow-on: MatAns now persists across a power cycle (D39), HW-verified

Same-day follow-on to the bugfix session below. That session's stale-doc
pass reclassified "MatAns doesn't survive a power cycle" as by-design (a
transient global, never written to SD). The developer then decided that
stance should be reversed: MatAns should persist like the named matrices
`[A]..[J]` do. Implemented and HW-verified same day.

**What changed**: `matrices_persist.cpp`'s single-matrix save/load was
refactored from index-specific `save_matrix`/`load_matrix` (file-static,
`namespace {}`) into path-based `save_matrix_file`/`load_matrix_file`
(declared in `matrix.hpp`, shared by `MatrixStore` and MatAns — no format
duplication). `math::matexpr::save_ans`/`load_ans` (declared in
`mat_expr.hpp`, defined in the firmware-only `matrices_persist.cpp` so the
host build stays storage-free) write/read MatAns to its own
`/picocalc/matans.dat`, same PCM2 header/element format as `[A]..[J]`. A
new `mat_ans_mutable()` accessor (`mat_expr.cpp`) gives the persistence TU
write access to the `g_mresult` global that `mat_ans()` exposes read-only
elsewhere. `HomeScreen::evaluate_input` (`home_screen.cpp`) calls
`save_ans` after any matrix-result commit; `main.cpp` calls `load_ans` at
boot and retries it in the late-init loop (same D14 cold-boot contract as
the named-matrix load — `printf("late-init: matans loaded ...")` on a
delayed success). A `g_ans_loaded` latch (mirrors `MatrixStore::loaded_`)
stops a late-init retry from clobbering an in-session result. Decision
**D39** records the rationale (parity with `[A]..[J]`/scalar `ans`) and the
one-file-per-store mechanism.

**Tests / build**: full host suite green, `test_matrix` unchanged at **369
checks** — no new host-side coverage was added for this feature (the
persistence path is firmware-only, gated behind `platform::Storage`, same
as `MatrixStore`'s own save/load, which is likewise HW-verified rather than
host-tested). Both `build/pico` and `build/pico2` link clean; Pico 1 bss
unchanged at 222,520 bytes. `clang-format` clean.

**HW verification**: cold-boot verified on the Pico 2 (`e5f2a10-dev` plus
this change) — a matrix result set into MatAns survived a physical
power-off/on and was restored from SD on the next boot.

**Doc reconciliation**: the "MatAns is by-design transient, not a bug"
language added by the bugfix session below (and the HW-PENDING Batch 5 row
above) is now superseded — amended in place there rather than rewritten,
since it was accurate when written; `next-session.md`'s forward-looking
MatAns text is updated to describe the new persisted behavior.

Files touched: `src/math/matrices_persist.cpp`, `src/math/matrix.hpp`,
`src/math/mat_expr.{hpp,cpp}`, `src/apps/home_screen.cpp`, `src/main.cpp`.

## 2026-08-02 — bugfix session: SEQ trace float noise + SEQ editor recursive-row color, both HW-verified; stale-doc corrections

Fixed the two minor bugs found during the 2026-07-27 eval (SEQ-mode trace,
sequence editor color swatch), flashed to the Pico 2, and confirmed both
fixed on-device (build `e5f2a10-dev`). Also corrected three stale claims in
`next-session.md` left over from earlier sessions (below). No decision
number consumed — these are bug fixes inside the already-code-complete
Phase 4D, not new design calls.

**Fix 1 — SEQ-mode trace (F4) float noise.** The trace readout
(`GraphScreen::draw_trace`, `src/apps/graph_screen.cpp`) read x/y back from
the pixel-quantized point cache, so sequence values showed float noise
(e.g. `4.9999997`) instead of the exact integers the table (F5) shows for
the same points. Fix: read exact values straight from
`math::seqexpr::value()` instead, with a NaN guard that falls back to the
cached readout if the evaluator isn't primed. Covers **both** seq plot
styles: TIME (`(n, u(n))`) and WEB cobweb vertices (`(u(k-1), u(k))` /
`(u(k), u(k))` — two cache points per step `k`). Notable in-session
discovery: the first cut only handled TIME and looked done on a quick
desk-check, but the actual test board's seq plot style was WEB — which
persists in `GraphState`/PCG5 across the format-version resets that have
happened since, so it silently carried over from whatever it was last set
to. The readout stayed noisy on-device until the WEB branch was added.
Lesson for future seq work: plot style is sticky across sessions/reboots —
test both styles explicitly, don't assume the default.

**Fix 2 — SEQ editor drew every recursive row red.** `SlotEditorScreen`
(`src/apps/slot_editor.{hpp,cpp}`) validated row text by compiling it
against the plain engine to decide white-vs-red; the plain engine can't
resolve `u(n-1)`-style self-references, so *every* recurrence rendered red
("broken") and only explicit forms (computed directly from `n`, no
self-ref) showed white — this was the "color swatch tracks
recursive-vs-explicit form" symptom from the 2026-07-27 eval notes; the
graph itself always plotted correctly regardless of the swatch color. Fix:
added a stateless `math::seqexpr::compiles(const char*)`
(`src/math/seq_expr.{hpp,cpp}`) that runs the same lag-rewrite + engine
compile `begin()` does, but with **no** iterator/compile-state side
effects (compiles into a scratch `SeqState`, frees the handle immediately)
— so the editor can validate a row without disturbing a live sweep. Added
a `SlotEditorScreen::field_valid(int, const char*)` virtual hook (default:
plain-engine compile, i.e. unchanged behavior for Y=/param/polar editors)
and had `render()` call it instead of the old free function directly.
`SeqEditorScreen` (`src/apps/seq_editor.{hpp,cpp}`) overrides the hook to
call `seqexpr::compiles` for the `u/v/w(n)=` expression rows; the
`nMin`/seed rows (re-formatted numerics, not expressions) are always
valid.

**Stale-doc corrections** (already applied to `next-session.md`; recorded
here for the record, not new findings this session): the home-screen
`MatAns` token was listed in an old watch-item as an open Pico 1 gap, but
actually shipped as **4D.14** (`matans` expression token,
`mat_expr.cpp:591`) — corrected in both `next-session.md` and the "Open
design threads" backlog paragraph above. "fnInt shading should follow
curve color" was similarly listed as an open feature request but shipped
as **4D.11** (`function_color_dim(s.slot)`, `graph_screen.cpp:1146`). The
`MatAns` "doesn't survive a power cycle" bug (2026-07-27) and its Pico 2
board-to-board discrepancy (2026-08-02) are reclassified as **by-design**:
`mat_ans()` is a transient global (`g_mresult`, `mat_expr.cpp:27`) never
written to SD, so the Pico 1's empty-after-boot reading is correct and the
Pico 2's "persisted" reading was warm-reset RAM retention, not a source
bug — see the HW-PENDING table's Batch 5 row above, now amended to match.

**Tests**: 12 new checks in `tests/host/test_seq.cpp`
(`test_compiles_validator`) — recursive/lag/cross-ref forms valid, circular
(`u(n)`), malformed lag (`u(n-3)`), unknown-function, and garbage forms
invalid, empty text valid, and confirmation the stateless check doesn't
disturb a live compiled sweep. Full host suite green, `test_seq` now **63
checks** (was 51); no other suite's count changed.

**Build**: both `build/pico` and `build/pico2` rebuilt clean;
`clang-format` clean (no reformatting needed). Pico 1 bss unchanged at
222,520 bytes — no new static state (the validator is a stack-only scratch
compile).

Files touched: `src/apps/graph_screen.cpp`, `src/math/seq_expr.{hpp,cpp}`,
`src/apps/slot_editor.{hpp,cpp}`, `src/apps/seq_editor.{hpp,cpp}`,
`tests/host/test_seq.cpp`.

## 2026-07-27 — on-device eval: 4D Batches 2-4 all PASS — Phase 4D on-device eval backlog now clear

Observations-only test-drive session on the Pico 1 (current Phase 4D build; no
code changes). Ran the full checklist for the three remaining open HW-PENDING
rows: **Batch 2** (complex matrices, 4D.25), **Batch 3** (sequence graphing,
4D.6-8), **Batch 4** (zoom + shading, 4D.9-11). All passed; Batch 3 turned up
two new minor bugs (below). Also re-confirmed the Batch 7 `π` tick-label fix
renders correctly (real glyph, not blank) on this build.

**Batch 2 (complex matrices)**: no findings. Editor a+bi/polar migration,
REAL-mode "Non-real result" guard, `det`/`rref`/`ref`/`[A]^-1`/`rank`/
`transpose`/`augment`/`[A]^2`, scalar `i*[B]` multiplication, mixed-matrix
add, element read, complex scalar store, and power-cycle persistence all
checked out. (A `ref([A])` result that looked wrong mid-session was a
data-entry mistake on the interviewer's side, not a device bug.)

**Batch 3 (sequence graphing)**: overall pass — MODE cycling, basic ramp,
Fibonacci table, cross-referenced sequences, window/ZoomFit, WEB-mode cobweb
convergence, bad-form error cases, F6 CALC no-op all confirmed — but two new
bugs, neither root-caused or fixed yet:

1. **SEQ-mode trace doesn't snap to exact values.** F4 trace on a sequence
   (e.g. the basic ramp `u(n)=u(n-1)+1`) shows x/y with float noise instead
   of the exact integers the F5 table shows for the same points.
2. **Sequence editor color swatch tracks recursive-vs-explicit form, not the
   assigned plot color.** In the sequence editor list, a recursive definition
   (references `u(n-1)`/`u(n-2)`) always shows its swatch red; an explicit
   one (computed directly from `n`, no self-reference) always shows white —
   regardless of the color actually assigned. The graph itself still plots
   in the correct color either way.

**Batch 5 (data & catalog glue, spot-checked in passing)**: one bug found —
`MatAns` does not survive a power cycle, unlike named matrix variables
(`[A]` etc.), which Batch 2 confirmed persist correctly.

**Batch 4 (zoom + shading)**: no findings. ZDecimal, ZSquare, ZBox
(crosshair/rubber-band/Alt-move/ESC-cancel), per-function shade toggle with
persistence, two-curve `H` band shading, and fnInt shaded-region color all
checked out.

Two UI-friction feature requests were also raised (not bugs, no fix yet):
matrix results with many decimal places are hard to read (cap displayed
digits?); multi-character constant names are hard to read in the constants
picker (flagged "kiv" for future design thought). Two previously-logged open
items were re-checked and remain unchanged (not new): 2-Var stats `Sx`/`Sy`
still not subscripted; the `const` screen's numeric-value/description text
overlap.

Full verbatim report: `docs/notes/testdrive-2026-07-27-observations.md`
(committed `a8fed7b`).

**Net effect on the Phase 4D on-device eval backlog**: with Batches 2-4
cleared today (joining Batch 1 and Batches 5-9, all cleared 2026-07-26), **all
nine D38 batches are now hardware-verified on the Pico 1** — see the updated
table rows above. Phase 4D itself isn't closed yet: the close-out follow-ons
(F-evaluator check per D37, idea H revisit, `ti-parity.md` + README status
update) are still outstanding — see `next-session.md`.

## 2026-07-26 — eval fix: diag-screen phase label was stale ("Phase 4C")

Second eval observation: the diag screen still said "Phase 4C". The phase
can't be derived from git like the hash/dev suffix, so it's now a single
source of truth next to the build-id block: `set(PICOCALC_PHASE "4D")` in
CMakeLists.txt, injected as a define and printed as "Phase %s [%s]" in
main.cpp. The session-wrapup agent's README status pass now also bumps it
when a phase/sub-phase goes code-complete, so it shouldn't drift again.

## 2026-07-26 — eval fix: `π` tick labels were blank (small font had no `π` glyph)

First Batch 7 eval observation: ZTrig tick labels showed `/2` instead of
`π/2`. Root cause: tick labels draw with `gfx::small_font()` (Spleen 5x8,
ASCII 32..126 only) but `kGlyphPi` is slot 127 — one past the end, so
`draw_char` silently drew nothing. The 8x16 mathglyphs pipeline never
covered the small font ("`π` has always been 8x16-only" per gen-fonts.sh).

Fix (two rounds, same day): first a hand-drawn 5x8 `π` via `--extra`; then
reworked per developer preference to a **copied glyph** like the 8x16
fonts use — new `bdf_to_utft.py --donor FILE` (fallback BDF for --map
codepoints the primary lacks, cell size must match) sourcing `π` (U+03C0)
from Markus Kuhn's public-domain X11 fixed 5x8, vendored at
`drivers/ucs-fixed/5x8.bdf` (vendored, not fetched, so the default-font
regen stays offline; both fonts are 5x8/ascent-7 so it bakes unshifted).
gen-fonts.sh 5x8 line: `--last 127 --map 127:960 --donor ...`; the
hand-drawn mathglyphs-5x8.txt is gone. spleen5x8.h regenerated (8x16
byte-identical). Host suite + lint green; flashed to the Pico 1, boot
verified. Re-check the `π` ticks in the Batch 7 eval row with this build.

## 2026-07-26 — 4D Batch 9 shipped: device polish (4D.19-20) — **Phase 4D CODE-COMPLETE**

Ninth and final D38 batch, same day. **All of Phase 4D is now
code-complete** (25 tasks across 9 batches; on-device evals pending —
see the HW-PENDING table, Batches 2-9). Host suite green (15 binaries,
1740 checks); lint + format clean; both boards build; **flashed to the
Pico 1** and boot-verified. Pico 1 bss **222,520** (+36).

1. **Soft-sleep APD (4D.19)**: new `platform/power.{hpp,cpp}` —
   inactivity timer fed by the main loop's key drain
   (`power::note_key`), timeout dims LCD + keyboard backlights to 0;
   any key wakes and is **swallowed** (the wake key must not type).
   No deep sleep in v1 (core-1 display service + tinyusb risk, D38);
   DISPOFF also deferred — backlight-only sleep. **All STM32 writes go
   through a paced queue in `power::tick()`**: one register write per
   main-loop pass, `≥250 ms` apart, only while `Keyboard::bus_idle()` —
   the battery_poll discipline (a wedged STM32 needs a physical power
   cycle).
2. **Brightness settings (4D.20)**: new `apps/settings_screen` (typed
   `settings`/`setup`): LCD brightness (STM32 reg 0x05, the Phase-1
   verified path), keyboard backlight (vendored `set_kbd_backlight`,
   reg 0x0A — first use), APD timeout OFF/1/2/5/10/30 min. Every change
   applies through the paced queue and persists.
3. **Persistence**: `/picocalc/settings.dat`, magic **PCS1** (lcd, kbd,
   apd). A missing/old file keeps the STM32's own boot defaults
   untouched (no surprise brightness jump on first boot); load hooks
   boot + the D14 late-init retry (`late-init: settings loaded`).

Phase 4D closing follow-ups (per the D38 plan): the F-evaluator
follow-on check (D37) and the idea-H (polymorphic variables) revisit
are now due; Phase 5 (CAS) follows per D32/D33.

## 2026-07-26 — 4D Batch 8 shipped: matrix eigenvectors (4D.23)

Eighth D38 batch, same day. Host suite green — 15 binaries, **1740
checks** (test_matrix 339→369); lint + format clean; both boards build;
**flashed to the Pico 1** and boot-verified. Pico 1 bss **222,484**
(unchanged).

`matops::eigenvectors` (D38/P4-13): real eigenvalues from the existing
QR core, then per eigenvalue the **rref nullspace of `A − λI`** — a
looser 1e-8-relative pivot epsilon absorbs the QR error in `λ`
(`rref_t` now takes the epsilon; `rref()` passes its usual
1e-12-relative one). Exactly one free column expected; unit-normalized
with a deterministic sign (largest-magnitude component positive),
columns in the eigenvalues' descending order. **Distinct real spectra
only**: repeated eigenvalues error "No unique eigenvector" (whole
eigenspace or defective — either way no canonical answer), complex
pairs error "Complex eigenvalues", complex matrices "Non-real matrix"
(D36/D37). Exposed as composable `eigenvec([A])` in matexpr + catalog.
Tests: diagonal/symmetric known vectors, a `3×3` verified via `A·v = λ·v`,
Jordan-block + identity + rotation refusals, matexpr composition.

## 2026-07-26 — 4D Batch 7 shipped: display & formatting (4D.1-5)

Seventh D38 batch, same day. Host suite green — 15 binaries, **1709
checks** (test_math 204→221, test_layout 46→47); lint + format clean;
both boards build; **flashed to the Pico 1** and boot-verified. Pico 1
bss **222,484** (unchanged — all flash/text). All five font headers
regenerated (slot 141 added).

1. **ENG display mode (4D.1)**: `DisplayMode::kEng` — exponent snapped
   to multiples of 3, mantissa in [1,1000) via log10 with edge
   renormalization; MODE Display row cycles 4 modes. Persists through
   the existing GraphState display field (same width, no PCG bump).
2. **▶Frac (4D.2)**: new `math/frac.{hpp,cpp}` — bounded
   continued-fraction `decimal_to_fraction` (`den ≤ 10000`, ~1e-9
   relative tolerance so irrationals refuse), `format_fraction`,
   `pi_multiple`. Home-screen `>frac` postfix evaluates the scalar and
   shows `p/q` (decimal fallback when no tight fraction); `>dec`
   strips to the default display. Ans commits as usual.
3. **`π` tick labels (4D.3)**: `tick_label` detects small rational
   multiples of `π` (`|p| ≤ 12`, `q ≤ 6`) and renders `π/2`-style labels
   with the real `π` glyph — ZTrig's grid finally reads properly
   (the 2026-07-18 KIV).
4. **Subscript-x glyph (4D.4)**: slot 141 (U+2093) baked into all five
   fonts — hand-drawn for Spleen (mathglyphs-8x16.txt), Unifont-sourced
   for Terminus/Unifont, TTF-rendered for JuliaMono/Iosevka; all gen
   scripts updated to `--last 141` and **all five headers regenerated**
   (the four non-Spleen scripts fetch their font sources).
   `gfx::kGlyphSubX`; the stats 1-Var output now shows `Sₓ`/`σₓ` (2-Var
   keeps plain x/y pairs — Unicode has no subscript-y). The optional
   `NodeType::kSubscript` pretty-math node stays future work.
5. **Fraction centering (4D.5)**: `make_fraction` now places the bar
   half a char above the node baseline, so it centers on the midline of
   baseline-aligned text siblings instead of sitting on the text's
   bottom row (the whole stack hung too low). HBox ascent/descent
   bookkeeping absorbs the raised baseline; test_layout locks it.

## 2026-07-26 — 4D Batch 6 shipped: named lists (4D.13, P4-10 full integration)

Sixth D38 batch, same day. Host suite green — 15 binaries, **1691
checks** (test_lists 211→239); lint + format clean; both boards build;
**flashed to the Pico 1** and boot-verified. Pico 1 bss **222,484**
(+2,052 — the 20-slot registry, its persist index, editor state),
~48 KB headroom.

1. **Registry** (`math/named_lists.{hpp,cpp}`): up to 20 named lists
   (2-5 chars, lowercase letter-first; `valid_name` rejects catalog
   functions, constants, reserved identifiers — `ans`, `matans`, lift
   operand names, seq lag placeholders — and the `l<digit>` namespace).
   Slots are Arrays (complex dtype rides the 4D.24 tier); unified
   **refs** (0-5 = l1-l6, 6+k = named slot k) via `list_by_ref` /
   `list_ref_name`.
2. **Expression integration** (`list_expr.cpp`): named tokens ride the
   existing operand-extraction seam (a named token extracts into a lift
   operand slot like a brace literal — the whole lift/complex-lift
   machinery works unchanged, `≤4` list terms per expression as before);
   bare recall, reductions, dot/cross/norm, in-place sorts all resolve
   named refs; **store-to-name creates the list at commit time**
   (`{1,2}->costs`; deferred so a failing expression leaves no stray),
   full registry errors "Too many named lists".
   `Result` gains `lists_mask` (every ref written) + `names_modified` —
   which also **fixes a D35 bug**: plain `sort_asc(l1)` set
   `lists_modified` with `stored_list = -1`, so the home screen called
   `lists().save(storage, -1)` — an out-of-bounds `lists_[-1]` read
   writing a garbage file, and the actual sort never persisted.
3. **List editor**: columns extend past l1-l6 into the named lists
   (headers show names); Alt+N/Alt+R/Alt+X create/rename/delete with a
   name prompt on the entry line; saves route by ref.
4. **Stats + plots**: stats List/X/Y/Freq selection cycles named lists
   (labels + result headers show names); `StatPlotConfig.x_list/y_list`
   now store refs (uint8 values 6+ = named — no GraphState layout
   change, so **no PCG bump**; stale refs render empty, out-of-range
   clamps); `stat_plot::list_of` resolves refs.
5. **Persistence** (`named_lists_persist.cpp`): `/picocalc/listdir.dat`
   index (magic **PCN1**: used flags + names) + `/picocalc/nlist<idx>.dat`
   per slot (PCL2-shaped header, complex payloads supported); files are
   keyed by slot so renames only rewrite the index; boot + late-init
   retry hooks in main.cpp (`late-init: named lists loaded`).
6. Help gains a NAMED LISTS section; matexpr's list interop
   (`->lk` targets, list2mat/mat2list) stays l1-l6-only in v1.

## 2026-07-26 — 4D Batch 5 shipped: data & catalog glue (4D.12/14/17/18/22 + MatAns)

Fifth D38 batch, same day. Host suite green — **15 binaries** (new
`test_units`, 32 checks), **1635 checks** (test_matrix 306→339,
test_lists 196→211, test_math 198→204 via the catalog rows); lint +
format clean; both boards build; **flashed to the Pico 1** and
boot-verified. Pico 1 bss **220,432** (+1,060 — const picker, matexpr
literal scratch, listexpr vector temps), ~50 KB headroom.

1. **Matrix literals + MatAns (4D.14 + D38 scope add)**: matexpr parses
   `[[1,2][3,4]]` (rows of full scalar expressions, ragged rows error,
   complex elements make a complex matrix, 64-element cap) into an
   expression temp, and `matans` as a typed token for the last matrix
   result — both compose (`2*matans`, `det([[...]])`, stores). The
   dispatch gate widened accordingly (`[[`, `matans`, the new calls).
2. **List↔matrix bridge (4D.12)**: `list2mat(l1,...)` packs lists into
   matrix columns (zero-pads to the longest; composes as a matrix
   value), `mat2list([A], l1, ...)` unpacks columns into list targets
   (whole-expression, side-effecting; new `Result.lists_mask` tells the
   home screen which lists to persist; "Done (n lists)" text result).
3. **Vector ops (4D.22)**: listexpr whole-expression `dot(A,B)`,
   `cross(A,B)` (3-element, storable list result), `norm(A)` over any
   list-valued expressions (real-only v1, "Non-real list"); matexpr
   `norm([A])` = Frobenius via new `matops::norm_f` (complex OK — the
   norm is real). Dispatch keeps them apart: `norm([A])` hits matexpr,
   `norm(l1)` falls through to listexpr.
4. **Scientific constants (4D.17)**: 16-entry `ConstDescriptor` table
   in the catalog TU (CODATA values; multi-char names — `clight`,
   `navo`, `boltz`, `qe`, `eps0`, … — so a-z user variables can't be
   shadowed), engine-bound as TE_VARIABLEs in `build_lookup`
   (kLookupCount grew by kMaxConstants); new `apps/const_screen`
   picker (typed `const`) that inserts the identifier into the home
   input via the new `HomeScreen::insert_text`.
5. **Unit conversions (4D.18, D38: typed only)**: new `math/units.*` —
   ~60-unit table across 11 families (length/mass/time/speed/area/
   volume/temp/energy/power/pressure/force, offset-aware temperature),
   `convert(value, from, to)` with optional quotes and case-insensitive
   unit names, spliced to a numeric literal pre-engine
   (`unitexpr::substitute`, solveexpr's pattern) so it composes and
   stores like any literal.
6. Catalog gains 6 help-only rows (dot/cross/norm/convert/list2mat/
   mat2list; 68 of 72 entries used). New `tests/host/test_units.cpp`.

## 2026-07-26 — 4D Batch 4 shipped: zoom presets + shading (4D.9-11)

Fourth D38 batch, same day. Host suite green (14 binaries, 1429 checks
— no new host-testable math; zoom/shading is view-layer); lint + format
clean; both boards build; **flashed to the Pico 1** and boot-verified.
Pico 1 bss **219,372** (+40 — the ZBox/shade session members). No
persistence bump: shade_mode[7] was reserved in Batch 3's PCG6 (D38).

1. **ZDecimal/ZSquare (4D.10)**: `zoom_decimal(w,h)` (0.1 units/pixel,
   origin-centered, matched to Viewport's x-over-width-1 / y-over-height
   mapping) and `zoom_square(w,h)` (y refit about its center so units
   are square) in graph_model; graph keys 'D'/'Q', pane-aware.
2. **ZBox (4D.9)**: `ZBoxSession` on GraphScreen (AnalysisSession-shaped
   modal state): free 2-D crosshair (arrows, Alt = 10 px), first ENTER
   commits corner 1 (rubber-band rect), second ENTER maps both corners
   through the viewport into the window (min 4 px box, inversion-proof);
   ESC cancels; prompt rides the readout strip. Pure state — render only
   draws (§8).
3. **Inequality shading (4D.11)**: per-Y-slot `shade_mode` (0/above/
   below) persisted in the reserved PCG6 fields; cycled with **'S' in
   the Y= editor** (new SlotEditorScreen `field_key`/`field_marker`/
   `softkey_text` hooks; '^'/'v' marker by the checkbox). `draw_shades`
   column-fills from the plot_y_ cache beneath the curves in the slot's
   dimmed palette color (`function_color_dim`, new ~40% palette).
4. **Shade(lower,upper) (4D.11)**: 'H' on the graph starts a two-pick
   flow (UP/DOWN cycles active curves — candidate drawn thick via the
   existing PlotStyle.thick — ENTER commits each); the band between the
   two column caches fills in the lower curve's dim color; transient
   (TI ClrDraw-style), 'H' toggles off, mode switch drops it.
5. **fnInt shading in curve color** (scope add, D38): the CALC-integral
   fill uses `function_color_dim(slot)` instead of fixed blue.
6. Slot-editor label buffer widened 8→12 (the seq editor's "u(nMin)="
   label was silently truncated — caught during this batch, Batch 3
   bugfix). Help gains the D/Q/B/H/'S' rows.

## 2026-07-26 — 4D Batch 3 shipped: sequence graphing (4D.6-8), PCG6

Third D38 batch, same day. Host suite green across **14 binaries** (new
`test_seq`, 51 checks — **1429 total**); lint + format clean; both
boards build; **flashed to the Pico 1** and boot-verified over serial.
Pico 1 bss **219,332** (+1,176 over Batch 2 — SeqFunctions in
GraphState, doubled by the persistence image mirror), ~51 KB headroom.

1. **`math::seqexpr`** (new `math/seq_expr.{hpp,cpp}`): u/v/w
   recurrences per D38/P4-12 — full cross-reference at n-1/n-2 lags.
   Lag references can't ride tinyexpr, so `begin()` **rewrites**
   `u(n-1)` → placeholder variables (`u1`…`w2`) bound to memo storage
   via the existing `Engine::compile_with` extras seam, and compiles
   each sequence once (textual/seed/nMin match = no-op, so per-row
   table calls stay cheap). `value(s, n)` advances **all three
   sequences in lockstep** from nMin with a rolling two-deep memo —
   forward sweeps are O(1)/step, backward jumps restart from nMin,
   `kMaxN = 10000` bounds the iteration (§9). Seeds: seed1 = u(nMin);
   seed2 = u(nMin+1), consumed only by (n-2)-referencing sequences;
   no-lag expressions evaluate directly at any n. Malformed refs
   (`u(n)` circular, `u(n-3)`, `u(3)`) fail compile → slot undefined.
   The engine's `n` variable is the sweep slot (complex-check skipped,
   callers save/restore like x/t/theta).
2. **Graph integration** (4D.7): `Mode::kSeq` + descriptor;
   `graph/seq_points.{hpp,cpp}` (SeqSource time-series PointSource +
   `make_seq_def`); GraphScreen `recompute_seq` fills the existing
   parameter-step point caches (time series), and **web/cobweb mode**
   reuses the (free in seq mode) function-mode column cache for the map
   curve f(x), the point cache for the cobweb stair, and draws the y=x
   diagonal from viewport math — all strip-safe (§8: render reads
   caches only). Web mode requires a pure own-lag-1 recurrence
   (`lag1_only`); others skip. Trace rides the caches (`u  n=…` readout;
   web points pair up per step); ZoomFit sweeps the time series; **F6
   CALC is blocked in seq mode** (continuous-curve constructs, v1).
3. **Editor + screens** (4D.8): `apps/seq_editor.{hpp,cpp}`
   (SlotEditorScreen subclass: nMin row, per-seq expr row with checkbox
   + seed row accepting `1` or `{1,2}`); WINDOW gains
   nMin/nMax/PlotStart/PlotStep rows in seq mode (10 rows, tightened
   row height); MODE Graph-mode cycles 4 modes + new **"Seq plot"
   TIME/WEB row**; table shows an integer-n column (`n` label, u/v/w
   value columns, non-integer rows NaN; the memo makes a top-to-bottom
   row sweep incremental); nav routes F1 to the seq editor; help
   updated.
4. **Persistence: PCG5→PCG6** — GraphState gains `SeqFunctions` (exprs,
   enables, two seeds), the n-range quartet, `seq_style`, **plus the
   reserved Batch 4 shading fields** (`shade_mode[7]` + 8 spare bytes)
   so zoom/shading lands without a second reset (D38). One-time
   graph-state reset on first boot, established precedent.
5. **Tests**: new `tests/host/test_seq.cpp` (51 checks: ramp/geometric/
   Fibonacci-lag-2/cross-ref/mutual/three-seq, explicit formulas, bad
   forms, nMin offsets, kMaxN cap, memo-across-begin, refresh() picking
   up variable edits, web eligibility + map_value). `test_graph` link
   list gains seq_expr/seq_points (table_model dependency).

## 2026-07-26 — 4D Batch 2 shipped: complex matrices (4D.25)

Second D38 batch, same day. Host suite green across all 12 binaries —
**1378 checks** (test_matrix 233→306); lint + format clean; both boards
build; **flashed to the Pico 1** and boot-verified over serial (temp +
psram-bulk heartbeats healthy). Pico 1 bss **218,156** (+4,824 over
Batch 1's 213,332 — exactly the union row-buffer widening below), ~52 KB
headroom; D28 watch continues.

1. **`matops` generalized to Complex** (`src/math/matrix.cpp` rewrite):
   the row-streaming kernels are now templated over an element-type
   policy (`RealOps`/`CplxOps`) — det/inverse/rref/ref/rank/add/sub/
   mul/scalar_mul/transpose/augment/reshape/power/copy all take both
   dtypes; pivoting compares **moduli**; mixed real/complex operands
   promote to a complex result (`CplxOps::read` widens real rows
   back-to-front in place). The three 200-elem row buffers became a
   `calc_t`/`Complex` **union** (one buffer set serves both tiers;
   +4.8 KB bss instead of +9.6). Output temps retype per expression
   (`retype()` — recycled `g_temp`s may carry a stale dtype).
   `determinant` gained a Complex overload (the calc_t entry point now
   errors **"Non-real matrix"** on complex input, D37); `scalar_mul`
   gained a `Complex k` overload; new `matops::make_complex(Array&)`
   (2-D in-place dtype migration, mirrors `listops::make_complex`).
   `eigen_core` **stays real-input** and errors "Non-real matrix" (D37).
2. **matexpr scalars ride Complex** (`src/math/mat_expr.cpp`): the
   parser's scalar `Value` is now a `Complex`; scalar spans fall back to
   `complexexpr::evaluate` when `eval_field` refuses (`i`, `2i`
   shorthand — the digit scanner folds a trailing `i` — and
   complex-valued variables); `det`/element access return complex
   scalars; `^` uses `c_pow` off the real fast path; complex scalar
   results commit **complex Ans/var stores** (`Result.scalar_complex` +
   `cvalue`, mirroring listexpr's Batch 1 shape; home screen formats
   via `format_complex`). REAL-mode gating is strict (Batch 1 rule): a
   complex `[X]` operand errors "Non-real result" at the token, and a
   complex result (e.g. `i*[B]` over a real `[B]`) errors at commit.
   `format_matrix` formats complex elements mode-aware.
3. **Matrix editor complex entry/display** (`src/apps/matrix_editor.cpp`):
   cell entry falls back to `complexexpr` exactly like the list editor
   (REAL mode → "Non-real result"; complex value → `make_complex`
   migration with a "Complex max 5000 cells" cap message); cells render
   short mode-aware complex forms (`format_cell_c`, same 11-char
   fallback shape as the list editor); the entry line shows the full
   `format_complex` form (`cur_val_` widened 24→48); F8 clear reverts
   the slot to the real dtype.
4. **Persistence** (`src/math/matrices_persist.cpp`): complex payloads
   under the unchanged **PCM2** header (the dtype byte was already
   there) — 16 B/elem chunks through the same 2 KB buffer
   (`kChunkComplex = 128`), complex load requires PSRAM (late-init
   retry, D14) and caps at `kMaxComplexElements`; older firmware treats
   a complex image as corrupt and skips it (established precedent).
5. **Tests**: `test_matrix` +73 checks (complex det/inverse round-trip
   `A*A^-1=I`/rref/rank/power/transpose/augment/mixed promotion/
   make_complex/reshape-dtype/identity-retype; matexpr complex layer
   incl. REAL-mode gates, dtype-preserving stores, complex Ans, format
   glyph). `scripts/host-tests.sh`: test_matrix links complex_expr.cpp.

No persistence-format bump needed this batch (PCM2 already carried
dtype). HW-PENDING row added (checklist above in the table).

## 2026-07-26 — Phase 4D STARTED: D38 batch plan; Batch 1 shipped — complex variables/Ans (4D.15) + complex lists (4D.24)

Phase 4D implementation begins. Both boards build; lint + format clean
(including two pre-existing lint failures fixed, block 4 below); host suite
green across all 12 binaries — **1305 checks** (test_lists 134→196,
test_complex_expr 44→74). Pico 1 flashed and boot-verified over serial
(`psram-bulk: OK`, battery + temp heartbeats, no crashes). Flash-path note:
the BOOTSEL-volume `cp` failed with "Permission denied" this time (a new
failure mode vs. the old xattr complaint), so `picotool load -f` remains the
reliable path; also, `picotool info` **segfaults** in picotool v2.3.0 —
`load`/`reboot` work fine, just don't lean on `info`.

**1. Phase 4D planning pass (D38).** A full plan for 4D was drawn up
(code exploration of engine/storage, the graph subsystem, and the
render/platform HAL) and the developer resolved every remaining open
question — recorded as **`decisions.md` D38** (full detail there).
Highlights: **4D.16 (xyLine/normprob plots) discovered ALREADY SHIPPED**
in Phase 3D (Session 15, D27) and closed with zero work; 4D.21 (build-id
diag label) closed — shipped 2026-07-25 (`f444db9`); **P4-12** = full
u/v/w + cross-reference in v1; **P4-10** = named user lists, full
integration (4D.13 re-estimated 4 → ~15 h); **P4-13** = rref-nullspace of
`(A−λI)`; units = typed `convert()` only; APD = soft-sleep v1 +
`/picocalc/settings.dat` (magic PCS1); two scope adds accepted
(home-screen `MatAns` token → 4D.14, fnInt shading in the curve's color →
4D.11); **sequencing = risk-first batches** (complex storage → complex
matrices → sequence graphing → zoom/shading → catalog glue → named lists
→ display/formatting → eigenvectors → device polish).
`phase4-spec.md` §7.3/§8/§11 and the summary table updated accordingly
(4D subtotal ~165 h, Phase 4 total ~300 h).

**2. Batch 1, first half: 4D.15 complex Variables/Ans.**
- `Variables` widened with a parallel `imag[28]` array (`engine.hpp`);
  `vars[]` stays the flat real view because tinyexpr binds raw slot
  addresses. New helpers `is_complex`/`set_real`/`set_complex`.
- New `math::refs_complex_var(expr, skip_slot)` (`engine.cpp`) detects
  references to complex-valued slots (`a`-`z`/`ans`/`theta` tokens).
- **Real-only consumers now ERROR, never truncate** (P4-11/D37):
  `Engine::eval_internal` ("Non-real variable"), `eval_field` (checks
  before rebinding x), and `compile`/`compile_with` — which grew a
  **`sweep_slot` param** excluding the caller's sweep variable, so a stale
  complex `x` can't block graphing `Y1=sin(x)`; `Engine::kNoComplexCheck`
  serves the slot editors' syntax-validity-only compiles. All
  graph/table/solver/seq compile sites pass their sweep slot.
- `complexexpr` resolves complex-valued variables itself
  (`parse_scalar_span` intercepts bare var tokens; opaque spans like
  `fac(a)` give a pointed "Non-real variable" error). The 4C "Complex
  results can't be stored" restriction is **removed** — `2i->a` now
  stores.
- `home_screen`: dispatch forces the complex path on `refs_complex_var`;
  complex Ans/store commit via `set_complex`; complex store display
  `3+2i→a`; REAL mode gives "Non-real result".
- Real writes clear the imag part everywhere (engine evaluate, `mat_expr`
  scalar store, `solver_screen`, graph trace/analysis stores);
  `evaluate_at` saves/restores both parts.
- **`variables.dat` format bump: new magic PCV1** (header + vars + imag,
  `home_screen.cpp`). The old raw 224-byte file is ignored → **one-time
  variables reset on first boot** under this firmware (expected,
  precedented — same "old files ignored" pattern as PCL2/PCM2).

**3. Batch 1, second half: 4D.24 complex lists.**
- `Dtype::kComplex` (interleaved re/im, 16 B/elem); complex arrays are
  **PSRAM-only regardless of size** (D37) and cap at **5000 elements**
  (`kMaxComplexElements`) so one 80 KB region holds a full array. `Array`
  gained `cget`/`cset`/`read_range_c`/`write_range_c`/`set_dtype`
  (empty-only retype); real accessors return NaN / no-op on complex
  arrays (loud failure per D37); byte-based zero-fill.
- `listexpr`: complex brace literals (`{1+i, 2-i}`); a narrow **complex
  vector lift** (v1 scope exactly per D37: `+`/`−` of terms, scalar `*`
  and `/`, one list per term; everything else gives pointed errors like
  "Complex lists support only +, -, scalar * and /"); `sum`/`mean` of a
  complex list supported **standalone only** (new
  `Result::scalar_complex`/`cvalue`; home_screen commits complex Ans);
  `stdev`/`median`/`prod`/`sort`/`cumsum`/`delta` error "Non-real list";
  complex list results error "Non-real result" in REAL Number mode
  **before** any store; `format_list` formats complex elements via
  `format_complex`.
- `listops`: dtype-aware copy; `csum`; `copy_complex`; `make_complex`
  (in-place real→complex migration); dtype guards on
  sum/prod/sort/cumsum/delta; `seq` retypes its output real.
- List editor: complex cells display (`format_complex` with a short
  fallback); entering a complex value into a real list migrates it via
  `make_complex` (REAL mode rejects); delete-row handles complex; sort
  gives "Non-real list"; F8 clear reverts the list to the real tier.
- Stats `one_var`/`two_var`/regressions error "Non-real list" on complex
  input; stat plots skip complex lists (the slot renders empty).
- **Lists persistence: PCL2 header unchanged** — the dtype byte was
  already there; complex payloads (16 B/elem) now save/load. Old firmware
  treats a complex list file as corrupt (graceful skip).
- `scripts/host-tests.sh`: test_lists now links `complex_expr.cpp`.

**4. Two PRE-EXISTING lint failures fixed** (HEAD from 2026-07-25 didn't
pass `./scripts/lint.sh`): the `framebuffer.cpp` int-to-ptr cast in
`display_service_main` (NOLINT with rationale — the inter-core FIFO is a
32-bit mailbox by design) and a dead store in `main.cpp` diag rendering.

**5. Pico 1 state.** Flashed with this build: bss **213,332** bytes
(+1,148 over 212,184 — the imag array + PCV1 image + editor scratch;
~57 KB headroom), boots healthy (psram-bulk OK, battery + temp
heartbeats, idle die temp 28-31 C). **Expected one-time variables reset
(PCV1)** on first boot; lists/matrices/graphstate formats unchanged
(PCL2/PCM2/PCG5). Batch 1's hands-on eval is queued in the HW-PENDING
table above and `next-session.md`.

Known limitations / deferred (all per the D37/D38 v1 scope, not
oversights): the complex vector lift covers only `+`/`−`/scalar `*`,`/`;
`sum`/`mean` on complex lists are standalone-only; stat plots skip complex
lists rather than plotting real parts; `eigen_core` stays real-input;
complex arrays always pay the PSRAM tier and cap at 5000 elements.
**Next per the D38 batch plan: Batch 2 — complex matrices (4D.25)**,
~22 h est: generalize `matops` (det/inverse/rref/ref/rank/augment/
reshape/identity/power/transpose/solve_linear) to `Complex` via the
static-row-buffer kernels; magnitude-based pivoting; matrix editor
complex entry/display reusing 4D.24's storage tier.

**Addendum (same day, after `c0d7321`): Batch 1 eval PASSED; polar-mode
display fix.** The developer ran the full Batch 1 checklist on the
Pico 1 — all passed (HW-PENDING row cleared above). One observation:
complex display in the list editor was weird under **polar** number
mode — complex elements showed a+bi form while real-valued elements
showed `r∠0`. Two root causes, both fixed:
- `math::format_complex` only short-circuited real values in the
  rectangular branch, so the polar branch rendered a plain `5` as
  `5∠0`. The `is_real()` early-return now precedes the mode branch —
  a real value displays as a plain number in every mode.
- The list editor's 11-char cell fallback (`format_cell_c`) was
  hardcoded to a short a+bi form, and polar strings almost always
  overflow 11 chars — so polar-mode complex cells nearly always
  regressed to a+bi. The fallback is now mode-aware
  (`%.3g∠%.3g`, degree-aware theta via `math::fn::deg`).
New host regression check ("polar mode real value stays plain",
test_complex_expr 75/75). Host suite 12/12 green, lint clean, both
boards rebuilt, Pico 1 reflashed — **developer confirmed the display
now works as intended.** Also (harness only, no firmware impact): the
three `.claude/agents/*.md` definitions pinned to `model: sonnet` now
pin `model: claude-sonnet-5` — the bare alias resolved to
claude-sonnet-4-5, unavailable on this foundry deployment (note: the
deployment currently rejects sonnet-5 too, so those agents error until
it's enabled; the pin is forward-correct).

## 2026-07-25 — Bugfix session: `!` factorial on the complex path fixed; D10 stall isolated to the multicore FIFO (DMA cleared)

Bug-fixing session on the Pico 1 (connected throughout, flashed via
`picotool load -f` — the `cp` xattr complaint recurred and aborted the
BOOTSEL-volume copy, so picotool was the reliable path all session).

**1. `!` factorial bug FIXED (the last open Pico 1 finding from 3D.14).**
Root cause (root-caused 2026-07-22 by code scan, worklog that date):
`math::complexexpr::evaluate` has no postfix-`!` rule of its own, and
`math::engine`'s `!`→`fac()` rewrite lived in an anonymous-namespace
`preprocess()` it couldn't reach — so `5!` failed as a syntax error
whenever input routed through the complex path (any non-REAL Number mode,
or an `i`-bearing expression). Note `fac(5)` already worked there (it
falls through `parse_scalar_span`→`eval_field`), only the postfix form
broke. **Fix**: exposed `math::preprocess_factorial()` (a thin public
wrapper over the existing anonymous `preprocess`) in `engine.hpp`, and
called it in `complexexpr::evaluate` on the trimmed body before parsing;
`fac()` itself still resolves through `eval_field`'s real engine like any
other scalar span. Added 4 host checks to `test_complex_expr`
(`5!`→120, `3!+2`→8, `(2+1)!`→6, `2*4!`→48) — all green (host suite
54/54). **HW-verified**: `5!`→120 and `4!`→24 on the Pico 1 in complex
mode. bss unchanged at 201896 (no new static data).

**2. D10 dual-core stall — DIAGNOSED: it was never the DMA, it's the
multicore FIFO handshake.** Item 1b from `next-session.md`, the queued
first step ("diagnose the FIFO stall — timing/handshake bug vs. real HW
constraint — before rebuilding"). Hypothesis going in: the D10
(2026-07-10) "core-1 FIFO stall on frame 1" was really a **DMA-to-SPI
hang** misattributed to the FIFO, because the dead core-1 service's job
handler called `push_rect_dma` (the DMA path, which has *never* run on
hardware — the shipped blocking path uses `spi_write_fast`), and if that
DMA never completed the service never acked, so core 0 blocked on
`drain_acks()` forever — indistinguishable from a FIFO stall. The same
D10 session had also found the vendored *bulk-PSRAM DMA* hung, making a
shared DMA fault plausible. **Test**: routed strip-mode pushes through
`push_rect_dma` synchronously on core 0 (no multicore), with per-render
timing prints, flashed, observed. **Result: DMA-to-SPI is healthy.** The
home screen renders correctly via DMA; full-frame ~160-172 ms (20 strips),
partial band ~15 ms. Confirmed on **warm reboot** *and* a **genuine cold
power-on** (correct home screen at frame 1 + live `dma-push:` heartbeat
while rails settle) — so the display DMA has **no** dependency on the
D14 PSRAM/SD rail settle: it sources pixels from the SRAM `strip_buf`,
on its own `dma_claim_unused_channel` channel, on the SPI peripheral —
nothing to do with the PSRAM QSPI/PIO or the D10 bulk-PSRAM-PIO fix.
Bonus: DMA (~160 ms) beats the blocking path (~200 ms, D10) even without
dual-core, since chunk conversion overlaps transfer.
**Conclusion**: the D10 stall lives in the **multicore FIFO handshake**,
not DMA — which de-risks reviving D10's compute/core-0 + DMA-push/core-1
display pipeline (the highest-value dual-core target per the 2026-07-24
scoping: SPI push dominates compute, so the win is freeing core 0 during
the ~160 ms push, not a single-frame latency cut). The diagnostic was a
temporary `framebuffer.cpp` edit, fully reverted; the Pico 1 is back on
the clean production build (blocking `push_rect`, boots healthy, `psram-bulk:
OK` + battery heartbeats).

**3. D10 ROOT-CAUSED AND FIXED (same session): XIP flash contention, not
the FIFO.** Continued the diagnosis by rebuilding the core-1 service
incrementally with instrumentation (a timeout-guarded one-shot run from
the main loop so it lands after USB enumeration and can't wedge the
device):
- **Step 1 — raw FIFO echo** (core 1 pops a value, pushes it back +100):
  **works flawlessly**, round-trips in a few us with USB connected. So the
  multicore FIFO handshake was *never* the problem.
- **Step 2 — core 1 runs the actual `push_rect_dma` + ack** (the exact
  pattern the dead D10 service used): **hard-wedged the whole chip** — USB
  dropped entirely (a hard fault, not a soft hang; a hang would have hit
  core 0's ack timeout and kept printing). Needed a BOOTSEL-catcher poller
  + power cycle to recover.
- **Developer observation that cracked it**: the crashing firmware boots
  fine with the **USB cable unplugged**. So the fault needs *both* core-1
  display access *and* an active USB stack on core 0.
- **Static read of `lcdspi`**: no IRQ / no DMA / no lock of its own —
  nothing in its logic to hard-fault. But `spi_write_fast`/`spi_finish`
  were already deliberately marked `__not_in_flash_func` (RAM-resident),
  a strong hint the SPI hot path can't safely execute from flash. The
  rest of the core-1 path (`push_rect_dma`, `dma_push`, `convert_565_666`,
  `define_region_spi`, `hw_send_spi`, CS toggles) ran from flash.
- **Hypothesis → fix → verified**: the RP2040 XIP cache is shared; core
  0's tinyusb/`stdio_usb` servicing (active only with USB plugged) churns
  XIP while core 1 executes the display path from flash → hard fault.
  Marking that whole path `__not_in_flash_func` (RAM-resident) removes the
  contention. **Confirmed on HW**: core 1 now runs `push_rect_dma` and
  acks reliably with USB connected — pushes 1..11+ all `ack=1` (~2 ms for
  a 4-row band), `psram-bulk: OK`/battery heartbeats keep flowing, no
  crash, and the developer confirmed the color-cycling test band renders
  correctly at the bottom of the screen. This also explains why the same
  `push_rect_dma` ran fine on **core 0** (only one core hitting XIP at a
  time). Fix committed as the RAM-residency change to `display.cpp` +
  `lcdspi.c` (the `mc-diag` scaffolding in `main.cpp` was reverted).
  **Next: wire the production dual-core pipeline** into `framebuffer.cpp`
  (core 0 renders the next dirty strip while core 1 DMAs the current one),
  now that the blocker is gone — see D10 addendum in `decisions.md`.

**4. Production dual-core display pipeline WIRED (same session,
HW-validated).** Revived `gfx::display_service_main` as the real core-1
service (pop job → `push_rect_dma` → ack) and rebuilt strip-mode
`render_frame` as a two-buffer pipeline: core 0 renders strip N+1 into one
ping-pong buffer while core 1 DMAs strip N from the other; a buffer is
reused only after its push is acked (`outstanding < 2`), and `render_frame`
drains all acks before returning so callers still see a completed frame.
`start_display_service()` launches core 1 once at boot (strip mode / Pico 1
only — the Pico 2 full-framebuffer path stays synchronous on core 0 and is
untouched, since that board isn't in hand to test). A `service_running`
guard keeps a synchronous core-0 fallback if any render ever runs before
the launch. Concurrency is clean: the only `push_rect` callers are in
`framebuffer.cpp`, and `render_frame` is only ever called from core 0
(main loop + stats "Computing…"), so core 1 is the sole SPI driver — no
cross-core bus contention. Cost: +10 KB bss for the second strip buffer
(212184 total, ~57 KB headroom). **HW-validated on the Pico 1**: developer
exercised home screen, expression entry, history scroll, screen
transitions — renders correctly (no torn/stale strips), no hang, feels at
least as responsive as before. This closes the D10 dual-core display leg
end to end (root cause → fix → pipeline).

**5. Perf measured (A/B on the Pico 1, temporary `render_frame`
instrumentation, reverted after).** Synchronous blocking `push_rect` (the
pre-session shipped path) vs. the DMA pipeline, matched by render load,
full-frame redraw (20 strips, rows 0-320):
- light render (~13 ms compute): **173.6 → 146.5 ms, −27 ms (~16%)**
- medium render (~28 ms compute): **190.3 → 147.8 ms, −42 ms (~22%)**
- status band (2 strips, the common dirty-band case): **15.4 → 13.5 ms,
  −2 ms (~12%)**

Headline finding: **pipeline frame time is flat at ~146-148 ms regardless
of render load** (up to the ~28 ms tested) because the render compute now
*fully hides* under the push, whereas synchronous time grows linearly with
compute — so the benefit grows with screen complexity. Decomposing the
~27 ms light-frame win: ~14 ms from DMA vs blocking push (the push itself,
~160 → ~146 ms, conversion overlaps transfer) + ~13 ms from render/push
overlap. **Push floor ≈ 146 ms** (~7.3 ms/strip = SPI wire time,
irreducible without a faster SPI clock). **Compute-bound screens get ~0
benefit** — one graph redraw showed `total=1,177,314 render=1,169,899`
(the render callback alone was 1.17 s); the pipeline only hides compute up
to the ~146 ms push budget, so heavier screens need the *secondary* D10
candidate (parallelize `recompute_function` onto a second engine) or plot
optimization, not this pipeline. Also noted: this design still blocks
core 0 in `drain_acks` (frame completes before `render_frame` returns), so
the win is frame-time, not "core 0 free for input during the push" —
that would need a deeper async redesign, unnecessary for the 16-22%
already gained.

**6. Grid usage-feedback fix (same session, HW-confirmed).** Acted on the
wishlist item logged earlier this session: a tiny `Xscl`/`Yscl` relative to
the axis range made `GraphScreen::draw_axes` draw thousands of merged grid
lines (slow + an illegible wash). Added a `thin_factor(per_px, min_px)`
helper and coarsen the grid step to the smallest multiple of `scl` spaced
>= 4 px — the "largest meaningful grid" — bounding line count to ~80/axis;
no change at normal scales (factor 1). Tick labels now snap to the
coarsened grid step (`grid_every * thin_factor(...)`) so they stay on grid
lines (a no-op when the grid isn't coarsened). HW-confirmed on the Pico 1:
dense case renders fast and legible, normal case unchanged. Wishlist item
moved to Completed/Closed (no phase/D-number).

**7. Die-temperature read + diag-screen cleanup (same session, HW-confirmed).**
Added `platform::die_temp_c()` reading the RP2040/RP2350 on-chip sensor
(ADC input 4, no external pin; `hardware_adc` linked). Shown on the diag
screen and on a 30 s `temp:` serial heartbeat — useful for watching the
Pico 1 overclock + core-1 pipeline thermals (idle reads ~28-31 C, i.e. the
overclock/dual-core cost is negligible). The read is cached with a 500 ms
min-refresh so it's stable within a frame: `render()` runs once per strip
(~20x/frame) and must be idempotent — a live per-strip re-read made a digit
on a strip boundary show two values (half-character glitch). Also closed
the stale-diag-screen backlog item: fixed the "Milestone 1" header comment;
added a **build id** (`git rev-parse --short HEAD`, `-dev` when the tree is
dirty) captured in CMake as `PICOCALC_BUILD_ID` and shown right-aligned on
the diag title line as `Phase 4C [<hash>-dev]`; and **removed the leftover
`Frame:` counter** — a Phase-1 bring-up artifact that did `frame_++` inside
`render()`, so it incremented per strip and its glyph straddled a strip
boundary (same class of glitch). HW-confirmed on the Pico 1: build id, die
temp, and the tightened layout all render cleanly, no glitch.

## 2026-07-24 — Docs/planning: D10 dual-core scoping, matrix/complex design departures closed (D36, D37), idea H raised

Docs/planning-only session — no application source touched, only
`docs/notes/*.md` and `docs/phases/phase4-spec.md`. No board reflashed;
both boards remain in their 2026-07-22 (D35) flash state. Four blocks:

1. **D10 dual-core display stall — scoped for the next bug-fixing
   session, not this one.** Revisited why core 1 was never adopted for
   the display service: D10 (2026-07-10) found that routing the strip
   push through a core-1 service over the multicore FIFO stalled on the
   very first frame; the synchronous-core-0 workaround shipped and the
   FIFO stall itself was never root-caused (`display_service_main`/
   `push_rect_dma` are still in the tree, unused). Surveyed the rest of
   the codebase for other parallelization candidates — matrix ops
   (`inverse`, `eigen_core`), iterative regression fits (`lm_fit`,
   `poly_fit`), and `GraphScreen::recompute_function`'s per-`Y=`-slot
   sweep. Conclusion: reviving D10's original compute/core-0 +
   DMA-push/core-1 pipeline is the highest-value target, since profiling
   since D11/D35 has consistently shown SPI push time dominating over
   compute (recompute ~15-17 ms vs. ~200 ms full-frame push pre-D13) —
   this is a pipelining problem, not a data-splitting one.
   `recompute_function` is a secondary, harder candidate (its shared
   `math::engine()` instance mutates a shared `X` var, so a naive split
   needs a second engine/vars context); matrix/regression ops were ruled
   out as inherently sequential (row-reduction/iteration). Added as item
   **1b** in `next-session.md`'s "The next job", queued into the next
   bug-fixing session alongside the already-known `!` factorial fix (item
   1) — not a Phase 4D item.
2. **Soak/feedback session** (testdrive-observations skill, both boards:
   Pico 1 current HEAD, Pico 2 Session 19 build) — its own artifact,
   `docs/notes/testdrive-2026-07-24-observations.md`, was already written
   and committed separately (`0c2cdae`) mid-session; not re-logged here.
   Key outcomes: MatAns and fnInt-shading feature requests folded into
   4D scope (already tracked in `next-session.md`'s "The next job" #2,
   from the 2026-07-22 Phase 4A-4C pass); "Non-real result" phrasing,
   font/glyphs, and D16 trace-sync judged fine as-is, no action; F3
   MODE/ZOOM and the Session 13 caps not tested this session, still open
   watch-items; new feedback logged but **not yet scoped into any
   phase** — fnInt/trace numeric limit entry (typed values, not just
   cursor-drag); and vector-ops/matrix feedback that fed directly into
   block 3 below.
3. **D36: pulled vector ops (E) and eigenvectors (G, new idea) into
   Phase 4D.** The soak session's vector-ops/matrix feedback overlapped
   directly with `design-departures-matrix-complex.md` idea E — the
   list↔matrix bridge half already shipped as 4D.12, but the vector-ops
   half (`dot`/`cross`/`norm`) never made it into 4D's task list — and
   raised a new idea, G (eigenvectors): 4A/4C ship eigen*values* only,
   no way to recover the corresponding eigenvectors. Rather than wait for
   the post-4D scoping pass `next-session.md` had planned, pulled both
   forward now: **4D.22** (`dot`/`cross`/`norm` on vectors, plus matrix
   Frobenius `norm`) and **4D.23** (matrix eigenvectors, real-only for
   v1, mirroring D28's real-only-eigenvalues precedent before D30 added
   the complex spectrum). Added open question **P4-13**
   (`phase4-spec.md` §11) for 4D.23's algorithm choice (nullspace of
   `A - λI` via existing `rref` vs. inverse iteration) and
   repeated/defective-eigenvalue handling. C/D (complex lists/matrices)
   and F (unified evaluator) were left deferred at this point, per their
   own gating reasons. 4D's subtotal grew ~109 → ~124 hrs (Phase 4 total
   ~244 → ~259 hrs).
4. **D37: closed out the remaining matrix/complex design departures (C,
   D, F) instead of leaving them for a post-4D pass.** Immediately after
   D36, worked through the rest of `design-departures-matrix-complex.md`
   via a user interview:
   - **P4-11 resolved: error, not silent truncation.** Real-only
     consumers of a complex value — matexpr scalar subterms, listexpr
     reductions, the graphing/table hot path — error rather than
     silently drop the imaginary part. Generalizes the rule from
     "complex variables" (the original P4-11 scope) to complex
     list/matrix elements too.
   - **C (complex lists): go, as 4D.24.** Complex-valued lists route
     **exclusively through the PSRAM region tier**, never the fixed
     28-slab/56 KB SRAM pool (`ArrayStore::kSlabCount * kSlabBytes`,
     ~67 KB headroom left as of D35) — zero bss growth, even for a
     3-element complex list, trading away the SRAM fast path small real
     lists get. v1 scope: storage, display, elementwise ops
     (add/sub/scalar-mul), `sum`/`mean`. `stdev`, regression, `sort`
     error on complex input in v1.
   - **D (complex matrices): go, as 4D.25**, reusing 4D.24's PSRAM-only
     storage answer. **Full complex linear algebra in v1** (the more
     ambitious of two scoping options offered, chosen by the user over
     "storage + elementwise only"): det (complex LU), inverse (complex
     Gauss-Jordan, magnitude-based pivoting), rref/ref/rank,
     augment/reshape/identity/power/transpose, and the solver's
     `solve_linear` path all generalize to `Complex`. Explicitly
     excludes eigenvalues/eigenvectors *of* a complex-valued matrix (a
     complex Hessenberg+QR core — materially bigger than generalizing
     arithmetic to `Complex`, and distinct from 4C's existing
     complex-eigenvalues-*from-a-real-matrix* feature, D30) — a future
     gap, not covered by 4D.23 or 4D.25.
   - **F (unified evaluator): committed as a real follow-on once 4D
     ships**, not indefinite parking — its own trigger ("2+ of B-E ship
     and duplication becomes visible") is expected to fire once 4D
     closes.
   4D's subtotal grew ~124 → ~160 hrs (Phase 4 total ~259 → ~295 hrs).
   `docs/phases/phase4-spec.md` (§1, §7.3 prose, §8 task table with new
   rows 4D.24/4D.25, §11 P4-11 resolution),
   `docs/notes/design-departures-matrix-complex.md` (A-G marked closed,
   header status updated), and `docs/notes/next-session.md` (item 4
   rewritten as "CLOSED 2026-07-24 (D37)") all updated to match.
5. **Idea H raised, explicitly NOT decided.** Follow-up question: how
   much work to make variables fully polymorphic — any `A`-`Z` holds
   real/complex/list/matrix, MATLAB-style, collapsing the three separate
   namespaces (`A`-`Z`/`[A]`-`[J]`/`l1`-`l6`) themselves, not just
   unifying the evaluators the way idea F does. Scoped as new idea **H**
   in `design-departures-matrix-complex.md`, grounded in real code:
   `Variables::vars` is a flat `calc_t[28]` with no Array-ownership
   capability; `ArrayStore`'s 28-slab/56 KB SRAM pool; `evaluate_input()`'s
   token-shape-gated dispatch cascade (`src/apps/home_screen.cpp`). Rough
   size 100+ hrs, deliberately not pinned tighter — flagged as needing
   its own design pass (tagged-`Value` representation, array-backed-
   variable capacity policy, the `[A]`/`A` namespace-collapse product
   question, persistence format). **Not given a D-number, not scoped
   into any phase task table** — the final call was to revisit after 4D
   ships, same checkpoint as F.

No code changes; host test count and both-boards build status unchanged
from the 2026-07-22 D35 flash. See `decisions.md` D36/D37 for full
rationale/tradeoffs/revisit-triggers, and `next-session.md`'s "The next
job" for the current handoff state.

## 2026-07-22 — Pico 1 perf fixes: stat-plot point cache, list-editor dirty bands, per-list/matrix persistence (D35)

Fourth block of work today, following 3D.14 and the Phase 4A-4C eval above. Where
those two blocks were docs/investigation-only, this one is code: root-caused and
fixed both non-blocking perf findings from 3D.14 (5000-point scatter plot slow to
render, list editor feels sluggish), plus a related bug the developer's own
retest surfaced mid-session. Full technical detail in **D35**
(`docs/notes/decisions.md`); this entry summarizes.

1. **Bucketed pixel-space point cache for stat plots** (`src/graph/stat_plot.cpp`,
   `src/graph/stat_plot.hpp`, call sites in `src/apps/graph_screen.cpp`).
   Root cause: `draw_stat_plots()` streamed a plot's *entire* list from its Array
   (PSRAM-tier above ~256 elements, D21) on every `render()` call — and
   `render()` runs once per `config::kStripHeight`-line strip (~20x/frame) on the
   Pico 1 vs. once for the whole screen on the Pico 2 (§8), so the same code paid
   a ~20x hidden multiplier on this board. Fix: `recompute_stat_plots()` now takes
   the viewport and builds a capped (800 points), decimated `PointCache` once per
   actual data/window change; scatter and normprob (order-independent) get
   counting-sorted into strip-height buckets so `render()` only visits the
   bucket(s) overlapping `fb.clip_y0()/clip_y1()`; xy-line keeps insertion order
   (segments depend on it) but still benefits from the small SRAM cache instead
   of re-streaming PSRAM every strip; box-plot outliers get a one-line guard
   (skip the fence-scan unless the slot's fixed row is in the current strip).
   Built clean both boards, lint clean, all 1219 host checks pass (stat_plot has
   no host coverage per the phase3-spec §8 strip-safety note — unchanged).
   Pico 1 bss +~8.4 KB (**201896 bytes** total, was ~193.5 KB) — comfortably
   inside the ~76 KB headroom watched since D28. Flashed and developer-confirmed:
   scatter "much faster," decimated output "looks right," xy-line/box-plot/
   normprob all still correct.
2. **List-editor dirty-band narrowing** (`src/apps/list_editor.cpp`,
   `src/apps/list_editor.hpp`). The screen already used the D13 dirty-band
   mechanism but only ever invalidated the whole 13-row grid on any change.
   Added `invalidate_row(int)` and `invalidate_header()`; `kUp`/`kDown`
   navigation and `commit_edit()` now narrow to just the affected row(s) (plus
   the header band on commits, since appending changes the "l1:N" count) when
   the visible window didn't scroll; delete/sort/clear keep the full-grid
   invalidate (they touch every row). Built clean, tests/lint pass. Flashed and
   developer-confirmed: "held key is definitely better" — but the developer also
   clarified the *actual* originally-reported sluggishness was specifically about
   "entering values when there are already large lists," which pointed at fix 3.
3. **One-file-per-list persistence** (`src/math/lists.hpp`,
   `src/math/lists_persist.cpp`, call sites in `src/apps/list_editor.cpp` and
   `src/apps/home_screen.cpp`). Real bottleneck, found by reading
   `ListStore::save()` after the developer's retest pointed at data entry, not
   rendering: it re-serialized **all six lists'** full contents to SD on every
   single commit — an I/O cost proportional to total stored data, not the edit
   size, and the dominant cost behind "large lists feel sluggish." Replaced the
   single concatenated `/picocalc/lists.dat` with one file per list
   (`/picocalc/list1.dat`..`list6.dat`, magic bumped **PCL1→PCL2** — old file
   simply isn't read under the new paths, same "old files ignored" precedent as
   prior format bumps); `save()` now takes the index that changed (every call
   site already only ever mutates one list per operation, verified by reading
   each one, not assumed). `load()` keeps the old all-or-nothing-per-item
   contract for the PSRAM-tier D14 retry case, but now tracks a per-list
   `loaded_[]` latch so a pending retry never re-reads (and clobbers an
   in-session edit to) a list that already succeeded. Built clean, tests/lint
   pass (one nit fixed: `save_lists()` made `const`). Flashed — developer
   confirmed the expected one-time reset (old lists showed empty, as designed),
   confirmed entry perf "much faster," and confirmed append/edit/delete/sort/
   clear and the home-screen list-expression store paths all still persist
   correctly.
4. **One-file-per-matrix persistence** (`src/math/matrix.hpp`,
   `src/math/matrices_persist.cpp`, call sites in `src/apps/matrix_editor.cpp`
   and `src/apps/home_screen.cpp`). Developer asked mid-interview whether
   matrices had the identical bug — confirmed yes (`MatrixStore::save()` had the
   exact same concatenated-file pattern) — and the identical fix shape was
   applied: `/picocalc/matrix1.dat`..`matrix10.dat` (magic **PCM1→PCM2**),
   index-aware `save()`, per-matrix `loaded_[]` latch. Built clean, tests/lint
   pass. Flashed — developer confirmed the expected one-time reset (matrices
   showed empty), confirmed entry perf on a large matrix "much faster," and
   confirmed edit/DIM-reshape/clear and the home-screen matrix-expression store
   paths all still persist correctly.

Host test count is **unchanged at 1219 checks** (198 math + 46 layout + 72 graph
+ 134 lists + 71 dist + 91 infer + 225 matrix + 27 solve + 117 analysis + 122
stats + 66 complex + 50 complex_expr) — no new host tests were added or needed,
since stat_plot and the persistence layers have no host coverage per existing
project convention (strip-safety and SD I/O both need real hardware/framebuffer
to exercise meaningfully). Both boards build clean; lint clean.

**Known limitations / deferred, explicitly**: `kMaxCachedPoints = 800` means very
dense scatters (checked with 5000 points) are visually decimated rather than
literally rendering every point — accepted as a non-issue at 320px screen width,
confirmed by the developer rather than assumed. The per-file persistence change
is a real, precedented format break — any lists/matrices saved before this
session were lost on first boot under the new firmware (expected, not a
surprise — confirmed with the developer during the interview). Pico 2 was not
reflashed this session; these fixes are board-generic (same code path, no
`#ifdef`s) so it should already benefit, but that is **not separately
verified** — carried to `next-session.md`. The `!` factorial bug root-caused
earlier today is unrelated to this session's work and remains unfixed (see
"The next job" in `next-session.md`).

## 2026-07-22 — Task 3D.14: Pico 1 combined pass — Phase 3 CLOSED (D18)

The Pico 1 (RP2040) board was swapped back into the PicoCalc unit, having sat on
Session 7 firmware for three days (Phase 2's Pico 1 verification pass was
deliberately deferred per D18, to be combined with Phase 3's own both-boards
pass, task 3D.14). Rebuilt `build/pico/picocalc_graphcalc.uf2` from current HEAD
(f9dbfb6, the Session 19 font/glyph build — no code changes were needed) and
flashed via BOOTSEL (`RPI-RP2`). Serial capture across three windows confirmed a
healthy boot: PSRAM OK, battery telemetry sane, graph recompute running, no
crashes or hangs.

Ran the full task 3D.14 checklist against this board: the Pico-1-specific
strip-renderer risks (split-pane clipping, graph status-bar clip, render
idempotency), the entire Session 8+9 fix list (screen-stack leak, held-key
scroll overrun, status-bar overdraw/staleness, charging-bit decode, DEG/RAD
persistence, wording fixes, ZStandard, typed commands, F-key remap,
case-sensitivity, DEL/SPACE, polar-gap fix, split-trace activation), the Phase 2
acceptance checklist (function/parametric/polar/tables/SD-PSRAM health), and the
Phase 3 acceptance checklist (list editor 3A, stats 3B, distributions 3C,
inference 3D, StatPlot layer — box-plot-outlier and normal-vs-skewed contrast
tests). Everything passed except two non-blocking findings, logged verbatim to
`session3D14-pico1-observations-verbatim.md`:

- `!` (factorial) throws a syntax error on this board — not investigated at the
  time; **root-caused later the same day by code scan, see the next entry
  below** (a genuine, board-independent bug, not a keyboard quirk). Factorial
  predates Phase 3, so this is not a Phase 3 regression.
- The list editor and a 5000-point scatter plot both feel sluggish on the
  Pico 1 — not profiled; could be strip-renderer overhead, RP2040 clock speed,
  or list/plot-specific cost.

This closes task 3D.14 and resolves **D18** (deferred Pico 1 pass). With 3D.14
done, **Phase 3 is declared closed** — retro written to `phase3-retro.md`
(what shipped / went well / was hard / carried into Phase 4, following the
`phase1-retro.md`/`phase2-retro.md` convention). The two findings above carry
forward as non-blocking backlog items, not blockers. No code changed this
session (docs/observations only); host test count and both-boards build status
are unchanged from Session 19.

## 2026-07-22 — Phase 4A-4C Pico 1 eval + `!` factorial root-cause (code scan)

Same session as 3D.14 above, same board/build (no reflash needed — Phase
4A-4C and Session 19 fonts were already on the binary flashed for 3D.14).
Ran the Phase 4A (matrices + solver), 4B (CALC menu / graph analysis), and 4C
(complex numbers) checklists against the Pico 1 — the first hands-on
functional walkthrough of any of these three sub-phases on **either** board
(Pico 2 was flashed at Session 19 but never walked through for 4A/4B/4C
specifically). Full verbatim record:
`phase4abc-pico1-observations-verbatim.md`.

All acceptance checks passed: matrix editor/ops/stores/persistence, solver
(form + inline), big-matrix PSRAM-tier perf (fine — unlike the list/scatter
sluggishness from 3D.14); CALC menu across function/parametric/polar and
both angle modes, including the tangent-line and shaded-fnInt strip-render
risks; complex-number mode cycling, arithmetic, store rules, polar glyph,
eigenvalue text display. Two reports turned out to be intentional per
`decisions.md` (matrix+scalar addition dim mismatch — D28, only
scalar-multiply is defined; case-insensitive matrix names — D28's deliberate
exception to D19), not bugs. One real UX gap (`MatAns` has no home-screen
token — editor-only, unlike scalar `ans`) and one feature request (fnInt
shading should follow curve color) logged for later.

**Closed the Session 16/17/18 Pico 2 HW-PENDING rows as a formality**: the
matrix/CALC-menu/complex-number logic is 100% board-independent (no
board-conditional code in any of these paths), and the harder rendering case
(Pico 1's strip renderer) just passed the identical checklist — so a
dedicated Pico 2 hands-on pass would be repeating the same checklist against
the same code, not exercising anything Pico 2-specific. Also fixed two
stale "NOT flashed" notes on the Session 17/18 rows — Session 19's flash
(2026-07-21) put current HEAD (including 4B/4C) on the Pico 2, that just
never got a hands-on walkthrough. **Genuinely still open, not covered by
today's pass**: Pico 2 perf feel for any Phase 3/4 feature has never been
re-measured against current code (only the pre-Phase-3 2.25 baseline
exists) — perf doesn't transfer between boards the way correctness does.

**`!` (factorial) syntax error — root-caused by code scan, no hardware
needed:** `math::complexexpr::evaluate` (`src/math/complex_expr.cpp`) has no
equivalent of `math::engine`'s `preprocess()` postfix-`!`→`fac()` rewrite. In
`kReal` Number mode (default), `HomeScreen::evaluate_input` only uses
`complexexpr` as a discardable probe and falls through to `math::engine()`
(which has the rewrite) on failure, so `5!` works. In `kRectangular`/`kPolar`
mode, `complexexpr`'s own "Syntax error" becomes the final, displayed result
— `math::engine()` is never reached. Reproduces in any non-REAL Number mode
(MODE screen, F3, "Number" row), on any board — **not** a per-unit
keyboard/hardware quirk as originally speculated. Fix candidate: give
`complexexpr` the same `!`-postfix rewrite (or share `engine::preprocess`).
Not yet fixed — added to the backlog (see `next-session.md`).

No code changed this session (docs/investigation only); host test count and
both-boards build status unchanged from Session 19.

**Same day, third block: closed the remaining HW-PENDING formalities.**
Applied the same board-independent-logic reasoning to the still-open Session
11 (lists), 12 (stats), and 15 3D (inference/plots) rows — closed their Pico
2 legs as a formality, same as Session 16-18. Session 10 round 3 (bulk
PSRAM) was already fully resolved on both boards and got marked closed
outright. Session 15's storage-health row was corrected to **fully
closed** per developer confirmation: hot-plug/retry-forever was checked on
both boards (not just inferred from Pico 1), and the Y=-editor truncation
detail was directly observed incidentally during other on-device testing.

Then ran a short interview for the one item that had no supporting evidence
either way — **Session 10 round 2**, closed 2026-07-22: `L` axis-label
toggle survives a reboot (confirmed — note the original PCG3 one-time-reset
transition itself is long past, both boards are now on PCG5, so this
confirms steady-state persistence, not the historical migration); `rand()`
shows a sensible, varying value each call (confirmed); ZTrig gives short
tick labels (`1.571`-style, confirmed); `F` ZoomFit auto-fits the y-range
correctly (confirmed). The HW-PENDING table is now clear except the
deliberately-deferred Pico 2 perf re-baseline and the still-informal
Session 19 font/glyph sweep.

`.claude/skills/testdrive-observations/` (the interview skill used across
today's sessions to gather and log all of this) is now tracked in git —
it had been sitting untracked all session.

## 2026-07-21 — Docs/tooling: wishlist restructure, validator fix, GitHub math-rendering pass

Documentation- and tooling-only session — no C++ source changes, no
hardware flashing, no code review; nothing here required a new
decision number. Prompted by a walkthrough of the D30 complex-number
storage rationale, which surfaced that the wishlist's provenance
trail stopped at "Graduated" (no record of what actually shipped).

- **`wishlist.md` restructured**: added a **Completed / Closed**
  section (after Active / Graduated). Moved both Graduated items there
  now that they've shipped — Complex numbers -> **D30** and TI-84
  CALC-menu graph analysis -> **D29** — each with an as-built summary
  and a decisions.md cross-reference. Corrected both dates to
  **2026-07-20** while doing so (initially assumed 07-21; verified
  against `decisions.md`, which dates both D29 and D30 07-20). Also
  moved the JuliaMono font item out of Active (where it had been
  inline-marked "Closed") into Completed / Closed, pointing at D31's
  general font selector. Graduated is now empty with a pointer note.
  Added three new Active items: vertical centering for fraction
  expressions (currently top-aligned to the line instead of centered
  on the bar), auto power-off/standby after idle, and remembering
  screen brightness/keypad backlight across power cycles (flagged as
  needing a feasibility check first — unclear whether the PicoCalc's
  backlight control is even readable back or write-only).
- **`scripts/validate_md.py` fix**: the unicode-math-outside-code-span
  check wasn't stripping inline code spans (`` `...` ``) before
  scanning, unlike the `$`-balance check next to it, which already
  did. A literal glyph reference like `` `√(x)` `` — documenting the
  D31 font glyph table, not math prose — was still flagged as a
  violation. Added the same backtick-stripping step used by the
  `$`-balance check.
- **Glyph references backtick-wrapped** across `decisions.md`,
  `worklog.md`, `next-session.md`, `wishlist.md`: these are literal
  on-device font glyphs/substitutions (D31), not math notation, so they
  read as code/verbatim rather than tripping the math-prose convention.
  Iterated twice — the first pass wrapped individual symbols; a second
  pass fixed cases where only the bare unicode char got backticked
  instead of the whole token it belonged to (e.g. the polar-slope
  formula's individual `θ`s -> the whole `r·cos(θ)/r·sin(θ)` expression
  in one span; individual `σ` chars -> the whole `σx`/`σy` tokens).
- **Genuine math-in-prose violations fixed** (loose `±`/`×`/`≥`, not
  glyph refs) in `worklog.md`, `testdrive-phase2-observations.md`,
  `phase3-spec.md` — converted to the project's existing `$\pm$`/
  `$\times$`/`$\geq$` LaTeX-math convention (already used in
  `dependencies.md`/`hardware.md`/etc).
- **GitHub math-rendering fix**: GitHub's `$...$` inline math doesn't
  render when a digit touches the `$` delimiter directly (ambiguous
  with a currency amount). Fixed 65 instances across 11 files
  (`hardware.md`, `worklog.md`, `feasibility.md`,
  `testdrive-phase2-observations.md`, `phase1-spec.md`,
  `phase2-spec.md`, `phase3-spec.md`, `phase1-plan.md`,
  `phase4-spec.md`, `AGENTS.md`, `README.md`) — e.g.
  `2$\times$` -> `$2\times$`, `320$\times$320` -> `$320\times320$`,
  `$\pm$1000` -> `$\pm1000$`.
- `python3 scripts/validate_md.py docs/ AGENTS.md README.md`: **24
  files validated, 0 issues** (final state, after the fixes above).
- **Identified, not fixed**: a stale diag-screen label
  (`src/main.cpp:213`) still hardcodes `"[milestone 1]"`, a leftover
  from the Phase 1 bootstrap plan (closed 2026-07-08) that was never
  updated through milestones 2-5 or phases 2-4. Fix design recorded in
  `next-session.md`'s Backlog line this session: swap it for the
  current phase name plus a build identifier (git short hash on a
  clean tree, `dev` on a dirty one), which needs CMake to capture
  `git rev-parse --short HEAD` + `git status --porcelain` and pass it
  through as a compile definition; the stale `main.cpp:6-8` header
  comment should go too. Not implemented this session — src/ untouched.

No test suite change (no source touched); no board builds run; no
flashing. `docs/phases/*-spec.md` edits in this session were the
mechanical GitHub math-rendering fix only, not content/scope changes.

## 2026-07-21 — Session 19: Font system + real math glyphs, `eig` alias, list UX polish (D31)

Large multi-part UI-polish + bugfix + font session, spanning 2026-07-20
into 2026-07-21. Started from a testdrive papercut (ASCII `<` for the
polar angle, plain `i`) and widened into a full pass: a build-time
swappable 8x16 main font with a shared math-glyph slot map, real-glyph
substitutions across every screen that had been using ASCII stand-ins,
an `eig` alias for `eigenvals`, and a list-history UX fix. All recorded
as **D31** in `decisions.md` (see there for the full as-built detail and
the on-device font comparison notes) — this entry summarizes what
landed and doesn't re-derive D31. Host suite grew **1206 -> 1219
checks** (`test_math` 197->198, `test_layout` 41->46, `test_lists`
133->134, `test_matrix` 219->225; all other suites unchanged), 0
failures; lint clean; format clean; both boards build with no new
warnings. Pico 1 text 362004 -> 364068 (+2064 B), bss 188684 -> 188820
(+136 B, ~188.8 KB of 264 KB — still the D28/D29/D30 watch item,
essentially flat). Pico 2 text 349068 -> 351164 (+2096 B), bss 382604
-> 382740 (+136 B). **Flashed to the Pico 2 (Terminus default build);
boots healthy, telemetry clean over serial.**

- **`eig` alias for `eigenvals`** (`src/math/mat_expr.cpp`): added to
  `kMatFns` and the whole-expression `eigenvals(...)`/`dim(...)` parse
  path (`eig([A])` now resolves identically to `eigenvals([A])`); the
  "must stand alone" rejection inside a larger expression covers it too.
  `catalog.cpp` gained the help entry; `test_matrix.cpp` covers the
  alias.
- **List UX (testdrive 2026-07-20 follow-up)**: `format_number_compact`
  (`math/format.{hpp,cpp}`) — a 4-significant-figure, ~5-character
  variant used by `format_list` so more list elements fit on one line;
  falls back to the full formatter for integers, FIX/SCI modes, and the
  scientific-notation range. Home screen (`home_screen.{hpp,cpp}`) gained
  **LEFT/RIGHT horizontal scroll of the newest result** when the input
  line is empty and the view is pinned to newest (`result_full_` keeps
  the untruncated string, `result_scroll_` is the pan offset, windowed
  by `result_max_scroll()`); otherwise LEFT/RIGHT still move the input
  cursor as before. A separate full-precision detail screen was
  considered and left KIV.
- **Swappable 8x16 main font + real math glyphs — the big one (D31)**:
  build flag `-DPICOCALC_FONT=spleen|juliamono|iosevka|unifont|terminus`,
  **default terminus** (`CMakeLists.txt`, `gfx/font.cpp`); the 5x8 small
  font stays Spleen always. All five fonts carry the same 32..140 slot
  map, including new high slots 127..140: `π`, ∠, `θ`, `σ`, Σ, χ, `μ`,
  imaginary `i`, store-arrow ⇒, `λ`, `≠`, …, ², `√`. New tooling:
  `scripts/ttf_to_utft.py`
  (freetype raster) and `scripts/hex_to_utft.py` (native Unifont .hex);
  `bdf_to_utft.py` gained `--extra`/`--hexfont`/`--hexmap`/`--hexshift`;
  per-font `scripts/gen-{fonts,juliamono,iosevka,unifont,terminus}.sh`;
  `scripts/mathglyphs-8x16.txt`; vendored OFL/dual licenses under
  `drivers/{juliamono,iosevka,unifont,terminus}/` (README + license only
  — font sources are fetched on demand, not committed); five committed
  headers in `src/gfx/fonts/`; `requirements-dev.txt` pins `freetype-py`.
- **Real-glyph substitutions across the UI**: `format_complex` polar
  `<`->∠ and `i`->the imaginary-unit glyph; MODE Number row shows
  `a+bi`/`r∠θ`; `render/layout_builder.cpp` gained a `preprocess_glyphs`
  pass that rewrites `pi`/`i`/`theta` and the `->` store op up front, so
  the substitution reaches the plain-text fallback too (e.g. `3+2i`
  renders correctly even when it doesn't build a full layout tree);
  `sqrt` deliberately stays a real function identifier (needed for the
  fraction/call structure, e.g. `1/sqrt(2)`) but its rendered name is
  `√`, so it prints inline as `√(x)` (a true radical vinculum over the
  argument is KIV). Home-screen result store indicator `>`->⇒;
  truncation `...`->… in `list_expr.cpp`, `mat_expr.cpp`, and
  `slot_editor.cpp`; graph-trace + table polar label `th`->`θ`
  (`graph_screen.cpp`, `table_model.cpp`); stats results `σx`/`σy`,
  `Σx`/`Σx²`/`Σy`/`Σy²`/`Σxy`, `r²` (`stats_screen.cpp`); inference `!=`->`≠` and
  `mu`/`sigma`->`μ`/`σ` (`infer_screen.cpp`); distribution `mu`/`lambda`->
  `μ`/`λ` (`dist_screen.cpp`). New display-byte constants: `gfx::kGlyph*`
  (`gfx/font.hpp`) and `math::kAngleGlyph`/`kImagUnitGlyph`/
  `kEllipsisGlyph` (`math/format.hpp`). Tests updated: `test_layout`,
  `test_lists`, `test_matrix`, `test_graph`, `test_complex_expr`.
- **Non-bug**: a reported "2-Var stats doesn't scroll" turned out not to
  be one — all 17 result rows fit on screen, so no scroll is needed.
  `kResVisible` was briefly changed then reverted to 17 (net: no change
  there).

Decisions recorded as **D31** (see `decisions.md`): the font-as-build-flag
design, the shared 32..140 slot map and its glyph sourcing (Unifont for
spleen/terminus/unifont, native TTF glyphs for JuliaMono/Iosevka), the
full substitution list, and the on-device font comparison verdict
(Terminus default; Unifont good; Spleen best-if-thicker; JuliaMono
worst; Iosevka a bit unbalanced from rastering).

Known limitations / deferred:
- No true radical vinculum — `√` is inline-only (`√(x)`), not drawn over
  the argument.
- No true subscripts (`Sₓ`, `σₓ`) in stats/inference displays — still text,
  just with real Greek letters now instead of `mu`/`sigma` spelled out.
- Rasterized fonts (JuliaMono, Iosevka) read worse than the bitmap fonts
  at 8px 1bpp with no antialiasing; antialiasing / a higher-res panel /
  a desktop emulator build would likely help — all unplanned, tracked
  in `wishlist.md`.
- Four non-default font build dirs (`build/pico2-jm|io|uni|term`) are
  now stale relative to this session's other (non-font) changes; a
  rebuild picks up everything. `build/pico2` is the canonical default
  (Terminus) and is what's flashed.
- Pruning the non-default fonts (if the selector is ever judged
  unnecessary) is left as a future call, not made this session.

Still HW-PENDING (unchanged from Session 18, plus this session's own
glyph-correctness sweep, see the table row above): the Session 11/12/
15/16/17/18 batches (lists, stats, storage health, inference/stat
plots, matrices/solver, CALC menu, complex numbers) still await their
on-device pass; then **3D.14** (the combined Pico 1 pass, D18); then
**Phase 4D** (CAS engine, `phase4-spec.md` §6).

## 2026-07-20 — Session 18: Phase 4C — complex numbers (D30)

All of 4C.1-4C.9 plus P4-7 (complex matrix eigenvalues, user pick — the
spec's own note said "likely defer") in one pass. Two user decisions taken
upfront: **P4-9 default number mode = REAL**, **P4-7 = add conjugate-pair
eigenvalues now**, both recorded with the rest of the as-built calls as
**D30**. No hardware was connected this session — **nothing was flashed**;
the Pico 2 stays on the Session 16 (4A) build. Host suite grew **1070 ->
1206 checks** (two new binaries: `test_complex` 66, `test_complex_expr`
50; `test_matrix` 199 -> 219), 0 failures; lint clean (two real
clang-tidy findings fixed: a De Morgan simplification, three
`modernize-return-braced-init-list`, one dead store); format applied; both
boards build clean. Pico 1 text 354036 -> 362004 (+7968 B), bss 188616 ->
188684 (+68 B, ~188.7 KB of 264 KB — unchanged watch item from D28/D29).
Pico 2 text 341420 -> 349068, bss 382536 -> 382604.

- **`Complex` type + math** (`src/math/complex.{hpp,cpp}`): arithmetic
  (Smith's algorithm for division — stable across extreme magnitudes),
  modulus/argument/from_polar, and the elementary set from the spec:
  `c_sqrt` (Numerical Recipes' cancellation-safe form), `c_exp`, `c_ln`
  (principal branch), `c_pow`, `c_sin/cos/tan`, `c_asin/acos/atan`
  (log-form identities), `c_abs/arg/conj/real/imag`. Fully host-tested
  against known values (Euler's identity, sqrt(3+4i)=2+i, round-trips
  through the inverse trig identities).
- **`NumberMode`** (`math/types.hpp`): `{kReal, kRectangular, kPolar}`,
  storage/persistence/MODE-screen row all mirror the existing `AngleMode`
  pattern exactly (D30 item 1) — new "Number" row on the MODE screen,
  `GraphState` shadow field, persisted GraphState bumps to **PCG5** (a
  one-time reset on first boot after this build, like PCG3/PCG4 before
  it).
- **`math::complexexpr`** (`src/math/complex_expr.{hpp,cpp}`): the
  home-screen complex evaluator, a recursive-descent parser over
  `Complex` mirroring `matexpr`'s shape (D28) since `Complex` can't flow
  through tinyexpr either. Special-cases only `i` (+ the `2i` literal
  shorthand) and the complex-aware function set; everything else —
  `pi`/`e`/`theta`/`ans`, bare variables, and the rest of the real
  catalog — reuses `eval_field` as an opaque real span (the same
  technique `matexpr::parse_scalar_span` already uses), so switching
  to a+bi/polar mode doesn't lose access to `ncr`/`round`/the
  distributions/etc. as long as their own arguments stay real.
  Deliberately **side-effect-free** (unlike `matexpr`/`listexpr`) so the
  home screen can use it as a cheap probe in plain REAL mode: a would-be
  `NaN` (`sqrt(-4)`) upgrades to a proper "Non-real result" domain error
  without double-committing Ans/a store (D30 item 4). `i` is now a
  globally reserved identifier (D30 item 2), same tier as `e` — blocked
  as a store target in the real engine, `matexpr`, `listexpr`'s `seq`,
  and `solve_expr`'s solve-variable parsing, all with pointed error text.
- **`format_complex`** (`math/format.{hpp,cpp}`): rectangular ("3 + 2i",
  pure-real/imag, unit-coefficient elision) and polar. No angle glyph was
  baked — the vendored Spleen BDF has no true U+2220 (checked; nearest
  are angle *quotation marks*, wrong shape) — polar uses ASCII `<`
  (`"2<60"`, the common EE phasor-notation convention) as a stand-in,
  flagged to revisit if it reads badly on hardware.
- **P4-7: matrix eigenvalues, full spectrum** (`src/math/matrix.cpp`):
  the D28 Hessenberg+Wilkinson-QR core is now `eigen_core`, filling
  `Complex` and never erroring on a conjugate pair (that's a legitimate
  result now, not a domain error). Two public entry points:
  `eigenvalues(Array&)` keeps its **exact old contract** (still errors
  "Complex eigenvalues" on any complex pair — existing tests/callers
  untouched) and the new `eigenvalues_complex(Complex*, int*)`.
  `mat_expr.cpp`'s `eigenvals([A])` now calls the complex-capable one: an
  all-real spectrum is still `Kind::kList` (storable into l1..l6,
  unchanged); a spectrum with a conjugate pair is a new `Kind::kText`
  (`matexpr::Result` gained a `text` field) — an unstorable formatted
  string like `{i,-i}`.
- **Home-screen dispatch** (`apps/home_screen.cpp`): the final scalar
  step in `evaluate_input` now branches on `number_mode()` /
  `complexexpr::mentions_i()` — non-REAL mode or a literal `i` routes
  through `complexexpr` (applying its own Ans/store once); plain REAL
  mode still hits the unchanged real engine, with the one-shot probe
  described above layered in front for the NaN-upgrade case.
- New host suites: `tests/host/test_complex.cpp` (66 checks, the
  `Complex` type standalone) and `tests/host/test_complex_expr.cpp` (50
  checks — the parser, `mentions_i`, store rules, `format_complex`,
  `NumberMode` plumbing); `test_matrix.cpp` grew 20 checks for
  `eigenvalues_complex` and the `eigenvals()` `Kind::kText` path.

Decisions recorded as **D30** (see `decisions.md`) — full detail there;
summary: REAL default (P4-9), `i` globally reserved, complex results
can't be stored (Variables/Ans stay real-only — widening them is out of
scope), no baked angle glyph (ASCII `<`), `eigenvalues()`'s old contract
frozen while `eigenvals([A])` gains the richer text form (P4-7).

Known limitations / deferred:
- No complex-valued variable storage — `5->a` works if real, `2i->a`
  errors. Would need widening `Variables::vars` past `calc_t`.
- No baked ∠ glyph; polar display uses ASCII `<` (`"2<60"`).
- `eigenvals([A])`'s complex form can't be stored into l1..l6 or nest
  inside a larger matrix expression (same limitation `dim`/`eigenvals`
  already had for lists).
- The REAL-mode NaN-upgrade probe re-parses every plain REAL home-screen
  expression once through `complexexpr` on Enter — home-screen-only cost
  (Enter-rate, not frame-rate; graphing never touches this path).

Still HW-PENDING: the full 4C on-device batch (MODE Number row cycle,
non-real domain errors reading clearly, a+bi/polar display and store
rules, the `<` polar stand-in, `eigenvals()` complex text) — plus the
older Session 11/12/15/16/17 batches; then **3D.14** (the combined Pico 1
pass, D18); then **Phase 4D** (CAS engine, `phase4-spec.md` §6 — weeks
32-36), which per the spec's own §5.5 hook uses this session's `Complex`
type as its numeric backing for complex roots.

## 2026-07-20 — Session 17: Phase 4B — graph analysis / CALC menu (D29)

All of 4B in one pass, on top of the Session 16 (4A) close. No hardware was
connected this session (`/dev/cu.usbmodem*` empty) — **nothing was flashed**;
the Pico 2 stays on the Session 16 build. Host suite grew **953 -> 1070
checks**, 0 failures; lint clean; both boards build clean (a format pass fixed
two `-Wformat-truncation` warnings by growing two `line[64]` -> `line[96]`
buffers in `graph_screen.cpp`). Pico 1 text 354036, bss 188616 of 264 KB
(**unchanged from the 4A baseline** — the Gauss-Kronrod tables are
compile-time constexpr arrays in flash/text, not bss). Pico 2 text 341420,
bss 382536. Two open spec questions resolved as **D29**.

- **Numeric calculus primitives** (`src/math/numeric_solve.{hpp,cpp}`, the 4A
  solver file per the spec's file plan): `numeric_extremum`/`_fn` (Brent's
  method: golden section + parabolic interpolation), `numeric_derivative`/
  `_fn` (central difference + one Richardson step, O(h^4)),
  `numeric_integral`/`_fn` (adaptive Gauss-Kronrod G7-K15, depth-capped at
  12 so pathological integrands can't hang; Kronrod nodes skip panel
  endpoints so endpoint singularities like `1/sqrt(x)` integrate cleanly).
  Each has a callback core (`EvalFn`) plus an expr-string wrapper — the
  callback form exists because parametric/polar integrands (`Y(t)*X'(t)`)
  aren't a single expression string.
- **Graph analysis engine** (`src/graph/analysis.{hpp,cpp}`): `AnalysisOp`
  (Value/Zero/Minimum/Maximum/Intersect/Derivative/Integral) +
  `AnalysisResult`, and `analyze_value/zero/extremum/intersect/derivative/
  integral`, mode-aware across function/parametric/polar — parametric slope
  = (dy/dt)/(dx/dt); polar slope differentiates the Cartesian forms
  r*cos(theta)/r*sin(theta) (correct in degree mode); parametric fnInt =
  integral of Y(t)*X'(t) dt; polar fnInt = area only, (1/2) integral of
  r^2 d(theta), always in radians internally regardless of angle mode
  (**D29 resolves P4-8**). Intersect solves same-independent-variable
  crossings only — documented limitation for parametric/polar.
- **Interactive session state machine** (`src/graph/analysis_cursor.{hpp,cpp}`):
  `AnalysisSession`, modeled on the existing `TraceCursor`, drives the
  TI-84 multi-step flow (e.g. zero: "Left Bound?" -> "Right Bound?" ->
  "Guess?"). **D29 resolves P4-6**: intersect curve picking is cursor-cycle
  (Up/Down + ENTER through "First curve?"/"Second curve?"), not a list
  picker; picking the same curve twice is refused. Fully host-testable.
- **UI integration**: new `src/apps/calc_menu.{hpp,cpp}` (`CalcMenuScreen`,
  form-list, 7 ops) pushed from a new **F6 "CALC" softkey** on the graph
  screen or typed `calc`/`analyze` (home screen); picking an op pops back to
  the graph and starts the session there, riding the existing `trace_`
  cursor machinery. `graph_screen.{hpp,cpp}` gained the analysis draw path:
  result marker, tangent line for dy/dx, shaded region under the curve for
  fnInt (function mode only, column-based fill off the cached plot-y array
  — new, since no Phase 3 shaded-region primitive existed despite the spec
  assuming one; §8 strip-safe), and a prompt/readout strip. Results store
  TI-style: root/location -> the mode's independent variable (x/t/theta),
  headline value -> Ans. Help screen gained the command + F6 CALC entries.
- New host suite: `tests/host/test_analysis.cpp` (117 checks) — the three
  numeric primitives directly, `analyze_*` in all three modes (spec
  acceptance cases: max of `4-x^2` at 0, intersect of `x`/`x^2` at 0 and 1,
  dy/dx of `x^2` at 3 = 6, integral of sin 0..pi = 2, parametric slope on
  the unit circle, polar area of a circle in both radian and degree mode),
  and the `AnalysisSession` state machine incl. the intersect
  same-curve-refusal case.

Decisions recorded as **D29** (see `decisions.md`): P4-6 (intersect =
cursor-cycle) and P4-8 (polar fnInt = area only) resolved; min/max keep the
TI "Guess?" step in the UI but Brent's method only uses the bracket,
ignoring the guess value — a judgment call to revisit on hardware.

Known limitations / deferred:
- Intersect can't find parametric/polar curves that cross at different
  parameter values (same-independent-variable crossings only).
- Min/max "Guess?" step is UI-only, not fed to the solver's bracket.
- No arc-length option for polar fnInt (area only, per D29/P4-8).
- Phase4-spec.md §4.3/4.5's assumed Phase-3 shaded-region primitive doesn't
  exist; the fnInt shading in `graph_screen.cpp` is new, function-mode-only.

Still HW-PENDING: the full 4B on-device batch — F6 CALC menu on the physical
keyboard, cursor feel riding curves in all three modes, shaded fnInt region
and tangent-line rendering, result-store-to-variable behavior, and the
min/max Guess-step judgment call — plus the older Session 11/12/15/16
batches; then **3D.14** (the combined Pico 1 pass, D18); then **Phase 4C**
(complex numbers, phase4-spec.md §5).

## 2026-07-20 — Session 16: Phase 4A — matrices + numeric solver (D28)

All of 4A.1-4A.9 in one pass. Three user calls taken upfront via a question
form (TI-style `[A]`-`[J]` matrix syntax; eigenvalues error on complex pairs
rather than a partial answer, since complex support is 4C; solver ships as
both a form screen and inline `solve()`), recorded as **D28**. Host suite grew
**716 -> 953 checks**, 0 failures; lint clean (five real clang-tidy findings
fixed: branch-clone, an analyzer null-path in `augment`, `std::max`, a dead
store, a missing `const`); format applied; both boards build with no new
warnings (pre-existing `home_screen` strncpy warnings remain); flashed to the
Pico 2, warm boot verified over serial.

- **`matops` + `MatrixStore`** (`src/math/matrix.{hpp,cpp}`): free functions
  over 2-D `Array`s (listops-style streaming — the spec's reference-returning
  `Matrix` class sketch doesn't fit the get/set PSRAM `Array`): add/sub/mul/
  scalar, transpose, LU determinant (direct for <=3x3), Gauss-Jordan inverse,
  rref/ref/rank, powers (`^-1`/`^0`/`^n<=100`), reshape (row/col-overlap
  preserving, for the editor's DIM), QR eigenvalues (Givens Hessenberg +
  Wilkinson shift, n<=10, real-only — a complex conjugate pair is the
  "Complex eigenvalues" error per the user's D28 call), descending 1-D list
  output. `MatrixStore` holds [A]-[J].
- **Persistence** (`src/math/matrices_persist.cpp`): `/picocalc/matrices.dat`,
  magic **PCM1**, the `lists_persist` pattern (all-or-nothing PSRAM load);
  wired into `main.cpp` boot + late-init retry.
- **`[A]` expression layer** (`src/math/mat_expr.{hpp,cpp}`): a recursive-
  descent evaluator (matrix ops aren't element-wise, so this isn't a
  listexpr-style lift) covering `[A]*[B]`, `2*[A]`, `[A]/3`, `[A]^-1`,
  `[A]^T`, `[A]^n`, `[A](r,c)` element access, `det`/`rank` inline scalars,
  `inverse`/`transpose`/`rref`/`ref`/`augment`/`identity`, `dim`/`eigenvals`
  whole-form list results, `-> [C]`/`-> lk`/`-> a` stores, a persistent
  MatAns buffer. Routed first in `home_screen`'s `evaluate_input`. Verified
  `[`/`]` are typeable (`kPrintable` + pass-through).
- **`matrix`/`mat` editor** (`src/apps/matrix_editor.{hpp,cpp}`): grid
  editor, TAB cycles [A]-[J] + Ans (read-only), F7 DIM, F8 clear, strip-safe
  cached render (§8).
- **Numeric solver** (`src/math/numeric_solve.{hpp,cpp}`): bisection to a
  tight bracket + Newton polish, Newton-from-midpoint fallback when there's
  no sign change, `lo == hi` = explicit-guess form, solve variable saved/
  restored. Reused by 4B's zero/intersect later.
- **`solve`/`solver` form screen** (`src/apps/solver_screen.{hpp,cpp}`):
  equation (optional top-level `=`), variable cycle, Lower/Upper/optional
  Guess; root -> variable + Ans; residual + iterations shown.
- **Inline solve** (`src/math/solve_expr.{hpp,cpp}`): `solve(f,x,lo,hi)` /
  `solve(f,x,guess)` / `solve(lhs=rhs,...)` substituted to numeric literals
  pre-evaluation (innermost-first, like the list reductions) — composes in
  any expression.
- **Pools grown** for the matrix population: `ArrayStore::kSlabCount` 12 ->
  28 (+32 KB bss), `kMaxPsramRegions` 12 -> 24; `kMaxCatalogEntries` 56 -> 72
  (12 help-only rows: matrix functions + `solve`).
- New host suite: `tests/host/test_matrix.cpp` (199 checks, incl. the
  `mat_expr` layer + the PSRAM tier) and `tests/host/test_solve.cpp` (27
  checks).

Known limitations / deferred:
- **Pico 1 bss is now ~188 KB of 264 KB** (~76 KB stack/heap headroom) —
  flagged for the 3D.14 Pico 1 pass; the knob is `ArrayStore::kSlabCount`.
- No matrix literals on the home screen — the editor is the only entry path
  for populating [A]-[J] (matches D28's syntax call; watch on device).
- `dim`/`eigenvals` are whole-form results (list-valued) and can't nest
  inside a larger expression.
- Element stores (`5 -> [A](2,3)`) are editor-only, not available inline.
- A pre-existing unicode `×` in `decisions.md` was fixed in passing (found
  by the markdown validation pass).

Still HW-PENDING: the full 4A on-device batch (bracket typing feel, matrix
editor, `[A]*[B]->[C]` round-trip, det/inverse/eigenvals spot-checks,
`matrices.dat` first-save + power cycle, solver screen + inline `solve()`,
>16x16 PSRAM-tier timing) — see the HW-PENDING table above — plus the older
Session 11/12/15 batches; then **3D.14** (the combined Pico 1 pass, D18);
then Phase 4B.

## 2026-07-20 — Session 15 (part 2): Phase 3 sub-phase 3D — inference + stat plots (D27)

All of 3D.1-3D.13 in one pass (3D.14, the combined Pico 1 pass, remains —
it needs the physical board swap). Host suite now **716 checks** (new
`test_infer`, 91), lint clean, both boards build (Pico 1 text ~305 KB,
bss ~147 KB/264 KB), flashed to the Pico 2. Conventions recorded as
**D27** (resolves P3-5 + P3-6).

- **`math::stats` inference** (`src/math/infer.{hpp,cpp}`): z (1/2-samp,
  summary), t (1-samp/2-samp/paired, Data or summary, pooled or Welch
  with fractional df), 1/2-prop z, chi-square GOF + 2-way (columns =
  l1..lk), one-way ANOVA (groups = l1..lk), linreg slope t-test; the six
  interval families. `Alt` (!=, <, >) on mean/prop/slope tests;
  p-values via new one-sided `dist` survival functions (`normal_sf`,
  `t_sf`, `chisq_sf`, `f_sf` — far-tail precise). Lightweight streaming
  `mean_sd` (no quartile selection) for the t machinery.
- **`test` command** (alias `infer`) → 15-kind form screen with
  Data/Stats source toggle, list pickers, InputLine numeric fields,
  H1/pooled/count cycles; results as cached lines (§8).
- **StatPlot layer** (`src/graph/stat_plot.{hpp,cpp}`): scatter,
  xy-line, histogram, modified box plot (1.5-IQR outlier marks, fixed
  bands), normal probability plot (Blom). Cache/draw split for strip
  safety: recompute caches bins/five-numbers/sorted+quantile Arrays;
  render only streams and draws. Plot1-3 config via the `plot` command
  (persisted — **PCG4**, one-time graph-state reset on first boot);
  graph screen draws plots under curves; **`Z` = ZoomStat**.
- **Reference vectors**: `tests/host/gen_infer_vectors.py` (mpmath).

Remaining in Phase 3: on-device eval (Sessions 11/12/15 HW-PENDING) and
**3D.14** — the combined Pico 1 pass (D18): reflash `build/pico/…uf2`,
Phase 2 sweep + Sessions 8/9 fixes + Phase 3 acceptance + strip-render
idempotency of every §8 screen, map-file re-check.

## 2026-07-19 — Session 15 (part 1): Session 14 observation fixes — storage health (D26)

Implemented the logged Session 14 batch (`session14-observations-verbatim.md`):

- **Retry-forever** (D26): the D14 30 s late-init window is now only the
  fast phase; unhealthy SD/PSRAM retry on a 10 s heartbeat indefinitely.
  `run_self_tests()` skips green subsystems (the PSRAM word test
  bump-allocates per run — must not repeat forever).
- **SD hot-plug**: DET pin polled ~1 s in the main loop. Eject →
  `Storage::on_card_removed()` (f_unmount + `sd::invalidate()`),
  `g_sd_test = kNoCard`; insert → immediate retry. Persisted state
  loads exactly once per power-on (re-insert never clobbers the
  session).
- **Red `SD` / `PSRAM` status-bar indicators** while down
  (`ui::set_health_flags` + chrome), clearing on recovery;
  band-invalidated like the battery refresh.
- **Y=/PAR/POL editor**: long expressions truncate with `...` before
  the enable checkbox (stored regression models ran beneath it).

Both boards build, lint clean. HW checks queued in the Session 15 row.

## 2026-07-19 — Session 14: Phase 3 sub-phase 3C — probability distributions (D25)

Session 13's batch was **developer-verified on device** at the start of this
session (HW-PENDING row cleared above), then 3C.2-3C.8 were completed in one
pass. Host suite now **625 checks** (new `test_dist`, 71 checks + parser-path
checks in test_math), lint clean, both boards build, **flashed to the Pico 2**
(boot verified over serial). Conventions recorded as **D25** (resolves P3-4).

- **`math::dist`** (`src/math/dist.{hpp,cpp}`): normal/t/chisq/F
  pdf+cdf+inv and binomial/poisson/geometric pmf+cdf on the 3C.1 cephes
  primitives (`ndtr`/`ndtri`, `incbet`/`incbi`, `igam`/`igamc`/`igami`)
  + `std::lgamma` closed forms. Two-sided CDFs (P3-4 → D25), lower-tail
  inverses, real-valued df, NaN on domain errors, far-tail saturation
  guards (`ndtr` overflows at 1e99), TI integer rule for discrete args.
- **Link fix**: cephes had compiled but never linked into a binary;
  `lgam` pulls an `isfinite()` *function* that neither newlib nor macOS
  libm exports → `src/math/cephes_support.c` shim (in the cephes CMake
  target + host-tests), documented in `drivers/cephes/README.md`.
- **3C.7 registration**: catalog fp3/fp4 casts, 18 rows (47 total,
  `kMaxCatalogEntries` 32 → 56 — `kLookupCount` follows), help FUNC
  summary column now yields to long signatures. The test_math catalog
  check now builds a numeric call at the declared arity (signatures use
  descriptive parameter names, which are not variables).
- **3C.8 `dist` command** → guided form (Distribution/Function cycles,
  InputLine parameter fields with shared named slots, Calculate shows
  the equivalent call + result and updates Ans). Help COMMANDS/KEYS/
  SYNTAX updated.
- **Test infra**: `tests/host/gen_dist_vectors.py` (mpmath, 50-digit
  reference values); new `.venv` + `requirements-dev.txt` policy for
  Python dev-deps (developer rule this session).

Remaining in Phase 3: on-device eval (Session 11/12/14 HW-PENDING rows),
then sub-phase 3D (inference + stat plots), then the combined Pico 1
pass (3D.14, D18).

## 2026-07-19 — Session 13: on-device observation batch — bug fixes + usability (D24)

Worked the verbatim Session 11/12 usage-notes list
(`phase3A-3B-observations-verbatim.md`): fixed the two reported bugs, implemented
the direct requests, parked the design questions on the wishlist. Dispositions
recorded as **D24** (the 3C naming calls move to D25). Host suite now **508
checks** (was 473), lint clean, both boards build (Pico 1 bss ~135 KB/264 KB
after +9 KB of lift-operand buffers), **flashed to the Pico 2** (BOOTSEL cp
path, boot verified over serial — battery + `psram-bulk: OK` heartbeats).

Bugs fixed:

- **Brace-literal broadcast** (`{1,2,3}+2` → "Expected a list"; `{1,2,3}+{2,2,2}`
  → "Bad list element"): the whole-literal test was first/last-char only (so
  `{..}+{..}` misparsed as one literal) and the vector lift knew only l1..l6.
  Fix is general **lift operands** (D24.1): top-level literals and wrapper calls
  evaluate into 4 side arrays bound as extra engine vars — wrapper results now
  compose in expressions too (`cumsum(range(1,4))+1`).
- **Home screen unreachable after graph/HOME interplay**: `switch_to()` at
  depth 1 `replace()`d the stack root (trigger: F4 trace from home), leaving no
  home screen beneath. `switch_to` now never displaces the root (pushes instead).
- **List editor negative numbers** drew in placeholder gray (leading-'-' test);
  placeholder detection is now exact-match on "_"/"---".

Implemented from the notes:

- **`range(lo, hi[, step])`** — inclusive, default step +/-1 toward hi,
  seq-backed, catalog-registered. The quick large-list generator (item 5/7).
- **`mean` / `median` / `stdev` (+`std`) home reductions** via `stats::one_var`,
  and **reduction args generalized to any list expression** (innermost-first) —
  `sum(range(1,10000))`, `mean(l1*2)` (lifts the D22 bare-arg limitation).
- **Aliases**: `?` → help, `list` → lists, `stat` → stats.
- **Stats "Computing..." indicator**: one forced frame before the synchronous
  Calculate (D23 revisit closed).
- **Pi glyph**: `bdf_to_utft.py --map` bakes U+03C0 at 0x7F in the 8x16 font
  (byte-identical regeneration otherwise); layout builder renders identifier
  `pi` as the glyph (host-tested, incl. no substitution inside longer idents).
- Help updated (COMMANDS aliases, LISTS syntax incl. literals/range/reduction
  args, 4 new FUNC rows — catalog at 29/32 entries).

On-device eval of this batch queued in HW-PENDING (Session 13 row) alongside
the still-pending Session 11/12 sweeps.

## 2026-07-19 — Session 12: Phase 3 sub-phase 3B — descriptive stats + all ten regressions (D23)

Continued Phase 3 per next-session.md (the 3A on-device eval still needs the
developer at the keyboard; its checklist stays in HW-PENDING). All nine 3B
tasks (3B.1-3B.9) are code-complete, host-tested, lint-clean, built for both
boards, and **flashed to the Pico 2** (BOOTSEL-volume cp path; boot verified
over serial — `psram-bulk: OK`, battery heartbeat).

- **`math::stats`** (`src/math/stats.{hpp,cpp}`, host-testable through the
  D22 psram_backend seam): `OneVarStats` (plain + freq-weighted),
  `TwoVarStats`, `regress()` for all ten models, `eval_model`,
  `format_model`, display metadata. Spec structs + the project error
  convention (`ok` + static error string).
- **Quartiles without sorting**: weighted rank selection by binary search
  over the order-preserving uint64 image of the doubles — one streaming
  counting pass per bit, all ranks batched into the same passes (<= 64
  total), optional x-range filter. Serves plain quartiles, freq-weighted
  quartiles (integer freq >= 0, freq 0 excludes), and the median-median
  group medians with one code path and zero allocation (D23).
- **Regressions**: polynomial (1-4) via normal equations on
  center+scaled x with binomial expansion back (quartic on year-scale x
  stays conditioned — host-tested); ln/exp/pwr linearized with TI-style
  r/r² from the linearized fit; **logistic + sinusoidal via LM (P3-3
  resolved → D23)** with logit-linearization / frequency-scan seeding;
  median-median via filtered selection (x-boundary ties group by value).
  `r` = NaN where TI doesn't define it; `r²` = 1 - SSE/SST elsewhere.
- **3B.8**: `format_model` emits an engine-parseable model in x
  (`%.10g` coefficients, parenthesized exponents); the stats screen
  writes it to the chosen Y slot, enables it, saves graph state. SinReg
  b/c convert to degrees when the global mode is DEGREE (spec §10).
- **3B.9**: typed **`stats`** command (D20) → `StatsScreen`: form
  (Analysis / lists / Freq / Store / Calculate) + scrollable cached-text
  results; strip-safe (compute in on_key, render draws only). Help KEYS
  + SYNTAX updated.
- **Tests**: `tests/host/test_stats.cpp`, 122 checks — known-answer
  stats (incl. weighted + a 1000-element PSRAM-tier list), all ten
  fits (exact-data recovery for LM models), error paths, and an
  engine-compile + eval cross-check of every generated model string.
  Suite now **473 checks**.
- Deviations from spec sketch: stats structs gained `ok`/`error`; r/r²
  conventions and `converged` semantics per D23; `one_var` returns
  quartiles NaN for n=1.

Same session, after the 3B commit: **task 3C.1 (cephes vendoring) —
done** (see the status addendum above; commit `deps: ...`). The
`TE_FUNCTION0 + arity` registration in `build_lookup` already
generalizes to arity 3-4, so 3C.7 only needs catalog-side fp3/fp4
helpers + headroom.

Next: on-device eval (Session 11 + 12 rows in HW-PENDING), then the
rest of 3C: `math::dist` wrappers (P3-4 naming call at 3C.2), catalog
registration, `dist` helper screen.

## 2026-07-19 — Session 11: Phase 3 sub-phase 3A — Array, lists, list editor (D22)

Started Phase 3 per next-session.md. All five 3A tasks (3A.1-3A.5)
code-complete in one session; both boards build, lint clean, 106 new host
checks (suite now 351), Pico 2 flashed and boot-verified over serial.

**Design departure recorded as D22** (the load-bearing discovery of the
session): the spec's §2.1 `Array` sketch assumed pointer access, but the
PSRAM is SPI-attached and **not memory-mapped** — `platform::Psram` deals
in addresses via `read()`/`write()`, and its allocator is bump-only. The
as-built API is therefore `get`/`set` + `read_range`/`write_range`
(which is also exactly the shape D21's dtype-tag rule wants), and
`ArrayStore` recycles fixed-size storage: 12 x 2 KB SRAM slabs, up to
12 x 80 KB PSRAM regions on a free-list (bounded, fragmentation-free).
The spec §2 got an "as built" note.

What shipped:

- **`math/array.{hpp,cpp}`** — dtype-tagged (D21) 1-D/2-D `Array`,
  tier migration at 256 doubles (slab→region and back), zero-filled
  growth, cap 10000; `math::psram_backend` seam so host tests run the
  identical code against a malloc shim (`tests/host/host_psram_backend`).
- **`math/lists.{hpp,cpp}` + `lists_persist.cpp`** — `ListStore` l1-l6;
  `/picocalc/lists.dat` (magic `PCL1`, per-list dtype+count header,
  elements streamed in 2 KB chunks both ways — a full file can be 480 KB,
  far beyond any SRAM buffer, hence new **`Storage::read_file_range`**
  (f_lseek) in the platform layer). Load is all-or-nothing and returns
  false until PSRAM is up when large lists exist (D14 cold boot); main's
  late-init loop retries it (`late-init: lists loaded`). Saves are
  on-mutation (editor commits, home-screen list stores/sorts).
- **`math/list_ops.{hpp,cpp}`** — sum/prod, in-place sorts (NaN-safe
  total order; PSRAM tier uses an **external merge sort**: 256-element
  sorted runs into a temp region, streaming merge passes ping-ponging
  region<->region, ~6 passes at 10000), cumsum, delta_list, seq (engine
  compile-once, var slot saved/restored), copy — all chunked/streaming.
- **`math/list_expr.{hpp,cpp}`** — the home-screen syntax layer (D22):
  literals, l-refs, `->lk` store, bare-arg reductions substituted as
  numeric literals, wrapper functions, and the **vector lift** — any
  engine expression over l1..l6 compiles once via the new
  `Engine::compile_with(extras)` (l1..l6 bound as per-element variables)
  and evaluates in 256-element chunks. `sort_asc(l1)` bare-arg form
  sorts in place per spec; compound args are by-value.
- **`apps/list_editor.{hpp,cpp}`** — grid editor (3 of 6 lists visible,
  horizontal scroll, append row, type-to-edit via `eval_field`, DEL
  row-delete, F6/F7 sort, F8 clear, global F1-F5 intact), reached by the
  typed **`lists`** command. Strip-safe: visible cells cached as text on
  change; render only draws. Dirty-band tracked.
- **Home screen**: list expressions get first crack in evaluate_input
  (kNone falls through to the scalar engine untouched); `Entry.result`
  widened 24→48 for `{...}>l1` results; scalar-result formatting
  factored. **Catalog** gained help-only rows (fn == nullptr, skipped by
  build_lookup) for the eight list functions; help FUNC column widened
  (kSummaryCol 13→19), KEYS/SYNTAX got LIST EDITOR / LISTS sections.

Testing: `tests/host/test_lists.cpp` (106 checks) covers Array basics +
tier boundaries + recycling, all ops (incl. 5000-element external sort,
NaN ordering, seq edge cases), and ~40 list_expr cases (grammar, stores,
errors, empty lists, formatting truncation, PSRAM-tier lift). test_math's
catalog check was taught about help-only rows (arity check now
registration-only).

Flash: BOOTSEL cp path; note **`cp` exits 1 on macOS with "could not
copy extended attributes"** — harmless, the UF2 lands and the board
reboots (verified: volume unmounted, app re-enumerated, `psram-bulk: OK`
heartbeat + battery line on serial). On-device functional eval is queued
in HW-PENDING (Session 11 row).

Deferred/notes:

- Reductions take bare list names only; list literals can't sit inside
  element-wise arithmetic (both documented in D22 — revisit if 3B wants
  a real tagged-value evaluator).
- List results don't set Ans (scalar Ans preserved — D22).
- The editor's F8 clear is immediate (no confirm) — watch in eval.
- ArrayStore worst case: 24 KB static SRAM (slabs) + 960 KB PSRAM.

## 2026-07-18 — Session 10: pre-Phase-3 deferred-item batch (D9 fonts, rand seed, ZoomFit, axis labels)

Reviewed the deferred-items backlog before Phase 3; the user picked four to
clear first (D10/D14 stay next in line): D9 was easy, ZoomFit is a good
feature, axis tick labels need on-device evaluation (and needed D9's small
font), and rand() needed seeding before statistics work begins.

**D9 font upgrade — done (also D17 permissive-path step 3):**

- Vendored **Spleen 2.2.0** (BSD-2-Clause) under `drivers/spleen/` (8x16 +
  5x8 BDFs + LICENSE + README with regen commands).
- New `scripts/bdf_to_utft.py` converts BDF → the UTFT header layout
  `gfx::Font` already reads (packed row-major bitstream; glyphs composed via
  BBX/ascent). Verified by decoding glyphs back to ASCII art.
- Generated `src/gfx/fonts/spleen8x16.h` / `spleen5x8.h` (ASCII 32–126,
  ~1.5 KB + ~0.5 KB); `gfx::main_font()` is now the 8x16, new
  `gfx::small_font()` is the 5x8. Coyote `font1` is **no longer compiled
  in** — NOTICE.md updated (GPL surface now lcdspi/i2ckbd/pwm_sound only).
- Layout: Spleen's cell has built-in leading (caps ink rows 2–11), so
  16px rows pack tight. `kRowH 14→16` (table, files), `kLineH 14→16` +
  `kVisibleLines 19→16` (help), help scroll indicator moved into the title
  bar. Everything else already scaled off `font.height()` or had roomy rows;
  bar heights and text y-offsets unchanged (caps ink fits).

**rand() seeded** (closed the lint-era backlog item): `math::fn::rand01()`
is now a **xorshift64\*** PRNG (top-53-bits → [0,1) double) with
`seed_rand(uint64)`; firmware `main()` seeds from the SDK entropy source
(`get_rand_64()`, new `pico_rand` link dep). Host tests stay deterministic
under the default seed; 6 new checks (range, determinism, divergence) —
math suite 105→111.

**ZoomFit** (`F` on the graph screen, task 4.7 finally): function mode
refits y over the current x-range (TI behavior); parametric/polar refit
both axes to the curve extent. Sweeps world coordinates through the same
`PointSource`s recompute plots from (kMaxCurvePoints cap; engine vars
saved/restored like recompute). 5% margin, half-unit span floor for flat
curves; no active/plottable curve → no-op. Help KEYS updated.

**Numeric axis tick labels** (task 4.4, deferred since Phase 1 M4): drawn
in the small font at scl grid lines, thinned to >= ~48px (x) / ~24px (y)
apart, origin skipped, placed beside the axes (flipping/clamping at
edges; screen-edge fallback when an axis is off-screen). **`L` toggles
live** — this shipped explicitly as an *evaluation* feature: judge on
device whether it's too distracting; not persisted. Strip-safe (pure
draws in `draw_axes`' const path).

Lint clean (two float-loop-counter findings fixed by switching to the
integer-index grid idiom), both boards build, 216 host checks green.
**Pico 2 flashed same session** (BOOTSEL cp path, ~15 s mount wait
confirmed again); on-device eval queued in HW-PENDING.

**Round 3 (same day) — D10 root-caused, fixed, HW-verified; D14 scoped.**
The deferred-queue review moved to D10/D14:

- **D10 bulk-PSRAM hang: solved.** Reading the vendored driver against
  its PIO program found the mechanism — the PIO takes **8-bit transfer
  counts** (`out x, 8`/`out y, 8`; max 255 bits = 31 bytes/transaction),
  and `psram_write()`/`psram_read()` let the count byte wrap above 27/31
  data bytes, desyncing PIO from the DMA stream (count 0 underflows
  `jmp x--` into a ~2^32-bit shift loop) and wedging the blocking DMA
  wait. Fix: `Psram::read/write` chunk internally (27 B writes / 31 B
  reads, single DMA call + one mutex hold per chunk; also respects the
  chip's ~8 us tCEM). **Un-quarantined** — any length/alignment works.
- **Watchdog-guarded bulk self-test** in `run_self_tests()` (permanent):
  cap-straddling sizes, unaligned start, cross-chunk addressing, 1 KB
  timing. The historical failure is an infinite DMA wait, so the test
  arms a 2 s watchdog with a scratch-register marker — a regression
  reboots once and the next boot skips the test (no boot-loop). Verdict
  repeats on a 30 s serial heartbeat (`psram-bulk:`); diag screen shows
  `PSRAM: word OK, bulk OK`.
- **HW-verified on the Pico 2 same session**: `psram-bulk: OK (1KB
  write 150 us, read 156 us)` — ~6.8 MB/s, roughly 40x the word path.
  Unblocks the Array PSRAM tier (D21 keeps Phase 3 SRAM-only by choice,
  not necessity) and Phase 4 matrices.
- **Serial-capture gotcha found**: pico stdio_usb transmits only with
  DTR asserted — `screen` does that, plain `cat` does not (why captures
  looked dead). New `scripts/serial-capture.py` asserts DTR/RTS for
  non-interactive use: `serial-capture.py [seconds] [match-substring]`.
- **D14 (rail settle)**: software instrumentation is already sufficient
  (late-init timestamps + heartbeats); root cause needs bench time —
  scope plan written into next-session. Unchanged risk profile.

**Round 2 (same day) — eval verdict + fixes.** On-device: screens look
good; **axis labels are keepers**. Three fixes from the eval, flashed:

1. **`L` toggle now persists**: `axis_labels` moved into `GraphState`
   (default on), saved on toggle. Persistence magic bumped **PCG2→PCG3**
   — one-time state reset on first boot with this build (the loader
   falls back to defaults + Phase 1 legacy-file migration, so ancient
   yfuncs.txt content may resurface once; re-enter window/mode and
   resave).
2. **`rand()` rendered as `rand())`** in history: the layout parser's
   empty-arg-list path let `parse_expr` consume the `)` as a stray
   one-char text atom, and `make_paren` then drew its own. Fixed in
   `layout_builder.cpp` (empty args → empty text node); host layout
   test added (suite 33→37).
3. **Tick labels capped at 4 significant digits** (`%.4g`): ZTrig's
   pi/2 steps printed full double precision. **KIV (recorded in
   next-session)**: symbolic ticks (pi, pi/2) for irrational steps, and
   more broadly surd-form / fraction / pi-fraction *answer* display.

---

## 2026-07-18 — Session 9: offline-spin verdict, items 8+9 re-fixed & verified, D18 Pico 1 deferral

**Offline spin on 079a8b2: 8/10 Session 8 fixes verified on-device** — including
the split-F1 trace toggle (the one code inspection couldn't reproduce) and
MODE/graphstate persistence. The two failures were re-root-caused, fixed,
flashed, and **verified on-device the same session**:

- **Item 8 (held-key scroll overrun): the Session 8 drain was a no-op.**
  `Keyboard::poll()` is a two-phase machine — the first call only selects the
  FIFO register and returns kNone; the read lands $\geq10$ ms later. The drain loop
  broke on that first kNone, so it still consumed one event per frame. New
  `Keyboard::fifo_empty()` reports whether the last *completed* read found the
  FIFO empty; the main loop now drains through mid-phase kNones until a real
  empty read (event cap 16 + 250 ms budget as wedge guards). Verified: scroll
  stops at release.
- **Item 9 (battery staleness): the ~1 s target was never achievable** — the
  1 Hz main-loop check read a cache whose internal I2C refresh was still 30 s
  (worst case ~31 s; the observed 2-3 s was a lucky phase). Battery API split:
  `battery_status()` is now cache-only (render-safe, no I2C ever);
  new `battery_poll()` — sole call site, the main loop's 1 Hz check — owns the
  refresh. Cadence set to **5 s by developer call** (stability over a snappy
  charging indicator; an STM32 wedge needs a physical power cycle). Serial
  `battery:` prints on change + 30 s heartbeat instead of every read.
  Verified: status bar follows a charger plug within ~5-6 s — which also
  **confirms the charging-bit decode** (battery was at 84%).

**D17→D18: Pico 1 Phase 2 pass deferred to post-Phase 3** (board swap is
tedious; the board-conditional surface is 4 files; clip logic is shared and
Pico-2-exercised; RP2040 static RAM is 62.5 KB of 264 KB). Folds into Phase 3
task 3D.14. Guardrail added to phase3-spec §8: new `render()`s must be
strip-safe (idempotent, ~$20\times$/frame on Pico 1; no host coverage exists).

**Flash-path revision:** the RP2350 BOOTSEL volume mounts again and
cp-to-volume is preferred — `picotool load` hung for minutes at a black
screen. Gotcha recorded: BOOTSEL reboot needs `picotool reboot -f -u`
(plain `-f` reboots into the application).

**Usage-observation round + six improvements implemented (same session).**
Observations logged (`testdrive-phase2-observations.md` §"round 2"),
designs settled in a quiz with the developer, then implemented:

1. **Graph status bar + top-bleed clip**: GraphScreen now draws the
   status bar (title shows GRAPH FUNC/PARAM/POLAR) and confines plot
   drawing to the plot rows via a tightened pane clip (restored for
   chrome; split panes unaffected — Framebuffer gained pane rect
   getters).
2. **Square ZStandard**: default window y = $\pm8.75$ (= 10·280/320), so
   the standard window is square as displayed.
3. **Typed commands** on home: `cls` (session-level scrollback clear
   via display watermark — recall walk and history.txt untouched),
   `clrhist` (full wipe incl. history.txt), `help`, `diag`, `files`;
   grey right-aligned "type help" hint on the empty input line.
4. **Case-sensitive input** (D19): lowercase folds removed from
   preprocess + store op; `2->A` errors pointedly; `1E10` literals
   still fine (strtod). Stored-var echo now prints lowercase.
5. **DEL/SPACE semantics**: DEL clears (editor rows; WINDOW/table-setup
   fields edit-from-empty; ASK-table row delete), SPACE toggles slot
   enable in editors.
6. **F-key remap** (D20): global F1 editor / F2 window (table: setup) /
   F3 mode / F4 trace / F5 graph↔table, Alt+F5 split (HW-verified via
   diag key echo before implementing), `-`/`=` zoom, F6-F9 freed,
   global F6 diag toggle removed, FILES left the diag screen. New
   shared `apps/nav.{hpp,cpp}` (push_mode_editor, goto_graph_trace).
   Help KEYS/SYNTAX tabs rewritten for the new map.

Both boards build; lint clean; host tests 105+33+72 = 210 checks green
(new case-sensitivity coverage). Flashed to the Pico 2 (cp to BOOTSEL
volume). Next: on-device sweep of the remap + fixes, then close out
Phase 2 (2.24 done, judge 2.25, scope 2.22) → retro → Phase 3.

## 2026-07-17/18 — Session 8: THE Phase 2 test drive (2.24) + same-session fixes

**The full 2.24 checklist passed on the Pico 2** (Pico 1 deferred). Full record:
`docs/notes/testdrive-phase2-observations.md`; raw serial + 2.25 perf baseline in
`docs/notes/testdrive-serial-2026-07-18.txt`. Perf headline: recompute is nowhere
near the bottleneck — parametric pair ~1.0-1.4 ms, function set ~5 ms, polar
~2-5.3 ms, split ~4.1 ms vs the ~200 ms frame push.

**Bugs found on-device, all root-caused and fixed same session (079a8b2):**

- Stuck PSRAM/SD `FAIL` on the diag screen after a cold boot: the D14 late-init
  loop never re-ran self-tests that failed while rails were marginal. Now retries
  inside the 30 s window and prints late-init events over serial.
- Screen-stack leak: editor F4 *pushed* graph even when the editor sat on top of
  it; at kMaxDepth every push silently no-oped ("F4 stops working, ESC fixes
  it"). New `ScreenManager::switch_to` pops/replaces instead.
- Cardioid missing its final arc in degree mode: sweeps dropped the partial last
  step (up to one full step short of THmax). Sources now emit a final sample
  clamped to the range end; radian defaults had the same ~1.9° gap unnoticed.
- Held-key table scroll overran after release (event backlog): main loop now
  drains the key queue before each render.
- Home status bar: tall pretty-printed history entries drew over it (layout
  height checked only after drawing), and battery %/charging went stale under
  event-driven rendering. History now clips at the bar; battery cache polled
  ~1/s with a status-band repaint on change.
- Charging flag read bit 7 of the echoed register ID (always 0) — the Session 6
  "low byte assumption" was wrong. Now `raw & 0x8000` (value-byte bit 7) + a raw
  serial print for confirmation below 95%.
- DEG/RAD (and display mode / FIX digits) reset every boot: MODE-row settings now
  persist in graphstate.dat (**magic bumped to PCG2** — one-time state reset).
- Label lies: ESC/F4 pop to the *previous view* (behavior endorsed, wording
  fixed); table softkeys now standard divided cells; window footer fixed.

**Features from test-drive requests (same commit):** expression eval in all
numeric entry fields via `math::eval_field` (`2*pi`, `pi/180`; parse errors keep
the old value — strtod used to silently commit `2*pi` as 2.0); editor rows that
fail to compile render red; FILES screen (diag F6 → F5) lists /picocalc via the
existing `Storage::list_dir`; home F1 opens the mode-appropriate editor.

**Split-trace note:** "can't start trace inside split" was reported, but code
inspection says F1 is forwarded to the graph pane correctly and the split always
full-redraws. Softkey bar + help now advertise F1; verify the toggle on-device.

**Flash-path note (Pico 2):** macOS stopped mounting the `RP2350` BOOTSEL volume
this session; `picotool info` still saw the device, and `picotool load <uf2>` +
`picotool reboot` flashed fine. That is now the preferred path.

Both boards build; lint clean; 079a8b2 flashed to the Pico 2. Next: developer's
longer offline spin, then fix verification + the Pico 1 pass (see HW-PENDING).

## 2026-07-12 — Session 7: lint baseline clean + Phase 2 start (task 2.1 graph/ extraction)

Two commits: `lint: clang-tidy baseline clean`, `graph: extract Viewport + Plotter`.

**Lint cleanup (closed the "clang-tidy not installed" backlog item):**

- clang-tidy was installed via Homebrew `llvm` (keg-only → `lint.sh` now prepends
  `/opt/homebrew/opt/llvm/bin` when needed).
- Two silent problems found: (1) every TU failed to find newlib/libstdc++ headers
  (clang-tidy replays `arm-none-eabi-g++` commands but doesn't know GCC's built-in
  include paths — `lint.sh` now queries g++ for its search list and passes
  `--extra-arg=-isystem` per dir); (2) clang-tidy exits 0 on plain warnings, so lint
  "passed" while reporting them — `.clang-tidy` now sets `WarningsAsErrors: '*'`.
- Config was also backwards for this codebase (wanted `kmax_depth`-style constants,
  UPPER_CASE enum constants, no `#pragma once`); fixed to kCamelCase + prefix-k and
  dropped checks wrong for embedded (`.at()` needs exceptions; MMIO = fixed-address
  derefs; unchecked printf returns; cognitive-complexity on key dispatchers).
- ~50 mechanical fixes auto-applied (const-correctness, std::min/max, bool literals)
  — **caution**: `--fix` corrupted 4 `const char* arr[]` declarations into invalid
  `const char const*` and const-ified a written-through pointer in
  `Framebuffer::fill_rect`; all caught by rebuild + rerun. `misc-const-correctness`
  pointer analysis is now off (that FP class).
- Real code fixes: `atof/atoi` → `strtod/strtol`; factorial rewrite + `strip_zeros`
  use bounded copies (strcpy/strcat gone); grid-line loops use integer counters
  (float accumulation); `quiet_NaN()` replaces `0.0/0.0`; `Storage::read/write_string`
  const; `rand()` NOLINTed (seeding stays backlogged).

**Phase 2 task 2.1 — `graph/` extraction (per phase2-spec §2/§4):**

- New `src/graph/`: `viewport.{hpp,cpp}` (data↔pixel transform, Phase 1 formulas
  verbatim incl. the width-1 x-spacing), `plotter.{hpp,cpp}` (`PlotStyle`,
  `PointSource` interface, `Plotter` with the 140px discontinuity heuristic and
  the +/-1000 py clamp).
- Design call: GraphScreen **keeps its int16 column cache** (it's what makes trace
  redraws cheap) and replays it through `Plotter`'s pixel-space `begin()/point()`
  path; `Plotter::plot(PointSource&)` feeds the same path, so cached function mode
  and the future evaluate-on-plot modes (parametric/polar) share one segment logic.
- `value_to_py` and all duplicated transform math in recompute/draw_axes/draw_trace
  deleted in favor of `Viewport`.
- New host test `tests/host/test_graph.cpp` (18 checks) locks the transforms to the
  Phase 1 formulas — the refactor is provably behavior-preserving on the math side;
  a visual HW spot-check is queued above.
- **Deviation from spec §14**: trace was NOT generalized into `graph/trace.hpp` in
  2.1 — today's trace is a pixel-column walk over the function cache, and there's no
  second mode yet to generalize over. Folded into task 2.7 (parametric trace).

**Phase 2 task 2.2 — `graph::Mode` + mode-aware `GraphState`:**

- `graph/graph_mode.hpp`: `Mode` (kFunction/kParametric/kPolar — kCamelCase per
  codebase+lint convention, not the spec's UPPER_CASE) + `ModeDescriptor`/
  `descriptor_for()`. Slot counts 7/6/6 per §1/§9 (§3's "(function/polar)" comment
  saying 7 read as a typo). Polar descriptor's `independent_var = 0` = engine theta
  slot.
- `graph/graph_state.hpp`: `GraphState` = mode + Y/parametric/polar slots + shared
  x/y window + t/theta ranges (defaults §5.2/§6.2) + `TableConfig` (§7.1, lives in
  graph/ for layering). **Nested structs, not the spec's flat list**, so Phase 1
  screens keep their `GraphWindow&`/`YFunctions&`; save/load deferred to 2.23 with
  the migration (no dead persistence code).
- `apps::graph_model`: structs moved to graph/, apps keeps `using` aliases —
  zero churn in screens; globals are now references into `graph::state()`.
- Parametric/polar slots use `config::kMaxExprLen` (256) per §9; Y-slots stay 96
  until 2.23 (yfuncs.txt buffers sized to it).
- test_graph.cpp grew descriptor + defaults checks (host total now 144).

**Phase 2 tasks 2.3 + 2.4 — FunctionSource, engine sweep slot, ParametricSource:**

- `graph/function_source.{hpp,cpp}`: PointSource iterating viewport pixel columns
  through `eval_compiled` — Phase 1's recompute inner loop wrapped; GraphScreen now
  fills its cache from it (behavior identical).
- `Engine::eval_compiled(handle, var_slot, value)` overload — Phase 1 hardcoded the
  X write (§5.3/§14); 2-arg form delegates with the X slot. Parametric sweeps
  `'t'-'a'`; polar (2.8) will sweep `Variables::kTheta`.
- `graph/parametric_source.{hpp,cpp}`: t sweep with integer step counter +
  endpoint slack (1e-9) — `[0,2pi]` at `2pi/63` emits exactly 64 points; a point is
  defined only when both x(t) and y(t) are finite.
- Host tests: swept-slot checks (t/theta/X-compat), unit-circle sweep, degenerate
  zero-step case. Host total now **161 checks** (79 math + 33 layout + 49 graph).

**Phase 2 task 2.5 — SlotEditorScreen base + parametric editor (D15):**

- Editor architecture decided (D15): one `apps::SlotEditorScreen` base owning
  selection, InputLine editing, dirty-band row invalidation, key dispatch, and
  the render loop; per-mode subclasses provide labels/text/toggle/clear/checkbox
  + an `after_commit` hook. Chosen over both "one mode-aware Y= editor with
  if-branches" and "three duplicated screens" — the D13 invalidate footgun now
  lives in one file, and polar (2.9) should be ~50 lines.
- Commit 1 was a pure extraction (Y= behavior unchanged — same constants, same
  draw calls); commit 2 added `ParamEditorScreen`: 6 pairs as 12 rows (22px),
  pair checkbox on the X row, auto-enable when both halves non-empty, X-commit
  auto-focuses an empty partner (§5.1), F3 clears one field and drops the
  enable when the pair goes incomplete.
- **Not yet wired**: no navigation reaches the parametric editor until the mode
  selector (2.22), and its slots don't persist until the GraphState migration
  (2.23) — both deliberate, per spec task order.
- HW-PENDING: Y= editor visual/behavior spot-check after the extraction (queued
  with the 2.1 graph check).

**Phase 2 tasks 2.6 + 2.7 — mode-aware window screen; parametric plot + trace:**

- WindowScreen: fixed 6-field mapping → mode-driven field table; parametric
  prepends Tmin/Tmax/Tstep (§5.2 order) pointing into `graph::state()`; rows
  tighten to 28px when 9 fields; selection re-clamped on activate. Polar theta rows
  = 3 more table lines at 2.10.
- GraphScreen mode-branched: parametric recompute sweeps `ParametricSource` per
  complete enabled pair into a clamped (px,py)-per-step cache
  (`kMaxCurvePoints` = 340/pair ≈ 8 KB; default Tstep uses 64; tiny Tstep
  truncates — documented limitation). Undefined steps keep their index so the
  trace t-readout stays aligned.
- Trace generalized to `graph::TraceCursor` (index = pixel column in function
  mode, parameter step in parametric; clamped stepping host-tested). UP/DOWN
  cycles the active slots of the current mode; readout "P<n> t= x= y=".
- Graph F5 now pushes the parametric editor in parametric mode ("PAR" softkey).
- Host total **165 checks**. Week 11–12 subtotal (2.1–2.7) is code-complete;
  acceptance ("circle + Lissajous plot with trace") needs mode switching on
  device → argues for pulling a minimal 2.22 forward.

**Minimal 2.22 pull + built-in help (2.26–2.28, pulled from week 16):**

- MODE screen "Graph mode" row cycles FUNC<->PARAM (`graph::state().mode`);
  polar joins the cycle with 2.8–2.11. Mode unpersisted until 2.23.
- `math/catalog.{hpp,cpp}`: `FnDescriptor` table for all 17 parser functions;
  `build_lookup` registers functions by iterating it (variables stay inline).
  Host test asserts every catalog signature parses via the real engine — the
  drift guard §10 asks for. `kLookupCount` sized by `kMaxCatalogEntries` (32).
- `apps/help_screen`: FUNC tab (catalog-driven: signature + summary), KEYS tab
  (per-screen key map incl. PARAM-era keys), SYNTAX tab (store op, e/E rules,
  ans, factorial, angle mode, graph modes, history). Home F5 = "HELP"
  (previously unassigned). All content in flash — no SD dependency.
- **Content caveat**: KEYS reflects the current keymap; the F-key layout
  rethink (feedback 7) is still open — revise help strings if it lands.
- Host total **183 checks** (97 math + 33 layout + 53 graph).

**Polar week (2.8–2.11):**

- `graph/polar_source.{hpp,cpp}`: theta sweep (integer step counter + endpoint
  slack, same as parametric) writing `Variables::kTheta`; Cartesian conversion
  honors angle mode (§6.3) — in degree mode the range is degrees and
  `r*cos/sin` converts accordingly. Host tests: cardioid (radians, 64 points,
  starts (2,0)), r=1 circle in degree mode hitting the four axis points.
- `apps/polar_editor`: SlotEditorScreen subclass — r1..r6, palette label
  colors, auto-enable on non-empty, ~50 lines (D15 paying off as predicted).
- WindowScreen: polar prepends THmin/THmax/THstep; the name column now sizes
  to the longest field name (function/param layout unchanged at 5 chars).
- GraphScreen: `recompute_polar` shares the parametric (px,py)-per-step cache
  (only one parameter mode is active at a time — no extra 8 KB); helpers are
  now mode-switched (`param_style()` = parametric|polar); F5 routes to the
  polar editor ("POL" softkey); trace readout "r<n> th= x= y=" with theta in
  current angle-mode units. Theta var saved/restored around the sweep.
- MODE screen graph-mode row cycles FUNC/PARAM/POLAR; help KEYS/SYNTAX updated.
- Host total **188 checks** (97 math + 33 layout + 58 graph).
- Acceptance queued for HW: cardioid `1+cos(theta)`, rose `2*sin(3*theta)`,
  both angle modes (spec week-13 acceptance).

**Task 2.23 (pulled from week 16) — unified GraphState persistence:**

- `GraphState::save/load` → `/picocalc/graphstate.dat`: "PCG1" magic +
  size-guarded raw image (GraphState is static_assert'd trivially copyable).
  Layout change = bump magic → old image rejected, defaults/migration apply.
  Impl in `graph/graph_persist.cpp` so host-test links stay platform-free;
  6.5 KB image buffer is static (Pico stack is too small).
- `apps::load_graph_state`: unified image first; on miss, one-time migration
  from window.dat + yfuncs.txt, then writes unified. Old files ignored, not
  deleted. `save_functions`/`save_window` = thin wrappers over the full save;
  param/polar editors + MODE graph-mode row now persist their changes.
- Y-slots grew 96 → `config::kMaxExprLen` (256) per §9 — safe now that the
  yfuncs.txt writer is gone (its buffers were the 96 constraint).
- HW-PENDING: first boot after flash must migrate existing Y-funcs/window;
  parametric + polar curves and mode must survive a cold power cycle.

**Tasks 2.12–2.18 — table view:**

- `apps/table_model.{hpp,cpp}` (split out of table_screen for host-testability
  — not in the spec's file list): column mapping per mode (enabled slots in
  order, gaps skipped; parametric = two columns per pair, §7.3) and
  `evaluate_table_row` (per-slot compile/eval/free; syntax errors → NaN
  column). Per-row compile is the simple/spec-shaped path — if scroll feels
  slow on HW, the lever is compiling once per regenerate (note for 2.25).
- `TableSetupScreen`: Start/Step/Independent(AUTO/ASK); immediate-apply +
  unified save (deviation from the §7.1 mock's F1:SAVE/F2:CANCEL — matches
  the WINDOW screen convention; revisit if it feels wrong on-device).
- `TableScreen`: 17 visible rows evaluated into a cache once per change
  (dirty_ flag — same strip-render pattern as GraphScreen); auto mode
  scrolls infinitely both directions (row n can be negative); ask mode holds
  up to 32 entries (oldest dropped when full; ENTER adds via the detail-line
  InputLine, F5 deletes); LEFT/RIGHT shifts the 3 visible dependent columns
  with </> overflow markers; detail line = full-precision selected row.
- Entry point: **Graph F4 "TBL"** (was the free softkey slot); F3/ESC pops
  back to the graph. G-T split (F4 in the mock) comes with 2.19.
- Host total **202 checks** (97 math + 33 layout + 72 graph).

**Tasks 2.19–2.21 — split-screen graph|table (D16):**

- `gfx::Framebuffer::set_pane_clip/clear_pane_clip` (§8.1): a rect composing
  with the strip window, enforced in set_pixel + fill_rect (all primitives
  funnel through them — verified before touching this HW-verified code).
- **Horizontal split** (P2-1 → D16): graph pane rows 0–138 at full 320px
  width — column caches, trace x-mapping, and plot code untouched; only the
  viewport height shrinks. Table pane rows 142–298 (7 rows), divider between,
  white edge marks the focused pane.
- GraphScreen/TableScreen: geometry constants became members with
  `set_pane`/`reset_pane` (set_pane marks dirty — cached py depends on
  height). SplitScreen **reuses the singletons** — no duplicated caches, no
  forked trace/window state; on_deactivate resets panes so pushed screens
  (setup, editors) render full-screen and return cleanly.
- Trace sync (2.20, option c nearest-row): `GraphScreen::trace_value/
  sync_trace_to_value` + `TableScreen::selected_value/highlight_value` —
  works in all three modes (pixel column in function, nearest parameter step
  in parametric/polar). Option b (trace steps by table-step) KIV after the
  test drive.
- Keys (D16): F4 = switch graph↔table (full-screen) / pane focus (split);
  F9 (Shift+F4) toggles split from graph or table; ESC exits; table-focused
  F3 exits (its "GRAPH" meaning) while graph-focused F3 still zooms out.
- HW-PENDING: split rendering on the Pico 1 strip renderer (clip-rect
  compose), sync feel, pane sizes.

---

## 2026-07-11 — Session 6: STM32 fw v1.6 (battery works) + dirty-band partial rendering

**Developer hardware work**: updated the STM32 keyboard firmware to **v1.6** (not the
v1.2 the notes suggested; `PicoCalc_BIOS_v1.6.bin` is in the repo root). **The battery
indicator now works on-device** — the missing register 0x0B was indeed just old
firmware; no code change was needed, as predicted. Still to check under v1.6: charging
color/bit, phantom keys after a battery refresh, Shift-on-arrows, F10 (see the queue).

**Dirty-band partial rendering** (task 5.6 part 2, decision **D13**) — the last big
Phase 1 code item. The ~200 ms per-keypress latency is SPI push time, which scales
with pixel count, so:

- `ui::Screen` grows opt-in dirty-band tracking: `track_dirty()` + `invalidate(y0, y1)`
  (row band, full width); `take_dirty()` consumed per frame. Non-tracking screens
  keep full-frame redraws; `ScreenManager` fully invalidates any screen that surfaces
  to top of stack.
- `Framebuffer::render_frame()` takes the band and renders/pushes only those strips
  (both strip mode and the Pico 2 full-buffer path, which now treats its buffer as
  scratch). Empty band → render skipped entirely.
- Home screen: typing/recall/ESC = input band (~28 of 320 rows → ~20 ms expected);
  Enter = everything above the softkeys (also refreshes battery/mode status); history
  scroll = history band. Y= editor: per-row bands (~26 rows) for edit/select/toggle.
- Graph screen intentionally left full-frame (trace/zoom touch ~280 rows anyway — D13
  "revisit when").

Both boards build; 106 host checks green (host tests don't cover `ui/`).

**HW verification round 2 (same session, live with the developer over USB serial):**

- **Dirty-band rendering verified on Pico 1**: typing/recall/ESC instant, Enter,
  history scroll, Y= editor select/edit/toggle, all screen switches — no stale rows
  or seams anywhere. 5.6 closed.
- **Battery**: % displays correctly (100%). Found + fixed: on cold power-on the STM32
  is still booting when the first frame renders, so the first read failed and the
  10 s backoff pinned "--" in the status bar. `battery_status()` now has a 10 s boot
  grace (2 s retries that don't count toward the give-up cap). Verified after a
  power cycle: % appears at the first keypress ~2 s in.
- **STM32 v1.6 keyboard behavior unchanged from v1.2**: Shift+arrows still swallowed
  (diag serial shows the kShift press arrive with *no* arrow event), F10 still never
  emitted (Shift+F5 → F5). D12's Alt/Ctrl view-scroll stands. No phantom keys after
  a 40 s idle spanning a battery refresh.
- **Charging color inconclusive**: at 100% the charger is idle, so the charging bit
  being 0 proves nothing. Retest when the battery is below ~95% (queue row).

**HW verification round 3 (same session): rest of the queue cleared on Pico 1.**

- **Pretty math**: mostly right on first look, but `1/sqrt(2)` rendered inline —
  a function call parses to an HBox, which D2's is-simple check didn't accept.
  Fixed: calls (recognized structurally, `HBox[alpha-name, paren]`) and
  superscripts now count as simple operands, so `1/sqrt(2)` and `x^2/2` stack
  (D2 revision; 6 new layout tests, 33 total). Re-verified on-device.
- **Verified**: store op `2->A`/`A+1`→3 (`-` and `>` type fine), trace + S/T
  presets, mode toggles (status bar follows), reboot-to-bootloader (mounted
  RPI-RP2 — used it for the final reflash), SD card r/w self-test OK on the
  diag screen + history persistence. That completes the 5.7 exit test on Pico 1.

**Pico 2 (RP2350) bring-up (same session, continued): display path works;
cold-boot PSRAM/SD root-caused (D14).**

- **First flash ever on Pico 2.** The untested full-framebuffer display path
  **works**: home screen renders, diag shows "Pico 2 (RP2350)", color bars
  correct, keyboard + battery fine. (BOOTSEL volume is `RP2350`, not `RPI-RP2`.)
- **PSRAM + SD both failed on cold power-on, both fine on warm reboots.**
  Debugged over three instrumented flash cycles (buffered init trace dumped
  over USB serial after boot; timestamps). Measured: PSRAM reads zeros at
  0.5 s, near-correct data (bit-shifted — analog marginal, same at 75 MHz and
  18.75 MHz SCK) at 0.6-2.5 s, perfect at 7.5 s. SD answers CMD0/CMD8 cold but
  never completes ACMD41 until ~7.5 s, then inits instantly (R7 voltage echo
  clean). **The peripheral rail needs ~5-8 s to settle after cold power-on
  with the Pico 2 module**; Pico 1 doesn't show this. Matches community
  reports (RP2350 PSRAM cold-boot failures; fuzix SD failure on PicoCalc
  Pico 2, clockworkpi/PicoCalc#12).
- **Fix (D14): deferred late-init.** Boot stays instant; the main loop
  retries PSRAM (`Psram::reinit()` — chip reset via the existing PIO, no
  PIO/DMA re-allocation) and SD (`Storage::init()`) every 2 s for the first
  30 s. Late storage arrival re-runs self-tests + loads history/variables/
  graph state and refreshes the screen.
- Debug harness worth remembering: `stty -f /dev/cu.usbmodem* 1200` works on
  RP2350 for no-touch reflash; boot prints race USB enumeration, so buffer
  init logs and dump them once `stdio_usb_connected()` (or just late).
- **Verified on Pico 2 (cold power-on, 2026-07-12):** with the D14 late-init,
  a cold boot ends with the diag screen showing PSRAM OK + SD OK (came up
  before the developer even opened diag). Instant boot preserved.

Full flash-test-fix loop on Pico 1 with live USB-serial capture. Three flash cycles.

**Verified working** (removed from the HW-PENDING queue): evaluation/history, input
recall + view scroll, `e`/E-reserved, HOME key, ESC-exits-diag, graph colors, shifted
F-keys, graphing with zoom, and the `1e10` display fixes from this session.

**Graph profiling (5.6 part 1) DONE**: `graph recompute:` 15.3-17.1 ms for two enabled
functions (sin(x), x^2-3) on Pico 1 — well under the 50 ms target. Evaluation is not
the bottleneck; the ~200 ms full-frame display push is (dirty-rects = 5.6 part 2).

**New bugs found on-device and fixed** (HW-found, host tests added where possible):

1. **`1e10` displayed as "1" / result "10e9".** Two independent bugs: (a) the layout
   builder had no scientific-literal support and silently rendered a *truncated* tree —
   fixed by consuming `[eE][+-]?digits` after a number AND falling back to whole-string
   plain text whenever input is left unconsumed (also un-breaks `2->A` and multi-arg
   calls in history); (b) the Pico SDK's printf emits unnormalized `%e` mantissas at
   exact powers of ten ("10.000000000e+09") — host libcs don't, so host tests couldn't
   catch it; `normalize_mantissa()` fixes the output in both sci paths. +10 host checks.
2. **STM32 keyboard-controller forensics** (diag key echo over serial):
   - Shift on arrows is swallowed (STM32 emits shift-release, then a plain arrow) →
     view-scroll rebound to **Alt/Ctrl+UP/DOWN** (both pass flags through; D12 revised).
   - Shift+F1..F4 → scan codes 0x86-0x89 (F6-F9) confirmed. **Shift+F5 emits plain
     F5** — F10 does not exist in this STM32 firmware (decode keeps 0x8A for future fw).
   - **The battery register (0x0B) is unsupported by this unit's STM32 firmware**:
     reg 0x01 answers, 0x0B times out (100 ms) at select or read. Indicator shows "--";
     `battery_status()` stops after 5 consecutive failures until reboot.
   - **Hammering the STM32 wedges it** (the Session-4 build's broken backoff retried
     every strip): keyboard dead until a *physical power cycle* — the STM32 is not
     reset by USB reflash. Rule: pace all STM32 traffic, never poll aggressively.

Both boards build; 106 host checks (79 math + 27 layout). Battery debug instrumentation
removed after verification. Remaining for phase 1 close-out: SD/persistence (FAT32 card),
store-op typing, trace/S+T presets, mode/reboot 5.3, full exit test 5.7, Pico 2 bring-up.

---

## 2026-07-11 — Session 4: battery level indicator; first HW-test attempt stalled

HW verification of the polish fixes started: new firmware flashed to Pico 1 over the
1200-baud reset, serial capture attached. The diag-screen key tests were run **but the
serial log came back empty** — then the developer suspected a flat battery and paused.
Diagnose the capture path when the device returns (the key echo should print every
press; an empty log means the capture, power, or USB path failed — not the firmware).

That pause surfaced a gap: nothing displays battery level. `platform::read_battery_info()`
existed since M1 (STM32 register: percent + charging bit) but had no UI. Added:

- **`platform::battery_status()`** — cached accessor: refreshes at most every 30 s and
  only while the keyboard poll state machine is idle (new `Keyboard::bus_idle()`).
  The raw read blocks ~16 ms and shares the 10 kHz I2C bus with the keyboard's
  two-phase FIFO poll — an interleaved read would be decoded as FIFO data and produce
  phantom key events, hence the guard.
- **Status bar** (chrome, all screens): battery icon + percent at the far right; green
  above 50%, amber 21-50%, red at 20% and below, cyan while charging; "--" when
  unavailable.
- **Diag screen**: "Battery: N% (charging)" line.

Both boards build; 96 host tests still pass (feature isn't host-testable — HW rows
queued). **The on-device firmware is now one build behind** — reflash before resuming
the HW checklist.

---

## 2026-07-11 — Session 3: Phase 1 polish from test-drive feedback

Implemented all five actionable items from the Session-2 feedback entry (decisions
D11, D12). Both boards build; host tests 96/96 (6 new `e` checks); clang-format run.

1. **Graph colors** — new `colors::kGridLine` rgb(60,60,60) for grid lines (axes stay
   white); Y7 palette slot dark green → yellow rgb(250,220,40).
2. **Diag screen exit** — ESC now pops the overlay (F6 already toggled); added an
   on-screen "F6 or ESC exits." hint. Removed `GraphScreen`'s unreachable F6 handler
   and fixed its softkey label (F6 said "Y=", now "DIAG").
3. **Input history (D12)** — UP/DOWN walk past inputs shell-style (in-progress line
   stashed and restored); Shift+UP/DOWN scroll the history view. Supersedes 5.5's
   UP-on-empty single recall.
4. **`e` constant (D11)** — `build_lookup()` no longer binds letter 'e', so tinyexpr's
   builtin Euler constant resolves; `->e`/`->E` store returns "E is reserved".
5. **HOME key** — global intercept in `main.cpp` (like F6): pops to the home screen
   from any screen via new `ScreenManager::pop_to_root()`; on the home screen it
   falls through to the input line's cursor-to-start.

README per-screen usage updated. On-device verification for all five queued in the
HW-PENDING table (the shift+arrow reporting is the one real HW unknown — D12 names
the fallback). KIV: F-key layout rethink (feedback item 7).

**Addendum (same day)**: developer corrected the F-key picture — F1-F5 are physical,
F6-F10 are Shift+F1-F5 *translated by the STM32 into distinct scan codes* (that's how
F6 opened diagnostics). Extended `Key` to kF10 and decode to 0x8A (0x87-0x8A assumed
from the 0x81-0x86 pattern; HW-PENDING). This translation behavior cuts both ways for
D12: the STM32 demonstrably remaps shifted non-printables, so Shift+UP/DOWN may well
arrive as something other than arrow-plus-shift-flag — verify early.

---

## 2026-07-11 — Session 2: Phase 2/3 specs imported + consistency pass

Imported the developer's drafts of `phase2-spec.md` and `phase3-spec.md` (from
`picogc_phase2_3.zip`) into `docs/phases/` and reconciled them against the Phase 1
code and the committed Phase 4 spec.

**Added**: built-in help planned into Phase 2 (new §10; tasks 2.26–2.28, ~9 hrs;
total now ~110 hrs). `HelpScreen` with Functions/Keys/Syntax tabs, entry Home F5
(unassigned in Phase 1). Function catalog driven by a `math::catalog` descriptor
table that `build_lookup()` also consumes — one source of truth so help can't drift
from the parser. Motivated by test-drive feedback item 6 (entry below).

**Consistency fixes applied to the drafts**:

- phase2 §5.3/§6.1: corrected engine claims — `eval_compiled` hardcodes X (task 2.4
  parameterizes the swept slot), and `theta` is its own variable slot (`kTheta`),
  which the polar sweep drives (draft claimed theta would be aliased to `t`).
- phase2 §8.1/§14: framebuffer clips strip-only (vertical); split-screen needs a real
  clip-rect — added to task 2.19 (draft assumed clipped rendering already sufficed).
- phase2 §12: removed unmeasured "~400K evals/sec benchmarked" figure (5.6 is still
  HW-PENDING); replaced with a pessimistic bound.
- phase2: `TableConfig` moved `apps::` → `graph::` to keep apps→graph layering;
  header/total hours fixed (~120 vs ~101 → both ~110 incl. help).
- phase3: header hours 160→170 (matches task tables); dropped "reuse Phase 1's
  numeric solver" (none exists — the solver is Phase 4 §3.4; 3C uses a local
  bisection); `extern` globals → singleton accessors per project convention; noted
  tinyexpr is fixed-arity (no default args) for parser registration (3C.7).
- phase4-spec: weeks renumbered 16–25 → 26–35 (it predates Phase 3's existence;
  Phase 3 occupies weeks 17–25).
- README Phase 2 line updated ("multi-function graphing" already shipped in Phase 1).

**Left as-is (deliberate)**: Phase 2 `GraphState` sizes slots at `kMaxExprLen` (256)
vs Phase 1's 96-char `YFunctions` — persisted struct grows to ~6.4 KB, fine; the
Matrix-vs-Array reconciliation stays deferred to Phase 4 start (phase3 §10 records it).

---

## 2026-07-11 — Test-drive feedback (on-device, Pico 1)

Developer used the calculator for a while on hardware. Observations, each diagnosed in
code this session. No fixes applied yet — several need a design decision first.

1. **Graph grid too bright.** Grid lines use `colors::kGrayLine` = rgb(200,200,200) —
   near-white on the panel (`graph_screen.cpp draw_axes`). Proposal: add a dedicated
   dark-gray `kGridLine` (~rgb 60,60,60) for the grid; axes stay white. Don't darken
   `kGrayLine` itself — it's also the history-expression text color and hint text.
   Palette on black bg: Y7 dark green rgb(0,120,0) is the dim one; consider yellow.
2. **Can't exit the F6 diagnostics screen.** F6 is a global toggle in `main.cpp` — a
   second F6 press *should* pop it. DiagScreen swallows every other key incl. ESC, so
   the natural exit key does nothing. Fix: ESC pops; draw an "F6/ESC exits" hint line.
   HW question: confirm whether the second F6 press really never arrives (STM32 quirk)
   or the tester only tried ESC. Related dead code found: `GraphScreen::on_key` has a
   kF6 case (unreachable — main intercepts F6 first) and the graph softkey bar labels
   F6 as "Y=" — mislabeled, should be DIAG.
3. **Input history navigation.** Today: UP on empty input recalls only the newest
   expression (5.5); any further UP scrolls the output view. Wanted: shell-style —
   repeated UP/DOWN walks back/forward through past inputs; a separate control scrolls
   the view. Keyboard has no PgUp/PgDn (coyote scan codes), but shift state is tracked.
   Proposal: UP/DOWN = input-history recall, Shift+UP/DOWN = scroll output.
4. **`e` is not Euler's number.** `build_lookup` binds all 26 letters as variables and
   tinyexpr checks the user lookup *before* its builtins (tinyexpr.c base()), so `e`
   resolves to variable E (0.0). `pi` works because it's two letters — never collides.
   Current convention: single letters = variables (case-folded by preprocess),
   multi-letter names = builtins + pi/theta/ans. Workaround today: `exp(1)`.
   Decision needed: reserve `e` as the constant and drop variable E (TI users rarely
   use E; recommended), vs. case-sensitivity (e=const, E=var — needs preprocess rework).
5. **Home key does nothing.** It decodes fine (0xD2 → `Key::kHome`) but only InputLine
   consumes it (cursor-to-start — invisible on an empty line; other screens ignore it).
   Proposal: global intercept in main.cpp like F6 — pop to the root (home) screen from
   anywhere; when already on Home with text in the input, keep cursor-to-start.
6. **Built-in help**: not planned in any written spec (phase 2/3 specs don't exist yet;
   phase 4 is CAS/matrix/MicroPython). Candidate for `phase2-spec.md`: a catalog/help
   screen — function list with signatures + key map. Cheap and high-value on a device
   with no manual.
7. **F-key mapping (KIV).** Corrected 2026-07-11: F1-F5 are direct physical keys;
   F6-F10 arrive via Shift+F1-F5 (the STM32 translates them to their own scan codes).
   That's exactly TI's five top-row keys on the direct layer — a TI-order remap
   (Y=/WINDOW/ZOOM/TRACE/GRAPH) with secondary functions (DIAG, HELP) on the shifted
   layer is the obvious candidate. Watch what feels natural during the next test
   drive before committing.

---

## 2026-07-10 — Session 2: first hardware bring-up (Pico 1)

First flash to a real PicoCalc. Initial symptom: screen of random colors + dead keyboard.
Diagnosed on-device by bisection (vendored-only `picocalc_diag` proved the panel works →
bug is ours) and USB-serial boot tracing. Found and fixed three bugs, all in **D10**:

1. **Boot hang** → the "random colors". `run_self_tests()` used the vendored *bulk* PSRAM
   transfer, which hangs on hardware (single-word PSRAM works). Froze after display init
   but before first draw, leaving power-on noise on the panel. Fix: word-based self-test;
   bulk `Psram::read/write` quarantined (added `read_word`/`write_word`).
2. **Dual-core display stall**. Pushing strips through a core-1 FIFO service stalled on
   frame 1. Fix: render synchronously on core 0 via the vendored blocking `spi_write_fast`
   path (the diagnostic's known-good mechanism). Core 1 idle; DMA/dual-core deferred.
3. **Dead keyboard**. I2C timeouts were 2 ms but a 2-byte read on the 10 kHz keyboard bus
   takes ~3.5 ms, so every read timed out. Fix: `kI2cTimeoutUs = 100 ms`.

Result: **boots to the home screen; display + keyboard confirmed working on hardware.**
Also made rendering event-driven (redraw only after a keypress) since a full-frame push is
~200 ms (5 fps) — removes idle redraws. Removed the debug instrumentation afterward.

Follow-ups: verify the rest of the calculator on-device (needs a FAT32 SD card for
persistence — boot showed sd=0), capture graph-profiling numbers, then the ~200 ms redraw
latency is the main perf item (dirty-rectangle partial updates — task 5.6). See the
HW-PENDING queue above.

---

## 2026-07-08 — Session 1: environment + skeleton + Phase 0 start

**Done:**

- Verified/repaired host toolchain. Quirk: Homebrew *formula* `arm-none-eabi-gcc` lacks
  newlib (`nosys.specs` link failure); the working compiler is ArmGNUToolchain 15.2.rel1
  from the `gcc-arm-embedded` cask. Documented in `docs/dev-environment.md`, AGENTS.md.
- Pico SDK 2.2.0 + pico-examples checked out in-repo (gitignored). picotool 2.3.0 via brew.
- Extracted the project skeleton package; adapted docs to this host; fixed build-dir naming
  (`build/pico`, `build/pico2`), pinned SDK 2.2.0 in CI, scoped C++-only compile flags.
- Initial commit `f76d10c`. Both boards build the blink stub to .uf2.

**Phase 0 status vs checklist:** 0.1.1–0.1.5 done (verified via hello_serial + skeleton
builds), 0.1.6 HW-PENDING, 0.2.* done, 0.4.* done, 0.5 done, 0.6.1/0.6.2/0.6.5 done.
Remaining: 0.3 (vendor drivers), 0.6.3 (optional CLAUDE.local.md — skipped, developer's
call), 0.7 (remote push — no remote configured yet).

**Next:** task 0.3 — clone Coyote OS, vendor `lcdspi/ i2ckbd/ rp2040-psram/ pwm_sound/`,
vendor FatFs R0.15a, record SHAs + licenses.

### Checkpoint: Phase 0 complete (2026-07-08)

- Vendored from Coyote OS `e86cf36d` (2026-02-05): `lcdspi/` (incl. font1/battery fonts),
  `i2ckbd/`, `rp2040-psram/` (MIT, upstream polpo; examples dropped), `pwm_sound/`, plus
  `coyote_reference/` (config.h SD pinout, keyboard_definition.h scan codes — reference only).
  GPL-2.0 text kept as `drivers/LICENSE.coyote-os`; noted GPL implication in dependencies.md.
- Vendored FatFs R0.15a from elm-chan.org (`ff.c`, `ffsystem.c`, `ffunicode.c`, stub
  `diskio.c`; SD SPI glue to be written in task 1.5).
- Phase 0 checklist all [x] except 0.1.6 (HW-PENDING) and 0.6.3/0.7 ([s], developer's call).
- Not yet in build: drivers are intentionally NOT in CMakeLists.txt (per 0.3.4) —
  integrated incrementally in tasks 1.3–1.6.
- Useful discovery: Coyote OS uses tinyexpr (C) and pico-vfs as submodules; we'll use
  tinyexpr++ per spec (task 2.1) and plain FatFs instead of pico-vfs.

### Checkpoint: Milestone 1 (bootstrap) code complete (2026-07-08)

Tasks 1.1–1.9 all [x] in phase1-plan.md; both boards build the diagnostics firmware.
Decisions D6–D9 recorded (RGB666 wire format, async keyboard, FatFs LFN, interim font).

Layer map as built:
- `src/platform/`: display (565→666 push, DMA), keyboard (async poll SM), sd_card
  (own SD SPI driver) + sd_diskio (FatFs glue) + storage (FatFs API), psram (bump
  allocator over PSRAM addresses), system (battery via STM32), platform::init().
- `src/gfx/`: framebuffer (strip ping-pong on Pico 1 / full FB on Pico 2, clipped
  primitives, core-1 display service over multicore FIFO), font (UTFT-format).
- `src/ui/`: Screen base + fixed-depth ScreenManager.
- `src/main.cpp`: core dispatch + DiagScreen (self-tests for SD/PSRAM, key echo).

Notes / known limitations:
- **Full-frame push is ~98 ms @ 25 MHz SPI** (3 B/px wire format) → ~10 fps if the
  whole screen redraws every frame. Fine for milestone-1 accept ("text visible"),
  but the spec's 30 fps target needs dirty-rect updates and/or SPI overclock —
  planned lever for task 5.6. Milestone 2+ UI should avoid full-screen redraws.
- Overclock constant (`config::kOverclockHz`) intentionally NOT applied yet.
- `set_backlight` uses STM32 reg 0x05 (standard PicoCalc fw) — not in the vendored
  driver, needs HW confirmation.
- lint.sh not run: clang-tidy unavailable (Homebrew `llvm` not installed — ~1.5 GB;
  developer's call). clang-format installed (v22) and applied; line width 100.
- Vendored driver C files emit warnings under our -Wall/-Wextra/-Wpedantic (they
  compile as part of our target via INTERFACE libs). Cosmetic; suppress later if
  it drowns signal.

### Checkpoint: Milestone 2 (calculator core) code complete (2026-07-08)

Tasks 2.1–2.8 all [x]; both boards build the calculator firmware; 53/53 host tests pass.
Decisions D1 (store op `->`) and D4 (plaintext history) recorded.

What's new:
- `src/math/`: `Engine` (tinyexpr wrapper + `->` store op + `!`→`fac()` preprocess),
  `functions` (angle-aware trig, ln/log10, nCr/nPr, fac, rand, round, min/max, deg/rad),
  `format_number` (int / 10-sig-fig / scientific), `types` (calc_t=double, AngleMode).
- `src/ui/input_line`: cursor editing (insert/backspace/del/home, horizontal scroll).
- `src/apps/home_screen`: input line + 50-entry ring-buffer history (right-aligned
  results, pretty via format_number), UP/DOWN scroll, F4 angle toggle, SD persistence
  of history (TSV) and variables (binary). main.cpp now boots to HomeScreen; F6 opens
  the milestone-1 diagnostics overlay.

Testing approach (NEW — matters for session continuity):
- `tests/host/test_math.cpp` + `scripts/host-tests.sh` compile the math layer with the
  **host** compiler and assert real values (2.1–2.4, 2.6 acceptance criteria). This is
  how we verify calculator correctness without a PicoCalc. Extend this suite as the
  math/renderer grows. Cross-compile + host-test + doc-update is now the per-milestone
  loop.

Decision worth remembering: used **C tinyexpr** (not tinyexpr++) — see dependencies.md
for rationale (C ABI fits -fno-exceptions/-fno-rtti; extended fns live in our C++).

Known limitations / deferred:
- Results in history are plain text (format_number), NOT yet 2D-typeset — that's
  milestone 3 (the renderer replaces the result string with a layout tree).
- HomeScreen redraws the full frame each key/frame (~10 fps ceiling, see M1 note).
  Acceptable for text entry; revisit with dirty-rects if it feels laggy on HW.
- Softkey bar is a static label placeholder; real softkey dispatch is task 5.2.
- rand() uses libc rand() unseeded — deterministic across boots. Seed from an ADC
  noise source or uptime at first use during polish.

### Checkpoint: Milestone 3 (natural math renderer) code complete (2026-07-08)

Tasks 3.1–3.7 all [x]; both boards build; 74/74 host tests pass (53 math + 21 layout).
Decision D2 (simple-operand fraction heuristic) recorded.

Design:
- `src/render/layout_node.hpp`: one fixed-size tagged-union `LayoutNode`
  (Text/HBox/Fraction/Superscript/Paren). **No virtual functions** — a plain
  `NodeType` tag + switch, so it's RTTI-free (-fno-rtti) and pool-friendly.
- `src/render/pool.{hpp,cpp}`: 8 KB bump allocator, `pool_new<T>()` placement-new,
  reset per build. On exhaustion, builders degrade to plain text (never crash).
- `src/render/layout_builder.cpp`: recursive-descent parser producing sized nodes.
  Grammar: expr(+/-) → term(*,/) → power(^ right-assoc) → unary(-) → atom
  (number | ident | ident(args) | (expr)). Fractions only for simple operands (D2).
- `src/render/layout_render.cpp`: `render_node()` walks the tree; strip-clipped;
  stroked auto-scaling parens for tall content.
- HomeScreen history now renders **expressions** as 2D math (`render_node`); results
  stay plain text (a formatted number is already display-ready, and the layout parser
  would choke on result annotations like "5>A" / error strings).

Testing: NEW `tests/host/test_layout.cpp` asserts node types + sizes for the Phase 1
constructs (fractions, superscripts, parens, function calls, nesting, right-assoc `^`).
This is how the renderer is verified without a screen; the visual/alignment quality
still needs the HW-PENDING check.

Known limitations / deferred:
- Single font size → superscripts are same-size-but-raised, not 75%-shrunk. Fine at
  8x12; revisit if a smaller font is added (would also help nested exponents).
- Fraction vertical centering is approximate (bar sits at the math baseline; adjacent
  inline text aligns to the bar, so it reads slightly "numerator-high"). Cosmetic;
  tune after seeing it on HW.
- SqrtNode deferred to Phase 2 per spec (sqrt renders as "sqrt(x)" text for now).
- Rebuilding history trees every strip (~20x/frame) is wasteful but cheap for short
  strings; optimize with dirty-rects / cached measurement in task 5.6 if needed.

### Checkpoint: Milestone 4 (graphing) code complete (2026-07-08)

Tasks 4.1-4.9 all [x]; both boards build; 81/81 host tests pass. Decisions D3 (trace
readout at bottom) and D5 (keep double, float deferred) recorded. **Phase 1 is now
feature-complete** — only milestone 5 (polish) and hardware verification remain.

New:
- `math::Engine` gained a compile-once/eval-many path (`compile` / `eval_compiled` /
  `free_compiled`) so graphing does 320 evals per function, not 320 re-parses. Shared
  `build_lookup()` helper. GraphScreen saves/restores the user's X around the sweep.
- `src/apps/graph_model`: Y1..Y7 + GraphWindow singletons, 7-color palette, SD
  persistence (yfuncs.txt TSV, window.dat binary), zoom presets/ops.
- `src/apps/y_editor`: Y= list editor (navigate, inline edit via InputLine, enable
  checkbox, clear, jump to graph).
- `src/apps/graph_screen`: column-cached plotting (recompute on dirty), axes+grid,
  discontinuity detection, trace cursor, zoom. Softkeys F1 trace / F2,F3 zoom /
  F5 Y=; keys S,T = standard/trig presets.
- `src/apps/window_screen`: 6-field editor; ESC replots and returns to graph.
- HomeScreen softkeys now F1=Y=, F2=WINDOW, F3=GRAPH, F4=MODE; main loads graph
  state at boot.

Host tests: added compile/eval_compiled coverage to test_math (60 checks now).
The plotting/axes/trace geometry is not host-tested (needs the framebuffer) — that's
the largest HW-PENDING surface this milestone.

Known limitations / deferred:
- **ZoomFit (F4 in spec) not implemented** — needs a y-range auto-scan over enabled
  functions. Left as a small follow-up; F2/F3/S/T cover the common cases.
- **Axis tick numeric labels not drawn** (grid lines are). Deferred to M5 polish;
  needs careful label placement to avoid clutter at 8x12.
- Graph coordinate coloring/labels and the "no functions" hint are basic; refine in M5.
- Trace steps by pixel column (reads the cache), not by evaluating at sub-pixel x —
  fine for a 320px viewport.

### Checkpoint: Milestone 5 (polish) code complete — PHASE 1 CODE COMPLETE (2026-07-08)

Tasks 5.1-5.5, 5.8, 5.9 [x]; 5.6 [~] (profiling hook in, numbers need HW); 5.7 [!]
(HW test, no PicoCalc attached). Both boards build; 90/90 host tests pass.

New:
- `src/ui/chrome`: shared `draw_status_bar` (title + RAD/DEG + FLT/FIX/SCI + 2nd/A
  indicators) and `draw_softkeys` (6 cells). HomeScreen/GraphScreen/ModeScreen use them.
- `src/apps/mode_screen`: angle mode, display format (FLOAT/FIX/SCI), fix digits, and
  "Reboot to bootloader" → `reset_usb_boot(0,0)` for flashing without the BOOTSEL button
  (task 5.8). Reached via Home F4.
- `math::format_number` gained FIX/SCI modes (global `DisplayMode` + fix digits),
  host-tested.
- Expression recall: UP on an empty Home input line restores the last expression (5.5).
- Graph `recompute()` times itself and prints "graph recompute: N us" to USB serial +
  stores `last_recompute_us_` (5.6 profiling hook).
- Error handling verified by host tests: 1/0→Inf, 0/0→NaN, syntax→"Syntax error"
  (shown in red), no crashes (5.4).
- README rewritten: feature list, host-tests section, per-screen usage, flash-from-
  firmware note.

**Phase 1 is code-complete.** The only remaining work is on real hardware (see the
HW-PENDING queue above): boot both boards, run the exit test, confirm SD persistence,
record graph-render timing, then write `docs/notes/phase1-retro.md` and begin
`docs/phases/phase2-spec.md`.

Deferred within M5:
- clang-tidy not run (Homebrew `llvm`/`clang-tidy` not installed — ~1.5 GB; developer's
  call). clang-format IS applied repo-wide each checkpoint.
- ZoomFit (4.7) and axis numeric tick labels (4.4) still deferred from M4.
- 2nd/Alpha status indicators are plumbed through `StatusFlags` but not yet driven by a
  real 2nd/Alpha key mode (the STM32 reports ASCII directly). Wire when those modes land.
