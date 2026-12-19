# Code Review Report -- PicoCalc Graphing Calculator (`graphite`)

**Date:** 2026-12-19
**Base commit:** `efc9064` (`v0.5.1`)
**Scope:** All 44.4K LOC across `src/` and `host/`, cross-checked against [AGENTS.md](../AGENTS.md), [architecture.md](architecture.md), [decisions.md](notes/decisions.md), [next-session.md](notes/next-session.md), and the linked ELFs (`build/pico/picocalc_graphcalc.elf` and `build/pico2/picocalc_graphcalc.elf`).

---

## Action Plan & Issue Tracker

| Task | Issue | Target | Status |
|---|---|---|---|
| **1. Safety, correctness, slab-leak & dual-core fixes** | [#88](https://github.com/moodoki/graphite_picocalc_gc/issues/88) | `v0.5.2` (`fix/codereview-v0.5.2`) | Done (v0.5.2) |
| **2. Pico 1 SRAM & stack optimization (~26 KB SRAM + 512 B/call stack)** | [#89](https://github.com/moodoki/graphite_picocalc_gc/issues/89) | Merged (PR #92, -31.9 KB Pico 1 SRAM) | Done |
| **3. Parallel-logic, chrome & evaluator drift consolidation** | [#90](https://github.com/moodoki/graphite_picocalc_gc/issues/90) | `refactor/codereview-task3-consolidation` | Done (pending PR) |

---

## Executive Summary

The codebase exhibits strong embedded discipline in several key areas: **zero heap allocations or allocating STL containers** in `src/`, clean C/C++ separation at the MicroPython leaf boundary (D74), a single shared CMake source list between firmware and host (D92), and thorough decision/measurement tracking.

However, the audit uncovered high-impact findings across all four requested dimensions:

1. **Concrete memory-corruption & stack-overflow bugs (6 critical):**
   - Stack buffer overflow in `calc_matrix_out` ([mp_calc_module.c](../src/scripting/mp_calc_module.c)) on >32-column matrices (`kMaxDim = 99`).
   - Negative out-of-bounds stack write in `cas/poly.cpp` ([poly.cpp](../src/math/cas/poly.cpp)) for exponents `> INT_MAX`.
   - Unbounded core-0 recursion in `cas/parser.cpp` ([parser.cpp](../src/math/cas/parser.cpp)) on chained `x^x^x^...` (bypasses `kMaxDepth`).
   - `snprintf` return-value underflow / buffer overflow in `DistScreen::calculate()` ([dist_screen.cpp](../src/apps/dist_screen.cpp)).
   - Silent garbage results over stale `math::scratch` memory when `infer.cpp` receives complex lists ([infer.cpp](../src/math/infer.cpp)).
   - Two `nullptr` dereferences on pool OOM in `render/layout_builder.cpp` ([layout_builder.cpp](../src/render/layout_builder.cpp)).
2. **~30-40 KB of Pico 1 SRAM is reclaimable without cutting features** (Pico 1 currently has **247,184 B used / 14.95 KB free** of its 256 KB main bank):
   - **Hidden `.data` blind spot:** [size-report.sh](../scripts/size-report.sh) prints an **empty** `.data` symbol table because the Pico SDK marks `.data` executable (so `nm` labels `.data` symbols `t`/`T`, not `d`/`D`). Inspecting the ELF with `readelf` revealed **5,936 B of `libm.a` machine code silently copied into Pico 1 SRAM** -- including **4,892 B** pulled solely by 5 calls to `std::lgamma` in [dist.cpp](../src/math/dist.cpp) even though Cephes `lgam()` is already linked in Flash.
   - Another **~25-30 KB** sits in non-`constexpr` tables in `.data` (`kCatalog` = 1,320 B), single-use boot/scratch buffers (`run_psram_bulk_test` = 2,048 B, `sinusoid_fit::acc` = 3,584 B, `stat_plot` scratch = 7,296 B, `g_solve_args` = 1,024 B, `g_ops` = 896 B), mutually exclusive UI caches (`GraphScreen` = 4,480 B, `render::g_pool` = 8,192 B), and two permanent `ArrayStore` slab leaks (`stat_plot.cpp` and `calc_api.cpp`).
   - Setting FatFs `FF_FS_TINY = 1` cuts **512 B off every `Storage` stack frame** (576 B -> ~64 B) on Pico 1's 4 KB core-0 stack at zero SRAM cost.
3. **Parallel logic with active behavioral drift:** Four independent expression parsers (`tinyexpr`, `unified_compile`, `cas/parser`, `render/layout_builder`) already disagree on `0^0`, `e`, unary exponents, implicit multiplication, and store-arrow precedence; `host/` vs `src/platform/` diverge on key mapping and display clipping; 14+ screens hand-roll chrome/hint bars, form editors, and global F-key stacks.
4. **D74/D76, D47, and `AGENTS.md` compliance gaps:** Seven deep MicroPython bindings omit D76 `stack_room()` checks; `GraphScreen::render` and `TableScreen::render` still compile/evaluate expressions inside `render()` (violating D47); `mode_screen.cpp` and `framebuffer.cpp` directly include Pico SDK headers; raw `double` appears on 576 lines across 72 files.

---

## 1. Parallel Logic Implementations & Drift Risks

*(Settled architectural choices -- keeping `tinyexpr` on the numeric path per D50/#16, `Kind::kList`/`kMatrix` split per #14, and split-screen status bar per #81 -- are acknowledged; focus below is on active bugs and unowned drift.)*

### 1.1 Four Expression Parsers & Multiple Builtin Tables (Active Disagreements)

The codebase maintains four separate expression parsers ([engine.cpp](../src/math/engine.cpp), [unified_compile.cpp](../src/math/unified_compile.cpp), [cas/parser.cpp](../src/math/cas/parser.cpp), [layout_builder.cpp](../src/render/layout_builder.cpp)) plus separate function/constant tables across [catalog.cpp](../src/math/catalog.cpp), [unified_vm.cpp](../src/math/unified_vm.cpp), `tinyexpr.c`, and CAS passes:

- **`0^0` disagrees inside `unified_vm.cpp` itself:** `scalar_binop(Op::kPow)` ([unified_vm.cpp](../src/math/unified_vm.cpp)) routes `^` through `c_pow()` ([complex.cpp](../src/math/complex.cpp)), which returns `{0, 0}` for any `base == 0` (`0^0 -> 0`, `0^-1 -> 0`). Meanwhile `pow(0, 0)` calls `r_pow()` -> `std::pow` (`1` and `+Inf`), matching `tinyexpr` and CAS ([simplify.cpp](../src/math/cas/simplify.cpp)).
- **Euler's `e` missing in CAS:** `e` is Euler's constant in `unified_compile.cpp:248` and `engine.cpp`, but [cas/parser.cpp](../src/math/cas/parser.cpp) only puts `"pi"` in `kConstNames`. Thus `e` parses as `Expr::var('e')` and `integ(e^x, x, 0, 1)` fails (`eval_const` returns `NaN`), while `integ(exp(x), x, 0, 1)` succeeds.
- **`render/layout_builder.cpp` diverges sharply and silently truncates to 27 chars on fallback:**
  - `parse_power()` calls `parse_power()` instead of `parse_unary()`, so `x^-2` fails to parse and falls back to plain text.
  - `preprocess_glyphs()` and `parse_atom()` do not treat `'_'` as an identifier character -- `x_i` and `pi_2` get corrupted into glyph forms, and `sort_asc(l1)` fails to parse.
  - Multi-arg calls (`ncr(5,2)`), postfix `!`, implicit `2i`, lists/matrices, `->`, and equations all trigger fallback (`make_text(pre, strlen(pre), m)`), which **silently truncates at `kMaxText - 1 = 27` chars**.
- **Three duplicated top-level argument splitters (`solve_expr.cpp`, `units.cpp`, `cas/cas_eval.cpp`):**
  - [units.cpp](../src/math/units.cpp) does **not** resolve innermost-first (unlike [solve_expr.cpp](../src/math/solve_expr.cpp)), breaking nested `convert(convert(1, mi, km), km, m)`.
  - [units.cpp](../src/math/units.cpp) splices results **without parentheses** (unlike `solve_expr.cpp`), so `convert(-40, c, f)^2` rewrites to `-40^2 = -1600` instead of `1600`.
  - Both evaluate sub-arguments via `eval_field` (`tinyexpr`, real-only, depth-7 cap) rather than `unified::evaluate_scalar`, so `convert(sum(l1), mi, km)` fails.
- **Named-list reserved names drifted from `unified_vm` and CAS:** [named_lists.cpp](../src/math/named_lists.cpp) still lists dead `list_expr` tokens (`"lopa".."lopd"`) and omits `unified_vm`'s `kBuiltins` (`sqrt`, `exp`, `abs`, `sinh`, ...) and CAS ops (`diff`, `integ`, ...), allowing `{1,2}->sqrt` to shadow builtins.
- **Store arrow (`->`) precedence differs:** `unified_compile.cpp:743` and `autoclose.cpp:25` split on the **first** `->`; `engine.cpp:401` splits on the **last** `->`.
- **Implicit multiplication differs across all 3 math parsers:** CAS allows full implicit multiplication -- and because `starts_operand` accepts digits after skipped whitespace, **`2 3` silently parses as `2 * 3`**; `unified_compile` allows `<num>i` only; `engine` allows none.

### 1.2 UI Chrome, Editors, Forms, and Navigation

- **14 screens still hand-roll the bottom hint bar** (`fill_rect(0, 300, 320, 20, from_rgb(30,30,30))` + `draw_string`) instead of sharing a `ui::draw_hint_bar()` helper in [chrome.cpp](../src/ui/chrome.cpp). Magic colors `from_rgb(30,30,30)` (22x) and `from_rgb(0,0,60)` (16x) and `kSoftkeyY = 300` (10x -- and `296` in [home_screen.cpp](../src/apps/home_screen.cpp)) are scattered across `src/apps/`.
- **Mode-to-F1 softkey drift:** [graph_screen.cpp](../src/apps/graph_screen.cpp) handles all 4 graph modes (`Y=`, `PAR`, `R=`, `u=`), but [home_screen.cpp](../src/apps/home_screen.cpp) and [table_screen.cpp](../src/apps/table_screen.cpp) both omit `kSeq`, showing `1:Y=` in sequence mode.
- **Global F1..F5 navigation duplicated across 9 screens with stack-leak drift:** `slot_editor`, `window_screen`, `table_screen`, and `plot_screen` use `switch_to(&graph_screen())` on `F5`, while `list_editor`, `matrix_editor`, `stats_screen`, `infer_screen`, `dist_screen`, and `solver_screen` use `push(&graph_screen())` -- and all use `push()` for F1/F2/F3, leaking stack slots until `ScreenManager::kMaxDepth = 8` silently drops pushes ([screen_manager.cpp](../src/ui/screen_manager.cpp)).
- **Form screens & editors copy-pasted with drift:**
  - `StatsScreen` ([stats_screen.cpp](../src/apps/stats_screen.cpp)) and `PlotScreen` ([plot_screen.cpp](../src/apps/plot_screen.cpp)) support named lists via two different cyclers, while `InferScreen` ([infer_screen.cpp](../src/apps/infer_screen.cpp)) only supports `l1..l6`.
  - `ListEditorScreen` and `MatrixEditorScreen` duplicate `format_cell`/`format_cell_c`/`cell_text` and complex `commit_edit()` logic verbatim, and both hand-roll inline prompts instead of using [ui::PromptLine](../src/ui/prompt_line.hpp).
  - [text_editor_widget.cpp](../src/ui/text_editor_widget.cpp) reimplements `has_ext()` (ignoring `platform::has_ext()`) and duplicates filename validation with [files_screen.cpp](../src/apps/files_screen.cpp) (neither rejects `"."` / `".."`).

### 1.3 Persistence, Graphing, `calc_api`, and `host/` vs Firmware

- **Persistence drift across 5 files:** [lists_persist.cpp](../src/math/lists_persist.cpp) and [named_lists_persist.cpp](../src/math/named_lists_persist.cpp) copy-paste the `PCL2` reader/writer; truncated list files keep partial data whereas [matrices_persist.cpp](../src/math/matrices_persist.cpp) clears the matrix; only `save_ans` sets its load latch (other `save()` paths can be clobbered by a deferred cold-boot retry); [graph_persist.cpp](../src/graph/graph_persist.cpp) raw-`memcpy`s `GraphState` with zero post-load validation (enum bounds, NUL-termination, `NaN` window); [var_store.cpp](../src/math/var_store.cpp) skips `fs.mounted()`.
- **Duplicate `key_from_char` inside `src/platform/`:** [keyboard.cpp](../src/platform/keyboard.cpp) maps 11 operators/punctuation (`.`, `+`, `-`, `*`, `/`, `^`, `(`, `)`, `,`, `=`, `' '`) to dedicated `Key::*` enums, while [key_names.cpp](../src/platform/key_names.cpp) maps only alphanumerics and returns `Key::kPrintable` for operators. Result: `calc.key_held("+")` always returns `False` on hardware and host `--key +` sends the wrong key code.
- **Host vs firmware behavioral divergences:**
  - [display_headless.cpp](../host/display_headless.cpp) clips out-of-bounds `push_rect()`, while [platform/display.cpp](../src/platform/display.cpp) does **not** -- bugs that wrap ST7365P GRAM on hardware render cleanly on host.
  - [storage_posix.cpp](../host/storage_posix.cpp) aliases `/picocalc/foo` and `/foo`, differs from FatFs on `ensure_dir` over a regular file and `delete_file` on an empty dir, and has a negative-`skip` OOB index bug at line 290.
  - `PICOCALC_HOST_STRIPS=1` (`graphite-shot`) still allocates and hands out the 204 KB `frame_buf` from `scratch_pixels()` ([framebuffer.cpp](../src/gfx/framebuffer.cpp)) instead of Pico 1's 10 KB `strip_buf`, masking strip-scratch overruns.
  - `register_builtin_apps()` / `launch_sd_app()` are copy-pasted between [main.cpp](../src/main.cpp) and [main_host.cpp](../host/main_host.cpp); host `--eval` does not `pop_to_root()` and `--run` skips `calc_api_take_show_graph()`.
- **`calc.eval()` diverges from `HomeScreen` on persistence:** [calc_api.cpp](../src/scripting/calc_api.cpp) ignores `ur.commit` from `evaluate_home()`, so `calc.eval("42->a")`, `calc.eval("{1,2}->l1")`, and `calc.eval("[[1,2]]->[a]")` never persist across power cycles (unlike [home_screen.cpp](../src/apps/home_screen.cpp)).
- **`parametric_source.cpp` & `polar_source.cpp`** duplicate the step/endpoint loop; `graph_mode.cpp`'s `descriptor_for()` is dead in firmware while `analysis.cpp`, `analysis_cursor.cpp`, and `graph_screen.cpp` keep parallel `switch (mode)` blocks.

---

## 2. Inefficient Memory Usage (Pico 1: 264 KB SRAM, 14.95 KB Free, 4 KB Core-0 Stack)

### 2.1 The Hidden `.data` Blind Spot & `libm.a` in Pico 1 SRAM (5,936 B)

`scripts/size-report.sh` reports **40,116 B** in `.data`, yet prints **zero** symbols under `== Top 25 data symbols ==` because the Pico SDK linker script puts RAM-resident code and initialized globals together in `.data` with `SHF_EXECINSTR`, causing `arm-none-eabi-nm` to tag them `t`/`T` instead of `d`/`D`.

Inspecting `build/pico/picocalc_graphcalc.elf` and `.map` directly reveals that the Pico SDK's default `memmap_default.ld` copies linked `libm.a` `.text`/`.rodata` into `.data` (SRAM) on **both** Pico 1 and Pico 2:

| Linked `libm.a` object in `.data` (SRAM) | Pico 1 SRAM | Pulled solely by | Fix |
|---|---:|---|---|
| `w_lgamma` + `er_lgamma` + `e_log` + `k_cos` + `k_sin` + `s_finite` | 4,892 B | 5 calls to `std::lgamma()` in [dist.cpp](../src/math/dist.cpp) | Call Cephes `lgam()` (already linked in Flash) |
| `s_nextafter` | 368 B | `std::nextafter()` in [stats.cpp](../src/math/stats.cpp) | Bit-level `uint64_t` ULP step (10 lines, Flash) |
| `s_nearbyint` + `s_rint` + `TWO52` | 316 B | `std::nearbyint()` in [dist.cpp](../src/math/dist.cpp) | Use `std::round()` (in `pico_double` ROM) |
| `s_llround` | 216 B | `std::llround()` in [stats.cpp](../src/math/stats.cpp) | Cast `std::floor(x + 0.5)` after range check |
| `s_lround` | 144 B | `std::lround()` in [seq_points.cpp](../src/graph/seq_points.cpp) | Cast `std::floor(x + 0.5)` after range check |
| **Subtotal (`libm.a` in SRAM)** | **5,936 B** | | **Reclaims ~5.8 KB SRAM** |

*(Similarly, Cephes' non-`const` `static double` coefficient tables in `drivers/cephes/{ndtri,ndtr,gamma,const}.c` occupy 1,136+ B in `.data` SRAM; keeping `drivers/` read-only is a project rule, so this is noted as an explicit policy tradeoff.)*

### 2.2 Reclaimable Static SRAM Across `src/` (~30+ KB Total)

| Symbol / Region | Location | Pico 1 SRAM | Reclaimable | How |
|---|---|---:|---:|---|
| `render::g_pool` | [pool.cpp](../src/render/pool.cpp) | 8,192 B | 8,192 B | Only live inside `HomeScreen::render()`; mutually exclusive with `math::scratch::compute_region()` (22.5 KB). *(Also `LayoutNode` is 148 B due to `h.items[32]` in union -- ~80% padding per node.)* |
| `stat_plot` scratch (`g_buf_x/y`, `g_tmp_px/py`) + `g_cache` + `bucket_start` + `g_np_*` | [stat_plot.cpp](../src/graph/stat_plot.cpp) | 17,804 B | ~8,190 B | `g_buf_y` (2,048 B) and `g_tmp_px/py` (3,200 B) are recompute-only -> overlay `math::scratch::compute_region()`. Cache boxplot outliers in `g_points` to move `g_buf_x` (2,048 B) too. Union Hist/BoxPlot + `uint16_t counts[64]` + `int16_t bucket_start` saves 798 B. Drop orphaned `g_np_*` (144 B + slab leak). |
| `GraphScreen` mutually exclusive plot caches | [graph_screen.hpp](../src/apps/graph_screen.hpp) | 12,944 B | 4,480 B | `plot_y_[7][320]` (4,480 B) is mutually exclusive with `ppx_[6][340]` + `ppy_[6][340]` (8,160 B); Seq-Web only needs 3 of 6 slots and fits inside a union of 8,160 B. |
| `sinusoid_fit::acc[64][7]` | [stats.cpp](../src/math/stats.cpp) | 3,584 B | 3,584 B | `stats.cpp` only uses 6,144 of 22,528 B in `compute_region()`; overlay `acc` (and stack `bs[64]`) right after `g_bf`. |
| `run_psram_bulk_test::src/dst` | [main.cpp](../src/main.cpp) | 2,048 B | 2,048 B | One-time boot/late-init self-test; overlay `platform::io_scratch()` (8 KB, idle at both call sites). |
| `math::scratch::g_arena` excess | [scratch.hpp](../src/math/scratch.hpp) | 27,648 B | 2,048 B | Sized at 22,528 B for deleted `list_expr`; largest current owner (`unified_vm.cpp`) uses 20,480 B. |
| `array.cpp::g_chunk[256]` | [array.cpp](../src/math/array.cpp) | 2,048 B | 1,536-1,792 B | Only used by `fill()` and zero-fill; use `memset` for SRAM, `constexpr` Flash zeros for PSRAM zero-fill, and a 32-64-element chunk for `fill()`. |
| `catalog::kCatalog[66]` | [catalog.cpp](../src/math/catalog.cpp) | 1,320 B (`.data`) | 1,320 B | Non-`constexpr` `fp0..fp4` helpers force runtime startup init and place the whole table in `.data` RAM; a `constexpr` tagged union moves all 1,320 B to Flash `.rodata`. |
| `TableScreen::values_[17][12]` | [table_screen.hpp](../src/apps/table_screen.hpp) | 1,632 B | 1,224 B | Only `kVisibleCols = 3` columns are ever shown; caching visible columns only shrinks `values_` to 408 B. |
| `solve_expr::g_solve_args` + `unified_compile::g_ops` + `engine` static bufs | [solve_expr.cpp](../src/math/solve_expr.cpp), [unified_compile.cpp](../src/math/unified_compile.cpp), [engine.cpp](../src/math/engine.cpp) | 2,944 B | 2,944 B | `g_solve_args` (1,024 B) and `g_ops` (896 B) are disjoint from `compute_region()` / `g_stack`; `engine.cpp`'s 4x256 B statics exist only for deleted `complexexpr`. |
| `seq_expr::g_seq[3]` + `engine::g_lookup` slack + `var_store::g_img` + `unified` padding/consts + `cas_eval::args` + `g_load_chunk` + dead `g_eval` + `g_builtin` slack | Multiple | ~6,000 B | ~3,400 B | Hash `seq_expr` src (740 B), trim `g_lookup` 130->88 (672 B), move `g_img` to `io_scratch` (456 B), `consts` real-only (512 B), SoA `g_stack` (448 B), `g_load_chunk` -> `io_scratch` (256 B), delete dead `g_eval.{text,num}` (184 B), trim `g_builtin` 16->4 (240 B). |
| *Optional tradeoff:* `platform::staging` | [display.cpp](../src/platform/display.cpp) | 7,680 B | *(3,840 B)* | Halving `kChunkLines` 4->2 frees 3,840 B (requires frame-time check). |

### 2.3 Permanent `ArrayStore` Slab Leaks (Only 14 Slabs Exist on Pico 1)

1. **`stat_plot.cpp` (`g_np_sorted[3]` + `g_np_quant[3]`):** After `recompute_slot(kNormalProb)` finishes `cache_points()`, `g_np_sorted` and `g_np_quant` are never read again (`draw_slot` only reads `g_points`) and never cleared -- permanently pinning **2 to 6 of `ArrayStore`'s 14 SRAM slabs (4-12 KB)** or PSRAM regions.
2. **`calc_api.cpp` (`g_mat_scratch`):** Comment asserts `g_mat_scratch` is cleared after every op, but `clear()` is only called at the **start** of `mat_begin_impl`, leaving 1 SRAM slab pinned permanently after any Python matrix call.
3. **`unified_vm.cpp` (`g_temps`):** If `run()` errors mid-evaluation, allocated `g_temps[]` slabs/PSRAM regions stay pinned until the next `run()`.

### 2.4 Unnecessary `.data` Bloat (~21.7 KB Copied from Flash at Boot)

`graph::state()::instance` (7,488 B in `.data`) and 16 UI singletons (~14.2 KB in `.data`) -- including `text_editor` (5,048 B), `file_browser` (2,980 B), `g_log` (2,316 B), `table_screen` (2,216 B), and `stats_screen` (936 B) -- land in `.data` instead of `.bss` solely because of trivial non-zero default member initializers (`ui::Screen::dirty_y1_ = 320`, `TextBuffer::line_count_ = 1`, `OutputLog::line_count_ = 1`, `GraphState` defaults). Storing `dirty_y1_ = 0` / `newline_count_ = 0` and initializing `GraphState` defaults in `state()` reclaims **~21.7 KB of Flash** and eliminates boot-time copy overhead.

### 2.5 Core-0 4 KB Stack Hotspots

- **FatFs `FF_FS_TINY = 0` ([ffconf.h](../drivers/fatfs/ffconf.h)):** Every `Storage::{read,read_range,write,append}_file` allocates a **576 B `FIL`** on the stack (embedding a 512 B private sector buffer). `Storage` never holds two files open simultaneously; switching `FF_FS_TINY = 1` shrinks all four frames by **512 B** (saving stack on every SD call, including inside `mp_parse` streaming via `script_readbyte`).
- **`matops::eigen_core` (1,248 B frame, [matrix.cpp](../src/math/matrix.cpp)):** Holds `h[10][10]` + `cs_arr[10]` + `sn_arr[10]` (960 B) on the stack while `g_rowb`/`g_rowc` (6,400 B) in `compute_region()` sit completely idle.
- **`stats::sinusoid_fit` (992 B) -> `lm_fit` (672 B) = 1,664 B** ([stats.cpp](../src/math/stats.cpp)): Move `bs[64]` (512 B) into `compute_region()`.
- **`solveexpr::substitute` (696 B) -> `eval_solve_call` (~300 B) -> `numeric_solve_equation` (~280 B) -> `Engine::compile` (~280 B) -> `te_compile` (~1.4 KB) ~= 2.9 KB:** Four nested `char[256]` stack buffers across one call chain.
- **`mp_calc_module.c` <-> `calc_api.cpp` triple buffering:** `calc_cas_call` -> `cas_impl` -> `cas_result` holds three simultaneous 256 B text buffers (832 B) on stack; `calc.list_files` stacks `CalcDirEntry[4]` (288 B) + `DirEntry[4]` (288 B) + `DIR`/`FILINFO` (~328 B) ~= **1,250+ B** under MicroPython.
- **`render::build_layout` (352 B prologue, `char pre[256]`) + uncapped `render_node` recursion (80 B/frame)** and **`migrate_legacy_files` (`char buf[728]` on stack, [graph_model.cpp](../src/apps/graph_model.cpp))**.

---

## 3. Potential Bug-Prone Regions & Concrete Bugs Found

### 3.1 Critical (Memory Corruption / Stack Overflow / Crashes)

1. **Stack buffer overflow in `calc_matrix_out` ([mp_calc_module.c](../src/scripting/mp_calc_module.c)):** Allocates `double buf[CALC_CHUNK]` (32 doubles = 256 B) and calls `calc_api_mat_read_row(r, cols, buf, &err)` without checking `cols <= CALC_CHUNK`. Because `matops::kMaxDim == 99`, transposing a 35x1 matrix (`calc.transpose(m)`) or calling `calc.get_matrix("A")` on a >32-column matrix smashes up to 536 B past the stack buffer.
2. **Negative out-of-bounds stack write in `cas/poly.cpp` ([poly.cpp](../src/math/cas/poly.cpp)):** `monomial()` casts `p` to `int` before checking `p <= maxdeg`. For `solve(x^3000000000)` or `factor(x^3000000000)`, `static_cast<int>(3e9)` wraps negative, bypasses `if (p > maxdeg)`, and writes `coeffs[p] += c` wildly below `coeffs[]` on the stack.
3. **Buffer overflow via `snprintf` return misuse in `DistScreen::calculate()` ([dist_screen.cpp](../src/apps/dist_screen.cpp)):** Accumulates `dpos += std::snprintf(expr_ + dpos, sizeof(expr_) - static_cast<size_t>(dpos), ...)` into `char expr_[64]`. When 4 scientific-notation parameters exceed 63 chars (`normal_cdf`), `dpos > 64` underflows `sizeof(expr_) - dpos` to `~4 GB`, overwriting `DistScreen::msg_` and adjacent SRAM.
4. **Unbounded recursion / core-0 stack overflow in `cas/parser.cpp` ([parser.cpp](../src/math/cas/parser.cpp)):** `parse_power()` calls `parse_unary()`, which immediately calls `parse_power()` without incrementing `depth` when there is no leading `+/-`. `x^x^x^...` (30-50 chained carets) bypasses `kMaxDepth = 12` and overflows core 0's 4 KB stack into core 1.
5. **Silent memory garbage in `infer.cpp` on complex lists ([infer.cpp](../src/math/infer.cpp)):** Never checks `dtype() == Dtype::kDouble`. `Array::read_range()` silently no-ops on complex arrays ([array.cpp](../src/math/array.cpp)), leaving `g_buf_a`/`g_buf_b` filled with stale bytes from `math::scratch::compute_region()` (e.g. prior CAS nodes), returning `ok = true` with garbage statistics.
6. **Two `nullptr` dereferences on pool OOM in `render/layout_builder.cpp` ([layout_builder.cpp](../src/render/layout_builder.cpp)):** `args->type` and `is_radical(rhs)` -> `is_call(rhs)` -> `n->type` dereference without null checks when `g_pool` exhausts.
7. **Persisted matrix dimension overflow ([matrices_persist.cpp](../src/math/matrices_persist.cpp)):** Validates `rows * cols <= kMaxElements` but not `rows/cols <= matops::kMaxRowElems (200)`; a `1 x 500` file overflows `RowBuf` in `compute_region()`.

### 3.2 High (Functional Bugs, Concurrency, D74/D76, D47 Strip Safety)

- **Seven deep MicroPython bindings lack D76 `stack_room()` checks:** `calc.list_files` (~1,250+ B), `calc.read_file`, `calc.write_file`, `calc.append_file`, `calc.store`, `calc.plot`, `calc.window` (each ~900+ B with 576 B `FIL`), `calc.file_exists` (~500+ B), and `calc.stat_*` (~500-700 B). Also `picocalc_mp_exec_file` calls `Storage::read_file_range` (576 B `FIL`) from inside recursive `mp_parse()`.
- **D74 GC-reentrancy & partial-state hazards in `mp_calc_module.c`:** `calc_matrix_out` reads `MatAns` row-by-row between `mp_obj_new_list/float` calls (GC `__del__` can overwrite `MatAns` mid-read); `calc_set_list` resizes `l1..l6` before float conversion; `calc_matrix_in` calls `mat_begin` before checking `cols > CALC_CHUNK`.
- **`ProgramScreen` key-release, scroll, and stale-state bugs ([program_screen.cpp](../src/apps/program_screen.cpp)):**
  - `if (showing_output_)` never checks `if (!ev.pressed)` -- releasing `F1` after running immediately dismisses output, and arrows scroll twice per press.
  - `finish_run()`/`kDown` compute `over = line_count - visible_rows()`, ignoring the 1-row header reserved by `render_output()`, so the last line is unreachable.
  - `queue_app()` never resets `canvas_mode_`/`tracks_dirty_` (and lacks `on_deactivate()`), breaking the next SD app if the user exited a canvas app via `HOME`.
- **Unkillable script backstop bypass with `calc.capture_esc(True)` ([micropython_embed.cpp](../src/scripting/micropython_embed.cpp), [mp_calc_module.c](../src/scripting/mp_calc_module.c)):** `script_key_poll()` resets `g_esc_unconsumed = 0` on every popped ESC, so a script looping `wait_key()` (or `calc.input()`, which ignores `ch == 0`) prevents the double-tap ESC force-quit backstop from ever firing.
- **`calc_canvas.cpp` Bresenham bug & erased non-cleared drawings ([calc_canvas.cpp](../src/scripting/calc_canvas.cpp)):** Diagonal steps increment `cx += sx` before flushing row `cy`'s horizontal run (drawing 4-connected L-kinks and double-pushing the endpoint); `g_owns_display` is only set in `clear()`, so scripts drawing without `clear_screen()` have their pixels erased immediately on exit.
- **Core-1 XIP flash execution & missing memory barriers ([framebuffer.cpp](../src/gfx/framebuffer.cpp), [display.cpp](../src/platform/display.cpp)):** `gfx::display_service_main()` and `platform::display()` are not `__not_in_flash_func` (violating D10's XIP-vs-USB rule on every strip); cross-core `PushJob` / pixel buffer handoff has no `__dmb()` acquire/release barrier (RP2350 Cortex-M33 store buffer hazard).
- **Boot watchdog disarmed mid-bringup & HardFault conflated with wedge ([main.cpp](../src/main.cpp), [boot_trace.cpp](../src/platform/boot_trace.cpp), [fault.cpp](../src/platform/fault.cpp)):** `run_psram_bulk_test()` overwrites the 5 s boot watchdog with 2 s and then unconditionally disables it before `run_self_tests()` finishes; `fault_capture()` reboots via watchdog so boot-time HardFaults increment the wedge streak; `isr_hardfault` calls C++ `fault_capture` without moving SP off the 32-byte MPU stack guard (risking double-fault lockup).
- **D47 strip-rendering violations:**
  - [graph_screen.cpp](../src/apps/graph_screen.cpp) calls `recompute()` (compiling expressions) inside `render()`, and `draw_trace()` mutates `vars()['n']` and re-evaluates sequences 40x/frame on Pico 1.
  - [table_screen.cpp](../src/apps/table_screen.cpp) calls `regenerate()` inside `render()`, recompiling each expression 17x (up to 204 `eng.compile()` calls per frame) while mutating screen members.
  - [home_screen.cpp](../src/apps/home_screen.cpp) runs `render::build_layout()` with no strip-clip guard -- and builds symbolic result layouts twice per strip (up to 160 parses/entry/frame).
- **`FileBrowserScreen` singleton re-entrancy corruption ([files_screen.cpp](../src/apps/files_screen.cpp)):** Opening a `.txt`/`.py` from `FilesScreen` and pressing `F3:LOAD` re-pushes the same singleton in `kPick` mode, corrupting the underlying `kBrowse` instance on return.
- **`drain_keys()` 6.4 s freeze on I2C failure & STM32 pacing gap ([micropython_embed.cpp](../src/scripting/micropython_embed.cpp), [keyboard.cpp](../src/platform/keyboard.cpp), [power.cpp](../src/platform/power.cpp)):** I2C write failure leaves `fifo_empty_ == false`, causing `drain_keys()` to spin `64 x 100 ms`; `power::tick()` calls vendored `set_kbd_backlight()` (blocking 16 ms + 500 ms timeout) with no STM32 inter-transaction gap.
- **32-bit `long`/`int` overflow UB hidden by 64-bit host tests:** [frac.cpp](../src/math/frac.cpp), [cas/factor.cpp](../src/math/cas/factor.cpp), [cas/simplify.cpp](../src/math/cas/simplify.cpp), and `seq_count` ([unified_vm.cpp](../src/math/unified_vm.cpp), [list_ops.cpp](../src/math/list_ops.cpp)) cast huge `double`s to 32-bit `long`/`int` before bounds checks.

### 3.3 Medium (UI, Graphing, Math, Platform Edge Cases)

- **`ModeScreen::render()` erases its own hint text** ([mode_screen.cpp](../src/apps/mode_screen.cpp)): draws hint at `y = 300`, immediately overwritten by `draw_softkeys(y = 300..320)`.
- **`GraphScreen` `UP` and `DOWN` both step in the same direction** ([graph_screen.cpp](../src/apps/graph_screen.cpp)) and `zoom_fit()` is broken for `seq_style == 1` (web plot); extreme `window/x_scl` ratios can spin `draw_axes()` millions of times per strip.
- **`SplitScreen::on_key` intercepts `ESC` before pane sub-modes** and calls `sync_panes()` after `on_deactivate()` ([split_screen.cpp](../src/apps/split_screen.cpp)).
- **`TextEditorWidget` F4 (NEW) wipes dirty buffers without confirmation** ([text_editor_widget.cpp](../src/ui/text_editor_widget.cpp)).
- **Math/Graph numerical edge cases:**
  - `numeric_solve` reports `converged = true, residual = NaN` on poles like `solve(1/x, x, -1, 1)` ([numeric_solve.cpp](../src/math/numeric_solve.cpp)); `analyze_zero`/`analyze_intersect` report poles as roots; parametric `analyze_intersect` ignores `X(t)` ([analysis.cpp](../src/graph/analysis.cpp)).
  - `cas/solve.cpp` returns extraneous/out-of-domain roots (`solve(sqrt(x)=-2, x) -> 4`, `solve(sin(x)=2, x) -> asin(2)`); `cas/integrate.cpp` accepts `+Inf` as a finite definite integral; `dist.cpp` `int_arg(Inf)` returns `true`; `functions.cpp` `ncr(1e10, 1e9)` hangs.
  - `stat_plot.cpp`: complex `y_list` blanks single-var plots, `kBoxPlot` outlier marks clip at 8-px strip boundaries, `int16_t` pixel coords wrap modulo 65,536 on offscreen points, `NaN` at index 0 poisons `stream_min_max`.
  - `Viewport` divides by zero when `x_min == x_max` and overflows `int` before clamping ([viewport.cpp](../src/graph/viewport.cpp)); `Framebuffer::draw_rect()` draws stray lines when `w <= 0` or `h <= 0` ([framebuffer.cpp](../src/gfx/framebuffer.cpp)); `PngWriter::begin()` omits `width <= 1850` / null-sink / state-reset guards ([png_writer.cpp](../src/gfx/png_writer.cpp)).
- **SD / hot-plug / `calc.get_matrix`:** `Storage::init()` reads `SD_DET` before GPIO pull-up init ([storage.cpp](../src/platform/storage.cpp)); card eject never clears tier-2 SD apps from `AppRegistry` ([main.cpp](../src/main.cpp)); `calc.get_matrix()` overwrites `MatAns` just to read `[A]-[J]` ([mp_calc_module.c](../src/scripting/mp_calc_module.c)); `listdir.dat` load assumes NUL-termination ([named_lists_persist.cpp](../src/math/named_lists_persist.cpp)).
- **D53 per-element PSRAM `Array::get`/`cget` exposure:** Still present in `unified_vm.cpp` (`list2mat`, `mat2list`, `dot`/`norm` up to 10K elements), `matrix.cpp`, `array_format.cpp` (`format_matrix_impl`, complex `format_list`), and `list_ops.cpp` (`csum`, `copy` complex).

---

## 4. Code Smells & Project Rule Violations

| Rule (`AGENTS.md` / `architecture.md`) | Status | Violations |
|---|---|---|
| No heap / allocating STL (`new`, `malloc`, `vector`, `string`, `map`) | Clean | 0 violations in `src/` (only vendored `tinyexpr` and host-only `host/`). |
| No Pico SDK includes outside `platform/` | Violated (2 files) | [mode_screen.cpp](../src/apps/mode_screen.cpp) (`pico/bootrom.h`), [framebuffer.cpp](../src/gfx/framebuffer.cpp) (`pico/multicore.h` + unused `pico/stdlib.h`). Also `time_us_64()` directly in [main.cpp](../src/main.cpp). |
| No `PICOCALC_PICO*` `#ifdef` outside `config.hpp` / `platform/` | Violated (2 files) | [framebuffer.cpp](../src/gfx/framebuffer.cpp) (3 sites, documented in D94) and [main.cpp](../src/main.cpp). |
| Use `math::calc_t`, never raw `double`/`float` | Widespread drift | 576 lines across 72 files in `src/` (nearly all of `src/graph/`, `src/math/cas/`, `src/math/functions.*`, `src/apps/graph_screen.cpp`, etc.). |
| Wrap `printf` in `LOG_*` macros | Violated (2 files) | Unconditional `printf` in [graph_screen.cpp](../src/apps/graph_screen.cpp) and [screenshot.cpp](../src/ui/screenshot.cpp). |
| Dead code / stale comments | Multiple | Dead: `format_scalar_result`, `EvalScratch::{text,num}`, `WindowScreen::field_name`, `listops::seq` (test-only), `preprocess_factorial`, `{"exp", c_exp}`, `Plotter::plot`, `descriptor_for`, `render::pool_used`, `render::draw_expression`, `config::kMaxYFunctions`, `layout_render.cpp:38` dummy space draw. Stale comments: `framebuffer.hpp` (claims synchronous Pico 2 push), `config.hpp:84-88` (claims `strip_buf` lives on Pico 2), `graph_persist.cpp:31` (`~6.5 KB` vs actual `7,496 B`). |
| Tooling blind spot | Bug in script | [size-report.sh](../scripts/size-report.sh) misses every `.data` symbol (use `readelf -sW` filtered by `.data` VMA range instead of `nm` `d`/`D`). |

---

## 5. Prioritized Action Plan

1. **Immediate safety & correctness fixes (Issue [#88](https://github.com/moodoki/graphite_picocalc_gc/issues/88), target `v0.5.2`):**
   - Fix the 6 critical bugs: `calc_matrix_out` bounds check, `cas/poly.cpp` pre-cast exponent guard, `DistScreen::calculate()` `snprintf` clamp, `cas/parser.cpp` `parse_power` depth increment, `infer.cpp` `Dtype::kDouble` check, and `layout_builder.cpp` OOM null checks.
   - Fix `ProgramScreen::on_key()` missing `!ev.pressed`, `queue_app()` state reset, `ModeScreen` erased hint, `GraphScreen` `UP`/`DOWN` direction, `calc.eval()` `ur.commit` persistence, `g_mat_scratch` + `g_np_*` slab leaks, and `matrices_persist.cpp` `kMaxRowElems` validation.
   - Add `__not_in_flash_func` to `display_service_main()` / `platform::display()` and `__dmb()` around `PushJob`; fix `run_psram_bulk_test()` disarming the boot watchdog.
2. **Highest-ROI Pico 1 SRAM & stack wins (Issue [#89](https://github.com/moodoki/graphite_picocalc_gc/issues/89)):**
   - Replace 5 `std::lgamma` calls in `dist.cpp` with Cephes `lgam` (+ `nearbyint`/`nextafter`/`llround`/`lround`) -> +5.8 KB SRAM.
   - Overlay `render::g_pool` (8,192 B), `stat_plot` scratch (~7.3 KB), `sinusoid_fit::acc` (3,584 B), and `run_psram_bulk_test` (2,048 B) onto `math::scratch::compute_region()` / `platform::io_scratch()` -> +21.1 KB SRAM (add a debug-only single-owner guard to `math::scratch` at the same time).
   - Make `kCatalog` `constexpr` (+1.3 KB SRAM) and union `GraphScreen` `plot_y_` with `ppx_`/`ppy_` (+4.5 KB SRAM).
   - Set `FF_FS_TINY = 1` in `ffconf.h` (-512 B stack on every file op), move `eigen_core` arrays to `g_rowb`/`g_rowc` (-960 B stack), and add missing D76 `stack_room()` checks on the 7 unchecked deep bindings.
   - Fix `scripts/size-report.sh` so `.data` symbols are actually visible in future sessions.
3. **Drift consolidation (Issue [#90](https://github.com/moodoki/graphite_picocalc_gc/issues/90), fold chrome work in with #81):**
   - Extract `ui::draw_hint_bar()` + shared chrome color constants + unified F1..F5 navigation helper (using `switch_to` cleanly).
   - Unify `key_from_char` (`key_names.cpp` <-> `keyboard.cpp`), `PCL2` list persistence (`lists_persist` <-> `named_lists_persist`), `split_args` (`solve_expr`/`units`/`cas_eval`), and align `0^0` / `e` / `named_lists` reserved words across evaluators.

---

## 6. Task 2 Results (Issue [#89](https://github.com/moodoki/graphite_picocalc_gc/issues/89), branch `perf/codereview-task2-sram-stack`)

Completed and verified on host + connected Pico 1 H (Pico 2 builds clean; hardware out of service).

| Metric | Before (`998ba75`) | After Task 2 | Delta |
|---|---:|---:|---:|
| Pico 1 static SRAM (main bank) | 247,124 B (14 KB free) | 214,484 B (46 KB free) | **-32,640 B (-31.9 KB)** |
| Pico 1 `.data` | 40,052 B | 32,996 B | **-7,056 B** |
| Pico 1 `.bss` | 204,736 B | 179,152 B | **-25,584 B** |
| Pico 2 static SRAM (main bank) | 499,332 B (24 KB free) | 466,484 B (56 KB free) | **-32,848 B (-32.1 KB)** |
| Pico 2 `.data` | 40,996 B | 33,732 B | **-7,264 B** |
| Pico 2 `.bss` | 455,936 B | 430,352 B | **-25,584 B** |
| `Storage::{read,write,append}_file*` stack frame | 576 B | 64 B | **-512 B each** |
| `eigen_core` stack frame (Pico 1) | 1,248 B | 416 B | **-832 B** |
| `sinusoid_fit` stack frame (Pico 1) | 992 B | 480 B | **-512 B** |
| `calc.eigenvalues` 10x10 Hilbert (2 Python calls deep) | 3,864 B peak (232 B spare) | 2,880 B peak (1,216 B spare) | **-984 B** |

### Notes
- `rint` (292 B on Pico 1, 288 B on Pico 2) remains in `.data` because `libmicropython.a(objfloat.c.o)` calls `nearbyint()` inside the read-only MicroPython submodule.
- Updated D76 `stack_room()` thresholds in [calc_api.cpp](../src/scripting/calc_api.cpp) from Pico 1 H `-DPICOCALC_STACK_PROBE=ON` measurements: `kEigenStackNeed = 1350`, `kFileStackNeed = 1450`, `kPersistStackNeed = 1000`, `kStatStackNeed = 1700`.
- Host verification: 23/23 suites (5,880 checks, 0 failures) with `#ifndef NDEBUG` `math::scratch::ComputeLease` active; 38/38 doc images match in both full and strip modes.
- Hardware verification on Pico 1 H: distributions, matrix `eigenvals`/`eigenvec`, CAS `factor`, `calc.*` file/list/store/plot/stat bindings, and 10x10 Hilbert eigenvalues all pass (peak stack 2,412..2,944 of 4,096).

---

## 7. Task 3 Results (Issue [#90](https://github.com/moodoki/graphite_picocalc_gc/issues/90), branch `refactor/codereview-task3-consolidation`)

Consolidated duplicated chrome, navigation, platform, persistence, argument-splitting, and evaluator logic, and removed dead code:

- **Chrome, F1..F5 nav, and `InferScreen` named lists:** exported `ui::kSoftkeyY`, `ui::kBarBg`, `ui::kSelectBg`, added `ui::draw_hint_bar()`, added `apps::mode_editor_label()` (fixing `kSeq` F1 labels on `HomeScreen` and `TableScreen`), `apps::handle_global_fkeys()` via `switch_to()` (eliminating `push()` stack leaks), and shared `apps::cycle_list_ref()` (enabling named lists in `InferScreen`). Split-screen status/health overlay remains scoped to [#81](https://github.com/moodoki/graphite_picocalc_gc/issues/81).
- **Platform key mapping:** unified `platform::key_from_char()` in [key_names.cpp](../src/platform/key_names.cpp) (including operators/punctuation and `'^' -> Key::kPower`); removed the duplicate from [keyboard.cpp](../src/platform/keyboard.cpp).
- **Persistence:** extracted shared `PCL2` list reader/writer to `src/math/list_io.{hpp,cpp}` (clearing truncated lists to match `matrices_persist.cpp`), set `loaded_` on `save()` in `ListStore`/`NamedLists`/`MatrixStore`, added `fs.mounted()` check to `var_store.cpp::load_variables()`, and added post-load validation + NUL termination to [graph_persist.cpp](../src/graph/graph_persist.cpp).
- **Argument splitting & `units.cpp`:** extracted `math::split_args()` to `src/math/arg_split.{hpp,cpp}` shared by `solve_expr.cpp`, `units.cpp`, and `cas/cas_eval.cpp`; fixed `units.cpp` innermost-first nesting and parenthesized splicing (`convert(-40, c, f)^2` -> `(-40)^2`).
- **Evaluator alignment:** fixed `c_pow(0, 0) -> 1` and `c_pow(0, -1) -> +Inf` in [complex.cpp](../src/math/complex.cpp), added Euler's `e` to CAS (`parser.cpp`, `integrate.cpp`, `ln(e) -> 1` in `simplify.cpp`), and synced `named_lists.cpp` `kReserved` with `unified_vm` builtins and CAS ops (dropping dead `lopa..lopd`).
- **Cleanup & layering:** removed verified dead code (`format_scalar_result`, unused `EvalScratch::{text,num}`, `WindowScreen::field_name`, `preprocess_factorial`, dead `{"exp", c_exp}`, `Plotter::plot`, `render::pool_used`, `render::draw_expression`, dummy space draw in `layout_render.cpp`, `config::kMaxYFunctions`), wrapped `ModeScreen`'s `pico/bootrom.h` call behind `platform::reboot_bootloader()`, and fixed stale comments in `framebuffer.hpp`, `config.hpp`, and `graph_persist.cpp`.
