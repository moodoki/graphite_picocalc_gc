# Architecture & Design Decisions

A running log of decisions made during development. Each entry captures the question, the choice, the rationale, and what was traded off. New entries go at the top.

Format:

```
## DXX: <decision title>

**Date**: YYYY-MM-DD
**Status**: Accepted | Superseded by DYY | Deferred
**Context**: <what triggered the decision>
**Decision**: <what was chosen>
**Rationale**: <why this over alternatives>
**Tradeoffs**: <what we gave up>
**Revisit when**: <conditions that should trigger reconsidering>
```

---

## D103 — Resume from standby with ON/OFF

**Date** 2026-12-21 · **Status** Proposed

**Context**
D38, item 6 lets any key wake the calculator after the idle timeout.
A key pressed in a bag can bring the display back on.

**Decision**
A short press of ON/OFF, the idle timeout and the home command `standby`
share one path. Wait for the current operation and display transfer to
finish. Keep the session in RAM and use ON/OFF to resume.

**Rationale**
Stock controllers report ON/OFF over I²C. Check the queue every 200 ms
and discard other keys. GP9 is shared with a UART, so use it only if the
controller advertises support, the pin is free and the line passes a
low/high test. On the RP2040 this lets both cores sleep when peripherals
allow it. Keep the timer running to catch a missed wake after 30 seconds.

**Tradeoffs**
Keeping the timer rules out dormant mode. A stock controller may also
leave the LCD backlight faintly lit.

**Revisit when**
The board has a dedicated wake line or an independent wake timer.

---

## D102: a screenshot draws the screen again, straight into a PNG on the card

**Date**: 2026-12-14
**Status**: Accepted
**Context**: #19, asked for again on the forum: save a graph to use elsewhere.
The Pico 1 never holds a whole frame (200 KB), and the issue assumed a capture
would have to accumulate strips in PSRAM. It also assumed the Pico 2 always
has one; it does not, because `frame_buf` holds only the last dirty band.
(D101 is on the boot-wedge branch.)
**Decision**: `Alt+P` calls the current screen's `render()` again, 16 rows at
a time, into the idle render strips, and streams each row through a small PNG
encoder to `/picocalc/screenshots/`. One code path for both boards. The
encoder uses the "Up" filter, distance-1 matches and fixed Huffman codes.
**Rationale**: Strip mode already requires `render()` to be repeatable, so
drawing once more is nothing new. No PSRAM means a screenshot still works when
PSRAM is down. Both buffers are borrowed (`strip_buf`, `io_scratch`), so it
costs 28 bytes of static SRAM on the Pico 1. PNG because the point is to use
the picture elsewhere. Files are about 15 KB, and 43 KB for a graph.
**Tradeoffs**: **A Python script's graphics cannot be captured.** They go
straight to the panel, outside any `render()`, so there is nothing to draw
again, and `Alt+P` is refused while `owns_display()` holds. With the panel not
ours to write on, the refusal is reported only over serial. The encoder is
also worse than a real deflate, by design.
**Revisit when**: Someone needs script graphics. The likely route is keeping a
copy in PSRAM of what `calc_canvas` pushes, then encoding from that.

---

## D101: a boot watchdog and a stage trace, because a wedge in bring-up is indistinguishable from a dead board

**Date**: 2026-08-30
**Status**: Accepted
**Context**: A Pico 1 powered off and then would not come back, twice, and was
recovered both times by a BOOTSEL reflash. Investigation ruled out every
non-volatile cause: the firmware never writes its own flash (no
`flash_range_*` anywhere in `src/`), MicroPython has no flash VFS here, the SD
block layer is deadline-guarded throughout, and the persisted-state loaders
validate magic, dtype and count. The developer then left the unit long enough
to drain and it booted normally **without a reflash** — so the reflash had
never been the fix, and the stuck state was volatile with a decay time longer
than a normal power-off. `3V3_OUT` is the Pico module's own regulator output
and feeds the QSPI flash, the PSRAM (U301) and the SD card; a chip on it left
un-reset while the RP2040 does reset fits every observation.
**Decision**: Instrument rather than guess. Three changes: the backlight comes
on inside `platform::init()` right after `display().init()` instead of after
the self-tests; a new firmware-only `platform/boot_trace.{hpp,cpp}` records
the bring-up stage in `__uninitialized_ram` and reports a previous boot's
wedge on the 30 s heartbeat; and a 5 s watchdog is armed across
`platform::init()` and `run_self_tests()`, disarmed at `kStateLoad`.
**Rationale**: The failure could not be attributed because bring-up is silent.
A wedge inside `platform::init()` looks exactly like a board that never
started — dark panel, dead keys, and no serial, since boot printfs race USB
enumeration by ~2 s and are lost on precisely the boot worth seeing. The one
stretch that can block forever is `psram_spi_init()`'s PIO and DMA waits,
which have no timeout at all (`drivers/rp2040-psram/psram_spi.h`); the bulk
test's watchdog arms later, inside `run_self_tests()`, so nothing was covering
them. Lit-but-blank is a diagnosis; dark is not.
**Tradeoffs**: The watchdog turns a permanent hang into a reboot loop, which
needs its own escape — after 3 consecutive wedges at `kPsram`, bring-up skips
PSRAM and the calculator comes up with a red indicator, the same shape as
`fault.cpp`'s `kFaultsBeforeBootsel`. The guarded window deliberately stops
before the state loads: those go through FatFs, where a slow card legitimately
takes seconds, and guarding them would trade a hang we can already bound for a
reboot loop we could not. Cost is **+28 bytes of static SRAM** (246,864 vs
246,836) and one more source of `boot: watchdog_caused_reboot=1`, which now
also reads 1 after a wedge reboot — read it alongside the wedge line printed
just above it. **The mechanism was proven on hardware** with a temporary
injected hang: three ~5 s reboot cycles, then the escape, then `boot: previous
boot wedged at stage psram, streak 3`.
**Amended 2026-08-30 (second occurrence)**: the first cut armed the watchdog
**after** `stdio_init_all()`, which left the one stage that most needs it
uncovered. A wedge inside USB bring-up has no serial to report itself and, with
the watchdog armed later, nothing to cut it short — the board just stops. The
signature is diagnostic on its own: **no USB device of any kind, yet BOOTSEL
still mounts.** That also retires both earlier candidates, because each
predicted a USB device — a bootrom that rejected boot2 would have shown
`RPI-RP2` unprompted, and a wedge past stdio would have enumerated as CDC and
gone quiet. `boot_trace_begin()` now runs first in `main()`; a new `kStdio`
stage carries its own skip escape; and because skipping stdio costs the serial
console, `show_wedge_banner()` paints the stage and streak on the panel for 5 s
before any UI. **Pre-`main()` — runtime init and static constructors — remains
uncovered on purpose**: a hang that survives this change without rebooting
localizes itself there, which is a bisection result rather than a dead end.
Verified with a hang injected before `stdio_init_all()`: no USB at any point,
three ~5 s reboots, escape, panel reading `BOOT WEDGED AT: stdio`. Costs no
further SRAM (246,864, unchanged); core-0 stack high-water 1,692 → 1,836.
**Soak closed 2026-12-17, not reproduced, cause unattributed.** Rebuilt on ARM
GNU Toolchain 16.2.rel1 (build `1320862`) and soaked on the Pico 1 from
2026-12-14 to 2026-12-17, with the known trigger (power off shortly after power
on, back on after a short gap) exercised about 15 times. No wedge, no banner,
no reboot loop. This is **not** evidence of a fix: the last occurrence on 15.3
(2026-08-30) was followed by months of quiet, and the compiler change moved
code layout and timing. Merged because the instrumentation is the deliverable,
and it stays in the firmware, so a future occurrence on `main` still reports
its stage.

**Revisit when**: The trace attributes a real occurrence and the cause is
known — at which point the skip escape may become the wrong shape, or the
guarded window may want to move. Also if `Psram::reinit()` ever gains a caller
that expects it to work on an unconfigured instance; the `configured_` guard
this decision added exists because the skip made that path live.

---

## D100: no 2nd/ALPHA modifier modes — a TI convention a QWERTY keyboard does not need

**Date**: 2026-08-30
**Status**: Accepted
**Context**: `ui::StatusFlags` carried `second` and `alpha` and the status bar
rendered a `[2nd] [A]` prefix for them. Phase 6.4.8's chrome sweep found the
struct had exactly one occurrence in `src/` — its own definition — and that
`Key::kSecond` and `Key::kAlpha` are declared in `keyboard.hpp` and referenced
nowhere. Filed as #63, initially as a bug.
**Decision**: **It is not a bug and there is nothing to build.** 2nd and ALPHA
are not adopted, now or as a planned feature. The indicators are removed; this
entry is the record of why, so the absence reads as a choice rather than a
gap.
**Rationale**: TI's modifier modes exist to solve a hardware problem we do not
have. A TI-84 has around 50 keys and needs to reach several hundred functions,
so it overloads every key twice and shows the user which layer is live. **The
PicoCalc has a full QWERTY keyboard**: a letter is the letter key, and a
function is typed by its name into an expression the parser reads (D24's typed
commands, and the catalog behind `help`). There is no second layer to be in,
so an indicator for which layer you are in has nothing to report. Carrying the
UI for it was inherited shape, not a requirement — the calculator is
TI-*shaped* in its screens and its F-key scheme, and that resemblance is worth
having only where it earns its keep.
**Tradeoffs**: A user arriving from a TI-84 will look for 2nd and not find it,
and some TI muscle memory does not transfer. Accepted: the thing it would give
them is already available more directly by typing. If a feature ever does want
a transient modal prefix — a one-shot vector or unit entry, say — it can
reintroduce a flag then, with a caller and a reason, rather than inheriting one.
**Revisit when**: A feature genuinely needs a sticky modifier, or the project
targets a keypad without letters, where TI's problem becomes ours.

---

## D99: macOS coverage of the host build is local, not a CI runner

**Date**: 2026-08-29
**Status**: Accepted
**Context**: 6.4.6's row says "build `graphite-shot` on Linux **and** macOS
runners". Every job in all three workflows is `ubuntu-latest`, so as written
the task could not close. The two-OS requirement is not decoration: §3.5 calls
the host build a development instrument rather than an emulator, the two
platforms compile the shared tree with different compilers, and D96 exists
because one of them rejected a GCC-only asm-register declaration. Today
`host-images` failed on Linux over a MicroPython heap figure macOS and Linux
do not agree on — a real divergence, invisible until Linux ran.
**Decision**: Linux is covered by CI on every pull request. **macOS is covered
by the developer's own machine**, and a local pass counts as satisfying the
gate. No macOS runner is added.
**Rationale**: The development machine *is* macOS, so every change is built
and run there before it is pushed — the coverage exists, it is just not
reported by a badge. A macOS runner would re-do work that has already
happened, on the slowest and most expensive runner class GitHub offers, to
produce a second green tick for a platform no user ships on: the firmware
targets RP2040 and RP2350, and the desktop build is a tool. The asymmetry is
also the right way round — the platform that gets automated coverage is the
one nobody is watching.
**Tradeoffs**: A macOS-only regression is caught by a human remembering to
build, not by CI, so it can reach `main` if someone pushes without building.
That is a real hole and it is accepted knowingly: the same is already true of
`./scripts/build-all.sh` for the two firmware targets, and the failure mode is
a developer-facing tool breaking, not a shipped binary. It also means "green
on GitHub" is not by itself the full gate for anything touching `host/`.
**Revisit when**: A second developer joins, or `graphite-desktop` (6.4.5)
ships as something users install rather than something the project builds —
at which point macOS stops being a build convenience and starts being a
platform with users on it.

---

## D98: generated doc images are committed *and* regenerated in CI, with a drift check

**Date**: 2026-08-28
**Status**: Accepted (2026-08-28)
**Context**: 6.4.4 produces the first machine-generated images this repo has
had. Two consumers want opposite things.
[#33](https://github.com/moodoki/graphite_picocalc_gc/issues/33) wants them
committed, because the README has to render on GitHub and on the wiki with no
build step and no toolchain. §5.1 wants them regenerable and checked, because
an image set that silently stops matching the firmware is exactly the drift
this phase exists to prevent — and a stale screenshot is worse than a
photograph, since it looks authoritative.
**Decision**: Both. Committed PNGs under `docs-site/images/`, produced by
`scripts/gen-doc-images.py` driving `graphite-shot`, with a CI job that
regenerates the set and fails the build if the working tree differs — the same
shape `scripts/gen-doc-reference.py` and the Docs workflow's `check-reference`
job already use for `docs-site/reference/`. Generation must be deterministic:
a re-run on the same commit is byte-identical, on both host OSes.
**Rationale**: The constraints only looked opposed. This exact pattern is
already load-bearing in the repo for generated *text*, so extending it to
images adds a job, not a mechanism, and the reviewer's mental model does not
change. The alternative — build-dir images published only to the wiki — breaks
#33's actual requirement (GitHub's README renderer runs no build) and would
mean the most-read page in the project is the one page the drift check cannot
see.
**Tradeoffs**: Binary files in git history, which grow it monotonically and
diff as "changed". Kept tolerable by 1-bit-ish 320x320 PNGs and by there being
tens of them, not hundreds. Determinism is a real constraint on the renderer —
anything time-, RNG- or uninitialised-memory-dependent in a rendered screen
becomes a CI flake, and finding those is a cost this decision imports.
**Revisit when**: the image set outgrows a few hundred KB, or determinism
turns out to cost more than the drift check is worth — at which point
build-dir-plus-wiki is the fallback, and #33 would have to be reopened.

---

## D97: scripted input is a key script shared by both host executables, with stdin on the desktop

**Date**: 2026-08-28
**Status**: Accepted (2026-08-28)
**Context**: The 6.4 draft left two questions open about host input: whether
`graphite-desktop` needs the fork's `--uart-inject` equivalent, and whether the
headless target should grow a key-script format so a doc image can be any
screen reached by *navigation* rather than only one that can be constructed
directly. The 2026-08-23 session answered the value question sideways:
`PICOCALC_SERIAL_INJECT` on the firmware turned out to be a full remote —
enough to push a 10 KB file to the SD card in chunked calls, enumerate the
card and read scripts back, with no card removal and no keypresses.
**Decision**: One mechanism, in `host/keyscript.cpp`, linked into **both**
executables: a text file of key names — the same names `platform::Key` already
resolves for `key_held` and for 6B's `KeyEvent::name` (D87) — replayed into the
key queue, with the screen dumped on demand. `graphite-desktop` additionally
reads stdin lines and submits them to the home screen, mirroring the
firmware's serial injection. It lands in **6.4.4, not 6.4.0**.
**Rationale**: Scripted input is the more valuable of the two paths, so it
belongs to the headless target that CI runs, not to the window. Reusing the
existing name table is the same anti-drift argument D87 made: two tables that
answer "which key is this" will diverge, and here the divergence would be
silent, because a wrong name in a key script produces a *plausible* screenshot.
The 6.4.4 timing is forced by 6.4.7 and 6.4.8 — #52's truncated softkey row is
reached by navigating into the file manager, and the chrome sweep needs modal
and flag states (a cut armed, 2nd held, a subsystem unhealthy) that are
nothing *but* key sequences. Without key scripts the instrument cannot
photograph the bug it was built to look at, let alone the rest of the chrome. Keeping it out of 6.4.0 preserves
that spike's job, which is to fail fast on two OSes.
**Tradeoffs**: A key script is a second input format to keep working, and it
can only reach screens reachable by keys — a state that needs a specific SD
card or a specific variable still has to be set up out of band. Neither
executable gets an interactive host REPL out of this, which was never asked
for. Stdin on the desktop overlaps with the key script and is kept because it
is nearly free, not because it is needed.
**Revisit when**: key scripts start encoding long navigation paths that break
whenever a menu is reordered — the fix then is named entry points into
screens, not a richer script format.

---

## D96: MicroPython's host build uses the setjmp GC register scan

**Date**: 2026-08-23
**Status**: Accepted (2026-08-28)
**Context**: 6B's MicroPython embed build had never been compiled for anything
but `arm-none-eabi`. Generating the embed tree with `CC=clang` and compiling it
natively on macOS arm64: 135 of 136 files clean. The one failure is
`shared/runtime/gchelper_generic.c`, whose aarch64 register-scan path declares
`const register long x19 asm ("x19")` — a GCC extension for arch-specific
register capture that clang rejects outright.
**Decision**: Define `MICROPY_GCREGS_SETJMP=1` for the host build only. The
firmware build is untouched. 136/136 compile with it set.
**Rationale**: This is MicroPython's own documented escape hatch for exactly
this situation — `setjmp` spills callee-saved registers to a buffer the GC can
then scan portably, which is why the option exists. The alternative, requiring
GCC on host, would make the macOS build depend on a non-default compiler to
work around a portability flag that already exists. Patching vendored
MicroPython was never a candidate: `drivers/README.md` treats it as a submodule
precisely because it is too actively maintained to carry local changes.
**Tradeoffs**: The setjmp scan is marginally slower and marginally more
conservative than the register-specific path — irrelevant on a desktop, and it
never reaches the firmware. It also means host and firmware differ in one more
place, so a GC-timing-sensitive bug could in principle reproduce on one and not
the other. Filed under §3.5's general warning rather than treated as special.
**Revisit when**: MicroPython upstream makes `gchelper_generic.c`'s aarch64
path clang-compatible, or the host build stops using clang.

---

## D95: desktop sound goes through SDL_audio, not ALSA

**Date**: 2026-08-23
**Status**: Accepted (2026-08-28)
**Context**: The downstream Luckfox fork's host port is portable in every file
but one. `display_sdl`, `keyboard_sdl`, `storage_posix`, `psram_arena`,
`power_stub`, `fault_stub` and even the misleadingly-named `system_linux.cpp`
(which includes only `<ctime>`, `<cstdio>`, `<cstring>`) all build on macOS as
written. `sound_alsa.cpp` does not: it `dlopen`s `libasound` and drives it from
a pthread, against the shared `platform::Sound` interface 6.4 inherits.
**Decision**: Implement `sound_sdl.cpp` against `SDL_audio` instead of porting
the ALSA backend or writing a CoreAudio sibling. The headless target links a
silent stub and needs no audio library at all.
**Rationale**: `SDL_audio` already abstracts ALSA, PulseAudio and CoreAudio
behind one API, and SDL2 is the desktop target's dependency regardless — so
this adds nothing new to the dependency set while deleting the `dlopen` and
pthread machinery rather than duplicating it per platform. A CoreAudio backend
would mean two non-portable files where the fork has one.
**Tradeoffs**: Diverges from the fork, so that file cannot be taken as-is and
the two trees will not converge here. Accepted: it is ~220 lines, and the
`platform::Sound` seam it implements is shared either way. SDL's audio latency
is also higher than raw ALSA — immaterial for calculator beeps.
**Revisit when**: The desktop target needs audio behaviour SDL cannot express,
or 6.2's PCM sampler engine lands and has its own latency requirements.

**Amended 2026-08-28: the premise was wrong. There is no `platform::Sound`, so
6.4.5 has to build the seam before it can back it.**

The Context above says the fork's backend runs "against the shared
`platform::Sound` interface 6.4 inherits", and §2.1 of the spec says we "since
carry anyway" the `src/platform/sound.{hpp,cpp}` the fork added. Neither is
true: no sound abstraction exists in this repo. `drivers/pwm_sound` is built and
linked (`CMakeLists.txt:47`, `:401`) and has **zero callers in `src/`** — the
calculator has never made a sound. The claim came from reading the fork's file
list and assuming a file we would obviously have; nobody grepped for a caller.

The decision itself survives — when a seam exists, SDL_audio is still the right
thing behind it, and the reasoning about ALSA and CoreAudio is unaffected. What
changes is the cost: 6.4.5 now has to define `platform::Sound`, wire the
firmware side to `pwm_sound`, *and* write the host backend, on a task already
marked separable. It got more separable, not less. Nothing above 6.4.5 depends
on this, and the headless renderer needs no audio at all.

The same check found `commands_file.cpp` has nothing to implement either: there
is no commands seam, only an inline `#if PICOCALC_SERIAL_INJECT` block in
`src/main.cpp:757-846`. It leaves the spec's file list.

**Amended 2026-08-29: the firmware half is built, not proven.** Developer's
call, and it follows from the zero callers above — a seam nothing invokes
cannot be exercised except by writing a test caller, and a test caller written
only to make a beep audible is scaffolding that outlives its reason. So 6.4.5
defines `platform::Sound`, wires it to `pwm_sound`, and stops there on the
firmware side: it compiles, it is reviewed, it is not flashed and listened to.
The desktop backend *is* verified, because `graphite-desktop` can be run. The
first feature that genuinely wants audio is what verifies the board path, with
a real caller to verify it against. This narrows the gate, not the work — the
implementation was always the bulk of the 10 hrs.

---

## D94: host coupling is marked with `#if !PICOCALC_HOST` guards, not hidden behind shim headers

**Date**: 2026-08-23
**Status**: Accepted (2026-08-28)
**Context**: Compiling the tree natively found exactly three files that do not
build on host, each on a single include: `gfx/framebuffer.cpp`
(`pico/multicore.h`, the core-1 display service), `apps/mode_screen.cpp`
(`pico/bootrom.h`, reboot-to-BOOTSEL) and `apps/graph_screen.cpp`
(`pico/time.h`). 98 of 101 other sources compiled clean with no shims at all.
Two ways to close the gap: guard the three files, or put a directory of fake
`pico/*.h` headers on the host include path.
**Decision**: Guards, in the downstream fork's style — `#if !PICOCALC_HOST`
with the host branch declaring what it needs from a backend. No shim headers.
**Rationale**: The shim approach needs zero `src/` edits, which is exactly the
appeal and exactly the objection: **the guard count is the coupling metric.**
Three is a number that can be watched in review and defended in a diff. A shim
directory absorbs new Pico includes silently, so coupling grows without anyone
deciding to add it, and the day a shim cannot fake the semantics (not just the
symbol) the debt surfaces all at once. §5.1 already identifies drift as this
phase's main risk; this keeps one axis of it visible by construction.
**Tradeoffs**: Every new Pico-coupled file in a shared directory now needs a
guard written by hand, which is friction on firmware work — a small tax paid by
people not working on the host target. That is the intended signal, not a side
effect: it asks whether the coupling belongs in a shared file at all, or behind
`platform::`.
**Revisit when**: The guard count passes roughly a dozen, which would mean the
`platform::` seam has stopped doing its job and the answer is to fix the seam,
not to switch to shims.

**Amended 2026-08-28, on reading the three files before writing the guards: the
count is two, not three, and one of the two is wider than the include table
said.**

`apps/graph_screen.cpp` never needed a guard. Its whole coupling is two
`time_us_64()` calls timing `recompute()` (`:338`, `:359`), and
`platform::uptime_us()` has existed the entire time
(`src/platform/system.hpp:28`) — `home_screen.cpp:194,391` measures a duration
with it in exactly the same shape. So that file is a house-style cleanup that
brings it in line with the rest of the tree, not conditional compilation. The
original survey read includes and stopped there; reading the *uses* is what
found it. **That is the guard count doing its job on its first outing** — the
number is meant to make someone ask whether the coupling belongs, and asking
deleted a third of it.

`gfx/framebuffer.cpp` is correspondingly worse than recorded. It includes
`pico/stdlib.h` as well as `pico/multicore.h`, and — the part that matters — it
gates the frame buffer and the entire full-frame render body on the raw macro
`#if PICOCALC_PICO2` (`:16`, `:91`, `:237`), not on `config::kUseFullFramebuffer`.
D92's `config.hpp` fold alone therefore produces a host build that compiles,
links, runs and **draws nothing**, with no diagnostic anywhere. Those three
`#if`s are widened to `PICOCALC_PICO2 || PICOCALC_HOST` as part of the same
change. The general lesson is worth more than the fix: a `constexpr bool` and a
preprocessor macro that are supposed to mean the same thing, and are read in
different places, will eventually disagree — and the failure is silent by
construction, because the preprocessor deletes the code rather than complaining
about it.

---

## D93: two display backends, and the headless one lands first

**Date**: 2026-08-23
**Status**: Accepted (2026-08-28)
**Context**: #42 asks for a desktop emulator; #33 asks for a host-side renderer
for docs images. Both bottom out at the same seam —
`platform::Display::push_rect(x, y, w, h, buf)` — but they want different
things from it, and #33 was written believing it could only ever cover the
natural math display because `framebuffer.cpp` was not host-clean. D94 removes
that constraint, so a host renderer now reaches every screen.
**Decision**: Two backends over one source list, built as two executables.
`display_headless.cpp` composites to an RGB565 buffer and writes PPM, with no
external dependency; `display_sdl.cpp` is the interactive window. `graphite-shot`
(headless) is built and CI-wired **before** `graphite-desktop` (SDL).
**Rationale**: Ordering is the whole decision. The headless target closes #33
outright, needs nothing installed on a CI runner, and is the shortest path to
looking at #52 — a bug the text-fits lint gate structurally cannot see, since
`draw_softkeys` truncates to 6 chars a cell by design. Making the render check
depend on SDL would put an external package between CI and a docs image for no
gain, and would let a macOS `SDL_main` snag block #33.
**Tradeoffs**: Two backends to maintain against one interface, and the headless
one has no way to exercise input, so screens reachable only by navigation need
§6's key-script question answered before they can be captured. PPM is
dependency-free but not web-usable; a conversion step is assumed.
**Revisit when**: The key-script format lands and the two targets' input paths
start to converge.

---

## D92: the desktop target is a separate CMake project, over a source list shared with the firmware

**Date**: 2026-08-23
**Status**: Accepted (2026-08-28)
**Context**: #42 asks for "a third build target (alongside Pico 1 and Pico 2)".
The downstream fork instead made `host/` its own `project()` referencing
`../src`, and that fork is now 29 files stale after one phase — its
`host/CMakeLists.txt` source list predates every app, scripting and
text-editor file added in Phase 6.
**Decision**: Keep the fork's separate-project shape, and fix the thing that
made it rot. `host/CMakeLists.txt` stays its own project; a new
`cmake/graphite-sources.cmake` defines `GRAPHITE_PORTABLE_SOURCES` and
`GRAPHITE_PICO_SOURCES`, and **both** the root project and `host/` `include()`
it. `config.hpp` folds `PICOCALC_HOST` into the existing Pico 2 branch (full
framebuffer, synchronous push), as the fork does.
**Rationale**: The root `CMakeLists.txt` is bound to the Pico SDK from its
first lines — `pico_sdk_init()`, the SDK toolchain file, `pico_add_extra_outputs`,
`pico_enable_stdio_usb`, the MicroPython embed cross-build. A third target
inside it shares no toolchain, no linker script and no output format, so
literal-#42 would mean guarding nearly every line of that file. Splitting the
projects but sharing the *list* takes the fork's structural win without its
maintenance flaw: a new file lands in one place and both targets see it. The
fork's 29-file drift is the evidence, not a hypothetical.
**Tradeoffs**: Departs from #42's literal wording, so `cmake --build build/host`
will not sit alongside `build/pico` and `build/pico2` and one more build
invocation has to be learned. The shared list also becomes a coupling point:
reordering or restructuring it now touches three builds at once, and the
firmware builds must be verified unchanged when 6.4.1 converts them.
**Revisit when**: CMake's Pico SDK integration stops requiring a toolchain file
at project scope, which would make a genuine third target cheap.

---

## D91: third-party `.uf2`s run on the Pico 2 by address translation, and are delegated on the Pico 1

**Date**: 2026-08-16
**Status**: **PROPOSED — open, not accepted.** Written 2026-08-16; the developer
is researching further before deciding. Narrows D88 and revises D89's gate 3
*if all four are taken together* — D88-D91 stand or fall as one design. Nothing
here has been built, and no earlier decision is actually overridden until this
is accepted
**Context**: D88 was written on the assumption that a stock third-party `.uf2`
— one built by anyone else for the PicoCalc, linked at 0x10000000 — simply
cannot run once the calculator occupies flash start, and that this was a cost
of D88's layout. **Both halves were wrong**, and the investigation that found
so is worth keeping, because two of the three findings are hardware facts that
were sitting in this repo unread.

**Finding 1 — the RP2350 can do this in hardware, by design.** `QMI_ATRANS0..7`
(`pico-sdk/src/rp2350/hardware_regs/include/hardware/regs/qmi.h`) are eight
address-translation apertures over the XIP window, and the register
documentation states the intent outright: *"Address translation allows a
program image to be executed in place at multiple physical flash addresses (for
example, a double-buffered flash image for over-the-air updates), without the
overhead of position-independent code."* Set `ATRANS0.BASE` to the slot's 4 KiB
index, flush the XIP cache, jump — and a stock image runs from the app slot
believing it is at flash start, **with the calculator untouched**. `ATRANS0.SIZE`
bounds the aperture in hardware: *"offsets greater than SIZE return a bus error,
and do not cause a QSPI access"*, so an over-reading app faults instead of
silently reading the calculator's flash.

**Finding 2 — the RP2040 has no equivalent.** No address translation anywhere
in its XIP block. A stock image must physically occupy 0x10000000.

**Finding 3 — a resident chooser *can* coexist with stock images on RP2040, and
`uf2loader` already does it.** Its architecture: the loader lives in the **top
16 KB** of flash rather than at the start, stock pico-sdk UF2s are written to
flash start unmodified, and the user returns by **holding a key at power-on**.
It carries a documented caveat — it works *"if the app does not itself write to
flash"* — with a magic number in the app's vector table declaring the safe
region. So the honest RP2040 statement is not "impossible", it is **"only by
giving the stock image flash start, which costs the calculator its residency"**.

**The finding that settles D88 either way**: §3.4's original layout would not
have delivered third-party support either, because **a bootstrap at flash start
collides with a stock image's link address exactly as the calculator does**.
The layout choice and third-party support are *independent*. This looks like a
trade and is not one.

**Decision**: commit Phase 6.3 to template-built apps on both boards, and add
**task 6.3.10** for stock images on the **Pico 2 only**, via ATRANS. On the
Pico 1, a stock image is refused with an accurate reason that names
`uf2loader`. D89's gate 3 becomes a **classifier** rather than a refusal, so a
header-less image of our own family is `kForeign` and the per-board policy
decides what happens next.

**Rationale**: the Pico 2 path is cheap (~6–8 hrs), keeps every property D88
bought — no overwrite, calculator always resident, power-cycle recovery — and
*adds* a hardware-enforced bound the template path does not have. Refusing to
build it because the other board cannot would be giving up a real capability to
preserve symmetry, which is not a good trade on a two-board project where the
boards already differ in FPU, SRAM, framebuffer strategy and stack depth.

On the Pico 1, the alternative was rebuilding `uf2loader`'s architecture inside
the calculator — a boot-start shim, a top-of-flash chooser, the app overwriting
the calculator while it runs. That duplicates a GPLv3 project that already
works on this exact hardware, reintroduces a bootstrap component, and gives up
D88's structural safety net **on the board that can least afford flash**.
Delegating is the better boundary: **we launch apps; `uf2loader` switches
firmwares.** This is also, finally, a real job for the place D66 put
`uf2loader` — optional, user-installed, never depended on by our automatic
path.

**Tradeoffs**: a board-asymmetric feature, which this project has otherwise
avoided in user-visible behaviour. And ATRANS translates *reads*, not flash
programming — a stock app that writes flash uses physical offsets and can
therefore corrupt the calculator, which is the same hazard `uf2loader`
documents. Recovery is a USB reflash. This is a warning to surface at launch
time, not something the design can prevent.

**The largest technical unknown, and 6.3.10 is gated on it**: whether ATRANS
survives the app's own early boot. An SDK image configures QMI timings on
startup, and if anything in that path resets the aperture to identity, the app
would suddenly be executing from the calculator's flash. The switch routine
must also be RAM-resident and must never return to flash — the moment ATRANS
changes, the code that changed it is no longer mapped. Prove both in the spike
before building anything on top.

**Revisit when**: the RP2350's partition-table support is understood well
enough to be a cleaner route than raw ATRANS registers; or if a stock image
worth running turns out to need flash writes, which would change the warning
into a refusal.

---

## D90: native apps are the route out of issue #38's trade — D78 amended

**Date**: 2026-08-16
**Status**: **PROPOSED — open, not accepted.** Written 2026-08-16, under further
research. Would amend D78 and depends on D88; **D78 stands as written until this
is accepted**, so issue #38 remains an open question on its original terms
**Context**: D78 opened [issue #38](https://github.com/moodoki/graphite_picocalc_gc/issues/38)
— a Python-free release build, the only way to recover D70 lever C's ~6.3%
render cost on the Pico 1 — and deferred it *by its own terms* until Phase 6's
final SRAM numbers were known. They now are: 15 KB free (Pico 1), 24 KB
(Pico 2). But the decision #38 framed is a straight loss: **give up scripting
entirely to get the render time back.** Nobody wants to make that trade, which
is why it has sat open rather than being decided.

**Decision**: **#38 stops being a trade once D88's app slot exists.** Ship a
Python-free calculator in flash and a `Python` tile that chain-loads a
MicroPython-enabled build of *this same repo* from the app slot. The render
time is recovered on the default path; scripting costs one reboot to reach.

**Rationale**: the reason this works at all is that **no user state lives in
flash**. Variables, lists, matrices and graph state all persist to SD through
`platform::Storage`, so the hop between two firmware images is invisible to
the data — a script can store a variable and the calculator sees it after the
return reboot. That property was never designed for this; it falls out of
every persistence decision this project has made, and it is what makes two
resident images behave like one calculator.

It also changes what 6.3's app template is *for*. §3.4 always described the
template as the thing third parties build against. It has a first-party job
now: **building this project as an app**, linked at the slot base. That is one
extra CMake target, not new machinery, but it has to be true from 6.3.7
onward rather than retrofitted.

**Tradeoffs**: two firmware images on the card instead of one, and they can
drift — a user who updates the calculator and not the Python app gets two
different `calc` versions in one session. The app header (D89's gate 3) carries
a build stamp so the launcher can say so, but nothing forces them into step.
And the Pico 1's flash budget now genuinely matters: a MicroPython app image is
~640 KB against a 1 MB slot, which is comfortable but no longer academic.

**Revisit when**: 6.3.0's spike settles whether the chain-load is clean on both
boards. If it is not, #38 goes back to being the trade it was, and should be
decided on its original terms.

---

## D89: three independent gates decide whether a `.uf2` may be written, and none of them guess

**Date**: 2026-08-16
**Status**: **PROPOSED — open, not accepted.** Written 2026-08-16, under further
research. Implements the upfront board-discrimination requirement on D88. The
requirement itself is not in doubt (one card, two boards); the design below is
what is still open
**Context**: One SD card moves between the Pico 1 and the Pico 2 during
testing, so **a wrong-board binary will routinely be sitting on the card** —
this is the normal case, not an edge case. Writing one into the app slot must
fail safely and legibly, and it must fail *before* anything is erased.

**Decision**: three gates, checked in order, all of which must pass before a
single flash sector is erased. Each catches something the others do not.

**Gate 1 — the UF2 family ID.** A block's `file_size` field is the family ID
iff `UF2_FLAG_FAMILY_ID_PRESENT` is set in `flags` (`boot/uf2.h`). Ours is
`RP2040_FAMILY_ID` on the Pico 1 and `RP2350_ARM_S_FAMILY_ID` on the Pico 2,
as a new `config::kUf2FamilyId` — `config.hpp` is the one place board `#ifdef`s
are tolerated, and the loader must not branch on board identity itself. The
rules that matter:

- **no family ID present → refuse.** Never guess a board from anything else.
- **a block of another family is skipped but counted**, so a multi-family
  ("universal") `.uf2` programs only our blocks and one file serves both
  boards from the shared card — which is exactly the testing setup.
- **zero blocks for us and at least one for another known family → refuse,
  naming it** ("needs Pico 2"). Distinguishing that from "this is not a UF2"
  is the whole point; both are refusals, but only one of them is the user's
  card working as intended.
- RISC-V, ARM-NS, `ABSOLUTE`, `DATA` and the CYW43 family are named and
  refused rather than lumped into a generic error.

**Gate 2 — every target address inside our slot, 256-byte aligned.**
Independent of gate 1 *by construction*, because the slot base differs per
board (0x10100000 vs 0x10200000): a Pico 2 app's addresses fall outside the
Pico 1's slot even if gate 1 were somehow bypassed. Two mechanisms, one
answer.

**Gate 3 — our own 16-byte app header at the slot base.** It answers the
entry-point question the loader needs regardless (the SDK's image layout
differs between RP2040 and RP2350), and it separates "a valid RP2040 `.uf2`"
from "one of our apps".

**Gate 3 classifies; it does not refuse** (revised the same day, **D91**). An
image of our own family that lacks the header is **`kForeign`**, not
`kNotUf2` — a real and common case, because the PicoCalc has an ecosystem of
stock firmware images (Coyote OS, PicoMite, ports). What happens to a
`kForeign` image is D91's question, and the answer differs per board. Making
gate 3 a refusal would have baked in the assumption that the answer is always
"no", which it is not.

**Rationale**: every rule above is a *refusal by default*. The failure mode
this design exists to prevent is a half-erased slot, and the only way to be
sure is to complete validation before touching flash — a cheap block-0 sniff
at boot for the launcher's verdict, then an authoritative pass over every
block at launch time.

**The parser is pure and host-tested**, in the shape 6B.15 established:
`parse_app_manifest` proved its 29 rules on the host rather than one bad
`app.txt` at a time, and a wrong-board rejection is exactly the same kind of
rule. Blocks can be synthesised in a buffer, so **the requirement this decision
exists to satisfy is provable with no hardware at all** — including checking a
genuine RP2350 header against a Pico 1 build.

**The launcher lists a wrong-board app greyed, with the reason**, rather than
hiding it. On a card deliberately shared between two boards, a silently missing
tile is indistinguishable from a broken card, a bad manifest, or a failed scan.

**Tradeoffs**: gate 3 means a genuinely foreign `.uf2` is refused even when it
is the right family. That is not a real loss — see D88: a foreign image is
linked at 0x10000000, where the calculator lives, so it could never have run.

**Revisit when**: an app wants to ship one file containing both boards' images
*and* our header — the header is per-image, so a universal `.uf2` carries two.
The block-0 sniff gives a definite verdict only for single-family files; that
is every file our template produces, and the full pass covers the rest.

---

## D88: the calculator chain-loads a separate app slot — D66's bootstrap component retired, D59 dissolved

**Date**: 2026-08-16
**Status**: **PROPOSED — open, not accepted.** Written 2026-08-16; the developer
is researching further before deciding. **Would** supersede D59/P6-6 and amend
D66 — but only on acceptance. **Until then D59 and D66 stand as written**, and
the notes added to them are provisional
**Context**: §3.4 (compiled `.uf2` launcher entries) is being promoted from a
stretch goal to committed sub-phase **6.3**, because D90 makes it the enabling
work for issue #38. Scoping it for real meant re-reading D66, which requires a
**standalone permanent bootstrap binary at the reset vector** — its own linker
script, its own flash placement, and a one-time install step on a fresh device.
D66 itself flagged §3.4's ~25–35 hr estimate as understated because of it.

D66's argument was: the "always recovers to the calculator" guarantee "can't be
satisfied from inside the calculator's own image when an app is what's
currently resident in the boot region — the calculator's code isn't running to
make that check in that case."

**That is true, and it is true only of the layout §3.4 assumed** — one payload
region, the app written *over* the calculator. It is not a property of
reboot-based app loading.

**Decision**: the calculator stays at 0x10000000, built exactly as it is today,
and chain-loads a **separate, non-overlapping app slot**: 0x10100000–0x101FFFFF
on the Pico 1 (1 MB of 2 MB), 0x10200000–0x103FFFFF on the Pico 2 (2 MB of 4).

- **launch** — validate (D89), erase + program the slot, write the marker to
  `watchdog_hw->scratch[2]`, `watchdog_reboot()`
- **boot** — the calculator's `main()` reads the marker before any init and
  chain-jumps to the slot
- **return** — clear the marker, `watchdog_reboot()`. **Nothing is written.**
- **hung app** — power cycle; POR clears the scratch registers, so the
  calculator boots
- **corrupt slot write** — the calculator was never touched; it still boots

**Rationale**: the safety net §3.4 calls non-negotiable becomes **structural**.
Under D66's layout, "the worst case must be a corrupted app slot, never a
device that won't boot" is a property of the re-flash code being correct.
Here it is a property of the address map: the only image the boot ROM can
start is the one the loader never writes to. That is a strictly stronger
guarantee than the one it replaces, obtained by giving up flash address space
— which the Pico 2 has in abundance and the Pico 1 can afford at 640 KB used
of 2 MB.

It also retires a large amount of committed machinery:

- **D66's separate bootstrap** — no second binary, no second linker script, no
  provisioning step on a fresh device. The chain-load is ~15 lines early in
  `main()`, and D66's objection to putting it there does not apply, because the
  calculator is always resident. **D66's marker correction survives unchanged**
  and is load-bearing: bare `watchdog_caused_reboot()` is ambiguous with D47's
  fault recovery, the bulk-PSRAM self-test and an ordinary `picotool load -f -x`,
  so the dedicated `scratch[2]` marker is still exactly what is checked.
- **D59 / P6-6 dissolves entirely** — `/picocalc/firmware.uf2`, the lazy
  self-snapshot on launcher entry, the exposed build-size symbol and the
  `pico_set_program_version` gate. Returning from an app writes no flash at
  all, so there is nothing to fetch and nothing to keep in sync. D59 is
  marked superseded rather than amended: its question no longer exists.

**Tradeoffs**: apps must be **linked at the slot base**, from this project's
template. A stock `.uf2` from anywhere else is linked at 0x10000000, where the
calculator lives.

> **Narrowed same day by D91 — read that before quoting this.** The first draft
> of this entry said a stock image "cannot run" and that §3.4's foreign-app
> claim was simply wrong. Both statements are too strong. **The Pico 2 can run
> a stock image straight out of the app slot** via the RP2350's QMI address
> translation, with no overwrite at all; only the Pico 1 cannot, because the
> RP2040 has no equivalent. And what makes the Pico 1 unable to do it is **the
> chip, not this layout** — a bootstrap at flash start collides with a stock
> image's link address exactly as the calculator does, so §3.4's original
> layout would not have delivered it either. **The layout choice and
> third-party support are independent**, which is the opposite of what it looks
> like, and it is why this decision stands regardless of how D91 goes.

The calculator also
acquires a hard ceiling: its image may never grow into the slot base, which
6.3.8 makes a build-time assertion rather than something a flash write
discovers.

**What this does not remove**: the flash-write step itself. There is still no
`flash_range_program`/`flash_range_erase` anywhere in this tree — it is a
from-scratch RAM-resident HAL addition on a dual-core board with core 1 driving
the panel and a PIO driving PSRAM. **6.3.0's spike gates everything else** and
must pass on both boards; the RP2350 differs on bootrom scratch use, IMAGE_DEF
and the M33's VTOR/security state, and D65's hardware result covers the
reset-reason half of the marker but not whether POR actually zeroes
`scratch[2]`. Assume nothing there that a board has not shown.

**Revisit when**: the calculator image approaches the slot base on the Pico 1
(640 KB of the 1 MB reserved today), or a use case appears that genuinely needs
an app larger than its slot.

---

## D87: a key event carries its name, because `code` and `ch` cannot answer "which arrow"

**Date**: 2026-08-16
**Status**: Accepted (extends D81; found by §4.6 entry 1)
**Context**: 6B.9 gave a script three ways to read the keyboard —
`wait_key()`, `key_pressed()` and `key_held(name)` — and all three passed
their hardware check. Writing the periodic table app, the first thing that
actually navigates a grid, found that **none of them can tell you which arrow
was pressed**:

- `ev["code"]` is a `platform::Key` enumerator value. A script has no names
  for it, and hardcoding `70` would break the moment the enum gained a member.
- `ev["ch"]` is `None` for every key that is not a character, which is every
  arrow and every function key.
- `key_held("up")` resolves a name, but asks a different question — is it down
  *now* — and by the time a blocking `wait_key()` has returned, it may not be.

**Decision**: the event carries `name`, filled where `platform::Key` is
visible and taken from **the same table `key_held` reads**. `"up"`, `"down"`,
`"left"`, `"right"`, `"enter"`, `"esc"`, `"space"`, `"tab"`, `"back"`,
`"del"`, `"home"`, and `"f1"`–`"f6"`. It is `""` for a key with no name, never
`None`, so a script compares it without a guard first.

**Rationale**: one table read in both directions, rather than a second one
that could disagree — `ev["name"] == "up"` and `calc.key_held("up")` must mean
the same key, and two tables would let them drift silently until an app
behaved differently depending on which it happened to use. The alternative,
exporting `calc.KEY_UP` constants, adds a module attribute per key and still
leaves `key_held` taking strings, so the module would speak two dialects.

The function keys are included even though nothing needed them yet: they carry
no character either, so an app drawing its own softkey bar has exactly the
same problem, and adding them later would be a second decision about the same
thing.

**Tradeoffs**: a pointer per queued event (the queue is 16 deep) and a linear
scan of 17 entries per keypress — at human typing rates, nothing. The names
are static strings, so nothing is owned or freed.

**The lesson is the one D86 already recorded, arriving from the other side**:
6B.9 was verified through the paths that report `code`, and the gap only
appeared when something tried to *use* the result. §4.6 exists precisely to
walk real apps through the API before the API is frozen, and it earned its
keep here — the fix is one field, found before release rather than after.

**Revisit when**: an app needs a key this table does not name (the modifier
keys and `kSym` are deliberately absent — they arrive as their own events and
as the `shift`/`ctrl`/`alt` flags).

---

## D86: an SD app is the program screen without the editor, and its source is streamed, not staged

**Date**: 2026-08-16
**Status**: Accepted (implements §4.5; 6B.15/6B.16 as built)
**Context**: §4.5 has been settled since 2026-07-21 and 6A.1 has carried the
unused tier-2 hook since. Building it raised three questions the spec sketch
did not answer, one of which reversed a cost the spec had used to defer the
work in the first place.

**1. `exec_file` streams; it does not stage.** §4.1 deferred `exec_file` to
here on the grounds that reading a script would "cost a second 4 KB staging
buffer". It costs **144 bytes**. MicroPython's lexer pulls source through an
`mp_reader_t` a byte at a time, so a 128-byte window over the file is the
whole cost, whatever the script's length — there is no cap on how long an SD
app may be. What is still bounded by the 40 KB heap is the parse tree and the
bytecode, which is inherent to running Python at all and is the same bound the
RUN key already has. The reader is drained entirely during `mp_parse`, before
a line of user code runs, so it never overlaps a script's own
`calc.read_file`.

The traceback's source name is the app's path rather than `<stdin>`, so a
failing app says which file failed.

**2. An SD app is `ProgramScreen` in a second mode, not a new screen.** It
already owns everything an app needs: the output pane, canvas mode, the
`show_graph` hand-off, ESC. What app mode removes is the editor —
`on_activate` skips `configure()`, so **an SD app never touches the buffer the
user was editing**, and ESC pops to the launcher (§3.3) instead of dropping
into an editor the user never opened.

The script runs from `on_activate`, not from the launch thunk, so the screen
is already on top by the time it draws or asks for a graph. That makes
`calc.show_graph()` work from an app: `finish_run()` pushes the graph screen
from inside the outer `push()`, which `ScreenManager` handles because it
finishes its own stack work before calling `activate()`.

**One singleton, two modes, so the mode is always chosen explicitly.**
`queue_app()` enters app mode and `open_editor()` leaves it, and both callers
are three lines apart in `main.cpp`'s registry table. Without that pairing,
`HOME` — which pops to the root from anywhere, including out of a running app,
without passing through the ESC path — would leave the screen stuck in app
mode, and the next visit to the editor would come up as a stale app's output
pane with no editor beneath it.

**3. The manifest defaults rather than rejects.** `name` falls back to the
directory's own name and `entry` to `main.py`, so the smallest working app is
a directory holding an **empty** `app.txt` and a `main.py`. A directory that
contains an `app.txt` has already declared its intent; making it restate the
obvious buys nothing. What *is* refused, skipped with a serial log and never
fatal: an `entry` naming a file that does not exist (a tile that raises the
moment it is opened is worse than a tile that never appears), a composed path
too long for the 64-byte field (a silently truncated path names a different
file), and `type=` anything but `script`/`python` — so a §3.4 native manifest,
if that ever ships, is skipped with a diagnostic instead of being handed to the
Python interpreter as source.

**Rationale**: the parser is a pure function over a buffer, split from the
scan into its own translation unit, so all of the above is a host test rather
than something discovered one bad `app.txt` at a time on a board with a card
that has to come out to be edited. `scan_sd_apps()` takes the launch thunk as
an argument rather than being the bare `void scan_sd_apps()` the spec sketched:
launching a script means pushing a screen, and `platform/` must not depend on
`apps/`.

**Tradeoffs**: the manifest table is **1,536 bytes of permanent bss** (16 slots
x 96 B) and cannot be otherwise — `AppEntry` stores pointers into it, not
copies, so it has to outlive the scan. Everything else transient (the
directory listing, the manifest text) comes out of `io_scratch`'s shared
staging region on that header's terms, costing nothing. Measured: free SRAM
**15 KB** (Pico 1) and **24 KB** (Pico 2), down from 16/26.

A card swap replaces the tier-2 rows because `scan_sd_apps()` clears them
first, and the late-init loop rescans on every remount — but **adding an app
to a card already in the slot needs a reboot or an eject/reinsert**. There is
no filesystem watch, and polling for one would cost an SD listing on a
heartbeat forever to serve an action users take once.

**Two defects only the board could show**, both in code 6B.8-6B.10 had
already shipped and neither reachable from the RUN key:

- **A file is a module, not a REPL.** `mp_compile`'s `is_repl` was `true`,
  copied from `exec_str`, so every top-level expression statement printed its
  own value: an app calling `calc.draw_text` five times emitted
  `176 192 168 168 216` into its output pane with no way to suppress it.
  `exec_file` now compiles with `is_repl = false`. `exec_str` keeps REPL
  semantics deliberately — that is what makes `py 1+1` at the home screen
  show `2`.
- **`KeyEvent::ch` is filled for printable ASCII only**, so ENTER, BACKSPACE,
  TAB and DEL all reached a script as `0`. `calc.input()` had been waiting
  since 6B.9 for a `'\r'` the driver never produces — **ENTER did nothing**.
  The queue now normalises the four to their ASCII characters, in
  `micropython_embed.cpp` where `platform::Key` is visible, for the same
  reason `script_key_held`'s name table lives there.

The second one is worth naming: 6B.9's hardware pass exercised `wait_key`,
`key_pressed` and `key_held`, all of which report `code`, and never typed a
line into `calc.input`. A binding can be verified and still be unusable
through the one entry point nobody drove.

**Revisit when**: a §3.4 native app needs `type=native` to mean something;
or an app wants to be launched with arguments, which nothing in the manifest
format currently carries.

---

## D85: The script canvas pushes span-exact, and owning the screen means clearing the pending repaint

**Date**: 2026-08-16
**Status**: Accepted (implements D80; 6B.8-6B.10 as built)
**Context**: D80 settled that a drawing script owns the panel. Building it
answered three things D80 could not have known, one of which was a bug that
only hardware could show.

**1. Span-exact, and `read_buffer_spi` is the recorded upgrade path.** There
is no framebuffer to read back into on the Pico 1 — a full one is 200 KB
against 17 KB free — so each primitive pushes only the pixels it owns. Two
consequences that are API rather than implementation: **`draw_text` takes a
background colour** (transparent text would be one push per lit pixel), and a
diagonal line goes out as horizontal runs.

The vendored driver *does* expose `read_buffer_spi()`
(`drivers/lcdspi/lcdspi.c:106`), so genuine read-modify-write compositing is
available. It is deliberately not built: every draw would cost a panel read
before its write, at a readback speed nobody has measured, to buy transparent
text. **If a script ever needs real compositing, that is the door** — and it
is additive, not a rewrite.

**2. Nothing new was allocated.** Composition borrows the render loop's own
buffers.

> **Correction, 2026-08-16 (issue #39).** This entry originally said those
> buffers are "idle whenever a key handler is on the stack, because
> `render_frame` drains its pushes before returning". **That is true on the
> Pico 1 and false on the Pico 2.** The core-1 display service runs on *both*
> boards (D10 leg A); strip mode ends with `drain_acks()`, but the Pico 2's
> async full-frame push deliberately returns while core 1 is still
> transferring and drains at the *start* of the next frame.
>
> So a binding that pushed drove the same SPI peripheral and the same
> `staging` conversion buffer as core 1, concurrently. The panel lost colour
> depth **globally and until reboot** after a single `calc.draw_rect` —
> the drawing itself came out correct, which is what made it hard to see.
>
> Every canvas entry point now calls **`gfx::display_wait_idle()`** first.
> The right rule is: *nothing outside the render loop may touch the panel or
> the scratch buffers without waiting for core 1*, and that is now stated at
> the function rather than assumed.
>
> Three plausible causes were built and tested before this one — a `staging`
> overrun, the Pico 2 composing in the live `frame_buf`, and a stale address
> window — and all three were wrong. The asymmetry that mattered was not
> geometry (a full-width push degraded it identically) but *which core was
> using the bus*. That needed a board split worth recording:
the Pico 1 lends `strip_buf`, but the **Pico 2 lends the full framebuffer**.
In full-framebuffer mode nothing else references `strip_buf`, so
`--gc-sections` drops it — and referencing it from the scratch accessor
resurrected **10 KB on a board with 26 KB free**. Measured, reverted, and the
accessor is now `#if`-split.

**3. The bug hardware found: turning dirty tracking ON must clear the pending
band.** A script's pixels survive because `ScreenManager::render_frame` skips a
frame whose dirty band is empty. But while tracking was *off*, `take_dirty()`
reset the band to the **full screen** every frame — so a screen that switched
tracking on and then marked nothing still inherited one last full repaint. On
the device the canvas appeared and was immediately painted over by the editor,
and because canvas mode was correctly on underneath, **keys stayed dead until
`ESC`** — a confusing pair of symptoms with one cause.

`set_dirty_tracking(true)` now clears the band: switching to tracking means "I
name my own rows from here", and that has to start immediately.

A second, smaller one alongside it: `ProgramScreen::on_key` called
`invalidate_all()` whenever the editor reported a key consumed — and the RUN
key *is* consumed, so it repainted over the canvas the script had just drawn.
It now skips that when the run took the panel.

**Also settled, for 6B.9**: D81 said "one poller". Building it showed the rule
has to be **one drain routine and one queue** — a blocking `calc.wait_key()`
sits inside a binding where the VM hook never runs, so it must be able to
drive the drain itself. `ESC` is recognised inside the drain, so it works on
both paths. Key *names* are resolved where `platform::Key` is visible rather
than through a table of enumerator values in `calc_api.cpp`, which would have
gone quietly wrong the first time the enum gained a member.

**Rationale**: every one of these follows from where the code runs rather than
from preference — the same pattern §8 named after 6B.6.

**Tradeoffs**: a second path to the panel now exists, and `Framebuffer::bind`
plus a lent scratch buffer are two more invariants of the "one owner at a
time" kind this codebase already carries for `io_scratch`. Both are documented
at their definitions.

**Verified on hardware**: the canvas draws and survives; `ESC` stops an
infinite drawing loop cleanly and the canvas stays up; `wait_key` returns the
pressed character; file round-trip including a 5,000-byte chunked read;
missing file raises `ValueError('No such file')`.

**Revisit when**: something wants to draw *and* keep the editor visible — a
progress bar during a long run. That is a third mode, not a change to this
one.

---

## D84: `list_append` costs 16 bytes of Python heap, and eigenvalues is top-level-only

**Date**: 2026-08-16
**Status**: Accepted (implements D82; 6B.7 and 6B.17 as built)
**Context**: D82 decided list bindings were in scope and that a run's lists
save once at the end. Building them settled three things it left open, and
produced the measurement that justifies the whole task.

**1. The number.** D77 measured a 400-iteration loop accumulating samples in a
Python list: it exhausted the 40 KB heap and fragmented it badly enough that
the interpreter had to be rebuilt. The same 400 iterations through
`calc.list_append`:

| | free heap |
|---|---|
| before | 32,432 |
| after 400 appends | 32,416 |

**16 bytes.** `math::Array` moves to PSRAM above ~256 elements, so the samples
are never in the heap at all. That is what §4.6 entry 1's data-logging app
needs to exist, and it is now demonstrated rather than argued.

**2. Matrices cross as nested Python lists, not handles.** `math::Array` is
non-copyable and PSRAM-backed, and there are ten named slots — a chained
calculation would exhaust them. So `calc.det([[1,2],[3,4]])` copies into one
file-static scratch `Array`, `clear()`ed at the end of each operation so its
slab returns to the store immediately (measured peak is 12 live of 14).
Results land in MatAns, which is where the home screen puts a matrix result
too. `set_matrix("A", …)`/`get_matrix("A")` are the only bindings that touch
the persisted `[A]`-`[J]`.

`calc.eigenvalues` returns a **flat** list: `matops::eigenvalues` deliberately
produces a 1-D Array so its results can flow into l1-l6 (matrix.hpp), and a
script wants `[3.0, 1.0]` rather than `[[3.0, 1.0]]`.

**3. The eigen guard is set by margin, not by what survives.** `eigen_core` is
1,248 bytes, the largest frame in the firmware. Measured against a $10\times10$
Hilbert matrix — `kMaxEigen` is the size cap and ill-conditioning makes the
shifted QR work hardest:

| call site | peak of 4,096 | spare at peak |
|---|---|---|
| top level | 3,192 | 904 |
| two Python functions deep | 3,864 | **232** |

The two-deep call **worked**. It was still set to be refused:
`fault.cpp`'s `kLiveMargin` assumes a TinyUSB IRQ frame can exceed 256 bytes,
and the paint-and-scan instrument only records an ISR that actually fired
during the measurement — so 232 bytes is a run that looked fine while being
one interrupt from D48's overrun. `kEigenStackNeed = 1900` keeps ~400 spare
whenever the call proceeds, which makes eigenvalues effectively top-level-only,
like the `solve()` path and for the same reason.

Unlike D79's integrator this really is the worst case: the QR iteration is
iterative rather than recursive, and `eigen_core`'s frame is already sized for
`kMaxEigen`, so depth does not grow with the input.

**Rationale for deferring only lists and matrices**: variables and graph state
still persist immediately. A variable image is 456 bytes; a list can be 10,000
elements. `calc.store` in a tight loop has the same per-write cost and is
knowingly left alone — changing shipped, tested behaviour mid-chunk buys
nothing here.

**Tradeoffs**: a script killed by `ESC`, or one that raises, loses list samples
it had not saved. The flush runs *before* the GC collect in `exec()`, so a run
that ended by exhausting the heap does still persist what it gathered — but a
run that never returns does not.

**Revisit when**: a logging run long enough that losing it to an `ESC` matters.
`calc.save_lists()` is the small answer.

---

## D83: `calc.read_file` reads into the Python string's own storage

**Date**: 2026-08-16
**Status**: Accepted (resolves P6-19, decides 6B.10)
**Context**: §4.2 writes file I/O as `content = calc.read_file(path)` — whole
file, one call. The obvious staging buffer is `platform::io_scratch()`, and
D70 lever A gave that region an invariant: **no owner holds a pointer into it
across a call that could reach another owner**. A binding that read into it
and then handed control back to Python would violate that outright, and there
is no spare SRAM for a second buffer.

**Decision**: there is no staging buffer. The glue allocates the Python string
first — `vstr_init_len()` for the file's size — and **one** `calc_api_*` call
fills it through `Storage::read_file_range()` in chunks. The destination *is*
the result object.

**Rationale**: it removes the question rather than answering it. No
`io_scratch` involvement, so the D70 invariant is never in play; no size cap
beyond the Python heap; and §4.2's API shape is preserved exactly. It also
respects D74 without special pleading — the allocation happens in the glue,
before the leaf call, which is already the rule.

The two alternatives both cost something real. Borrowing `io_scratch` inside a
single call *is* legal under the invariant as written, but it caps a readable
file at 8 KB, adds a fifth owner to a region whose own comment lists four and
names two hand-checked edges, and copies the data twice. A chunked
`read_file(path, offset, n)` has the smallest C surface but pushes assembly
into Python, where string concatenation walks straight into D77's
fragmentation.

**Tradeoffs**: a file larger than the free heap fails at the allocation rather
than being streamable. That is the honest failure — the caller asked for the
whole thing as one object — but it is a real ceiling, and a low one: the heap
is 40 KB on the Pico 1 and D77 showed churn eats it faster than the live set
suggests.

**Revisit when — expected, not hypothetical.** The first thing likely to hit
this is **§4.6's periodic-table walkthrough**, which parses a bundled JSON
dataset; `json.loads()` needs the source string *and* the parsed objects live
at once, so the practical file ceiling is well under the free heap. Anything
that reads or parses a data file of real size lands in the same place.

The answer then is **chunked or seeking reads** — `calc.read_file(path,
offset, n)`, or a small file handle with `seek`/`read` — and the important
thing is that it is **additive**. `Storage::read_file_range()` already exists
and is what this decision calls underneath, so the streaming form is a second
binding over the same primitive, not a rework of this one. Nothing here has to
be undone to add it.

Do not pre-build it: a chunked API that nobody uses invites scripts to
assemble strings by concatenation, which is exactly D77's fragmentation
failure. Wait for a real file that does not fit.

---

## D82: List bindings are in Phase 6, and `list_append` persists at script end

**Date**: 2026-08-16
**Status**: Accepted (resolves P6-18, adds task 6B.17)
**Context**: §4.2 specifies `calc.set_list`, `calc.stat_mean` and
`calc.list_append`; §5's task table has none of them, going straight from
complex (6B.5) to matrices (6B.7). §4.6 entry 1's data-logging walkthrough
depends on `list_append` specifically — it is what keeps an open-ended logging
run *out* of the Python heap.

D77 turned that from a nicety into the point: a 400-iteration loop building
expression strings already exhausts the 40 KB heap. A logging script that
accumulates samples in a Python list will die. `math::Array` moves to **PSRAM
above ~256 elements** (D21), so a list-backed log lives outside both SRAM and
the Python heap entirely.

**Decision**: build `set_list`, `get_list`, `list_append` and `stat_mean` as
**task 6B.17** (~3 hrs; numbered after 6B.16 to avoid renumbering, but it
belongs beside 6B.7). `list_append` writes into the `Array` only — **the lists
a run touched are saved once, when `exec()` returns**, through the persist
hook that already exists.

`get_list` also settles D75's revisit condition: it is the binding that gives
Python real list data, which is why `calc.eval` was free to return a formatted
string for a list result.

**Rationale**: persisting per append is one SD write per sample. In a logging
loop that is the dominant cost, and it is the exact pattern the 2026-07-22
perf fix split `lists.dat` into six files to avoid. Saving once per run keeps
the loop free of I/O while still making the data durable without the script
having to remember anything.

**Tradeoffs**: a script killed by `ESC`, or one that raises, loses the samples
it had not saved. Stated plainly rather than hidden — and a script that wants
a checkpoint can call `calc.set_list` on what it has, which does persist.

**Revisit when**: a logging run long enough that losing it to an `ESC` matters
in practice. A `calc.save_lists()` binding is the small answer; a
persist-every-N-appends latch is the fussier one.

---

## D81: The VM hook queues key events instead of discarding them

**Date**: 2026-08-16
**Status**: Accepted (resolves P6-17, decides 6B.9; fixes an existing defect)
**Context**: `poll_interrupt()` runs from the VM hook every 20 ms, calls
`platform::Keyboard::poll()` once, and keeps only `ESC`. Its own comment says
it steals events from the main loop, which was harmless when nothing else
wanted them. §4.2's `calc.wait_key()`, `calc.input()` and `calc.key_pressed()`
all need exactly those discarded events.

Two facts narrowed this. `Keyboard` has **two independent surfaces** — the
event stream and `is_held()`, a direct query — so `calc.key_held()` never had
a conflict. And a drainer must loop until `fifo_empty()`, not stop on the
first `kNone`: the two-phase I2C machine spends $\geq 10$ ms per cycle, and breaking
early capped draining at one event per frame (hardware, 2026-07-18).

**Decision**: the hook keeps polling — it stays the **single** caller of
`poll()` — but non-`ESC` events go into a small static ring (16 entries,
~128 B) instead of the bin. `wait_key`, `input` and `key_pressed` drain that
ring. `key_held` continues to query directly.

**Rationale**: one poller means there is no race to reason about. The
alternative — letting the bindings poll and suspending the hook during
blocking reads — needs no ring, but `key_pressed()` is non-blocking and cannot
suspend anything, so the hook can still steal an event between two calls to
it. That is precisely the polling shape §4.6 entry 5's game loop uses.

**This also fixes a defect that already ships**: type-ahead during a running
script is silently dropped today. Nothing depended on it, so nobody noticed;
the ring makes it work by construction.

**Tradeoffs**: 128 bytes of bss, and a ring that can overflow — a script that
ignores input while the user leans on a key loses the oldest events. Dropping
oldest is right here (the newest keypress is the live one), and it is the
opposite of `ui::OutputLog`, which keeps the tail because a traceback is at
the end.

**Revisit when**: 6B.9 is built and something wants key events *and* the main
loop's own handling — a script running under a visible editor, say. That
needs a routing decision this does not make.

---

## D80: A drawing script owns the screen, and draws immediately — 6B.8's shape

**Date**: 2026-08-16
**Status**: Accepted (decides 6B.8, and settles what D79 deferred)
**Context**: §4.2 shows `calc.clear_screen()`, `calc.draw_text(10, 10, "…")`,
`calc.draw_line(…)`, and §4.6's periodic-table and real-time-game walkthroughs
depend on them. None of it works under the architecture as it stands, and the
reason is structural rather than missing code.

**Pixels only reach the screen by being pulled.** `Framebuffer::render_frame`
calls the current screen's `render()` once per 8-pixel strip, 40 times a frame
on the Pico 1. While a script runs, that never happens: the screen is blocked
in `on_key`, underneath the VM. That is exactly why 6B.12 buffers output and
why D79 defers `show_graph()` — and both of those were fine, because text and
a graph can wait for the end. **Drawing cannot**: a script that draws is
usually drawing *because* it wants to be watched.

Four ways out were considered:

1. **Immediate push with no ownership** — `calc.draw_*` calls `push_rect()`
   whenever it likes. ProgramScreen's own `render()` repaints over it on the
   next frame, so output survives or vanishes depending on timing. Worse than
   not drawing.
2. **Buffer and show at the end** — consistent with 6B.12 and D79, but needs
   an offscreen $320\times320\times2$ = 200 KB framebuffer. There are 17 KB.
   PSRAM could hold it, at the cost of ruling out anything interactive,
   including §4.6 entry 5.
3. **Defer 6B.8 out of Phase 6.**
4. **A script-owned graphics screen.**

**Decision**: **(4).** `calc.clear_screen()` puts the script into graphics
mode: a bare screen whose `render()` paints nothing, so the pull model has
nothing to say about the pixels underneath it. From then until the script ends
the script owns the display, and `calc.draw_*` write straight through
`platform::display().push_rect()` as they are called.

Three consequences that are part of the decision, not details:

- **No display list.** Each call draws and is forgotten. A recorded list would
  grow without bound in the one place — the Python heap — that D77 already
  showed is the binding constraint. The cost is that nothing repaints: if
  something else touches the screen, the script's output is gone, which is why
  ownership has to be exclusive.
- **Composition needs a row buffer, not a framebuffer.** `push_rect` takes
  pixels, so filled rects and lines go out span by span through one
  screen-width row (320 px = 640 B) and text a glyph cell at a time. Under
  1 KB total, against the 200 KB option (2).
- **`ESC` stays live throughout.** The VM hook still polls every 20 ms, so
  `KeyboardInterrupt` still ends a runaway drawing loop. Owning the screen must
  never mean owning the escape hatch.

**Rationale**: it is the only option that serves what the feature is *for*.
(1) is unpredictable, (2) buys determinism by making the interactive apps
impossible, and (3) leaves §4.2's own examples unbuildable. Exclusive
ownership is also the honest model — a script drawing at $320\times320$ and the
editor's own chrome cannot both be right about what is on the screen.

It also makes **6B.9 coherent**: a script that owns the screen can own the
keyboard, which is the natural answer to who gets key events while
`calc.wait_key()` is blocked (P6-17, still open).

**Tradeoffs**: a second path to the display that bypasses the dirty-region
system, in a codebase where D47 made "`render()` must be pure" a rule. The
rule is not broken — the script screen's `render()` does nothing at all — but
there are now two ways pixels get out, and a future reader has to know which
one they are looking at.

**Revisit when**: 6B.8 is built and something wants to draw *and* keep the
editor visible — a progress bar during a long run, say. That is a third mode,
not a change to this one.

---

## D79: `calc.show_graph()` is deferred, and a plot has no colour of its own

**Date**: 2026-08-16
**Status**: Accepted (implements D68, which settled the Y-slot semantics)
**Context**: 6B.6 gives a script `plot`, `window`, `show_graph` and the numeric
graph analysis. D68 had already decided the hard part — the first `plot()` of
a run clears all seven Y= slots, later calls append, the eighth raises — but
three things it did not cover turned up in the building.

**1. Showing the graph cannot happen inside the binding.** A binding runs
inside the VM, inside the screen's `on_key`. Pushing a screen from there
nests screen management inside itself, and would render nothing anyway until
the script returned to the main loop. So `calc.show_graph()` **sets a
request**, and the screen that ran the script performs the switch once
`exec()` returns — the same shape as 6B.12 buffering output instead of
streaming it. Only on a clean run: a script that raised has a traceback the
user needs to read, and hiding it behind a graph would be wrong even though
the plots before the failure did take effect.

**2. There is no per-plot colour.** §4.2 shows `calc.plot("sin(x)",
color="blue")`. `GraphState` has no colour field — slot colour is fixed per
index (Y1 blue, Y2 red, …) in `function_color()`, exactly as the Y= editor
shows it. Adding one means a persistence magic bump and a one-time graph
reset for every existing user, to make a script's curve a different colour
from what the same slot shows when typed. **Dropped**, and `plot()` returns
the slot number instead — which *is* the colour, and is also what the
analysis bindings take.

**3. Plotting forces FUNC mode.** A script that writes Y1 while the
calculator sits in POLAR would show a blank screen and no reason why.

**Also worth stating because it surprises**: D68's latch resets at each
top-level `exec()`, and each `py` line at the home screen is its own exec.
So `py calc.plot("sin(x)")` followed by `py calc.plot("cos(x)")` leaves one
curve, not two — the second line is a new run and clears first. Within one
exec they accumulate: `py calc.plot("sin(x)"); calc.plot("cos(x)")` gives
slots 1 and 2, and a script run from the editor is a single exec throughout.
That is the specified behaviour, not a defect, but it is not guessable.

**Rationale**: all three follow from where the code actually runs rather than
from preference. The alternative to (1) is re-entrant screen management for
no visible benefit; to (2), resetting every user's graphs for a cosmetic
option; to (3), a blank screen with no diagnosis.

**Tradeoffs**: a long-running script cannot show a graph part-way through.
Nothing in 6B renders mid-script — the display belongs to the screen that is
blocked in `on_key` — so this is the existing constraint, not a new one.
6B.8's display primitives are where that question actually has to be answered.

**Revisit when**: 6B.8 gives a script the framebuffer. If drawing mid-script
works there, `show_graph()` should probably become immediate for consistency.

---

## D78: A Python-free release build is the only way to get the render time back — deferred, not rejected

**Date**: 2026-08-15
**Status**: Deferred — tracked as [issue #38](https://github.com/moodoki/graphite_picocalc_gc/issues/38)
**Context**: MicroPython costs the Pico 1 about **41 KB of SRAM**. Making room
for it is what D70's recovery was for, and one of D70's three levers has a
user-visible price: **lever C, strip height 16 → 8, costs ~6.3% of render
time** (measured: 129.4 ms → 137.5 ms over an identical workload). Undoing it
needs 10,240 bytes and there are 17,580 free, with 6B.6-6B.10 and the SD app
manifests still to fit. The user raised shipping a build without Python for
people who do not want it.

**The cheaper alternative was measured first and does not work.** If the 40 KB
Python heap were oversized, cutting it would fund lever C for everybody with
one build and no second artifact. It is not oversized:

| | |
|---|---|
| MicroPython's own baseline after init | **544 B** |
| Live working set, realistic mixed workload | **~8 KB** |
| Peak with garbage, same workload | **22 KB** |
| 400 `calc.eval` calls | 9.4 KB, fully reclaimed — no leak |
| 400 evals building expression strings | **exhausts the heap** |

The live set is small, but that is not what the 40 KB buys — it buys **churn
headroom**, and a 400-iteration loop already runs out (see D77). Cutting to
30 KB would make ordinary loops fail sooner. **The heap is not a source of the
10 KB.**

**Also measured and worth recording, because it removes a tempting option**:
D70's lever B (ArrayStore slabs 28 → 14) costs nothing in normal use —
instrumented peak was 12 live of 14 with `miss 0`. Reverting it would buy back
no latency. **Lever C is the only one of the three with a general price.**

**Decision**: leave it deferred. A `-DPICOCALC_PYTHON=OFF` build would free
~42 KB on the Pico 1, enough to restore `kStripHeight = 16` and still leave
~48 KB. The scripting layer is isolated enough (D74) for the conditional to
live in CMake and `config.hpp` rather than scattering `#ifdef` through
application code, which is what AGENTS.md asks.

**Rationale for deferring rather than building it now**: the budget is still
moving. Five binding families and the SD app registry are unbuilt, and their
SRAM cost is unknown; designing a release-channel split around a forecast is
the same mistake D61 made with the heap size. It is also a **Pico 1 story
only** — the Pico 2 uses a full framebuffer and has no strip rendering, so a
Python-free build there buys nothing a user would feel.

**Tradeoffs of doing it, when it is done**: a third and fourth release
artifact, a wider CI matrix, and two performance profiles to test and support
— on a project where the Pico 2 has not yet run any 6B code at all.

**Revisit when**: 6B closes and the final free-SRAM number is known. If the
remaining bindings leave under ~12 KB, the split is the only way to offer the
faster render; if they leave more, a single build can afford lever C for
everyone and the question disappears.

---

## D77: Heap "exhaustion" was fragmentation, and the interpreter now rebuilds itself

**Date**: 2026-08-15
**Status**: Accepted
**Context**: Measuring what a script actually needs (D78) turned up something
worse than a sizing question. After a 400-iteration loop, **every subsequent
`py` statement failed with `MemoryError` — including `gc.collect()` and
`import gc`** — and only a power cycle cleared it.

Two things were wrong with the obvious diagnosis:

1. **It was not exhaustion.** Instrumenting the heap showed **31.5 KB free**
   when a **512-byte** allocation failed. MicroPython's GC is mark-and-sweep
   with no compaction; 400 surviving floats scattered among 1,200 freed
   strings left no run long enough to compile another statement.
2. **`gc.collect()` cannot be the escape hatch.** Every statement is
   *compiled* before it runs, and compiling allocates — so the call fails
   while being parsed, before it could collect anything.

**Decision**: two changes in `PythonInterpreter::exec()`, after every run and
not only after a failure.

- **Collect from C** (`picocalc_mp_gc_collect`). No compiler, no allocation,
  so it works exactly when Python cannot. Measured recovering 6.3 KB after
  the loop above.
- **Check the largest contiguous free run** (`picocalc_mp_heap_max_free`) and
  **rebuild the runtime when it drops below 1 KB**, announcing it through the
  same output path a script prints on: `[heap too fragmented to continue -
  interpreter reset, variables lost]`.

Note `gc_info` reports `used` and `free` in bytes but leaves `max_free` in
blocks (gc.c:818-819 multiplies two of the three). The conversion is real.

**Rationale**: collecting alone is not sufficient and measurement said so —
the collect ran, freed 6.3 KB, and the next statement still failed. Only
discarding the fragmented heap restores service. Announcing it matters
because the reset silently drops the script's variables; the alternative was
a Python subsystem dead until the battery is pulled.

**Tradeoffs**: a script's globals can vanish between one `py` line and the
next, which is surprising. It is strictly better than the behaviour it
replaces, and the message says what happened. The 1 KB threshold is one
constant; the observed failure was a 512-byte request.

**Verified on hardware**: the loop that used to wedge the board now prints the
message, and `print(...)` plus `calc.eval("2+2")` work immediately afterwards
with no reboot. `gc` being undefined after the reset is the warned-about
state, not a second bug.

**Revisit when**: a script legitimately wants to hold a large fragmented
working set across `py` lines. `MICROPY_GC_SPLIT_HEAP` is the upstream answer
if that ever matters.

---

## D76: The calculator's own frames — not MicroPython's — are what limits a binding, so every binding checks the stack first

**Date**: 2026-08-15
**Status**: Accepted (found on hardware, three hours after D73 said the stack question was closed)
**Context**: D73 measured MicroPython's stack use and concluded 4 KB was
enough: one-liners peaked at 1,832 of 4,096, and Python recursion to depth 40
raised a catchable `RuntimeError` with 808 bytes to spare. That conclusion was
correct and is unchanged.

It was also incomplete, and 6B.3 found out how within an hour of first flashing
the `calc` module. `calc.eval("solve(x^2-4,x,0,10)")` **hung the board**:
`fault: pc=0x998c9015 sp=0x20040ff0`, sixteen bytes below `__StackBottom` —
core 0's stack had run off the end of SCRATCH_Y into core 1's. D48's exact
failure mode, reached from a direction D48 never considered.

The reason is structural. `MICROPY_STACK_CHECK` guards **MicroPython's own**
recursion, at its own check points. A binding leaves the VM, and everything
below it — the CAS parser, the unified evaluator, `solveexpr::substitute`,
`numeric_solve`, tinyexpr — is checked by nothing. And those frames are the
deepest in the firmware: `substitute` alone was **1,672 bytes**, the single
largest frame in the binary, called from a VM already 1,857 bytes deep.

**Decision**: two changes, one to remove the cliff and one to fence it.

1. **`eval_solve_call`'s argument buffers moved to bss.** `char arg[4][256]`
   was 1,024 of `substitute`'s 1,672 bytes; the frame is now **696**. Safe as
   shared state because substitute resolves `solve()` calls innermost-first,
   one at a time, and nothing below it can re-enter. Costs 1 KB of bss and
   makes the home-screen path shallower too.
2. **A stack-headroom check at every binding**, through a hook the interpreter
   installs (`calc_api_set_stack_hook`). Not enough room means a Python
   `ValueError`, not a hang.

The thresholds are measured, not derived — `-DPICOCALC_STACK_PROBE=ON` was
added to report free stack at each binding, because `stack: peak` is a
high-water mark since boot and cannot answer "how much was free at *this*
call":

| path | free at binding | peak of 4,096 | consumed below |
|---|---|---|---|
| `calc.eval("1+1")` | 2,239 | 2,848 | 991 |
| `calc.diff` / `factor` / `solve` | 2,135 | 3,240 | 1,279 |
| `calc.eval("solve(f,x,lo,hi)")` | 2,239 | 3,544 | **1,687** |

`kEvalStackNeed = 1600` and `kSolveStackNeed = 2000` are those plus ~320 bytes
— the margin `fault.cpp`'s `kLiveMargin` already assumes an ISR frame can
want.

**Rationale**: the alternative to (1) was refusing the solve path outright,
which kills §4.2's second documented example and §4.6 entry 3's TVM
walkthrough. The alternative to (2) was trusting (1) to be sufficient — but
(1) buys a fixed 1 KB and the depth *above* the binding is unbounded, since a
script can call from any nesting level.

**Tradeoffs**: a binding is refused sooner than "a few frames down" — the
depths were measured directly on 2026-08-15:

| call site | `stack: peak` of 4,096 | outcome |
|---|---|---|
| `calc.eval("1+1")` at top level | 2,828 | works |
| inside one function | **3,412** — 684 B spare | works |
| inside two nested functions | — | **refused** |

So the usable rule is **one level of nesting**, not two or three, and
`calc.eval("solve(...)")` — which needs another 400 bytes below that — is
effectively top-level only. That is a real limitation and the honest one: the
frames below the binding do not shrink to compensate. Verified on hardware,
six frames down returns `ValueError('Not enough stack for eval')` and the
board stays up.

1 KB of bss also went to (1), which is why the Pico 1's free SRAM is 17 KB
after this chunk rather than the 18 KB the var_store extraction had briefly
bought.

**Revisit when**: 6B.6-6B.10 add bindings. **Every new one must be measured
with `PICOCALC_STACK_PROBE`, not reasoned about** — that is what this entry
exists to say. `calc.plot` reaches the graph state and `calc.det` reaches
`eigen_core`, whose 1,248-byte frame is now the largest in the firmware.

---

## D75: `calc.eval()` returns a number when it has one and a string when it does not

**Date**: 2026-08-15
**Status**: Accepted
**Context**: §4.2 shows `result = calc.eval("2 + 3 * sin(pi/4)")`, which
implies Python gets a *number* back. But the expression language returns four
kinds of thing — scalars, complex scalars, lists and matrices — and 6B.3 had
to say what each becomes in Python before any script depended on it.

The layer `calc.eval` calls, `math::unified::evaluate_home`, returns
**formatted text** plus a `scalar_value`. It does not hand back the underlying
`Value`, and §4.7 point 2 was explicit that anything reaching past the
formatted-text layer into an `Array*` has to copy it out synchronously or it
is reading freed memory by the next `run()`.

**Decision**:

| Result | Python |
|---|---|
| real scalar | `float` |
| complex scalar | `complex` |
| list, matrix, `"Done (n lists)"` | `str` — the formatted text |
| a CAS result that folded to a constant | `float` |
| any other CAS result | `str` |
| error | raises `ValueError` with the calculator's own message |

Real list data reaches Python through `calc.get_list`/`set_list` when those
are built, not through `eval`.

**Rationale**: the string case costs nothing and *cannot* violate the lifetime
rule — there is no reference to mismanage, because `evaluate_home` already
copied into its own buffer. The alternative, an eager Python list built from
the `Array*`, needs a second entry point beside `evaluate_home` that exposes
the live `Value`, and puts the one hazard §4.7 flagged back on the table in
exchange for convenience that `get_list` will provide anyway.

The complex case needed one non-obvious step and is worth recording: the
imaginary part is **not** in `HomeResult`. `scalar_value` is the real part
only (`unified_home.cpp:134`). It comes from **Ans**, which the VM writes for
every scalar result, store or no store, using `set_real` when the result is
real — so a stale imaginary part from an earlier evaluation cannot be
mistaken for this one's (`unified_vm.cpp:1914`).

**Tradeoffs**: `type(calc.eval(e))` depends on the expression, which is
un-Pythonic; a script that wants one shape must ask for it. Accepted because
the alternative — always returning a string — would make the common case
(`calc.eval("2+2") + 1`) require a `float()` call, and always returning a
float is impossible.

**Revisit when**: `calc.get_list` lands and a script wants `eval` to give it a
list directly. That is the point at which the second entry point earns its
keep, because the copy-out has a caller.

---

## D74: The `calc` module is three files, and the split is the safety property

**Date**: 2026-08-15
**Status**: Accepted (extends D71's boundary to the binding direction)
**Context**: 6B.1 confined every MicroPython header to `mp_port.c`, in C,
because MicroPython raises by `longjmp` and a C++ frame with a destructor in
that path leaks silently. 6B.3 is where traffic starts flowing the other way —
Python calling into `math::` — and the same hazard reappears from the other
side.

It is also worse than "don't call `mp_raise_*` from C++". `mp_obj_new_float`
can trigger a GC pass; a Python `__del__` finalizer can run arbitrary code
during that pass; a `MemoryError` longjmps out of it. So **allocation**, not
just raising, is a non-local exit.

**Decision**: three files with one rule.

```
src/scripting/calc_api.h       plain C, extern "C" — the boundary
src/scripting/calc_api.cpp     C++ leaves: math:: lives here
src/scripting/mp_calc_module.c MicroPython glue: args, objects, raising
```

The glue converts arguments, calls **exactly one** `calc_api_*` function that
returns a status code and fills caller-provided buffers, and only then builds
Python objects or raises. Nothing in `calc_api.cpp` calls MicroPython, so no
longjmp can cross a C++ frame — by construction, not by discipline.

Two consequences worth stating because they are not obvious:

- **Error strings are static.** Every `calc_api_*` reports failure through a
  `const char**` pointing at a literal or at the evaluator's own static
  message. Nothing crosses the boundary with a lifetime.
- **Result sets are packed up front.** `calc_api_solve` writes all its
  solutions into one caller buffer in a single call rather than offering
  "give me solution *i*". Building the Python list is exactly the window in
  which a GC finalizer could run another CAS operation and reset the pool the
  unread solutions live in. One call, no window.

Getting our own module through MicroPython's build was the other half. The
generator has to see `mp_calc_module.c` for its `MP_QSTR_*` names and its
`MP_REGISTER_MODULE`, but the file is compiled by CMake as ordinary firmware
source and is **not** copied into the generated package. Two lines in
`micropython_embed.mk` — `CFLAGS += -I../../src` and `SRC_QSTR +=` the file —
do it; `makeqstrdefs.py` sanitizes `..` and `/` out of its fragment names, so
an out-of-tree source is fine, and `builtinimport.c`'s reduced `__import__`
finds builtin modules with `MICROPY_ENABLE_EXTERNAL_IMPORT` off.

**Rationale**: the alternative is one file that both allocates Python objects
and calls C++, with a comment asking future readers to check every path. That
is the shape D71 already rejected once for the runtime glue, and the failure
mode is a silent leak with no diagnostic.

The split pays a second dividend that justified itself immediately:
`calc_api.cpp` depends on `math/` and nothing else, so
`tests/host/test_calc_api.cpp` exercises the eval pipeline, the variable-name
rules, the CAS composition and the reentrancy guard on the host — 117 checks
that would otherwise need a board. The one dependency that would have broken
that, persisting variables after `calc.store`, is a function pointer the
interpreter installs (`calc_api_set_persist_hook`).

**Tradeoffs**: three files and a status-code protocol where one file and
direct raising would be shorter. Argument conversion and result construction
are separated by a call, so a binding reads in two places.

**Revisit when**: never for the boundary itself. The *shape* — `op` as a
string into `calc_api_cas`, buffers sized by `kCalcTextMax` — can change
freely; 6B.6-6B.10 will stress it.

---

## D73: MicroPython runs on core 0's existing 4 KB stack — no stack switching, measured not argued

**Date**: 2026-08-15
**Status**: Accepted (measurement closed an open risk)
**Context**: §4.4 budgeted "8 KB C stack for Python calls". There is no 8 KB
to give: core 0's stack is **4 KB**, hard-capped by SCRATCH_Y, and
`PICO_STACK_SIZE=4096` is already the maximum the bank allows (D47). Both of
MicroPython's stack-hungry phases — the parser and the compiler — recurse, and
so does Python-level recursion. This was the single biggest unknown in 6B.

Three ways out were on the table, in increasing cost:

1. Run inside the existing 4 KB with `mp_stack_set_limit()`.
2. Relocate core 0's stack into the main SRAM bank with a custom linker script.
3. A dedicated `g_py_stack[]` in bss, entered by switching to PSP around the
   interpreter call, with its own paint/scan so the existing MSP guard stays
   intact.

**Decision**: **(1).** `mp_stack_set_limit()` is set 1 KB below the linker's
`__StackTop` — an absolute floor in SCRATCH_Y, not a depth relative to
wherever the UI happened to be when the interpreter came up. Neither (2) nor
(3) is being built.

**Rationale**: it was measured, on the Pico 1, with the paint-and-scan
instrument D47 already left in place:

| Workload | `stack: peak` of 4,096 | Outcome |
|---|---|---|
| one-liners (`print`, comprehensions, `2**0.5`) | 1,832 | fine |
| 15-line script: two functions, nested loop, conditional, comprehension | no new mark | fine |
| Python recursion to depth 40 | **3,224** | `RuntimeError` |
| recursion to depth 60, caught in Python | **3,288** | `RuntimeError`, caught |

`RuntimeError: maximum recursion depth exceeded`, catchable from Python, with
**808 bytes** still unused. The whole D48 failure mode — SP crosses
`__StackBottom` into core 1's stack and the machine hangs with a garbage PC —
is converted into an exception a script can handle. Options (2) and (3) both
spend SRAM we are short of (17 KB free on the Pico 1) to buy depth that
measurement says is not needed, and (3) is real assembly on two different
cores.

Note what the 4 KB is *not* short of: a realistic script never approached the
limit. The limit binds on **Python-level recursion**, which is the one case
where the user has an obvious workaround and an explicit error message.

**Tradeoffs**: recursion past ~35 frames raises where CPython would keep
going. That is a genuine behavioural difference and it is the right one to
accept — the alternative was a hang. The 1 KB reserve also has to cover
whatever ISR frame lands on top; `kLiveMargin` in `fault.cpp` assumes a
TinyUSB IRQ can exceed 256 B, and 808 B of measured headroom already includes
any IRQ live at the deepest moment, since the instrument counts actual writes.

**Revisit when**: a real script hits the recursion limit doing something
reasonable, or the `calc` bindings (6B.3-6B.10) push the peak past ~3,600.
`kStackReserve` in `micropython_embed.cpp` is one constant, and (3) is still
there if it is ever earned.

> **Revisited the same day — see D76.** The peak did reach 3,544, and the
> reason was not MicroPython: the calculator's own evaluator frames, which
> `MICROPY_STACK_CHECK` cannot see, are what a binding has to be checked
> against. The conclusion above is unchanged; it was just answering a
> narrower question than 6B.3 turned out to ask.

---

## D72: The MicroPython heap is statically reserved, and lazily *initialized* — D57 amended

**Date**: 2026-08-15
**Status**: Accepted (amends D57)
**Context**: D57 (§8 P6-1) says the Python heap is "lazily allocated ... not
reserved at boot", freed on leaving the program screen. Implementing 6B.2 made
it clear that sentence cannot be satisfied as written: **there is no
allocator**. `AGENTS.md` forbids heap allocation in application code and none
exists — every buffer in this firmware is a fixed static, an arena view, or a
PSRAM region. There is nothing for "allocate" to mean.

**Decision**: `scripting::(anonymous)::g_heap` is a static
`alignas(8) uint8_t[config::kPythonHeapSize]` in bss — 40 KB on the Pico 1,
96 KB on the Pico 2 — reserved for the life of the image. What is lazy is
`mp_embed_init()` / `mp_embed_deinit()`, which run on entering and leaving the
program screen (6B.14). The observable behaviour D57 wanted is preserved: no
interpreter state exists until a script screen is open, and a second entry
starts from a fully-free heap. What is *not* preserved is the implication that
the bytes are available to anything else in between.

**Rationale**: D70 had already reached this conclusion from the other
direction — "lazy allocation ... does not shrink the number that has to be
found; nothing large is idle while a script runs, because `calc.eval()` reaches
into the CAS scratch". The SRAM recovery work was undertaken *because* the full
40 KB has to exist. So this amendment changes no plan and no budget; it corrects
a sentence that reads as though it did.

The measured cost, Pico 1, `size-report.sh` before and after 6B.1/6B.2:

| | free SRAM | flash text |
|---|---|---|
| before (6A + 6C.1) | 61 KB | 473,220 |
| after | **20 KB** | 628,428 |

41,916 bytes of SRAM for a 40,960-byte heap: MicroPython's own static
footprint beyond the heap is **under 1 KB**, which is the number that had no
estimate anywhere in the spec. Pico 2: 126 KB → 29 KB free, against a 96 KB
heap. `json` + the `io` module it drags in cost 4 KB of flash and **zero**
SRAM.

**Tradeoffs**: 20 KB of Pico 1 spare is the real remaining budget for the
program screen, the output pane and every `calc` binding in 6B.3-6B.10. That is
workable but it is not comfortable, and it is now the number to re-measure at
each step rather than the 61 KB the recovery work banked.

**Revisit when**: the Pico 1 spare drops under ~8 KB. The lever then is
`MICROPY_CONFIG_ROM_LEVEL` (currently `CORE_FEATURES`) or the heap size itself
— both single constants, both measurable.

---

## D71: MicroPython enters as a git submodule, and large upstream projects will from now on

**Date**: 2026-08-15
**Status**: Accepted (direct user instruction)
**Context**: Every third-party dependency in this repo so far is a **vendored
copy** under `drivers/`, and `drivers/README.md` argues for that: stability, a
self-contained build, and local fixes living with our own commits. 6B.1 needed
MicroPython, which is ~60 MB, has ~40 contributors a release, and ships a
release every few months.

**Decision**: MicroPython is a **git submodule** at `drivers/micropython`,
pinned to **v1.28.0**. The rule generalizes, per direct user instruction:
small, single-purpose, rarely-updated C drivers stay vendored; large, actively
maintained upstream projects come in as submodules pinned to a release tag.
`drivers/README.md` now states both halves.

The submodule is **never edited**. All local configuration lives in
`drivers/micropython_port/`: `mpconfigport.h` (what the on-device Python
actually is), `micropython_embed.mk` (the generation entry point, plus the
`extmod/` modules the embed package does not ship), and `picocalc_mphal.h`
(HAL declarations the one-line upstream `mphalport.h` omits). Implementations
are in `src/scripting/mp_port.c`.

**Rationale**: The vendoring rationale assumed a dependency small enough that
hand-porting an upstream fix is cheaper than tracking a tag. MicroPython is not
that. Hand-porting it once would be a bad day; hand-porting each upstream fix
is not a maintenance model. Pinning to a tag keeps the *stability* half of the
vendoring argument fully intact — the pin only moves when we move it.

The self-contained-build half is the real cost, and it is paid: a fresh clone
needs `git submodule update --init --recursive`. CI already checks out with
`submodules: recursive`, so nothing there changed; `CONTRIBUTING.md` and
`docs/dev-environment.md` gained the step, and CMake stops with a pointed error
rather than failing later on a missing header.

**Tradeoffs**: The build now needs `make` and a **host** C compiler in addition
to the cross toolchain, because MicroPython's embed port *generates* the C tree
we compile rather than shipping one. That generation runs at CMake configure
time and is deliberately a **clean** build every time: the generator's
incremental path leaves stale per-module fragments in `genhdr/module/`, so
turning a feature off in `mpconfigport.h` still emitted its
`MP_REGISTER_MODULE` entry and the link failed on a symbol nothing compiled any
more. Configure is rare; a silently wrong qstr table is not worth the seconds.

**Revisit when**: a second large dependency arrives — the rule should hold, but
two data points are worth more than one.

---

## D70: SRAM recovery plan — four levers, ~40 KB without PSRAM and ~69 KB with it

**Date**: 2026-08-15
**Status**: Accepted (A-D sequenced; B's depth is measurement-gated)
**Context**: D69 established that the Pico 1 has **7.9 KB** of free SRAM,
not the ~57 KB the tooling had been reporting, and that the MicroPython
heap does not fit on either board as specced. This is the survey of what
can actually be recovered, measured against the real image rather than
estimated. Target is roughly **48 KB free** on the Pico 1 (40 KB heap
plus the 8 KB C stack §4.4 budgets), i.e. ~40 KB to find. The Pico 2
needs ~13 KB (83 free against a planned 96).

**A hypothesis that did not survive checking**: `strip_buf` is not
guarded by `#if PICOCALC_PICO2`, so it looked like 20 KB wasted on the
Pico 2. It is absent from the Pico 2 image — `config::kUseFullFramebuffer`
is a compile-time constant, so `--gc-sections` drops the strip path
entirely. No win there.

**Decision**: four levers, in this order.

**A. Fold the one-shot persistence buffers into a shared arena — ~18 KB,
lowest risk.** Four buffers that are never live simultaneously:
`apps::g_hist_io` (8,192 — home history file I/O), `graph::g_image`
(7,496 — graph state save/load), `math::g_chunk` x4 (8,192 — four
separate copies across the lists/named_lists/matrices persistence TUs),
and `ListEditorScreen::delete_row()::buf` (2,048). 25,928 B collapsing
to one ~8 KB slot. This is the same pattern and the same one-owner-at-a-
time discipline as `math::scratch::g_arena`, which reclaimed 21.8 KB the
same way in the pre-Phase-5 pass; `pre-phase5-review.md` even flagged the
`g_chunk` duplication as "~6 KB, lower priority" and it is still there.

**B. ArrayStore slab pool — ~41 KB with a PSRAM fallback, ~12 KB
without.** `math::array_store()::instance` is 57,516 B (28 x 2 KB slabs),
the single largest SRAM object and 22% of the main bank. `slab_alloc()`
hard-fails on exhaustion today, so a deep cut requires a PSRAM-fallback
path first. **User decision 2026-08-15: take the PSRAM option, and test
extensively; fall back to the safe ~22-slab cut if PSRAM read errors
appear.** The risk being accepted is D53 / issue #24 — an open,
un-root-caused intermittent per-element PSRAM read fault on the Pico 1.

**C. `strip_buf` — ~10 KB, Pico 1 only.** `uint16_t strip_buf[2][320*16]`
= 20,480 B, double-buffered so core 0 renders strip N+1 while core 1
DMAs strip N (D10). Two options return the same 10 KB: single-buffering
(loses the overlap) or `kStripHeight` 16 -> 8 (keeps the pipeline but
doubles `render()` calls to 40/frame, and `render()` is the path the
strip-safety rule exists to protect). **Decided by measurement on
hardware, not by argument** — build both, keep the lower frame time.

**D. `.data` -> `.bss` — ~24 KB of flash, zero SRAM.** Screen instances
land in `.data` because of non-zero default member initialisers. Worth
taking for flash; explicitly not a lever for this problem.

**Rationale**: A is nearly free and fixes the Pico 2 on its own. B is
where the real SRAM is. C is a genuine performance trade and so should
be measured rather than reasoned about. D is unrelated to SRAM and is
sequenced last so it cannot be confused with one.

**Tradeoffs**: A + B(safe) + C lands at ~40 KB recovered, i.e. ~48 KB
free — exactly at the line with nothing spare. A + B(PSRAM) + C lands at
~69 KB, which is comfortable but stakes the budget on the PSRAM path
being sound.

**A structural correction this survey surfaced, and it matters for 6B**:
**D57's lazy heap allocation does not reduce the static budget.** A
static array is reserved whether used or not, and a `malloc` from
`.heap` (2,048 B today) still needs the free SRAM to exist at that
moment. Lazy allocation means 40 KB must be free *when the program
screen opens* rather than permanently — the same number, unless
something large is genuinely idle then, and nothing is, because
`calc.eval()` reaches into the CAS scratch. This is the same shape of
error as D61: reasoning about a budget without checking what actually
reserves the memory.

### Outcome, 2026-08-15 — A, B and C landed; D declined

| | | Pico 1 free |
|---|---|---|
| start (after 6A + 6C.1) | 254,016 B used | **7.9 KB** |
| **A** persistence buffers folded | 238,340 | **23 KB** |
| **B** slabs 28 → 14 + PSRAM fallback | 209,668 | **51 KB** |
| **C** strip height 16 → 8 | 199,668 | **61 KB** |

**54 KB recovered**, against the ~40 KB the target needed. The Pico 2
went 83 → 126 KB free; lever A alone cleared it, as predicted.

Two of the three came in off their estimates and the reasons are worth
keeping. **A returned 15.3 KB, not 18**: `math::Array`'s own `g_chunk`
had to stay private, because tier migration can fire from inside
`resize()`, which the persistence *load* paths call while holding the
region — the one candidate that genuinely can overlap. **B returned
28 KB, not 41**: instrumented hardware peaked at **12** live slabs with
**11** live in steady state, so cutting to 8 would have permanently run
several built-in lists out of PSRAM. That trades ordinary-path speed
and extra D53 exposure for headroom the budget does not need; 14 keeps
normal use entirely in SRAM at `peak 12 of 14, miss 0`. The PSRAM
fallback itself was still built and is what makes any count safe — it
was verified at a deliberately hostile `kSlabCount = 4`, where 11
fallbacks fired and a 30-repeat sensitive check came back 30/30 clean.

**C was decided by measurement, and the measurement overturned the
intuition.** Single-buffering looked like the obvious way to halve
`strip_buf`; it is both the slowest option *and* only 260 B roomier
than halving the strip height. Timed over an identical workload:
16px double 129.4 ms avg, 8px double 137.5 ms, 16px single 140.5 ms.

**D declined (user decision, 2026-08-15).** It returns flash, not SRAM,
and flash is **22.3% used — 456 KB of 2048 KB**, so ~20 KB is 1% of a
resource with 1.6 MB free. The mechanism is removing non-zero default
member initialisers — a single `TextBuffer::line_count_ = 1` is what
drags the 5 KB editor into `.data`, and `GraphState`'s window bounds
drag 7.5 KB — and applying them at runtime instead, which leaves six
classes invalid until something remembers to call a reset(). That is a
use-before-init trap bought with 1% of an abundant resource. Recorded
here so it is not re-proposed as an SRAM lever: **it never was one.**

**One real SRAM item found while checking D, left open**:
`math::kCatalog` is a `const FnDescriptor[]` (1,320 B) sitting in
`.data` rather than `.rodata`, so it costs SRAM for a read-only table.
It is stuck there because `void* fn` needs a relocation. Moving it
would mean storing an index or enum instead of a raw pointer, which
touches `engine.cpp`'s binding path — worth doing if SRAM ever gets
tight again, not worth it at 61 KB free.

### Hardware verification closed, 2026-08-15

The two gaps flagged when A and C landed are now closed by a hands-on
pass on the Pico 1, and both came back clean.

**The 8-px strip risk did not materialise.** `render()` now runs 40
times per frame instead of 20 and the strip boundaries moved (0, 8,
16, … where they used to be 0, 16, 32, …), so any screen quietly
violating the idempotent-`render()` contract could have started
misbehaving — D47's Y=-editor lockup was exactly that class, and the
16 px status bar that used to be one strip is now two. Walked the home
screen, Y= editor, graph + trace, list editor, stats, Notepad and the
file browser: no torn or duplicated bands, no flicker between redraws,
no lockups, and nothing in the serial fault watch. The
`refresh_cells()`-style caching the list and matrix editors already do
is what made this a non-event.

**`ListEditorScreen::delete_row` verified.** This was lever A's one
untested path — its shift buffer now shares the io_scratch region with
list persistence, and the ordering (loop completes before
`save_lists()`) had only been checked by reading the code. Deleting a
row mid-list shifts the remaining values correctly and they survive a
reboot.

**Still unverified**: the launcher's scrolling path. With only two
built-in apps registered the list cannot overflow its ~9 visible rows,
so that code stays untested until 6B adds a third.

**Revisit when**: 6B's static cost is known. 61 KB free against a
40 KB heap plus its 8 KB C stack leaves ~13 KB for the interpreter
wrapper, the `calc` module and the program editor.

---

## D69: `size-report.sh` was omitting `.data` — real SRAM headroom is ~7 KB, not ~57 KB, and the MicroPython heap does not fit on either board

**Date**: 2026-08-15
**Status**: Accepted
**Context**: 6A landed and §0.1's owed post-6A measurement came in at
+920 B against D61's ~10 KB budget — suspiciously cheap for ~5 KB of
new static objects. A section-level cross-check found `.data` growing
5,584 B over the same change while `.bss` grew 920, which the headline
metric did not reflect at all. Chasing that discrepancy found the tool
was wrong, and had been for every phase that used it.

**The bug**: `scripts/size-report.sh` computed SRAM as Berkeley
`size`'s `bss + data` columns. On the Pico, `.data` has a flash LMA and
an **SRAM VMA**, and the SDK marks the section `READONLY, CODE`
(it carries RAM-resident functions as well as initialised variables).
Berkeley `size` therefore bins the whole section under **text** and
prints `data 0`. The script summed `bss + 0` and silently omitted
44,380 B of live SRAM. It also counted `.stack_dummy` (4 KB), which
lives in a dedicated scratch bank rather than the main SRAM bank.

**Decision**: Measure from the section table, not Berkeley columns.
`size-report.sh` now sums every ALLOC section whose VMA falls in the
board's main SRAM bank (`objdump -h`, parsed in python3 — BSD awk on
macOS has no `strtonum`), prints the per-section breakdown, and states
that the core stacks sit in the separate scratch banks. The old
comment claiming "bss+data must fit alongside the stacks" is replaced
with an explanation of this trap so it cannot be reintroduced.

**The corrected numbers** (Pico 1, main bank = 256 KB):

| | used | free |
|---|---|---|
| pre-6A (`564406f`), as D61 measured it | 210,764 | "58.2 KB" |
| pre-6A, **actual** | 247,496 | **14.3 KB** |
| after 6A + 6C.1 | 254,016 | **7.9 KB** |

Both rows measured with the corrected script against real builds of
each commit, not reconstructed. 6A + 6C.1 cost **6,520 B**, which is
close to the ~6.2 KB the implementation plan projected — the estimate
was fine; the baseline it was compared against was not.

**Consequence, and this is the part that matters: the MicroPython heap
does not fit on either board.** D61 cut the Pico 1 heap 48 → 40 KB to
buy margin against a 56 KB threshold it believed was 2.2 KB away. The
real free figure was 14.3 KB before 6A and is 7.9 KB now, so **neither
48 KB nor 40 KB was ever reachable** — the shortfall is ~32 KB, not a
tuning question. The Pico 2 is in the same position for the same
reason: 83 KB free against a planned 96 KB heap.

**Rationale**: The whole point of §0.1 was to stop 6B being scoped
against a number that would collapse mid-implementation. It did its job
— just one phase later than intended, and by catching the instrument
rather than the value.

**Tradeoffs / what this invalidates**: every headroom figure in
`phase6-spec.md` §0.1, §4.4 and Risk 6; D61 in full; and any SRAM
headroom claim in earlier phases that cited this script. The *deltas*
those phases reported are still meaningful (the omission is a roughly
constant offset within a phase), so no past decision about whether a
change grew or shrank RAM is affected — only the absolute headroom
claims are.

**Not a lever, to head off the obvious idea**: ~24 KB of the `.data`
section is our own screen instances (`g_image` 7,496 B,
`graph::state()` 7,488 B, `text_editor()` 5,048 B, `file_browser()`
2,848 B, `table_screen()` 2,216 B, …) landing there rather than in
`.bss` because they carry non-zero default member initialisers. Moving
them to `.bss` would return ~24 KB of **flash** (the initialiser image)
but **zero SRAM** — both sections are resident. The real SRAM levers
are still the ones in `pre-phase5-review.md` (ArrayStore slab cut
~12-16 KB, persistence `g_chunk` fold ~6 KB) plus, now clearly, a
decision about where a Python heap can live at all.

**Revisit when**: before any 6B work is scoped. Risk 6 needs rewriting
from "heap too small on Pico 1" to "heap does not fit on either board
as specced", and 6B.1 cannot be estimated until that has an answer —
PSRAM is not usable for a GC heap (`psram.hpp` is PIO SPI, not memory
mapped), so the options are a much smaller heap, freeing SRAM via the
`pre-phase5-review.md` levers, or reconsidering the embedding.

---

## D68: P6-15 resolved — `calc.plot()` clears the Y-slots on a script's first plot; P6-2 follows as buffered

**Date**: 2026-08-15
**Status**: Accepted
**Context**: P6-15 (raised by §4.6 entry 6, D-era 2026-08-14) asked what
`calc.plot()` does to `graph::GraphState`'s seven real, persisted Y1-Y7
slots — clear first, append to the next free one, or take an explicit
slot argument — and what happens when a script plots more functions than
there are slots. §4.2's own example plots twice with no slot argument
and no stated clearing behavior, so the question was user-facing rather
than an implementation detail. P6-2 (inherited from phase4-spec's P4-5,
never revisited) asked the adjacent question: does `calc.plot()` switch
to the graph immediately, or buffer until `calc.show_graph()`. The
2026-08-15 consistency pass flagged the two as needing one decision.
**Decision**: **Writing to function slots clears.** The **first**
`calc.plot()` of a script run clears all seven Y-slots, then writes
Y1; subsequent calls in the same run append to Y2, Y3, … An **eighth**
call raises a Python exception rather than wrapping or silently
dropping. The "have I cleared yet" latch resets at each top-level
`exec()`/`exec_file()` entry, so re-running a script from the editor
without leaving the program screen starts clean rather than
accumulating stale functions.

**P6-2 follows from this as buffered** — `calc.plot()` is a *state
write*, not a display action; it does not switch screens. `show_graph()`
remains the explicit "now display it" call. This was not separately
specified by the user; it is the reading the clearing decision forces,
and §4.2's existing example already implies it (a `show_graph()` call
after two `plot()` calls is redundant under immediate-switch
semantics). Flagged here so it can be corrected cheaply if the intent
was otherwise.
**Rationale**: Clearing is the predictable option and the only one that
keeps a script's output a function of the script alone — under
append-to-next-free, the same script produces different graphs
depending on what the user happened to have in Y1-Y7, and a re-run
accumulates. An explicit `slot=` argument avoids the clobber but pushes
bookkeeping onto every script author for a case most scripts don't
care about. Clearing also makes the 7-slot limit legible: a script gets
exactly seven, always, rather than "however many the user left free."
**Tradeoffs**: **This silently destroys the user's own Y1-Y7 the moment
any script plots anything**, and because `graph::GraphState` is
persisted (`save_graph_state()`), the loss survives a power cycle — it
is not confined to the script's run. That is a real cost and was chosen
knowingly. It is consistent with the shared-state model `calc.store`/
`calc.recall` already have (a script that stores leaves a variable
changed), but the blast radius is larger: seven expressions rather than
one scalar. **This must be stated plainly in app-author-facing and
user-facing docs** — "running a script that plots will replace your Y=
functions" — not left to be discovered. A future opt-in save/restore
(snapshot the slots on script entry, offer to restore on exit) is the
obvious mitigation if this bites in practice; deliberately not scoped
into 6B.6.
**Revisit when**: A real script gets run against real user graphs and
the clobber is felt. If it is, the mitigation above is additive — it
does not change the semantics decided here.

---

## D67: `AppRegistry` is two tiers, and `launch` carries its entry — plus a Phase 6 spec consistency pass

**Date**: 2026-08-15
**Status**: Accepted
**Context**: A consistency audit of `phase6-spec.md` (1,743 lines, read
in full and cross-checked against source) found 13 inconsistencies, one
of which was a real design gap rather than drift. §3.1 declared
`void (*launch)();` — a bare function pointer with no context — and
described apps as *"statically registered at boot (compiled-in, not
dynamically loaded)"*. §4.5 then specified a *"second, dynamically
populated tier"* of SD-discovered MicroPython apps, each of which
*"registers with AppRegistry"* and whose `launch()` must call
`exec_file(entry_path)`. A stateless function pointer cannot know which
path, and entries that don't exist until the SD scan runs cannot have a
thunk generated per app. §3.4's stretch `.uf2` apps have the same
shape. §1.1's *"Every app in scope here ships compiled into the same
firmware image"* contradicted §4.5 outright. 6A.1 is the literal next
task, so the signature had to be settled before `app_registry.hpp` gets
written.
**Decision**: **Two tiers, one list.** Compiled-in apps (Notepad, the
Python program editor) are statically registered at boot via an
explicit `register_app` list in `main.cpp`. SD-discovered apps —
MicroPython scripts (§4.5) and, if §3.4 is built, compiled `.uf2` apps
— are appended dynamically by `scan_sd_apps()` through a separate
`register_sd_app` entry point. Both read back through one
`count()`/`get()` loop. `AppEntry` gains `AppKind {kBuiltIn, kScript,
kNative}` and a `const char* path`, and `launch` becomes
`void (*)(const AppEntry& self)` so the entire dynamic tier runs on two
shared thunks. SD entries' strings point into the permanent
`SdAppManifest` table, never scan-time scratch.
**Rationale**: Passing `self` is the smallest change that makes §4.5
implementable at all — the alternative (a per-app generated thunk) is
impossible for entries discovered at runtime, and a registry-side
`void* user_data` is the same idea with less type safety. Splitting
registration into two calls rather than one keeps a failed or absent SD
card from being able to disturb the built-in entries, and fixes
built-in apps ahead of SD ones in launcher order for free. Explicit
`register_app` calls in `main.cpp` were chosen over static-initializer
self-registration (which §3.1's prose had ambiguously implied
*alongside* "registration happens in main.cpp" — the two are different
patterns) so launcher ordering is visible in one place and doesn't
depend on translation-unit init order.
**Tradeoffs**: `AppEntry` grows from 3 fields to 5 and `launch` takes
an argument every `kBuiltIn` app ignores — a small tax on the common
case to make the uncommon one possible. Risk 10 (over-engineering 6A)
argues against speculative generality, but this isn't speculative:
§4.5's SD tier is committed 6B scope (6B.15/6B.16), not a hypothetical
second consumer.
**Also fixed in the same pass** (drift, not design): §3.4 cited a
flash-write precedent this project does not have (zero hits for
`flash_range_program`/`flash_range_erase`/`hardware/flash` in `src/`,
`drivers/` or `docs/` — all persistence to date is SD I/O), and still
carried a paragraph declaring P6-5 unresolved three places after D66
resolved it; §4.2's variable and TVM examples violated the actual
variable model (`calc.store("A", …)` writes **Ans**, not `a`, per
`engine.hpp:27`; `solve(pv+pmt*n+fv, n, …)` used multi-letter names
that `solve_expr.cpp:92` silently truncates to their first character,
solved for `n` while assigning to `i_rate`, claimed to find `I%`, and
used a TVM identity containing no interest term at all); §4.4's
periodic-table paragraph and the preamble still said a 48 KB heap after
D61 cut it to 40 KB; §3.4 still said 6A's committed total was 14 hrs
(31 since D54/D55); §9.1 quoted 188.8 KB of bss against §0.1's measured
205.8 KB; §4.5's `namespace platform` block closed with
`// namespace scripting`; §2's file list had never been updated for
D54/D55's widget, Notepad or file browser, while §4.6 entry 4 asserted
it was current; §0.5 claimed no open policy calls while P6-2 and P6-15
were both undecided; and the preamble described Phases 5.1/5.2 as still
pending.
**Confirmed 2026-08-15**: the `main.cpp` explicit-list choice was
flagged to the user as the one part of this decision made without them,
and confirmed — compiled-in apps aren't expected to grow significantly
or often, so a hand-maintained registration list is not a burden worth
automating away with static initializers.
**Revisit when**: 6A.1 is implemented — if `kNative` never gets built
(§3.4 is stretch), `AppKind` collapses to two values, but `path` and
the context-carrying `launch` are still required by §4.5 alone.

---

## D66: P6-5 resolved — self-sufficient bootstrap, no `uf2loader` dependency; two corrections this surfaced

**Date**: 2026-08-14
**Status**: Accepted and **still standing**. **D88 (2026-08-16) proposes
amending it, but D88 is not accepted** — treat the following as the open
challenge to correction 2, not as its withdrawal. Self-sufficiency and
correction 1 (the dedicated scratch marker) are untouched either way. The
challenge: the bootstrap may not need to be a separate permanent component,
because its argument — that the calculator cannot make the boot
decision when an app is resident in the boot region — holds only for the
one-payload-region layout §3.4 assumed. D88 gives the app its own
non-overlapping slot, so the calculator is always what the boot ROM starts and
makes the decision itself, in ~15 lines of `main()`. The standalone binary, its
linker script and the fresh-device install step are all retired
**Context**: P6-5 asked whether §3.4 depends on `uf2loader` being
installed, or the calculator becomes self-sufficient for the
flash-write/reboot step. D65 (same day) hardware-confirmed the reset-
reason mechanism (`watchdog_caused_reboot()`) a self-sufficient
bootstrap would need, which removed the main reason to gamble on
`uf2loader`'s undocumented auto-boot behavior instead. User decision:
go self-sufficient.
**Decision**: §3.4's automatic app-slot-vs-calculator boot decision is
built entirely in this project's own code — never dependent on
`uf2loader` being installed, present, or behaving any particular way.
`uf2loader` is demoted from "either/or" to a **purely optional,
user-installed, manually-invoked recovery tool** (reached by holding a
boot key, if the user chooses to install it at all) — the calculator's
own logic never checks for or requires its presence. This removes the
external GPLv3 dependency from the automatic path entirely and makes
P6-5's original question (does `reset_usb_boot()` land in `uf2loader`'s
menu or bypass it) moot for the *automatic* path — it only still
matters if a user manually installs `uf2loader` as an extra personal
safety net, which is their choice to test, not this project's to
depend on.

Working through what "self-sufficient" actually requires surfaced two
corrections to §3.4 as previously written:

**1. `watchdog_caused_reboot()` alone is ambiguous — needs a dedicated
marker, matching this codebase's own existing pattern.** §3.4's current
text says the bootstrap should check "`watchdog_caused_reboot()` on
every boot — true → boot the app slot." But that flag is **already
shared by at least three other things**: D47's hard-fault recovery
reboot (`fault.cpp`'s `watchdog_reboot(0,0,0)`), the bulk-PSRAM
self-test's watchdog guard (`main.cpp`'s `kBulkTestMarker`), and — newly
observed via D65's own measurement — even an ordinary
`picotool load -f -x` flash-and-relaunch reads `watchdog_caused_reboot()
== true`. As literally specced, a hard fault inside the *calculator
itself* would read `true` on its recovery reboot and incorrectly divert
into the app slot instead of recovering into the calculator. This
codebase already has the right pattern for this — `fault.cpp`'s
`g_crash.magic == kCrashMagic` and `main.cpp`'s
`watchdog_hw->scratch[0] == kBulkTestMarker` both pair the bare
watchdog flag with a dedicated marker written immediately before the
deliberate reboot. §3.4's app-launch handoff needs the same: a distinct
magic value (a free scratch register — `scratch[2]`/`[3]` are unused;
`[4]-[7]` are boot-ROM-reserved, `[0]`/`[1]` are the bulk test's)
written right before the deliberate `watchdog_reboot()` call, checked
by the bootstrap instead of the bare flag.
**2. The "self-sufficient bootstrap" must be a genuinely separate,
permanent firmware component — not just an early check inside the
calculator's own `main()`.** The "power cycle always recovers to the
calculator, even from a hung *foreign* app" guarantee (§3.4, already
committed) cannot be satisfied by logic embedded in the calculator's
own image if an app is what's currently resident in the boot region —
the calculator's own code isn't running to make that check in that
case. Something has to run **first, unconditionally, on every single
reset, regardless of what's currently flashed into the app-boot
region** — which means a small, standalone, effectively-permanent
bootstrap binary at the true reset vector, structurally distinct from
both the calculator and any app, is required by the architecture, not
one implementation option among two. This is a bigger piece of new
engineering than "a few lines added to `main()`" — it's a new build
target (own linker script, own flash placement) and a new one-time
install step for a fresh device, on top of everything else §3.4 already
scopes.
**Rationale**: (1) is a straightforward correctness bug worth catching
before implementation, not after a hard-fault-during-calculator-use
bug report. (2) follows necessarily from a guarantee §3.4 already
committed to (P6-14/D65's "always boot the calculator" promise) — it
isn't new scope being added, it's scope that was already implied but
not yet made concrete.
**Tradeoffs**: §3.4's existing ~25-35 hr estimate was written before
(2) was worked through this concretely — a standalone bootstrap
component (its own minimal linker script, careful reset-vector
placement, its own one-time flashing story) is realistically more work
than "a small in-firmware bootstrap" reads as. Revisit the estimate
when §3.4 is actually scoped for implementation, not now.
**Revisit when**: §3.4 implementation begins — this decision fixes the
*shape* (self-sufficient, dedicated marker, separate permanent
component) but doesn't design the bootstrap itself (its exact linker
layout, flash region boundaries, and the app-slot validity check
needed before jumping there — a corrupted or empty app slot must not
be jumped into blindly, matching the "never fails to boot" constraint
§3.4 already states elsewhere).

---

## D65: P6-14 resolved on hardware — a real power-cycle does deassert `PICO_EN`, and `watchdog_caused_reboot()` reliably reads false for it

**Date**: 2026-08-14
**Status**: Accepted
**Context**: §3.4's "return to calculator on a hung app" mechanism
depends on `watchdog_caused_reboot()` distinguishing a deliberate
app-launch handoff (true) from a real user power-cycle (false).
Schematic evidence (AXP2101 PMIC, `PICO_EN` gating the Pico's own
`PICO_VSYS` regulator) suggested but did not confirm this — the actual
power-off sequencing lives in the STM32 keyboard MCU's firmware, outside
this project's source. Tested on the connected Pico 1.
**Decision**: Confirmed on hardware. Added a small permanent diagnostic
(`main.cpp`: one bool captured at the same point as `g_prior_fault`,
before anything else can re-arm the watchdog and overwrite the reason
bits; a `"boot: watchdog_caused_reboot=%d\n"` line on the existing 30 s
heartbeat cadence, same pattern as the `fault:`/`stack:` lines).
Two measurements: **(1)** a non-power reboot (`picotool load -f -x`'s
flash-and-relaunch, which never touches power) → `=1`. **(2)** a
genuine physical power-cycle via the case's power button (USB device
observably dropped and reappeared ~13 s later — consistent with a
manual button press/release, not an instant chip-level reset) → `=0`.
This confirms the schematic's prediction directly: the AXP2101's power
button really does deassert `PICO_EN`, producing a true POR, and
`watchdog_caused_reboot()` reliably reads false for it — exactly the
property §3.4's boot-time app-slot-vs-calculator decision needs.
**Rationale**: Hardware-observed, not inferred — the one thing schematic
reading alone couldn't settle, per §0.3's own framing.
**Tradeoffs**: The diagnostic is kept permanently (one bool + one
heartbeat print, negligible cost) rather than reverted after the spike —
matches the existing `fault:`/`stack:` diagnostic pattern and has
ongoing debug value (any future "why did it reboot" question).
**Revisit when**: A mainboard/PMIC hardware revision changes the
power-off sequencing, or the capture point in `main()` moves without
preserving the "before anything else can consume the reason bits"
ordering `g_prior_fault` already established.

---

## D64: Build order — Notepad (6C) ships before MicroPython (6B), proving the shared widget on a real app first

**Date**: 2026-08-14
**Status**: Accepted
**Context**: §1's phasing table already established that 6B and 6C have
no structural dependency on each other, only both on 6A (D54 already
noted Notepad "could ship before MicroPython if that were ever
wanted"), but the task tables (§5) and the previous session's sequencing
note both implicitly assumed 6A's shared `TextEditorWidget` (§3.5,
task 6A.5) gets built in the abstract, inside 6A, ahead of any concrete
app exercising it — with 6B.11 and 6C.1 then wrapping it "in parallel."
User direction this session: build the text editor as the **first real
app**, and have the MicroPython program editor be a wrapper over that
already-working editor, not a parallel consumer of an unproven one.
**Decision**: Resequence the build order (no change to which sub-phase
"owns" which task, or to any hour estimate) to: **6A.1-6A.4** (registry,
launcher, screen handoff, entry points) → **6A.6** (`FileBrowserScreen`
navigate+pick — moved ahead of the widget so `F3:LOAD` can be wired for
real, not stubbed) → **6A.5** (the shared widget) → **6C.1** (Notepad —
first real app on the launcher, exercises the widget's full save/
load/edit loop end-to-end, including on hardware) → **6A.7** (file
management — doesn't block Notepad's core loop, can trail) → **6B**
(MicroPython; 6B.11's editor is now explicitly "wrap the widget Notepad
already proved," not a second untested consumer). This supersedes the
previous session's 6A.5 sequencing note (stub `F3:LOAD`, wire it once
6A.6 exists) — building 6A.6 first removes the need for a stub
entirely.
**Rationale**: Notepad is a ~3 hr thin wrapper with no interpreter, no
`calc` bindings, and no Phase 5 dependency — the cheapest possible real
app to prove the widget against, and a full end-to-end (edit → save →
power-cycle → reload) hardware pass on it de-risks the widget before
6B's ~66 hrs commit to building on top of it. It also directly answers
Risk 10's own worry (§7 — "app framework becomes over-engineered for
one app... expand only when a second app actually needs more") with a
second real app *before* 6B rather than after, and gives an earlier
shippable milestone (a working Notepad app) than waiting for all of 6B.
**Tradeoffs**: None identified — this reorders existing tasks, it
doesn't add or remove any. The one thing worth watching: the widget's
`auto_indent_after` config path (Python-only, `:`-triggered) is
untested by Notepad, which configures it off — that specific code path
still gets its first real exercise from 6B.11, same as before.
**Revisit when**: N/A — this is a sequencing preference, not a
structural claim; nothing forces this order, it's just the recommended
one now.

---

## D63: P6-12 resolved — the sensor catalog splits into a generic-primitive tier and a dedicated-binding tier

**Date**: 2026-08-14
**Status**: Accepted
**Context**: §4.6 entry 2 (sensor/data-logging app) had settled its
architecture — generic `calc.gpio_*`/`calc.i2c_*` primitives, per-sensor
behavior as pure-Python glue scripts — but explicitly left P6-12 (which
sensors to actually support) as a user TODO. The user's real inventory,
given this session: **DHT11** (temperature/humidity), **DS18B20**
(temperature, Dallas 1-Wire), and assorted **LM393-comparator** breakout
boards (a generic Arduino-hobbyist sensor class — sound, IR/obstacle,
tilt, flame, raindrop, etc. — sharing one op-amp-comparator output
stage).
**Decision**: The catalog splits into two tiers, not one:
1. **LM393 boards need nothing new beyond one addition already implied
   but never bound**: these output a simple digital threshold (some
   boards also expose the raw comparator/trimpot analog node). §4.2 had
   `calc.gpio_read`/`gpio_write`/`gpio_mode` but no ADC primitive despite
   §4.6 entry 2 already flagging GP28 as ADC-capable — added
   `calc.adc_read(pin)`. This confirms the "generic primitives, Python
   glue" model holds for this whole sensor class; no further design
   work needed.
2. **DHT11 and DS18B20 both need a dedicated C++ binding, not a
   Python-glue script — a narrow, reasoned exception to "no per-sensor
   drivers."** Both are timing-critical single-wire protocols (DHT11:
   ~26 vs ~70 µs pulse-width bit encoding after a start handshake;
   DS18B20: Dallas 1-Wire, similarly tight slot timing, plus 64-bit ROM
   addressing/CRC in the general multi-device case) that a MicroPython
   bytecode loop cannot reliably time — and this project's embedding
   specifically compounds that risk beyond a generic "Python is slow"
   concern: **the GC can pause execution at an arbitrary bytecode
   boundary**, which would corrupt a bit-banged read mid-sequence in a
   way that's hard to distinguish from a flaky sensor board. Add
   `calc.dht11_read(pin)` and `calc.ds18b20_read(pin)`, each a
   synchronous C++ implementation that does the entire timed exchange
   in one call — matching MicroPython's own upstream precedent of
   implementing DHT/1-Wire via a C-level `machine.bitstream()` helper
   rather than pure Python, for the same reason. **DS18B20 v1 scope:
   single device per bus** (skip-ROM command) — full ROM search for
   multiple DS18B20s on one wire is a stretch, not core.
**Rationale**: Keeps the generic-primitive default intact rather than
special-casing "sensors" as a category — the split is decided per
sensor on a concrete, sourced reason (timing + this project's specific
GC-pause exposure), the same way entries 1 and 3 were each resolved on
their own merits rather than a blanket rule.
**Tradeoffs**: Two more C++ entry points scoped to this feature
whenever it's implemented, each needing its own cycle-timed
implementation and host+hardware test pass — more work than "just bind
`gpio_read` and let Python do it," but the alternative risks silent
wrong readings indistinguishable from a faulty sensor board.
**Revisit when**: This feature is actually picked up — confirm exact
timing tolerances against the RP2040/RP2350 datasheets before choosing
a busy-wait vs. PIO-program implementation for the two new bindings.
Also: this is a snapshot of the user's *current* sensor box, not an
exhaustive catalog — a genuinely new sensor later may fall in either
tier depending on its protocol, not automatically the generic one.

---

## D62: P6-13 resolved — editing vendored `pwm_sound.h`/`.c` is acceptable for the sound demo's tone extension

**Date**: 2026-08-14
**Status**: Accepted
**Context**: §4.6 entry 4 (sound demo) needs one new public entry point in
`pwm_sound.h`/`.c` to expose the arbitrary-frequency tone the ISR already
computes internally — the shipped API only exposes 3 fixed effects. D7's
precedent (reimplement in the wrapper instead of touching the vendored
driver) doesn't apply here: the tone state (`sound_frequency`/
`sound_duration`/slice handles) is `static`/file-private to `pwm_sound.c`,
unreachable from `platform::` without a header change. P6-13 asked
whether editing the vendored file anyway is acceptable given
D-prelude-1's "read-only by default" framing.
**Decision**: Yes. `drivers/README.md`'s own policy already answers this
directly — "editing in place is the exception, not the rule — when it is
unavoidable, follow 'Updating a vendored driver' ... and record it under
Local modifications" — and this is exactly that exception, not a new
precedent. There's also a live example of the same shape already in the
table: D51's `tinyexpr` fix. Requirement: keep the patch to the minimal
new entry point needed (expose the existing internal
frequency/duration computation, don't restructure the driver), add a row
to `drivers/README.md`'s Local modifications table referencing this
decision, and note the upstream target (Coyote OS) in case it's worth
reporting there.
**Rationale**: The policy exists to stop silent, undocumented drift from
upstream, not to block genuinely necessary local additions — the README
already anticipates and process-covers this case. Reimplementing outside
the driver (D7's usual answer) isn't available here because the relevant
state is compiled as file-private.
**Tradeoffs**: One more row in the re-vendor risk table; a future
Coyote OS re-vendor needs to re-apply this entry point (small, single
function) or confirm upstream already has an equivalent.
**Revisit when**: A re-vendor of `pwm_sound/` happens — check whether
upstream added arbitrary-tone support (making this local patch
obsolete, the same way D51 was superseded).

---

## D61: MicroPython heap pre-committed to 40 KB (Pico 1), ahead of 6A landing

**Date**: 2026-08-14
**Status**: Accepted
**Context**: §0.1's pre-flight checklist called for a fresh
`size-report.sh` measurement before sizing 6B's heap, since both existing
numbers (`pre-phase5-review.md`'s ~12 KB pre-CAS, the phase5.2-state
memory's ~5-10 KB) were stale and measured at different points in the
codebase's history. Measured on current `main` (`564406f`, pre-6A):
**bss+data = 210,764 B (205.8 KB) → 58.2 KB nominal headroom** on the
Pico 1. This reconciles the stale ~5-10 KB figure (it was already netting
out the 48 KB heap: 58.2 − 48 ≈ 10.2 KB) rather than contradicting it.
Risk 6 (§7) already named "drop the heap 48→40 KB" as the lever if the
pre-6A number came in under 56 KB free (48 KB heap + 8 KB C-stack). It
came in at 58.2 KB — **above** the threshold, but by only 2.2 KB, with
**zero 6A code written yet**. 6A's own additions (`AppRegistry`, the
launcher screen, `TextEditorWidget`'s line buffer, the generalized
`FileBrowserScreen`'s directory-entry state) are exactly the class of
fixed-size static array that costs low-single-digit KB apiece elsewhere
in this codebase (`g_hist_io` 8,192 B, `staging` 7,680 B, `home_screen`
instance 7,692 B) — so treating 2.2 KB as real headroom for 6A to grow
into was judged an unnecessary gamble.
**Decision**: Pre-commit now to a **40 KB Pico 1 Python heap** (Pico 2
stays at 96 KB — its ~216 KB spare isn't remotely close), rather than
waiting for a post-6A remeasurement to decide. §4.4's memory-budget table
and Risk 6 (§7) are updated to state this as the shipped number, not a
conditional lever.
**Rationale**: The lever was always going to be invoked once 6A's static
cost was known to be real, not hypothetical — the only question was
whether to decide before or after building 6A. Deciding after means
6B.3-6B.16 get scoped against 48 KB, then possibly rescoped mid-6B if the
post-6A number comes in under threshold, which is exactly the
"discovered mid-6B" failure mode §0.1 was written to prevent. Deciding
now costs nothing (40 KB is still a generous Python heap for the kind of
scripts §4.6's candidate apps describe) and removes a scoping variable
before 6B starts.
**Tradeoffs**: 8 KB less Python heap than the original spec's number,
in every 6B example and every future SD-discovered app — worth
restating in any app-author-facing docs derived from §4.2. If the
post-6A measurement comes back with much more headroom than expected
(e.g. 6A's additions turn out smaller than the low-single-digit-KB
comparables above), 40 KB is conservative rather than tight — an
acceptable trade given the alternative was risking the opposite.
**Revisit when**: The post-6A `size-report.sh` measurement §0.1 still
calls for (once 6A actually lands) comes back — if headroom is
comfortably above 56 KB + margin even with 40 KB assumed, there's room
to reconsider raising it back toward 48 KB before 6B.1 locks in the
build; if it's tighter than expected, this decision already absorbed
the shock.

---

## D60: 6B's `calc.eval()` binding shape, re-verified against the unified evaluator (closes issue #27)

**Date**: 2026-08-13
**Status**: Accepted
**Context**: [Issue #27](https://github.com/moodoki/graphite_picocalc_gc/issues/27)
flagged that §4.2's `calc` module bindings were specced against the
evaluator Phase 5.2 replaced, and listed four things to check before
6B could be scoped for real: which entry points still exist, the
returned-`Value` lifetime contract, `compile()`/`run()`'s
non-reentrant-singleton behavior, and which of the four retired
parsers the spec's examples assumed. Addressed by reading
`unified_eval.hpp`, `unified_home.hpp`, and
`HomeScreen::evaluate_input`'s actual call sequence
(`home_screen.cpp:398-499`) rather than re-reading the spec's own
assumptions.
**Decision**: `calc.eval()` should wrap the same three-step pipeline
`HomeScreen::evaluate_input` actually runs —
`math::cas::evaluate_home` → `math::solveexpr::contains_solve`/
`substitute` → `math::unified::evaluate_home` — not raw
`compile()`/`run()` and not the narrower `evaluate_scalar()`. Two
binding requirements follow from the lifetime/reentrancy findings: (1)
list/matrix results must be eagerly copied into native Python objects
inside the same call that produced them, never held as a reference
across a call boundary; (2) the binding needs an explicit reentrancy
guard (a simple in-call flag, clean Python exception on re-entry) as a
defensive measure against a MicroPython GC finalizer re-entering the
evaluator mid-call. Everything else in §4.2 (matrix/list/complex/
store bindings) calls `math::Matrix`/list-store/`Variables` APIs
directly and was confirmed unaffected by the evaluator swap.
**Rationale**: `evaluate_home()`/`cas::evaluate_home()`/`solveexpr::*`
are already standalone `math::` functions, not trapped in the UI
layer — replicating `HomeScreen`'s real pipeline is a wiring task for
whoever implements 6B.3, not a missing capability requiring new C++
surface. Recording the exact call order now means it doesn't need
re-deriving from source at implementation time.
**Tradeoffs**: None — this is pure de-risking, no scope or API surface
actually changed in §4.2 as a result.
**Revisit when**: 6B.3 implementation finds the real pipeline behaves
differently than this read of the source predicted — reopen #27 rather
than silently patching around a surprise.

---

## D59: §3.4 "return to calculator" fetches fresh from a known SD path, self-snapshotted lazily on launcher entry

**Date**: 2026-08-13
**Status**: Accepted and **still standing**. **D88 (2026-08-16) proposes
superseding it, but D88 is not accepted.** If it is, this question stops
existing: D88's app slot never overlaps the calculator, so returning from an app
clears the marker and reboots without writing any flash — no image to fetch,
nothing to keep in sync, and neither the build-size symbol nor the
`pico_set_program_version` stamp this decision needed. Worth keeping either way
for the
reasoning about self-snapshotting a running XIP image, which may be useful if a
firmware-update-from-SD feature is ever wanted for its own sake
**Context**: `phase6-spec.md` §8 P6-6 asked whether §3.4's compiled-app
"return to calculator" step bundles the calculator's own image as a
resource every app carries, or fetches it fresh from a known SD path at
return time. A follow-up question ("can the firmware write a version of
itself to SD?") established that fetch-fresh's main weakness — the SD
copy going stale relative to the running firmware — has a cheap fix:
on-device flash is memory-mapped (XIP), so the firmware can safely read
its own running image (ordinary memory access, none of the
write-into-flash risk the restore step itself has) and write it out as
a normal file.
**Decision**: Fetch fresh, from `/picocalc/firmware.uf2` (matching the
top-level-singleton-file convention `graphstate.dat` already uses, not
a per-app bundle). Kept in sync by the firmware **checking a
version/build stamp and, only on a mismatch, self-snapshotting its own
image there — lazily, on every app-launcher entry** (§3.2's
`on_activate`), not eagerly at boot.
**Rationale**: Removes fetch-fresh's only real weakness (staleness /
the manual-sync obligation) without paying bundled-copy's costs (one
image duplicated into every compiled app, and the versioning footgun
where an old app's bundled copy silently downgrades the firmware on
return). Checking on launcher entry rather than at boot means the cost
(a version-stamp compare, cheap; a full snapshot write, only on
mismatch) is paid only when someone is actually about to use a
compiled app, not on every boot regardless of whether §3.4 is ever
touched that session.
**Tradeoffs**: Needs two prerequisites this codebase doesn't have yet —
an exposed build-size symbol (linker-provided or baked into a fixed
flash offset at build time) and a version/build identifier
(`pico_set_program_version` or equivalent; zero hits in `CMakeLists.txt`
today) to gate the write. Neither is hard, but both are new, and belong
to whichever session actually implements §3.4, not assumed already
present.
**Revisit when**: §3.4 implementation, if the self-snapshot's actual SD
write cost (up to ~2 MB, Pico 1's flash budget) turns out to make
launcher entry noticeably slower than expected on real hardware.

---

## D58: App launcher — both entry points ship; only `ESC` routes through it, `HOME` keeps its global short-circuit

**Date**: 2026-08-13
**Status**: Accepted
**Context**: `phase6-spec.md` §8 had two open questions about 6A's
launcher UX: P6-3 (softkey vs. typed-command entry point) and P6-4
(whether leaving an app via `HOME`, not just `ESC`, routes through the
launcher or skips it).
**Decision**: P6-3 — **both** ship: a dedicated softkey and the
`apps`/`app` typed command, not a choice between them. P6-4 — **`ESC`
only** routes through the launcher; `HOME` is unchanged and keeps its
existing system-wide behavior of short-circuiting straight to the home
screen from any screen, apps included, same as every other screen
today.
**Rationale**: Two distinct keys serve two distinct purposes — `ESC` is
this project's established "step back one level" convention, `HOME` is
the global "start over" convention every other screen already honors
uniformly. Giving apps a special case on `HOME` would be the one
inconsistency in an otherwise uniform system-wide behavior, for a
one-hop convenience that `ESC` already provides via the launcher.
**Tradeoffs**: A user who reaches an app via `HOME` from deep in the
launcher and then hits `HOME` again to leave won't be returned to the
launcher — they land on the home screen directly, same as leaving any
other screen. Considered and accepted as the smaller inconsistency.
**Revisit when**: none anticipated — this matches existing screen
behavior rather than introducing a new pattern.

---

## D57: MicroPython heap is lazily allocated, not reserved at boot

**Date**: 2026-08-13
**Status**: Accepted
**Context**: `phase6-spec.md` §4.4/§6 already described the Python heap
as "only initialized when the user enters the program screen" in prose,
but §8's P6-1 had never formally decided static-at-boot vs. lazy — the
two sections were assuming an answer without one being on record.
**Decision**: Lazy — the Python heap (48 KB Pico 1 / 96 KB Pico 2) is
allocated on entering the program/app screen (6B.11's Python editor or
any §4.5 SD-discovered Python app) and freed on leaving (6B.14).
Nothing is reserved at boot. Notepad (6C) is unaffected — it has no
interpreter and never touches this budget.
**Rationale**: Zero steady-state SRAM cost during normal calculator use
(graphing included) is worth more than saving the (small, one-time)
init latency of allocating on first entry — matches the already-written
"MicroPython has zero steady-state cost" performance claim in §6, which
this decision now actually backs.
**Tradeoffs**: Entering the program screen pays MicroPython's init cost
every time rather than once at boot; not measured yet, expected small
next to interpreter/bytecode-VM cost already called out as the dominant
factor in §6.
**Revisit when**: HW measurement of program-screen entry latency shows
lazy init cost is not actually small.

---

## D56: Home-screen convenience scripts (§9.3, candidate 6.1) — abort on error, `/picocalc/scripts/`

**Date**: 2026-08-13
**Status**: Accepted
**Context**: §9.3 of `phase6-spec.md` left two questions open (P6-9,
P6-10) about a candidate feature that replays saved sequences of
ordinary `Home` lines via `submit_line()` (Phase 5.1) — deliberately not
full programmability, just convenience replay of a multi-step
calculation.
**Decision**: A line that errors **aborts the rest of the script**
(no continue-and-report-at-end mode). Script files live under
**`/picocalc/scripts/`**.
**Rationale**: Convenience scripts are expected to be linear multi-step
calculations where later lines depend on earlier results — continuing
past a failed line would silently compound it rather than surface it.
The script directory mirrors the existing `/picocalc/programs/`
(6B) and `/picocalc/notes/` (6C, D54) convention.
**Tradeoffs**: None significant — this is the simpler behavior in both
cases (abort is less code than partial-failure bookkeeping; a fixed
directory needs no configuration).
**Revisit when**: if 6.1 is ever promoted to a committed task and
turns out to need a non-linear/idempotent script shape (e.g. a setup
script safe to re-run past a step that's already done) — not expected,
not designed for here.

---

## D55: File management scoped into Phase 6; `FilesScreen` generalized in place

**Date**: 2026-08-13
**Status**: Accepted
**Context**: §3.7 of `phase6-spec.md` (added same session, D54) flagged a
generalized file browser as a real need — §3.5's `F3:LOAD` and the
existing `/picocalc`-only diagnostic `FilesScreen` were on a path to
duplicating listing/navigation code — but left two questions open
(P6-7: is delete/rename/new-folder in scope at all; P6-8: change
`FilesScreen` in place or add a separate picker component). Brainstorm
session decided both.
**Decision**: File management is in scope (P6-7: yes). `FilesScreen` is
generalized in place rather than duplicated (P6-8): one component grows
directory navigation (`ENTER` descends, a key returns to parent), a
picker mode (`start_dir`/`ext_filter`/`on_picked` callback, used by
§3.5's `F3:LOAD`), and management actions — delete (confirm-gated),
rename (reuses the existing filename text-entry), new folder — available
in both browse and picker modes. `platform::Storage` gains
`rename_file(old, new)` and `delete_dir(path)`; the latter is
**non-recursive by design** — refuses on a non-empty directory rather
than deleting its contents.
**Rationale**: One shared component instead of three call sites (Files
diagnostic, editor's LOAD, notepad's LOAD) each reinventing listing;
management is a small marginal add once navigation exists, and reachable
directly from a LOAD flow instead of needing a separate detour to delete
a bad save.
**Tradeoffs**: Destructive actions become reachable from more entry
points than before — mitigated by a confirm step on delete. Non-recursive
`delete_dir` is a deliberate footgun-avoidance restriction, not an
oversight: it means deleting a populated `/picocalc/apps/<name>/` folder
takes multiple steps (empty it, then remove it), not one.
**Revisit when**: recursive delete turns out to be genuinely wanted (e.g.
one-step removal of an SD-discovered app's whole folder) — reconsider
deliberately rather than defaulting to it now.

## D54: Phase 6 editor generalized into a shared 6A widget; Notepad becomes a committed 6C app

**Date**: 2026-08-13
**Status**: Accepted
**Context**: `phase6-spec.md`'s §4.3 program editor was written as a single Python-specific screen (6B.11). A documentation/brainstorm session flagged that nothing about line-numbered text editing is Python-specific, and a second consumer — a Notepad app, wanted independent of MicroPython — makes generalizing it a real requirement rather than the speculative over-engineering Risk 10 warns 6A away from.
**Decision**: Pull the editing behavior out of 6B and into 6A as a new task (§3.5 / 6A.5): a generic, config-driven text-editing widget (softkey row, file extension/save dir, optional RUN action, optional auto-indent trigger char). 6B.11 becomes a thin Python wrapper around it (RUN wiring to `PythonInterpreter::exec_file()`, `.py` ext/dir, syntax highlighting stretch unchanged). Notepad is promoted from a §9.2 unscoped candidate to a committed first 6C app (§3.6) — a second thin wrapper, `.txt` ext, no RUN key — depending only on 6A, not 6B.
**Rationale**: One editor implementation instead of two; Notepad ships independent of MicroPython/CAS readiness, which matters given issue #27's note that 6B's `calc` bindings need re-verifying against the post-5.2 evaluator before 6B is scoped for real — Notepad isn't blocked by that at all.
**Tradeoffs**: +3 hrs net on Phase 6's committed total (87 → 90 hrs) for the added Notepad task; 6A grows by one task beyond its original four, though within Risk 10's "expand only when a second app actually needs more" guardrail.
**Revisit when**: 6A.5 implementation finds Python-specific behavior load-bearing in the core buffer/cursor logic, not cleanly isolable to the softkey/RUN config layer — would mean the "generic widget" premise doesn't hold.

---

## D53: per-element PSRAM reads are intermittently wrong — list *display* corrupts where the arithmetic does not

**Date**: 2026-08-09
**Status**: Accepted — **PARTIALLY RESOLVED**: the one reachable path is fixed and verified, the root cause is unknown, and the entry stays open
**Context**: Found by 5.2.12's Pico 1 leg (D52), which is the first time anything
replayed the same list expression tens of times in a row on that board. Typing it
once, as every previous bench pass did, would never have shown it.

`l1/499500` with `l1 = seq(x,x,1,999,1)` renders element 1 as
**`4.004007642e-6`** instead of `4.004004004e-6` on roughly **8 runs in 30**, on
the same board, same session, same input. Rate is **identical on v0.3.2 and on
phase-5.2** (8/30 both), so this is **shipped behaviour, not a phase regression**.

**The stored data is fine; one *read path* is not.** Getting this right took
three tries and two of them were wrong, which is worth recording because both
failures were the same mistake:

1. `sum(l1*1)` returned `499500` on 20/20 — read as "values are correct". It
   cannot show anything: a 1.8e-6 element error moves a 499,500 sum to
   499500.0000018, which formats identically at 10 significant figures.
2. `sum(l1/499500)` returned exactly `1` on 25/25 — read as confirmation, and
   written up as "the values are correct, only the rendering is wrong". Also
   blind, and worse: after division the element error is **3.6e-12**, so the sum
   is 1 + 3.6e-12. Arithmetic on the corrupt value that was *supposed* to expose
   it instead buried it deeper.
3. `sum(l1)-499500` returns `0` on 25/25. **This one can see it** — subtracting
   the expected total leaves a 1.8e-6 residue with nothing to hide behind.

So the third test is the one that means something, and it says the **bulk** path
reads correct data. But the corrupt element is real, not a formatting artifact:
`4.004007642e-6 x 499500 = 2.0000018`, i.e. `l1[1]` genuinely came back as
2.0000018 instead of 2. **A sum is the wrong instrument for a single-element
fault**, and reaching for one twice cost this investigation more than the bug did.

**The split is by access pattern, not by data**: `read_range` (bulk, used by
every compute path) is clean; `Array::get` (one 8-byte PSRAM transfer per
element, used by display) is not.

**Mechanism**, as far as the evidence goes:

- `format_list` (`array_format.cpp:98`) reads **one element at a time** through
  `Array::get(i)` (`array.cpp:26`), which for a PSRAM-backed array is an 8-byte
  `psram_backend::read`. A 999-element list is 999 separate PIO/SPI transfers.
- The compute path does **not** do this — it streams in chunks — and the compute
  path is clean.
- `kSlabBytes = 2048` (256 doubles, D21) is the SRAM/PSRAM threshold, so a
  100-element list lives in SRAM and **never corrupts**, while a 999-element one
  lives in PSRAM and does. That threshold is also what M4's 256/257 pair
  straddles — it is not a streaming chunk boundary, and 5.2.12 initially
  mis-read it as one.
- **Pico 1 only.** The Pico 2 showed nothing across the whole pass.

**Decision**: record it now, fix before the next phase starts, and do not
attribute it to Phase 5.2.

**Rationale for the suspected root cause, stated as a hypothesis and not a
finding**: `Psram::read` issues `pio_spi_write_read_dma_blocking` per 31-byte
chunk (`psram.cpp:105`), and core 1's display service pushes the panel over
**DMA** (`display.cpp:53`). The Pico 1 renders in 16-px strips — roughly twenty
core-1 pushes per frame — where the Pico 2 pushes one full framebuffer. More
concurrent DMA/SPI activity per unit of work on exactly the board that shows the
defect. That is consistent with everything observed, but nothing here proves it;
no test in this pass isolated concurrency.

**Two candidate fixes, and why they are not the same fix**:

1. **Bulk-read the display path** — have `format_list` stream the array the way
   the compute path does instead of calling `get()` per element. Small, and it
   is a large speedup regardless (999 SPI transactions become ~4). But if the
   hypothesis above is right, this **narrows the window rather than closing it**,
   and every other per-element `Array::get` on a PSRAM array keeps the exposure.
2. **Fix `Psram::read`** — if it is DMA/SPI contention with core 1, the fix is
   arbitration, and it is the real one. Bigger, and it needs the hypothesis
   confirmed first.

Doing (1) and calling the bug closed would be the tempting mistake: the symptom
disappears from the one path that made it visible, while the cause stays.

### Fix applied, 2026-08-09 — (1) only, and the bug stays open

`format_list` now pulls real elements in blocks of 32 through `read_range`
instead of one at a time through `get()`, into a **static** buffer rather than a
local — destination-in-bss versus destination-on-the-stack is one of only two
differences between the clean path and the broken one, so the fix mirrors the
compute path exactly rather than inventing a third access pattern. It is also
strictly faster.

**Verified on the Pico 1: 0 corrupted in ~144 evaluations**, against 8/30 (27%)
before, across every shape in the battery.

**This does not close D53**, and the entry stays open deliberately:

- The **root cause is still unknown**. The concurrency hypothesis above is
  untested, and the observation that argues *against* it is that a 2 KB
  `read_range` performs ~67 chunked PIO transfers to `get()`'s one, yet only
  `get()` corrupts. Transfer count is not the variable; something about the
  8-byte single-shot read, or its stack destination, is.
- **~20 other `Array::get` call sites remain**, and any of them touching an
  array past `kSlabBytes` carries the same exposure. They have simply never been
  hammered 30 times in a row the way 5.2.12 hammered this one.
- `format_matrix_impl` still reads cell-by-cell and is untouched.

So: the reachable symptom is gone and the defect is not. Closing this needs the
concurrency test, not another symptom fix.

**What is and is not fixed, stated plainly** because "fixed" and "closed" are
being used for different things above:

| | state |
|---|---|
| `format_list` | **fixed**, 0 corrupted in ~144 runs against 8/30 before |
| `format_matrix_impl` | **not fixed** — still per-element, `array_format.cpp:58/68/75` |
| ~17 other `Array::get` call sites | **not fixed** |
| root cause | **unknown** |

### Follow-up probe, 2026-08-09: the exposure may be narrower than assumed

`format_matrix_impl` was left untouched on the assumption it carries the same
risk. **Probed, and it does not show the defect.** A 200x2 matrix — 400 elements,
so past `kSlabBytes` and PSRAM-backed, built by `list2mat(l1,l2)` so the visible
cells hold *varied* values rather than an identity matrix's zeros:

| input | result |
|---|---|
| `list2mat(l1,l2)` displayed | 1 distinct in 30 |
| `list2mat(l1,l2)->[G]` | 1 distinct in 30 |
| `[G](3,1)`, `[G](7,2)` — single-element `get(r,c)` on PSRAM | 1 distinct in 30 each |

Sensitivity is comparable to the test that caught the list case (~4-5 visible
values, 30 reps, where lists showed 8/30), so this is not a null result for lack
of looking. **It is still absence of evidence rather than proof** — matrices
could have a lower per-read rate, and both display paths truncate, so only the
first few values are ever sampled.

**But it argues the fault is narrower than "per-element PSRAM reads are
unreliable".** Something distinguishes the list result path from a stored
matrix, and the two obvious candidates are that the list case reads a *freshly
written temporary* while the matrix case reads settled storage, and that they
reach PSRAM through different call shapes. That is a sharper question than the
concurrency hypothesis and probably a cheaper one to answer.

**Practical effect on priority**: the remaining call sites may not be at risk at
all, which makes this lower-severity than the entry above implies — but nobody
should treat that as established on 30 samples of one shape.

### Investigation, 2026-08-09 (later): three locations eliminated, and it will not reproduce

An attempt to close this outright. It did not succeed, but it moved the question
a long way and the negative results are the useful part.

**The fix is causal — the control that had never been run.** Reverting
`format_list` to per-element reads on the current tree brings the fault straight
back: **7/30 and 2/30**, with the *same* corrupt value. Block reads genuinely
prevent it; the earlier 0-in-144 was not luck or drift.

**Three of the four candidate locations are ruled out**, using folds a
single-element error cannot hide (`sum(x)-expected`, never `sum(x)` alone — the
mistake this entry already records):

| candidate | test | result |
|---|---|---|
| the write path | `sum((l1*1)-l1)`, `(l1/1)`, `(l1+0)`, all 999 elements | **0/30 nonzero** |
| the failing expression's stored data | `sum((l1/499500)*499500-l1)` | **0/30**, stable to the digit |
| bulk read | `read_range` control in-firmware | **0/8000** |

So the fault is in the **per-element read**, and nowhere else in the chain.

**But it does not reproduce under direct instrumentation.** A temporary
firmware diagnostic (`psramdiag`, six variants: settled reads, immediately after
a bulk write, interleaved with writes elsewhere, spaced with a delay,
`format_list` itself on a locally allocated array, and a bulk control) ran
**40,000+ per-element PSRAM reads with zero failures** — including after driving
heavy 999-element streaming first, to reproduce the state the real failure
follows. Against roughly **2%** in the real path. **That is a ~1000x rate
discrepancy, so the trigger is contextual rather than a random per-read fault**,
and any theory that predicts a uniform per-read error rate is wrong. That
includes the DMA/SPI-contention hypothesis above, which now looks unlikely.

**The signature was misread the first time, and the correction matters.** This
entry earlier described a partial transfer — "the low 4 bytes did not land". That
came from comparing the bit patterns of the *derived numerator* (2.0 against
2.0000018), which is a computed quantity, not the value the read returned.
Comparing what was actually read — 4.004004004e-6 against 4.004007642e-6 — gives
a **single-bit flip at mantissa bit ~32** (2^-20 relative), not a partial
transfer. And the displayed values carry only 10 significant figures, so the low
mantissa bytes are not recoverable from them at all: the earlier byte-lane
reasoning was built on digits that were never there.

**What is left, and it is now a narrow question.** The only difference not
eliminated is **the array itself**: the diagnostic allocated a local
`math::Array`, while the real case formats an evaluator temporary from the pool —
a different PSRAM region, reached by a different allocation path. The next step
is to log the failing temporary's `psram_addr_` and compare it against an
address that reads cleanly, rather than to test the driver again.

**Revisit when**: someone picks this up. Start from the address hypothesis, not
from concurrency — 40,000 clean reads argue against the latter. The diagnostic
was deliberately not committed (it is a throwaway that hangs a `psramdiag`
command off `handle_command` under `PICOCALC_EVAL_PROBE`); rebuilding it is an
hour, and the six variants above are the ones worth keeping.

**Tradeoffs**: leaving it unfixed means a user can see a wrong digit in a long
list on a Pico 1 — cosmetic, since the value is right and anything computed from
it is right, but indistinguishable from a real arithmetic bug to whoever sees it.

~~**Revisit when**: the concurrency hypothesis is tested…~~ — **superseded by the
2026-08-09 investigation below**, which ran 40,000 per-element reads clean and
makes a concurrency explanation unlikely. Start from the address hypothesis
instead.

### Amendment 2026-08-15 — clock rate, raised as a candidate cause, and a latent trap found while checking it

The question raised was whether running the Pico 1 **overclocked** could
explain intermittent single-bit PSRAM read errors. It is a good instinct —
the PSRAM driver is **PIO-driven SPI**, and a PIO state machine's clock is
`sys_clk / clkdiv`, so the SPI bit rate scales directly with the system
clock. Marginal PIO/PSRAM timing is exactly the kind of fault that shows up
as rare single-bit corruption rather than as an outright failure, which is
D53's signature.

**But the premise does not hold as stated, and that is itself worth
recording**: `config::kOverclockHz = 200'000'000` (Pico 1) is **defined and
never applied**. There is no `set_sys_clock*` call anywhere in `src/` or
`drivers/`, and nothing in `CMakeLists.txt` sets a system clock. The
constant is dead configuration, so the board has been running at the SDK
default (125 MHz) for every measurement this project has taken, D53's
included. Clock rate therefore cannot be the cause of the faults observed
so far.

**The latent trap**: `platform::psram()` initialises with
`psram_spi_init(pio1, -1)`, which the vendored driver documents as
**clkdiv 1.0**, and its header states that "at RP2040 speeds greater than
280 MHz, a clkdiv >1.0 is needed". So the PSRAM SPI rate is pinned to
`sys_clk` with no compensation. If anyone ever wires `kOverclockHz` up —
and the constant sitting there invites exactly that — the PSRAM bus speeds
up by the same factor with no divider adjustment, and D53's symptom is
what a marginal bus produces. **Anyone enabling the overclock must raise
the PSRAM clkdiv in the same change.**

Two follow-ups for whoever picks up #24: confirm the running clock on
hardware (`clock_get_hz(clk_sys)` on the diag screen or the boot log) so
this rests on a measurement rather than on source reading; and consider
deliberately *varying* the clock as a probe — if the fault rate moves with
`sys_clk`, that is a far sharper signal than the address hypothesis and
cheap to test.

## D52: Phase 5.2 on-device verification — §9's measurement method did not survive contact with the hardware

**Date**: 2026-08-09
**Status**: Accepted (measurement + method correction)
**Context**: Task 5.2.12, both boards. §9 specified an A/B latency pass against a
released binary, timed **host-side** as the round trip from writing a line to
reading its echo, on the argument that "the same overhead sits on both sides, so
enough repetitions cancel it."

**That argument is wrong, and the hardware says so in two independent ways.**

- **The round trip has a ~113 ms floor and an ~80 ms spread** (Pico 2). A submit
  triggers a full-frame push — `main.cpp:398` says so: *"a full-frame push is
  ~200 ms, so redraw only after input."* The evaluator's own cost is 0.5-17 ms
  underneath that. The decisive observation is not the ratio but the ordering:
  the 999-element M2 row had a **lower minimum (80 ms) than `2+3*4` (104 ms)**.
  Scheduling phase dominates the work completely. And the push cost depends on
  the *result being rendered*, so it is not overhead that cancels — it is
  correlated with the thing under test.
- **Timing the whole `submit_line` does not work either**, which was the obvious
  next move and also wrong: it contains the SD history write
  (`persist_history_line`). `2+3*4` measured **19.0 ms**, of which **0.63 ms**
  was evaluation. 97% of the number was I/O.

**Decision**: measure with a firmware probe bracketing evaluation only — top of
`evaluate_input` to entry of `push_entry`, which every branch funnels through, so
it captures evaluation plus result formatting and excludes I/O and rendering —
and **rebuild the baseline from the v0.3.2 tag with the same probe**, applied to
both trees by one script so the instrumentation is provably identical rather than
hand-matched twice.

**Rationale**: §9 chose a released binary to avoid a rebuild and to compare
"what users have against what they will get". The second reason survives; the
first cost more than it saved. And the rebuild strengthens the control rather
than weakening it: v0.3.2 differs from `phase-5.2` **only** by the evaluator
work, so M5's movement is genuinely dispatch overhead rather than the "different
commit" confound §9 was guarding against.

**Results** — evaluation time in ms, median of 15, per-sample spread 0.02-0.19 ms
so every delta below is 10-100x its own noise. **Raw per-sample data and the full
method are committed at
[`docs/notes/measurements/phase5.2/`](measurements/phase5.2/README.md)** — cite
that, not this summary, when closing the phase:

| | input | Pico 2 base -> new | Pico 1 base -> new |
|---|---|---|---|
| M1 | `2+3*4` | 0.884 -> **0.627** (-29%) | 1.318 -> **0.899** (-32%) |
| M1 | `sin(30)+ln(2)` | 1.487 -> **1.165** (-22%) | 2.090 -> **1.519** (-27%) |
| M2 | `sin(l1)+2*l2` @999 | 10.889 -> **16.552** (+52%) | 28.552 -> **38.793** (+36%) |
| M3 | `l1/sum(l1)` @999 | 8.457 -> **7.019** (-17%) | 13.850 -> **12.610** (-9%) |
| M4 | `sum(sin(l3))` @256 | 2.116 -> **1.442** (-32%) | 5.851 -> **5.045** (-14%) |
| M4 | `sum(sin(l4))` @257 | 3.412 -> **2.676** (-22%) | 7.658 -> **6.775** (-12%) |
| M5 | `det([A])` 6x6 | 0.491 -> **0.637** (+0.146 ms) | 0.714 -> **0.895** (+0.181 ms) |
| M5 | `[A]*[B]` 6x6 | 0.552 -> **0.634** (+0.082 ms) | 0.965 -> **1.055** (+0.090 ms) |
| M6 | `seq(x^2,x,1,200,1)` | 1.851 -> **2.847** (+54%) | 3.821 -> **6.872** (+80%) |

The Pico 1 column is the **re-take after D53's fix**, which is the committed
dataset; the pre-fix run agreed within 0.02-0.05 ms on every row it captured, so
the fix is timing-neutral even though it sits inside the probe window. It also
fills M3, which the pre-fix run lost to the D53 defect itself — the stability
guard rejected the row when the displayed answer changed between repetitions.

**Against §9's own pass criteria**: M1 is not merely "within noise of today" but
**better on both boards**, because REAL mode no longer evaluates twice — the
`complexexpr` probe plus `engine` pair that register row D4 describes. M3
confirms §3's reasoning about hoisting the loop-invariant reduction. M4 improves
on both sides of the SRAM/PSRAM threshold.

**M2 is the regression §3 committed to reporting either way, and it is the
predicted one.** +5.66 ms over 999 elements is 5.7 us/element; two extra
streaming passes x 8 KB x read+write at D10's measured ~6.8 MB/s predicts ~4.8 ms.
The cost is the three-pass lift, not something unexplained. **M6 (+54%/+80%)** is
the second regression: quoted-body re-entry against `listexpr`'s per-element
tinyexpr compile.

**A follow-up run pinned what actually drives both**, because M1-M6 could not
separate "is a list" from "how many passes" — M2 is the only multi-source
broadcast in that corpus. Holding size fixed at 999 elements and varying
operation count: `2*l1` **-7%**, `sin(l1)` **-3%**, `l1+l2` **-13%**,
`sin(l1)+l2` **+17%**, `sin(l1)+2*l2` **+36%**. **The driver is operation count,
and the crossover is between one operation and two** — `l1+l2` builds a
999-element list from two sources and is *faster*, so neither "is a list" nor
source count explains it. In 5.2 the passes are **additive** (L4 ≈ L2 + L3,
21.8 + 10.4 against 30.6 measured); `listexpr` **fused** them, so extra
operations were nearly free.

**And matrices are not a regression category at all.** Varying size instead:
`det`'s overhead is **+0.192, +0.192, +0.191 ms at 10x10, 20x20 and 30x30** —
constant to within 1 us across 27x the work, because it is the fixed cost of
compiling a `Program`. M5's +15-30% is a small-matrix artifact: a 6x6 `det` is
only ~0.5-0.9 ms, so a fixed 0.19 ms reads large. By 30x30 it is +1.6%.

**M6 was apportioned by a third run**, varying element count with the body fixed
and then body complexity with the count fixed. It is a **per-element** cost, flat
from 100 to 999 elements, not `seq` setup — and it splits three ways: **~4.6
us/element of fixed `run_body` re-entry** (visible at +32% with a trivial body),
**~1.7x slower per operation** (per element per op, tinyexpr's compiled tree walk
~9.8 us against the VM's ~16.8 us), and **~1.6 us/element of per-element PSRAM
write** past 256 elements — the last being the only cheaply fixable part, and the
same shape as D53.

So the fair summary of this phase's performance is **"faster except when chaining
two or more operations over a list, or evaluating one repeatedly"**. The two
regressions have different causes and different prospects: **M2 is pass fusion**
— what `listexpr` did structurally and the flat RPN program gave up, and nothing
implicates the tagged-`Value` design or the stack machine — while **M6 is
per-element interpretation cost**, which is the harder one. Data and full tables:
[`measurements/phase5.2/`](measurements/phase5.2/README.md).

**M5 moved and that is a cost, not an invalidation.** §9 itself says a
difference there "means dispatch overhead, not arithmetic" — it is compiling a
`Program` before running it. The first version of the comparison script failed
the control on percentage alone, which on a 0.5 ms row is a statement about the
divisor; it now judges absolute milliseconds.

**Depth, which had never been tested on hardware.** The claim under test was that
moving depth off the call stack makes it free, and the falsifiable form is that
**stack peak must not grow with nesting depth**:

- Scalar/paren/unary: **confirmed**. The ladder plateaued at 2,756 and depths 32
  through 63 registered no new high-water mark at all. `kMaxStack = 64` is
  enforced exactly — 64 evaluates, **65 returns "Too deeply nested"**, no fault.
- **Matrix nesting is the exception: ~104 B of call stack per level.** Input
  *length* is free (2 to 30 flat terms, zero new marks) and it is not the CAS
  exact-form probe (`>dec` suppresses that; peaks still climb). Bounded in
  practice — depth 14 is the deepest a 128-char line allows, at ~2,230 of 4,096 —
  but the mechanism is unexplained and the blanket claim needs this caveat.

**Before/after on the same boards**: paren nesting 16 -> 62+, matrix nesting
**3 -> 14+**, worst stack peak **3,972 -> 2,344** (Pico 2) and **hard fault ->
3,068** (Pico 1).

**Footprint, in shipping configuration (probe off), and flash is the phase's
third regression**: `.bss` **-5,092 B on both boards**, text **+1,960 B (Pico 1)
/ +3,320 B (Pico 2)**. The first version of this entry reported only the RAM win,
which was not the whole picture. Flash is board-dependent — the Pico 2 pays 1.7x
the Pico 1 for the same source — and is **above the +1,500 B projected**. Both
columns include D53's fix (+268 B bss); the evaluator's own RAM delta is
**-5,360 B**.

**Neither footprint figure matches the phase's own projection, and they miss in
opposite directions** — `-6,888 B` of bss claimed against `-5,092` measured,
`+1,500 B` of text against `+1,960`/`+3,320`. Both are recorded as measured
rather than reconciled. v0.3.2 differs from the branch point only by D51, which
has no static data, so the baseline choice explains neither gap. Whoever picks
this up should find out which figure counted what before quoting either.

**Two things §9 asked for that this pass did not deliver**: `.bss` "confirmed on
the board" has no mechanism — the diag screen reports PSRAM, die temp, SD and
keys, but no static-RAM figure, so the ELF number is the only one available (and
is definitionally what was flashed). And M7's register replay ran clean on both
boards (31 inputs, 36 lines, no faults) but was compared by eye against the
register rather than diffed mechanically.

**Revisit when**: M2 or M6 shows up as a felt slowdown in real use. Both are
recorded costs, not blockers — the phase's case rests on correctness and bss.

## D51: tinyexpr's unary minus binds to its own operand — the `(-2)^2` fix ships ahead of the unified evaluator, not with it

**Date**: 2026-08-09
**Status**: Accepted (bugfix)
**Context**: Phase 5.2's differential harness found that the two shipped
home-screen evaluators disagree about `(-2)^2` — **-4** from tinyexpr, **4** from
`complexexpr` — so today's answer depends on the number mode. **D50** (on branch
`phase-5.2`, not yet merged) scoped the fix out of that phase deliberately,
because the defect is upstream in the vendored parser and patching it *there*
fixes graphing, tables, stats and the solver as well, where 5.2 alone fixes only
the home screen.

That is also why it ships first. The unified evaluator has no hardware
verification yet (5.2.12 is the only task left in that phase) and may not land on
schedule; a wrong arithmetic answer in `evaluate_real()` should not be gated on
it. This is the third instance of the same disagreement class after **D46** and
**D50**, and the first one fixed at the source.

**Two defects, one mistake.** Both are in `drivers/tinyexpr/tinyexpr.c`'s
`#ifdef TE_POW_FROM_RIGHT` build of `factor()` — the branch we compile
(`CMakeLists.txt:62`) — and both come from letting a negation and a `^` swap
places.

*B1 — a parenthesised negation was hoisted out of the power.* `factor()` called
`power()` (which scans leading signs), then stripped any `negate` node off the
top and re-applied it after the `^` chain. By then `-2` and `(-2)` are the **same
node**: the parentheses are gone, so nothing distinguishes the negation the user
grouped from the one they did not. Upstream reports the same defect as
[issue #52](https://github.com/codeplea/tinyexpr/issues/52), `(-1)^0 == -1`.

*B2 — a negated exponent was re-based.* The right-associative insertion loop took
`insertion->parameters[1]` as the base of the next `^`. When that slot held a
`negate` node it descended *through* the negation, so `2^-3^2` built
`2^((-3)^2)` = 512 instead of `2^(-(3^2))` = 0.001953125.

**Neither was pinned by a test, and the reason is worth keeping.** `(-2)^3` = -8
and `(0-2)^2` = 4 come out right *by accident* — an odd exponent absorbs the
misplaced sign, and the second spelling never reaches the hoist. The suite
happened to sample the accidents.

**Decision**: restate the grammar so the sign is scanned in `factor()` at each
level, and build the chain through an insertion point so a negation always stays
**outside** the sub-chain it introduced:

```
<factor> = {("-" | "+")} <base> {"^" <factor>}

-2^2    ->  -(2^2)      = -4    (TI convention, unchanged)
(-2)^2  ->  (-2)^2      =  4    (was -4)
2^-3^2  ->  2^(-(3^2))          (was 2^((-3)^2) = 512)
2^2^3   ->  2^(2^3)     = 256   (right-associative, unchanged)
```

**Rationale — why iterative and not recursive.** The short fix is to make
`factor()` recurse on `^`, which is four lines and obviously correct. It was
rejected: it costs a stack frame per caret, and a `^` chain carries **no
parentheses**, so `Engine`'s only depth guard — `too_deeply_nested()`
(`engine.cpp:262`), a paren-count pre-scan capped at 7 — cannot see it. `2^2^2^…`
would recurse unbounded against core 0's 4 KB. That is D45/D47/D48's failure mode
exactly, and this project has now paid for it four times; a bugfix is not the
place to reintroduce it. The insertion-point form keeps `factor()`'s frame flat,
and a 500-caret chain parses without incident.

**This is a local fix to a vendored driver**, the first one, so `drivers/README.md`
gains the "Local modifications" section its own policy has been reserving. A
re-vendor must re-apply it — or, per the correction below, adopt upstream's.

**Verified before/after on the same Pico 2**, by flashing each build and
replaying one 32-expression corpus through Phase 5.1's serial injection —
which is what that tooling was built for. In REAL mode (the tinyexpr path),
14 rows flip and every "must not move" row is byte-identical:

| Input | before | after |
|---|---|---|
| `(-2)^2` | -4 | **4** |
| `(-1)^0` | -1 | **1** |
| `sqrt((-2)^2)` | NaN | **2** |
| `(-3)^2+1` | -8 | **10** |
| `2^-3^2` | 512 | **1/512** |
| `-2^2`, `-3^2`, `2^3^2`, `2^2^3`, `(0-2)^2`, `-2^2^2`, `3--2` | | *unchanged* |

`seq((-2)^n,n,1,4,1)` covers the **compiled** path — the same
`Engine::compile`/`eval_compiled` API graphing and tables use — and goes
`{-2,-4,-8,-16}` → `{-2,4,-8,16}`, while `seq(-2^n,…)` stays `{-2,-4,-8,-16}`.
The two are now distinguishable, which they were not.

**Tradeoffs**: two inputs lose a plausible-looking answer, and both are the bug's
other half rather than a new regression.

- `(-2)^0.5` was `-1.4142` — that is `-(2^0.5)`, not a root of -2. It is NaN now,
  which is what a real evaluator has to say. On the home screen nothing changes
  (the REAL-mode gate already answered "Non-real result", because the mode probe
  runs `complexexpr`); on graphing the point simply goes undefined.
- `(-8)^(1/3)` was `-2`, the real cube root, arrived at by accident. It is NaN
  now. TI-84 agrees (`ERR:NONREAL ANS` in REAL mode) and `a+bi` mode still gives
  the principal complex root, but there is **no `cbrt` in the catalog**, so REAL
  mode has no spelling for a negative cube root. Recorded here so a bench session
  does not rediscover it as a regression.

A third effect is an improvement worth naming: `exact.cpp`'s gate 5 requires the
CAS result and the numeric result to agree to 1e-9. They disagreed on these
inputs, so exact forms were silently suppressed — `1/(-2)^2` displayed `-0.25`
where it now displays an amber `1/4`.

**Revisit when**: upstream tinyexpr fixes #52 and we re-vendor — port their fix
if it is equivalent, keep ours if it is not. The larger question, whether the
unified evaluator should replace tinyexpr on the numeric path outright, is
unaffected and stays where D50 left it: after 5.2 closes, with §9's M1 measured.

### Correction, 2026-08-09: upstream had already fixed it, four days earlier

**This entry twice said upstream #52 was open. It was not** — it was closed
**2026-08-05**, and the claim came from a web search taken at face value instead
of the two API calls that would have checked it. Only the narrow reading
survives: the bug is present in our vendored `4a7456e` (2025-12-12), which
predates the fix. Corrected here rather than quietly, because the wrong version
sends the next reader looking for work that no longer exists.

**What actually happened.** tinyexpr had been dormant for years; #52 was filed in
July 2019, diagnosed correctly by the maintainer within a day — *"it will
optimize `(-1)^0` to `-1^0` to `-(1^0)`, which is very wrong"* — and then sat.
The same 2019 comment predicted the second defect before anyone hit it: *"there
are probably other cases such as `-a^-b^-c` that need special consideration."*
On 2026-08-05 the project woke up and landed 22 commits, including
[`1e2ba48`](https://github.com/codeplea/tinyexpr/commit/1e2ba481) "Fix unary
operator handling with TE_POW_FROM_RIGHT, fixes #52".

**Their fix covers both defects and is equivalent to ours**, reached by a
different route. They keep the sign scan in `power()` and record it in a new
`state::applied_unary` flag, so `factor()` hoists only a unary operator actually
written to the left of a `^`; we moved the scan into `factor()` instead. For B2
they move the insertion slot inside the unary node
(`slot = p_unary ? &p->parameters[0] : &insert->parameters[1]`), which is the
same tree ours builds. Both are iterative — nobody reintroduced recursion per
caret. Verified rather than assumed: our 46-expression corpus runs against
upstream `master` with **0 failures**, and their `smoke.c` re-enables a
`/* TODO POW FROM RIGHT IS STILL BUGGY */` block that had been commented out
since 2020, containing `2^-3^4` and `-2^-3^-4`.

**So nothing goes upstream.** No issue to file, no fix to contribute; a duplicate
would be noise. The good-citizen move is the opposite one — stop carrying a
private fork of a fix that now exists upstream.

**The follow-up is a re-vendor, and `drivers/README.md`'s policy already decides
it**: "port their fix if it is equivalent" — it is. But `master` is **22 commits
ahead** and not a drop-in, so this is scoped work rather than a drive-by:

- It merged the **logic branch**, so `!` is now prefix logical-not with its own
  `logical_not`/`notnot` node types. We use `!` as *postfix factorial*.
  `Engine::preprocess` rewrites every `!` to `fac(...)` before tinyexpr sees one,
  so the collision is contained today — but that containment becomes
  load-bearing rather than incidental, and `!=` would now mean something.
- [`a851f2b`](https://github.com/codeplea/tinyexpr/commit/a851f2be) **"Limit
  parser recursion depth, fixes #136"** — that is **D47's bug**, fixed upstream.
  Our `kMaxParseDepth = 7` paren-count pre-scan in `engine.cpp` is a workaround
  outside the parser; theirs is inside it and counts what actually recurses.
  Adopting it could retire ours.
- Plus locale-independent number parsing, `unsigned char` ctype fixes, ARMCC
  support, and a CI workflow.

Until that happens our local fix stands and the "Local modifications" row is
still correct — it just has a shorter expected life than it looked like.

## D50: tinyexpr stays on the numeric path — its `(-2)^2` bug is a separate bugfix, and replacing it outright is a post-5.2 question

**Date**: 2026-08-09
**Status**: Accepted (scoping)
**Context**: Phase 5.2's differential harness (task 5.2.9) found that the two
shipped home-screen evaluators **disagree today**: `(-2)^2` is `-4` from
tinyexpr and `4` from `complexexpr`, so the answer depends on the number mode
or on whether the expression happens to mention `i`. The cause is upstream, in
`drivers/tinyexpr/tinyexpr.c`'s `TE_POW_FROM_RIGHT` build of `factor()`, which
hoists a negation out of a power without knowing whether parentheses closed it —
by then `(-2)` is just a `negate` node, indistinguishable from `-2`. `(0-2)^2`
gives `4` on both paths.

This is the second instance of the class that justified Phase 5.2 (D46 was the
first), and it raised the obvious follow-on: if the unified evaluator gets this
right, should it replace tinyexpr everywhere rather than only on the home
screen?

**Decision**: Three parts.

1. **The unified evaluator stays home-screen-only for 5.2**, as
   `phase4-spec.md` §5.2 requires. Graphing, tables, stats and the solver keep
   `evaluate_real()`.
2. **The `(-2)^2` fix is a separate bugfix**, taken outside 5.2 and not gated on
   it. It is ~5 lines in the vendored parser and parse-time only.
3. **"Replace tinyexpr entirely" is revisited after 5.2 closes**, with §9's
   measured per-sample numbers in hand (spec P5.2-7).

**Rationale**: The guardrail's stated reason no longer applies, and saying so
matters: §5.2 argued that "making the default numeric path complex would double
arithmetic cost", which describes the design 4C considered — a `Complex` value
type — not this evaluator, where real ⊕ real never touches complex arithmetic.
So the original argument does not transfer. Four other costs do, and they are
the real ones:

- **A `Program` is a fixed 2,064 B**; a tinyexpr tree is malloc'd and
  proportional to the expression (~120 B for `sin(x)+2*x`). Today's graph screen
  compiles → sweeps → frees one at a time and would survive, but caching Y1-Y7
  compiled would cost 7 x 2,064 = 14.4 KB against ~1 KB — more than the phase's
  whole bss win.
- **`compile()` and `run()` are non-reentrant singletons**, safe only because
  nothing on the home screen re-enters them. The numeric path does
  (`list_ops.cpp:290` compiles inside an evaluation; `eval_field` reaches the
  engine at the leaf of another parser's recursion).
- **The scratch-arena invariant**: the evaluator's chunk staging overlays
  `scratch::kCompute`, whose other owners are `stats`, `matrix` and `infer`.
  They cannot collide today only because the evaluator is home-screen-only.
- **No differential coverage off the home screen.** The 5.2.9 harness and the
  change register cover home-screen expressions; graphing, tables and stats have
  no corpus, so every plotted curve would become an unverified regression
  surface. 5.2.9 found three bugs inside *covered* territory.

Measured, for whoever picks this up:

| | tinyexpr | unified evaluator |
|---|---|---|
| text | 7,897 B | 30,734 B (both TUs) |
| bss | 0 (heap trees) | 2,442 B + 2,064 per live `Program` |

Splitting the bugfix out is what lets the correctness win land without any of
that: patched at the source it fixes the home screen *and* graphing, where 5.2
alone fixes only the home screen.

**Tradeoffs**: Until the bugfix lands, 5.2 trades a home-screen disagreement
(REAL vs RECT) for a home-vs-graph one — `(-2)^2` will read `4` on the home
screen while `Y1=(-2)^X` still plots the tinyexpr reading. That is a smaller and
more visible inconsistency than the current one, but it is a real regression in
kind and is recorded rather than glossed. Deferring the replacement question
also means the project keeps two evaluators, and with them the possibility of a
third D46.

**Revisit when**: 5.2 closes and §9's M1 has measured per-sample latency for the
stack machine against tinyexpr. That number is the one input the decision needs
and nobody has it yet — the honest answer to "faster or slower" today is that
it is unknown.

### Amendment, 2026-08-09: the missing input exists, and it argues against replacing

**5.2.12's M6 apportionment supplies the number this clause was waiting for**,
and from a better angle than M1. `listops::seq` — the path M6 compares against —
**compiles once and evaluates many**, which is the shape of the graphing hot loop;
M1 measures one-shot entry, which is not.

M1 and M6 point in **opposite directions**, and the distinction is the whole
answer. One-shot scalar entry is **22-32% faster** under the unified evaluator,
because it removes the REAL-mode double evaluation. **Repeated** scalar
evaluation is **~1.7x slower per operation** (per element per op: tinyexpr ~9.8
us, the VM ~16.8 us) with a further **~4.6 us/element of fixed re-entry**. The
home screen evaluates once per keypress; graphing evaluates hundreds of times per
redraw. So the measurement supports **exactly the split that already exists** —
unified on the home screen, tinyexpr on the numeric path — rather than the
replacement.

Two caveats, so this is not over-read: `seq`'s per-element loop is the closest
analogue to graphing, not the same code, and **nothing was profiled** — why the
VM costs more per operation than a tree walk is unknown, so the gap is not
established as irreducible. Full data: `measurements/phase5.2/README.md`.

#### What it would actually cost, projected onto the workload

**M2 does not transfer, and should not be counted here.** It is the *list* tier —
multi-operand broadcasting with additive streaming passes. `evaluate_real()` is
**scalar-only**; tinyexpr has no list broadcasting to regress, and the list tier
stays home-screen-only either way. **M6 is the entire question.**

Every numeric-path consumer is compile-once-evaluate-many, which is M6's exact
shape: `FunctionSource` (`eval_compiled` per pixel column), `TableModel` (per
row), `numeric_solve` (per iteration), and `fnInt` (thousands per integral).
Per-element scalar evaluation, Pico 1, from M6's body ladder at N=200 — SRAM, so
no PSRAM-write component muddying it:

| body | ops | tinyexpr | VM | ratio | 320-point redraw |
|---|---|---|---|---|---|
| `x` | 0 | 14.2 us | 18.8 | 1.32x | 4.6 -> 6.0 ms |
| `x^2` | 1 | 19.1 | 34.4 | **1.80x** | 6.1 -> 11.0 ms |
| `sin(x)+x^2` | 3 | 38.7 | 68.0 | **1.76x** | 12.4 -> **21.8 ms** |
| `sin(x)+cos(x)+x^2` | 5 | 54.5 | 94.6 | **1.74x** | 17.4 -> **30.3 ms** |

**~1.75x on the evaluation phase of everything tinyexpr serves.** Seven Y= slots
at three operations: **86.6 -> 152.3 ms per redraw, +66 ms.**

**And it lands on the one screen already known to be the bottleneck.** A heavy
Pico 1 redraw measured 1.17 s, and **D10 leg B exists specifically to
parallelise `recompute_function`** because it is compute-bound. Making it 1.75x
slower runs directly against work already queued to make it faster.

**Two objections that do *not* apply**, recorded so they are not re-raised:

- **Flash improves.** Retiring tinyexpr returns 7,897 B against the +1,960
  (Pico 1) / +3,320 (Pico 2) this phase spent — net **-4.5 to -6 KB**.
- **This entry's own 14.4 KB RAM figure is avoidable.** It assumed caching Y1-Y7
  compiled (7 x 2,064 B). Nothing requires that: M5 measures compile at a fixed
  ~0.19 ms against ~12 ms of evaluation per redraw, so compile-per-redraw is
  comfortably affordable. The *opposite* nuance has strengthened, though — the
  phase's real bss win is **-5,092 B**, not the projected -6,888, so there is
  less headroom than this entry assumed if anyone did want caching.

**What would have to change first.** The gap is two costs with different
prospects: a **~4.6 us fixed per-call re-entry** (the 1.32x on a trivial body),
which is VM entry/exit and plausibly attackable on its own, and the **~1.7x
per-operation rate**, which is the interpreter design — flat RPN with switch
dispatch against tinyexpr's direct tree walk through function pointers. Profile
before assuming either is fixed.

As it stands the trade is a 7,897 B flash win and one-parser tidiness against a
**1.75x slowdown on the most latency-visible screen in the product**. That is the
wrong way round, and it is the same conclusion the paragraph above reaches from
the other direction.

**Amendment, 2026-08-09 (same day): part 2 is discharged — see D51.** The bugfix
was taken immediately rather than left on the wishlist, on `main` and released as
**v0.3.2**, so it is in the shipping firmware whether or not 5.2 ever closes.
Two consequences for this entry:

- **The tradeoff above no longer applies.** `(-2)^2` reads 4 on the home screen
  *and* plots as 4; the home-vs-graph inconsistency this decision accepted as the
  price of splitting never actually shipped, because the split half landed first.
- **The scoping argument held up, and stronger than written.** "~5 lines,
  parse-time only" was wrong about the size — patching at the source turned up a
  *second* defect in the same function (`2^-3^2` = 512), which 5.2 would not have
  fixed anywhere, because the unified evaluator gets that case right and nobody
  was comparing on it. Splitting the fix out is what made the vendored parser get
  looked at at all.

Parts 1 and 3 are unchanged: the unified evaluator stays home-screen-only for
5.2, and replacing tinyexpr outright still waits on §9's M1.

## D49: Integer powers of a complex base are computed, not approximated — and why the display-tolerance alternative was rejected

**Date**: 2026-08-09
**Status**: Accepted (bugfix)
**Context**: Found by Phase 5.1's serial injection on its first real sweep, which
is the point of that tooling. `(1+i)^2` displayed `1.224646799e-16 + 2i` where it
should be `2i`. Not a display artifact: `real((1+i)^2)` returned the epsilon and
`(1+i)^2-2i` propagated it.

`c_pow` had exactly one exactness branch — real base, real exponent, `std::pow`,
added by **D46** for the same class of defect (`10202^2` a hair off 104080804).
A **complex** base fell through to `c_exp(c_ln(base) * exp)`, which cannot
produce an exact zero component: `1.2246e-16` is precisely `2*cos(pi/2)` in
double. Confirmed against CPython, which reproduces our wrong answer bit for bit
via `cmath.exp(2*cmath.log(1+1j))` while `(1+1j)**2` gives exactly `2j` — it
special-cases small integer exponents for this reason.

The test suite did not catch it, and *why* is worth keeping:
`test_complex.cpp:82` already asserted `(1+i)^2 == 2i`, but with `tol = 1e-9`.
The assertion was right; the tolerance could not distinguish an exact zero from a
1e-16 one. **A tolerance chosen for "close enough" cannot test exactness.**

**Decision**: binary exponentiation for a real, integer-valued exponent of
magnitude <= 100, mirroring D46's real-base branch. `(1+i)^2` is now exactly
`2i` as a *value*. New tests assert with `tol = 0`, because exactness is the
property under test.

**Rationale — two architectural camps, and why camp 1.**

*Camp 1, never generate the epsilon* (adopted): compute integer powers by
repeated multiplication. What CPython and most numeric libraries do. True CAS
systems (Mathematica, Maple, TI-Nspire CAS, HP Prime CAS) reach the same place by
a different route — they expand `(1+i)^2` **symbolically** to `1 + 2i + i^2`, so
no float is involved and exactness is structural.

*Camp 2, suppress at display* (rejected here, recorded below): leave the value
and widen the formatter's zero test.

Camp 2 was rejected because **it does not fix the value**. `real()` and ordinary
arithmetic both observe the component, so snapping only at format time would have
printed `2i` while `real((1+i)^2)` still returned `1.2e-16` — a worse
inconsistency than the original, because the display would then be lying about a
number the user can still extract.

**Camp 2, recorded for if this ever becomes an issue.** Camp 1 has a real limit:
it only helps where an exact algorithm exists. `(1+i)^2.5`, `(1+i)^i`, and
transcendental compositions that *should* yield an exact zero still go through
`exp(ln)` and can still show an epsilon. No camp-1 system avoids that. If those
paths start producing user-visible artifacts, camp 2 is the remaining lever, and
these are the notes for doing it properly:

- **The formatter is already asymmetric about zero, and that is the bug camp 2
  would fix.** `format.cpp:184` tests `z.is_real()`, which is *tolerant*
  (`eps = 1e-12`), so a negligible imaginary part is snapped away and `(1+i)^4`
  printed a clean `-4` even before this fix. `format.cpp:203` tests
  `z.re == 0.0`, which is *exact*, so a negligible real part survived. One axis
  forgiving, the other not.
- **Use a relative test, not an absolute one.** `is_real(1e-12)` is scale-blind:
  for a result of magnitude 1e13 an imaginary part of 1e-11 is relatively
  negligible but absolutely above eps, and at magnitude 1e-13 everything looks
  real. The principled form is `|re| <= eps * |z|`.
- **It changes behaviour, not just presentation.** A genuine `1e-15 + 2i` would
  display as `2i`. That is the same trade the imaginary axis already makes, newly
  applied to the real one — defensible, but it is a decision about lying to the
  user in a documented way, not a cleanup.
- Apply it at *display* only. Do not let a tolerance leak into `real()`,
  `imag()`, comparisons or arithmetic, or the inconsistency simply moves.

**Tradeoffs**: a cap at |n| <= 100 (CPython draws the same line); beyond it the
`exp(ln)` path takes over and the result is correct but not bit-exact — pinned by
a test so the fallback is not accidentally removed. Repeated squaring costs
O(log n) multiplications, negligible on this path.

**Revisit when**: an epsilon artifact appears from a path camp 1 cannot reach
(non-integer or complex exponents, transcendental compositions). Then implement
camp 2 per the notes above rather than re-deriving them.

**User-facing documentation**: this belongs in the user docs, not only here —
the distinction between results that are *exact by construction* and results that
are *numerically approximated* is something a calculator user should be told
plainly, along with the honest statement that `(1+i)^2` is exact while
`(1+i)^2.5` is not, and why. Flagged for the `docs/site` branch's CAS/complex
chapter.

---

## D48: `matexpr` gets the depth cap it never had — and the margin it leaves makes idea F worth doing

**Date**: 2026-08-08
**Status**: Accepted (bugfix; containment, with a named follow-up)
**Context**: The post-D47 group-5 bench sweep on the Pico 1 (stack guards live)
walked every heavy path with `stack: peak` on serial. Four of five were clean —
idle 1,540, graph redraw + zoom 2,360, and the list editor / 1-Var stats /
inference set never registered a new high-water mark at all (the first hardware
confirmation of D47's `eval_list_into` rework). The D45 ladder in both REAL and
a+bi reached 3,588, which turned out to be *by design*: D45's static prediction
for the home-screen entry at cap 7 was 3,728 with 368 margin, so the live mark
agreed with frame arithmetic derived by inspection to within ~140 B.

Matrix was not clean. `det(([a]*([c]+[d]))+[d])` hard-faulted, reproducibly.
The fault record's `pc`/`lr` were garbage (both resolve to `??`) because the
overflow corrupted exception stacking, but `sp=0x20040ff8` named it alone: 8
bytes below core 0's `__StackBottom` (`0x20041000`), i.e. SP had crossed its own
floor into core 1's stack. `matexpr` was the last parser with no depth cap —
D45 capped the CAS parser, D47 capped tinyexpr and complexexpr, and three of
those four were found by something crashing.

**Decision**: `kMaxParseDepth = 3` in `mat_expr.hpp`, enforced by an RAII
`DepthGuard` in `parse_unary` — the single point every level of the
`parse_expr -> parse_term -> parse_unary -> parse_power` cycle passes through
exactly once. RAII because `parse_term`/`parse_expr` call `parse_unary` in a
loop and siblings must not accumulate; three host tests pin that specifically,
since a naive increment-without-unwind passes every depth test and breaks flat
expressions. One production entry point (`home_screen.cpp`) means one constant,
unlike complexexpr's split cap.

**Rationale**: 3 is forced from both sides, and only measurement found the
boundary. A first attempt at 2 — derived from frame arithmetic (1,028 prefix +
848 entry + 808/level, predicting depth 3 at 4,300 and therefore unreachable) —
broke two shipped behaviours that `test_matrix` already pinned:
`det(identity(2))` and matrix literals inside a function argument are both
depth 3, because `parse_matrix_fn` and `parse_matrix_literal` each re-enter
`parse_expr`. On hardware depth 3 turned out to *fit*: 3,940 of 4,096. The
arithmetic was 360 B pessimistic — the four frames are not all live at once —
and had it been trusted, the cap would have shipped one level too tight.
Repeating D47's lesson exactly: measure, don't reason about frame sizes.

Measured on the Pico 1 (`stack: peak` high-water marks, 4,096 total):

| | before | after |
|---|---|---|
| `det([A]*[B]+[C])` (depth 2) | 3,492 | — |
| `det([[1,2][3,4]])` (depth 3) | 3,940 | **4,012** |
| `det(identity(2))` (depth 3) | — | 3,540 |
| `det(([a]*([c]+[d]))+[d])` (depth 4) | **hard fault** | "Too deeply nested" |

**Tradeoffs**: The guard costs stack. `P` gained `depth` and every level carries
a `DepthGuard`: the Pico 1 cycle went 808 -> 832 B/level, +24 B/level, which
over three levels is the +72 B seen live (3,940 -> 4,012). The static tooling
and the hardware mark agree exactly here, which is worth noting after a session
in which frame arithmetic was wrong twice. **So the fix converted a reachable
hard fault into an error message while shrinking the surviving margin from 156 B
to 84 B.** That is strictly better than faulting and it is not comfortable:
depth 3 is now something to defend, not build on. Expressions a user could
reasonably write (`det(([A]+[B])*[C])` is depth 3 and fine; anything one level
deeper) are now rejected.

The Pico 2 is not better off. Same 4 KB core-0 stack (`0x20081000`-`0x20082000`)
with core 1 immediately below, identical layout to the Pico 1 — the RP2350's
extra SRAM does not reach the stack, which lives in a 4 KB scratch bank on both
chips. Its frames are ~8% cheaper (cycle 768 vs 832), worth ~290 B of headroom
at depth 3 against the ~768 B a whole extra level costs. So one constant serves
both boards; no board-conditional cap.

**PSRAM cannot help.** It is 8 MB of PIO-driven SPI and *not memory mapped*
(`psram.hpp`: `alloc()` returns offsets, access goes through `read()`/`write()`),
so there is no address a stack could target — on either board, since both use
the PIO driver rather than the RP2350's native QMI mapping. At ~200 us/KB it
would be unusable for a call stack regardless.

**Amendment, same day — the cap alone was not enough, and the Pico 2 proved
it.** Flashed to the Pico 2 (first time on this branch) and `det([[1,2][3,4]])`
and `det(identity(2))` — both depth 3, both *allowed* by the cap — hard-faulted,
while `det([a]*[c]+[d])` was fine. This board's fault reporter gave a real PC
where the Pico 1's had given garbage: `parse_power`'s prologue
(`mat_expr.cpp:625`) called from `parse_unary`, `sp = __StackBottom + 160`.

The discriminator is a **numeric literal at maximum depth**. `parse_scalar_span`
put a `char span[256]` on the stack and handed it to `eval_field` -> the whole
tinyexpr engine (`Engine::compile`/`compile_with`, 280/288 B each) — at the
*leaf* of the recursion, i.e. the deepest point on the stack. **This is D47's
bug verbatim**: `a0939bf` fixed exactly it in `complexexpr`, but `matexpr` has
its own copy of that function and never received the fix.

Fixed the same way: `strtod` for a plain literal (what tinyexpr would have used
anyway), and `span` becomes `static` — non-reentrant by the same argument, since
`parse_scalar_span` consumes a terminal span and neither `eval_field` nor
`complexexpr::evaluate` re-enters this parser. **Cycle 832 -> 600 B/level
(Pico 1) and 768 -> 536 (Pico 2), -232 on both, for +256 B of `.bss`** (211,100
-> 211,356). Pico 2 re-verified: all five expressions correct, no fault, worst
case **3,860 of 4,096 (236 margin)**.

Two corrections to the entry above. First, the Pico 2 is *not* simply better
off — it faulted where the Pico 1 survived, despite every statically-reported
frame being smaller and its idle baseline 304 B lower. Second, part of why:
**`size-report.sh` does not count FP register saves.** The Pico 1 image has zero
`vpush` instructions; the Pico 2 has 19, including inside `math::eval_field` on
the crash path. Every Pico 2 frame figure in this entry is therefore low by an
unquantified amount, and the tool should be taught to count `vpush`.

The Pico 1 has not been re-measured since the leaf fix — board swaps are batched
to stage closures — and does not need to be for safety: **the leaf fix only ever
removes stack from this path**, and the Pico 1 was already passing at 4,012
without faulting, so it can only improve. The 4,012 figure is stale; the safety
argument is not.

**Method note worth keeping.** Three separate attempts this session to derive a
peak from frame sizes were wrong, always optimistic: depth 3 predicted
unreachable (it fit, 360 B error), the Pico 2 predicted ~3,500 (it crashed), and
the post-fix Pico 2 predicted ~3,300 (measured 3,860, 560 B error). Static frame
sums bound a *single* frame; they are not a model of a peak. Prefer measurement,
and where a board isn't available prefer **monotonic arguments** ("this can only
remove stack") over predictions.

**Revisit when**: depth 3 proves too restrictive in real use, or anything on
this path grows a frame. Note the cap was sized against the *old* 832 B/level
frames and may now be conservative — but raising it needs a measurement pass on
both boards, not arithmetic. Three levers, cheapest first: (a) frame reduction —
`parse_power` alone is 388-416 B holding matrix temporaries, cf. D47's
`eval_list_into` at 2,248 -> 32 B, worth maybe 2-3x the depth; (b) move core 0's
stack out of the scratch bank into main SRAM via the linker script — raises the
ceiling without touching frames, comfortable on the Pico 2 and tight on the
Pico 1's ~52 KB headroom, a whole-firmware change of the same class as
`PICO_USE_STACK_GUARDS`; (c) an explicit-stack iterative parser, whose depth is
bounded by an array rather than by frames — and that array *is* PSRAM-friendly,
being accessed sequentially rather than as a call stack.

### Amendment, 2026-08-09: the cap does not hold on the Pico 1, and it never did

**5.2.12's Pico 1 leg (D52) hard-faulted the shipped v0.3.2 firmware** on
`det((([A]*[A])+[A])*[A])` — depth 4, which this decision says is rejected. It is
not rejected on that board; the device reboots. `lr` resolves to
`matexpr::parse_unary` (`mat_expr.cpp:769`, *this entry's own guarded function*)
with `sp = 0x20040f60`, **160 bytes below `__StackBottom` (0x20041000)** and
inside core 1's stack.

**The reason is structural, and it is visible in this entry's own numbers.**
`DepthGuard` is RAII *inside* `parse_unary`, so entering depth 4 allocates the
frame **before** the guard can refuse it. This entry measured 600 B/level after
the leaf fix and recorded "the margin at depth 3 is now 84 bytes — containment,
not a fix". Re-measured now, `det([[1,2][3,4]])` peaks at **3,952 of 4,096**:
144 bytes of margin, against a ~600 B frame. The guard is one frame too late,
and always was.

The Pico 2 survives the identical input on identical code only because its frames
are smaller (536 B/level) and its baseline peak lower — which is why 2026-08-08's
Pico-1-then-Pico-2 sequence never caught it. **A cap that must allocate the frame
it is rejecting cannot protect the last level.** Checking the depth *before* the
recursive call, at each call site, is the shape that would have worked.

**Not fixed here, and that is a choice with a cost**: `matexpr` is deleted by
Phase 5.2, which handles the same input correctly at a 2,104 peak, so fixing it
would be work thrown away. But **v0.3.2 is the current release and every release
back to v0.2.0 carries this**, so until 5.2 merges there is a reachable
hard-fault on the Pico 1 — a plain matrix expression a user could type. If 5.2
slips, this needs a point fix on `main` rather than continued waiting; see the
wishlist entry.

**And the PSRAM sentence above oversold what got built.** 5.2 put the operand
stack in **bss** — `unified_vm.cpp:39`, 64 x 24 = 1,536 B, with the comment
saying exactly why — not in PSRAM. PSRAM was never needed: an explicit stack made
depth cheap enough that 1.5 KB of SRAM bought 64 levels against `matexpr`'s 3.
The claim that the array "*is* PSRAM-friendly" remains true and remains
unexercised.

**(c) belongs to idea F, not to `matexpr`** (decision 2026-08-08): the unified
evaluator retires this parser outright, so building an explicit-stack rewrite
here would be thrown away. F's case is now two independent arguments, not one —
D46's correctness argument (the real and complex evaluators silently disagreed
about DEGREE-mode trig since Session 18) and this session's structural one (four
parsers, four separately-discovered depth budgets, three of them found by a
crash). F should be designed with an explicit, PSRAM-capable evaluation stack
from the start rather than inheriting a fourth frame budget.

---

## D47: Stack frames are a budget — no compiling inside render(), no kMaxLen arrays on a recursive path, and a trap where core 0 meets core 1

**Date**: 2026-08-08
**Status**: Accepted (bugfix; the Y= lockup reported 2026-08-05, plus a second
instance of the same class found while fixing it)
**Context**: From the bench: "the Y= function editor freezes the calculator,
every time, on Pico 1 — only the first few pixel rows of the header render,
then keys are dead and it needs a physical power cycle." Testing stopped there,
so the whole Phase 5 CAS on-device checklist sat behind it.

The cause is the bug class **D45** named and then explicitly warned about:
"graph rendering, matrix ops and Phase 6's MicroPython heap may currently work
*because* nothing traps." Core 0's stack is the 4 KB `SCRATCH_Y` bank, sitting
directly on top of core 1's `SCRATCH_X`. Overrun does not fault; it walks
straight into core 1's live frames, starting at its outermost one.

`SlotEditorScreen::render()` coloured each row red-or-white by calling
`field_valid()` → `math::engine().compile()` — **inside the renderer**. Frames
measured on the linked Pico 1 ELF:

| frame | bytes |
|---|---|
| `main` | 216 |
| `ScreenManager::render_frame` + `Framebuffer::render_frame` | 80 |
| `SlotEditorScreen::render` | 120 |
| **`Engine::compile`** | **2,232** |
| `preprocess` (peer of the parse) | 560 |
| `te_compile` + one parser nesting level | 56 + 160 |

`Engine::compile`'s 2,232 B is almost all `te_variable lookup[kLookupCount]` —
122 entries x 16 B = 1,952 B, rebuilt on the stack on *every* compile.
`eval_internal` and `compile_with` each carried their own copy.

Every reported symptom follows. Strip mode renders in 16-px bands and the
header bar is exactly `kStatusH` = 16, so strip 0 pushes fine; core 0 then
renders strip 1 **while core 1 is mid-DMA on strip 0**, overruns into its
stack, and core 1 dies. Core 0 blocks forever in `wait_one_ack()`, and since
keys are polled on core 0, input dies with it. Every time, because the stored
expressions are the same each boot. The graph screen survives the same
expressions because `recompute_function` sits ~200 B shallower *and* runs
outside `render_frame`, with core 1 parked.

**Decision**: four changes, in the order they matter.

1. **`render()` only draws.** `SlotEditorScreen` caches field validity in a
   `valid_mask_` bitfield, refreshed from `on_activate()` and after each
   mutating key. This is the contract `list_editor.hpp` has documented since
   Phase 3A ("refresh_cells() from on_key/on_activate; render() only draws");
   the slot editors never got it. Secondary win: ~140 `te_compile` calls
   (each with its own mallocs) per frame, gone.

2. **The tinyexpr binding table moves to bss.** It is stable after startup —
   `a`-`z` bind to the singleton's `Variables`, and `constants()`/`catalog()`
   return constexpr tables — so it is built once. Safe to share because
   `te_compile` reads it only while parsing and engine compiles never nest.
   `Engine::compile` **2,232 → 280 B**, `eval_internal` likewise,
   `compile_with` 2,368 → 288 B, firmware-wide.

3. **The same disease, worse, on the list path.** The new frame report (below)
   immediately found it: `HomeScreen::evaluate_input` (872) →
   `listexpr::evaluate` (1,192) → `eval_list_into` (**2,248, and recursive**)
   = 4,312 B at recursion depth 1. A plain `{1,2,3}` on the home screen was
   already overrunning, silently, on a path HW-verified since Phase 3A. Fixed
   by keeping the leaf evaluators out of line (`noinline` on `eval_literal`,
   `eval_seq`, `eval_range`, `eval_clift` — inlined, their `kMaxLen` locals,
   `eval_seq`'s `arg[5][256]` worst of all, were charged once per level
   instead of once), moving every non-reentrant `kMaxLen` buffer to bss, and
   making the buffers that genuinely are per-level **depth-indexed** —
   the pattern `g_temp[kMaxDepth]` already used in that file.

4. **A hard recursion cap, and a trap.** `eval_list_into`'s recursion is now
   bounded in the function itself (`RecGuard`, `kMaxRec = 3`) rather than at
   individual call sites: the old `ctx.depth` only ever covered the
   cumsum/delta path, so `sort_asc(sort_asc(sort_asc(...)))` and the lift path
   through `extract_operands` both recursed uncounted. And
   `PICO_USE_STACK_GUARDS=1` + `PICO_STACK_SIZE=4096` put an MPU trap exactly
   at `__StackBottom == __StackOneTop`, with `isr_hardfault` recording the
   faulting PC in a watchdog scratch register and rebooting, so the next boot
   prints `fault: previous boot hard-faulted at pc=0x...`. Without that
   handler the guard would convert silent corruption into an indistinguishable
   lockup — the SDK's default handler is an infinite loop.

**Results** (Pico 1, measured):

| path | before | after |
|---|---|---|
| Y= editor render | ~3,200+, overrunning | **424** |
| home-screen list expr, worst case at the cap | ~4,300+, overrunning | **3,152** of 4,096 (944 margin) |
| `Engine::compile` frame | 2,232 | 280 |
| `eval_list_into` frame (per level) | 2,248 | 32 |

**Rationale**: shrinking `Engine::compile` alone would have fixed the Y=
lockup, but it would have left the actual defect — a 2 KB frame under a
renderer that runs ~20x a frame — in place for the next thing to trip over.
Caching validity fixes the design error; hoisting the table fixes the
firmware-wide exposure. Both were needed before the guard could be switched
on, and the guard is what stops the next instance being another silent
lockup.

**Tradeoffs**:

- **bss +10,284 B on the Pico 1** (198,836 → 209,120), trading SRAM for stack.
  Headroom 61.8 → 51.8 KB. This eats into the **Phase 6 margin specifically**:
  the MicroPython heap is 48 KB, so the spare drops from ~14 KB to ~4 KB. The
  three documented levers (heap 48→40 KB, ArrayStore slab cut, `g_chunk` fold,
  `pre-phase5-review.md`) are worth far more than this and are now more likely
  to be needed. A reclaim pass on the new statics is possible too — the four
  leaf scratch blocks are provably never simultaneously live and could be
  unioned for ~2.3 KB, deliberately not done here because a wrong aliasing
  union is the same class of bug this entry is about.
- The reported `size` figure jumps a further **4,096 B** that is *not* real:
  `PICO_STACK_SIZE` 2048 → 4096 doubles both `.stack_dummy` sections. Those
  live in the dedicated `SCRATCH_X`/`SCRATCH_Y` banks and were never
  allocatable. Compare `.bss` alone across this change, not `size`'s total.
- `kMaxRec = 3` makes deeply nested list expressions an error. The boundary
  case the code documents, `cumsum(sort_asc({...}))`, is exactly at the cap
  and still works; a fourth level now says "Too deeply nested". It used to
  corrupt core 1's stack instead.
- **The stack guard is a tripwire, not a barrier.** On RP2040 it is a single
  32-byte MPU subregion at `__StackBottom`
  (`runtime_init_stack_guard.c:14-32`), so it reliably catches gradual or
  recursive growth — the D45 and item-3 cases — but one oversized `sub sp, #N`
  can step straight over it. `scripts/size-report.sh`'s new frame listing is
  the deterministic half of the check: it walks prologues out of the ELF and
  reports anything over a threshold, which is exactly the measurement that
  root-caused this bug and found the list-path instance.

### What the hardware pass added: tinyexpr had no depth cap either

Flashed to the Pico 1 the same day. The boot was clean and the guard did not
trip through init — but **F1/F4/F5 still failed**, now as "black screen, then
back to the home screen" rather than the original dead-keys lockup. That is
the fault handler working: serial on the next boot read

```
fault: previous boot hard-faulted at pc=0x100551da
```

which resolves to `factor+0xa` in `tinyexpr.c` — the `push {r5, r6, r7, lr}`
**prologue** instruction. A fault on the prologue push is unambiguous stack
overflow, and it exposed the gap this entry had missed: **D45 gave the CAS
parser stated depth caps; tinyexpr's parser never got one.** Its recursive
descent costs **200 B per nesting level** (measured
`list`+`expr`+`term`+`factor`+`power`+`base`), with no limit of its own, so
depth is whatever the input says.

The input, in this case, was the user's own: `testdrive-2026-08-02` recorded
perf stress probes of "up to 20 nested trig calls", and one was still sitting
in Y1. The Y= path allows 16 levels. That is why the editor failed *every
time*, and why F4/F5 failed too — `recompute_function` compiles the same slot.

**`kMaxParseDepth = 8`**, checked in `eval_internal`/`compile`/`compile_with`
after `preprocess`. Sized to the tightest caller, not to taste: the list-lift
path (`evaluate_input` → `listexpr::evaluate` → 3x `eval_list_into` →
`eval_lift` → `compile_with`) leaves ~1,696 B for the parser, so eight levels.
The Y= path alone would allow sixteen, but one cap has to hold everywhere.
Over-deep input is now a parse error — the row draws red and stays editable.
`test_math` 235 → 242 covers depths 9/20/40 through both `compile` and
`evaluate`.

**HW-verified on the Pico 1**: Y= opens and renders, Y1 draws red (the stress
probe, correctly rejected), the graph works, and three consecutive
`graph recompute:` lines came in at 103,163 / 103,107 / 103,019 us with no
fault — the same path that had been faulting deterministically.

The sequencing is the lesson worth keeping: the guard plus the fault reporter
turned a second, still-unknown instance of this bug class into a PC and a
one-line diagnosis, on the first flash. Shipping the guard without the handler
would have produced another indistinguishable lockup.

### Third parser, and why this one needed two caps

Same session, immediately after: `math::complexexpr` was flagged above as the
obvious next uncapped parser, and it is — but it does not take the same
treatment. It has **two** recursion cycles, both routed through `parse_unary`,
which is where the guard therefore lives:

1. paren/function nesting — `parse_primary` -> `parse_expr` -> `parse_term`
   -> `parse_unary`;
2. right-associative `^` — `parse_power` -> `parse_unary`, **with no
   parentheses at all**, so `2^2^2^2^...` nests once per caret.

Cycle 2 is why the paren-depth pre-scan used for tinyexpr would not do here: a
string scan cannot see it. (tinyexpr has no such cycle — its `factor` builds
right-associativity iteratively via an insertion pointer, verified in source,
so `kMaxParseDepth`'s proxy is sound.)

The cap could not be a single number. At **360 B/level**, the affordable depth
depends on how deep the caller already is, and the two entry points differ by
1.2 KB: the home screen enters ~1,208 B in, while list and matrix evaluation
reach the same parser ~2,400 B in (`eval_literal` for `{1+i,...}` elements,
`eval_clift` for `2i*l1`, `eval_matrix_body` for scalar spans). One
conservative value would have had to be 4 — and rung N of the D45 ladder needs
depth N+1, so 4 would have broken `test_real_pow_exact`'s rung-4 case, which is
a deliberate D45/D46 regression test. So the cap belongs to the *entry point*:
`kMaxParseDepth = 7` (default) and `kMaxParseDepthNested = 4`, passed as a
defaulted argument to `evaluate()`.

Measured, all three paths:

| path | prefix | cap | total | margin |
|---|---|---|---|---|
| home screen | 1,208 | 7 | 3,728 | 368 |
| via `list_expr` | 2,400 | 4 | 3,840 | 256 |
| via `mat_expr` | 2,056 | 4 | 3,496 | 600 |

Getting the list prefix down to 2,400 took the same bss treatment on
`listexpr::evaluate` (720 -> 280 B) and `eval_clift` (360 -> 176 B). **One of
those was wrong and `test_lists` caught it**: making `eval_clift`'s
`CTerm terms[kMaxCTerms]` static broke `2i*l1` with a segfault, because only
`.sign` is assigned per use — `.scalar{1.0, 0.0}` and `.list = nullptr` come
from default member initializers that run per call for a stack local but
*once* for a static, so the second call saw the previous call's accumulated
scalar and a stale `Array*`. Reverted to the stack; 192 B is worth paying, and
a static silently carrying state between calls is the same class of defect this
entry exists to remove. Worth remembering when the leaf-scratch union below is
picked up.

`test_complex_expr` 113 -> 122. Pico 1 `.bss` 209,120 -> 209,888.

**Still uncapped: `math::matexpr`'s parser**, and it is the worst of the three
at **808 B/level** (`parse_power` alone is 416 B, holding matrix temporaries)
with only ~2 levels of headroom from the home screen. Not touched here — it
needs its own measurement pass and probably frame reduction before a cap can be
set that does not break ordinary matrix expressions.

### The actual root cause of the 4-paren crash, and three wrong answers first

Everything above fixes real defects, but **none of it fixed the crash the
bench kept reporting**: four nested parens hard-faulted the board, in every
number mode. Recording the sequence because the *method* was the problem.

Three wrong attributions, each from reasoning about static frame sizes
instead of measuring:

1. **`matexpr`** — ruled out by reading: it early-outs at `mat_expr.cpp:918`
   when the input has no matrix token, so it never sees `((((1+1))))`.
2. **`build_layout` inside `HomeScreen::render()`** — real, and the
   measured +376 B steps seemed to confirm it. But the step was
   complexexpr's 368 B/level, not the layout parser's 476. Cutting the
   layout path from 376 to 96 B/level moved the observed peak *not at all*,
   which is what exposed the mistake.
3. **complexexpr's recursion depth** — the cap was too generous, but depth
   was not what overflowed.

What settled it was building the right instrument, several rounds later than
it should have been: a **crash record in `.uninitialized_data`** holding the
whole exception frame. It survives the warm reset the handler triggers, where
two packed watchdog scratch words could only report "implausible" — and
implausible was exactly what these faults were. With the full frame:

```
fault: core 0  pc=0x10004f6e lr=0x20041490 sp=0x20040fe0
```

`sp` is 32 bytes below `__StackBottom` — one exception frame — so the guard
trapped cleanly, and `pc` resolves to `preprocess+0x12`, `engine.cpp:28`: the
prologue allocating `char tmp[256]` in a 560 B frame.

**The cause was the leaf, not the recursion.** `HomeScreen::evaluate_input`
runs `complexexpr::evaluate` as a probe on *every* input (to turn a NaN into
"Non-real result"), which is why this reproduced in REAL mode too. And
`parse_scalar_span` handled **every numeric literal** by copying it into a
buffer and calling `eval_field` — which runs the entire tinyexpr engine:
`Engine::evaluate` -> `eval_internal` -> `preprocess`, ~1,220 B. That sat at
the *leaf* of a 360 B/level recursion, i.e. at maximum stack depth.
`((((1+1))))` came to ~1,200 prefix + 4x360 + ~1,500 leaf, over 4,096. Three
parens fit; four did not.

Fixed by parsing plain numeric literals with `strtod` (which is what tinyexpr
would have used anyway) and moving the fat leaf buffers to statics — all
non-reentrant by inspection: `preprocess`'s `tmp`/`rebuilt`,
`Engine::evaluate`'s `body`, `eval_internal`'s `processed`,
`parse_scalar_span`'s `span`.

| frame | before | after |
|---|---|---|
| `preprocess` | 560 | 48 |
| `Engine::evaluate` | 316 | 64 |
| `eval_internal` | 280 | 32 |
| complexexpr per level | 360 | 240 |
| `eval_field` leaf | ~1,220 | 208 |

Worst case at the cap is now **3,128 of 4,096**, 968 B margin. HW-verified.

**Two things worth keeping from this.** First, the earlier garbage fault PCs
(`0xe6fd6f2e`, `0x998c9015`) were not noise: at 376 B/level a single
`sub sp, #N` leaps clean over the 32-byte guard window, so core 0 silently
killed core 1 instead of trapping, and the "PC" was core 1's corrupted return
address. The layout fix shrinking frames to 96 B/level is *why* the crash
finally trapped cleanly and named itself — an accidental but real benefit.
Second, the guard's own failure mode bit hard: a first cut of `paint_stack()`
wrote into the guarded 32 bytes, faulted on its first store, and boot-looped
the board past USB enumeration — unrecoverable without the physical BOOTSEL
button. Hence `kFaultsBeforeBootsel`: three consecutive faults now call
`reset_usb_boot()` so a boot-looping image parks itself in BOOTSEL.

Re-deriving both caps against the new frames also caught `kMaxParseDepth = 8`
overshooting its tightest caller (the list-lift path affords 7). Both parsers
now stop at **7 parens** — Engine counts parens, complexexpr counts recursion
levels where the top-level call is level 1, so its constant is 8 for the same
user-visible limit.

**Revisit when**: the frame report shows a new function over ~1 KB, or the
Phase 6 budget gets tight enough that the leaf-scratch union is worth taking.
Also revisit the parse caps if 7 parens ever rejects an expression someone
actually wanted — the home path alone affords 13 (Engine) and 10
(complexexpr); the binding constraint is the list-lift chain, which enters
~1,100 B deeper — it is bounded by the list-lift prefix, so shrinking
`listexpr::evaluate` (720 B) or `HomeScreen::evaluate_input` (568 B) buys
levels back. **`math::complexexpr` has its own recursive-descent parser
(`parse_unary` 232 B/level) and is still uncapped** — same class, reachable in
non-REAL number mode; it did not surface here but it is the obvious next one.
If core 0's 4 KB ever becomes the real constraint rather than individual
frames, the structural move is to relocate core 1's stack out of `SCRATCH_X`
(`multicore_launch_core1_with_stack`) and give core 0 a custom linker region —
deliberately not attempted here.

---

## D46: The complex evaluator must not disagree with the real one — DEGREE-mode trig, and exact real powers

**Date**: 2026-08-05
**Status**: Accepted (bugfix; Phase 4C defect found during the Phase 5 Stage 5
hardware pass)
**Context**: Reported from the bench: "trig functions in deg mode give results
identical to radian mode." Root cause is `src/math/complex.cpp` — `c_sin(z)`
is `{std::sin(z.re) * cosh(z.im), ...}`, calling `std::sin` on the raw value.
The real evaluator's trig goes through `functions.cpp`'s `rad()`, which
applies the degree scaling; the complex evaluator never did. So whenever
Number mode is RECT or POLAR (which routes home-screen evaluation through
`complexexpr`), **every trig call answered in radians and the MODE row's
DEGREE setting was silently ignored**. Confirmed on the host:
`sin(30)` in DEGREE gave `0.5` from the real path and `-0.9880316241` from the
complex path.

This is **not** a Phase 5 regression — `complex.cpp` predates it and has
shipped since Session 18 (Phase 4C). It surfaced now only because the Stage 4
verification script sends the tester into RECT/POLAR mode.

**Decision**: add angle-mode wrappers (`m_sin`/`m_cos`/`m_tan` scaling in,
`m_asin`/`m_acos`/`m_atan` scaling out) in `complex_expr.cpp`'s `kFns` table.
`complex.cpp`'s `c_*` functions stay pure math. The whole complex argument is
scaled, not just its real part (TI-89's behavior).

**Rationale**: `complex_expr.cpp`'s table is the only caller of the `c_*`
trig functions, so the wrapper layer is complete by construction. Putting the
scaling at the evaluator boundary mirrors where the real path already does
it, and keeps a `Complex` sine from depending on global UI state — which
matters because `Complex` is also used by matrices, lists and stats, none of
which should acquire an angle mode by accident. Scaling the whole argument is
what makes the decisive property hold: **for a real-valued argument the two
evaluators agree in either mode**, which is exactly what "DEG mode does
nothing" was violating.

**Tradeoffs**: `sin(2+3i)` in DEGREE now means `sin((2+3i) x pi/180)` rather
than radians-regardless. That is a genuine semantic choice for an input no
calculator agrees on, taken because it is the one that degrades correctly to
the real case. Nothing else in the codebase consumes complex trig, so the
blast radius is the home screen in non-REAL Number mode.

**Test gap this exposed**: `test_complex`/`test_complex_expr` never varied
angle mode, and `test_exact_trig` varies it but goes through the real
evaluator — so nothing crossed the two. `test_angle_mode()` now asserts both
evaluators agree on a corpus of real-valued trig in both modes
(`test_complex_expr` 75 → 99 checks).

### Second defect, same principle: `c_pow` was not exact for real powers

Found in the same bench pass. `10202^2` and the nesting rung
`((((2+1)^2+1)^2+1)^2+1)^2+1` displayed **white in REAL mode but amber in a+bi
mode**. Cause: `c_pow(base, exp)` was unconditionally `c_exp(c_ln(base) *
exp)`, so a real power came back a hair off the integer. That is enough to
fail `format_number`'s `x == std::floor(x)` test (`format.cpp:128`), dropping
the value out of the `"%.0f"` integer branch into `"%.10g"`, which prints a
fractional digit. The exact-form probe then compared `"104080805.x"` against
its own `"104080805"`, found them different, declared the result
"interesting", and rendered it amber.

Only that one rung showed it, and the reason is worth recording: rungs 1-3
(10, 101, 10202) are too small for the drift to reach ten significant
digits, and rungs 5-6 (>= 1e10) take `format_number`'s scientific branch
where it is invisible. **104080805 is nine digits — the only rung whose tenth
significant digit lands in the fraction.**

Fixed by taking `std::pow` directly when both operands are real and either
the base is positive or the exponent is an integer; genuinely complex powers
still route through `exp(ln)`. The real fast path also handles a negative
base with an integer exponent (`(-2)^3`), which `exp(ln)` cannot do on the
real line at all. This one lives in `complex.cpp` rather than the wrapper
layer, because unlike the angle scaling it is pure math with no dependence on
UI state.

**Note on what was *not* a bug**: the amber itself was the exact-form feature
behaving exactly as designed — the decimal really had drifted, and the exact
value really was the better answer. The defect was upstream, in the
arithmetic.

**Revisit when**: a second consumer of `c_sin`/`c_asin` appears — the scaling
is per-caller by design, so a new caller must decide for itself rather than
inherit it. `mat_expr.cpp:682` calls `c_pow` and now inherits the exact real
path, which is what matrix element arithmetic wants.

---

## D45: Phase 5 Stage 5 hardening — CAS pass scratch moves off the stack into a two-ended pool, plus stated depth caps and a real Risk-2 abort

**Date**: 2026-08-05
**Status**: Accepted (Phase 5 Stage 5, task 4D.22)
**Context**: Stage 5's brief was "stress testing + edge cases". An audit of
`src/math/cas/` against spec §13 first found something worse than a missing
test. `simplify_sum` and `simplify_product` each held four `kMaxOperands = 64`
arrays on the stack — **1,144 B and ~1,140 B frames, measured on the linked
Pico 1 object** — and they nest through `simplify_rec` once per level of
ADD-inside-POW-inside-ADD. Core 0's stack is `__StackBottom 0x20041800` →
`__StackTop 0x20042000`: 2 KB declared, and only 4 KB before `__StackOneTop`
(0x20041000), which is core 1's stack — running the display service on both
boards since D10 leg A. `PICO_USE_STACK_GUARDS` is not defined, so nothing
traps.

The blast radius was wider than CAS calls: `exact_form()` runs `parse_expr` +
two `simplify()` passes on *every* home-screen input whose literals are all
integers, so plain arithmetic reaches it.

**Reproduced on the Pico 2 (fd61849), 2026-08-05.** The ladder
`(2+1)^2+1` → `((2+1)^2+1)^2+1` → ... was typed out to rung 6, which is six
nested levels ≈ 6.9 KB of stack. It **returned the correct answer**
(1.173e32) and serial showed 46 `temp:` and 46 `psram-bulk:` heartbeats with
no gap, no fault, no reboot. The overrun ran past core 1's stack top *and*
past its declared bottom into the unused gap above the heap — core 1's
display loop only occupies the top few hundred bytes of its region, so
nothing live was hit. **The failure mode is therefore silent memory
corruption whose blast radius depends on what core 1 is doing at that
instant, not a deterministic fault** — which is worse to diagnose, and
invisible to the host suite (x86, 8 MB stack).

**Decision**: four changes, all in `src/math/cas/`.

1. **The `ExprPool` arena becomes two-ended.** Nodes bump up from the bottom
   as before; the passes' per-invocation scratch arrays bump *down* from the
   top under LIFO `scratch_mark()`/`scratch_release()` (RAII `ScratchScope`).
   `simplify_product`, `simplify_sum`, `split_term` and `deriv_product` take
   their arrays from there instead of the stack. Scratch cannot share the
   node end: `simplify()` runs its fixed-point loop up to 50 times without
   resetting, so a bump-only scratch would multiply by passes x depth and
   exhaust the arena; LIFO release makes every pass reuse the same space.
2. **Stated depth caps** replace bounds that happened to fall out of input
   length. Parser `kMaxDepth = 12` (parens, function arguments, unary sign
   chains); simplifier `kMaxDepth = 8` on the two n-ary passes only.
3. **Risk 2 is actually implemented.** `ExprPool` gained a sticky
   `overflowed()` flag and `near_capacity()` (the spec's 80%). `evaluate_home`
   now reports `"Too complex"` when the flag is set, and `exact_form` leaves
   the decimal standing — previously `simplify()`'s "last good form" fallback
   returned a tree indistinguishable from a converged one.
4. **`expand()` no longer simplifies twice.** The binomial path returned
   `simplify(sum)` and `expand()` then simplified that again — ~5.4 KB of a
   22.5 KB arena spent re-canonicalising an already-canonical tree.

**Rationale**: the arrays were the whole problem, and the pool is what the
arena exists for. Moving them there fixes the hazard at its source rather
than capping depth until the symptom goes away, keeps `kMaxOperands` at 64 so
no expression that worked before stops working, and converts an
unbounded-and-silent overrun into a bounded failure that returns `nullptr`.
The caps are then sized to the *measured* worst case rather than a round
number: the deepest-recursing CAS frame is now `integrate_rec` at 172 B, so
12 x 172 B + `evaluate_home`'s 580 B base keeps an operation near 2.6 KB,
inside the 4 KB with margin. Rejected: shrinking `kMaxOperands` to 24 (silently
degrades 25-64-term expressions and still leaves 2 KB at four levels), and a
depth cap alone (rejects working input, leaves the frames as a trap for the
next caller).

**Tradeoffs**: scratch costs ~1 KB of the 22.5 KB arena per nesting level,
bounded by the depth cap. Expressions nested past 12 levels are now refused
rather than attempted — no hand-entered expression comes close, and
`kMaxInputLen` (48) admits at most 7 of the worst-case shape anyway. The
`near_capacity()` abort is deliberately **not** applied to expand's binomial
path: that path is linear in n (capped at 20) with a known cost, and
`(x+1)^10` legitimately reaches ~76% of the arena, so an 80% abort there
would reject working input.

**Results**: `test_cas` 272 → **368 checks**, 0 failures; full host suite
green. Pico 1 bss 201,096 → **198,836** (−2,260). Largest recursive CAS frame
1,144 B → **172 B**. lint/format clean. The new `test_stress_edge_cases()`
immediately earned itself by catching a defect in the first cut of this very
change: `alloc_raw` bounded the node end against the arena end rather than
the scratch end, so nodes bumped through live scratch arrays and the pass
read back overwritten `Expr` pointers.

**Revisit when**: (a) a CAS pass is added that recurses deeper than
`integrate_rec` or carries a bigger frame — re-measure and re-derive the
parser cap, the arithmetic is in `parser.cpp`'s comment; (b) the arena moves
off `scratch::kCompute` or changes size, which shifts both the scratch budget
and the ~76% that `(x+1)^10` occupies; (c) **`PICO_USE_STACK_GUARDS` is
considered** — see the follow-up note below, deliberately left out of this
change.

**Follow-up left open (not done here)**: enabling `PICO_USE_STACK_GUARDS=1`
with `PICO_STACK_SIZE=4096` would put a trap exactly where core 0 starts
eating core 1's stack, turning this whole class of bug from silent corruption
into a hard fault. It is not bundled into Stage 5 because it is a
whole-firmware change, not a CAS one: this session proved at least one path
overran silently, and there may be others (graph rendering, matrix ops, and
Phase 6's MicroPython heap) that currently work *because* nothing traps.
It deserves its own soak on both boards rather than riding along with a
phase close.

---

## D44: Exact-form follow-ups — Alt+Enter decimal escape, exact trig at special angles, and non-REAL number modes

**Date**: 2026-08-03
**Status**: Accepted (Phase 5 Stage 4 follow-up, same day as D43)
**Context**: The first Pico 2 flash of D43's exact-form display raised three gaps
in immediate use. (1) `>dec` was the only way to see a decimal, which means
retyping the whole expression with a suffix — clumsy for the common "yes I know
it's $\sqrt{2}$, what's the number" case. (2) `sin(pi/3)` showed `0.8660254038`, not
`√3/2` — exact trig at special angles is the single most expected case of this
feature and it was missing. (3) Exact forms were REAL-mode only, a scoping
decision D43 recorded as a v1 limitation with no technical reason behind it.
**Decision**:

1. **Alt+Enter is the decimal escape.** With an expression entered it
   evaluates with the exact-form probe suppressed, identically to a trailing
   `>dec`. With the input line empty and the newest history result being an
   exact form, it re-runs *that* expression as a decimal, so an amber
   $\sqrt{2}$ can be turned into `1.414213562` without retyping. Commands
   (`cls`, `help`, ...) are unaffected. The `#HOME` and a new `#EXACT FORMS`
   block in the on-device HELP KEYS/SYNTAX tabs document it.
2. **Exact trig at special angles.** `sin`/`cos`/`tan` of a rational multiple of
   $\pi$ with denominator in $\{1,2,3,4,6\}$ fold to their exact values through a
   24-entry table indexed in twelfths of $\pi$ (one table covers both the $\pi/6$ and
   $\pi/4$ families; `cos(x) = sin(x + pi/2)` is an index shift, so only sine and
   tangent tables are stored). **Angle-mode aware**: in DEGREE mode the argument
   is read as degrees, so `sin(60)` folds exactly as `sin(pi/3)` does in RADIAN.
   `math::frac::pi_multiple` does the recognition.
3. **Non-REAL number modes get exact forms** for real-valued results. The probe
   moved into a shared `apply_exact_form` helper called from both the REAL and
   the complex dispatch branches. Genuinely complex values stay decimal.
4. **"Interesting" now compares formatted strings, not doubles.** A bare integer
   is still normally not upgraded, but it *is* when the numeric path would
   display something else.
**Rationale**: The decimal escape was first bound to Shift+Enter, on the
reasoning that `shift_held` rides on every `kEnter` event. **On hardware it does
not fire**: the diag screen showed the chord arriving as key code 59 (`kInsert`)
rather than 52 (`kEnter`). The STM32 *translates* Shift chords into their own
scan codes — Shift+Enter to 0xD1, the same family as Shift+F1..F4 to F6..F9 —
instead of reporting base-key plus modifier, which is the same underlying
behavior as the D12 arrow-swallowing seen from a different angle. Binding
`kInsert` would have worked but squats on a real key with its own meaning, so
the shortcut moved to **Alt+Enter**: Alt passes its flag through intact, and
Alt+UP/DOWN already scrolls the history view, so the modifier is established on
this screen. Reusing the existing `to_dec` plumbing made it a one-parameter
change rather than a new display path. For trig, the twelfths
indexing is what keeps this a table lookup instead of a case analysis: every
exact angle in both families is an integer number of $\pi/12$, so reduction is one
modulo. Handling DEGREE mode by reinterpreting the argument (rather than
declining to fold) matters because a calculator in DEGREE mode is where a user
most naturally types `sin(60)`. Point 4 is what lets `sin(pi)` show `0` instead
of `1.224646799e-16` and `cos(pi/2)` show `0` instead of `6.123233996e-17` —
float noise the numeric path cannot avoid and the exact path knows the answer to
— while keeping `tan(pi/4)` out of the amber path, since its
`0.9999999999999999` already formats as `1`. Comparing doubles would have caught
`tan(pi/4)` too; comparing `format_number` output is the precise test because
the display is what the gate is actually about.
**Tradeoffs**: The trig table is +5.3 KB flash (bss unchanged at 201,096). Only
sin/cos/tan — the inverse functions (`asin(1/2)` → `π/6`) are not folded, and
neither are hyperbolic or `atan2`. In DEGREE mode the argument must be an
integer number of degrees, so `sin(22.5)` does not fold even though `sin(pi/8)`
is expressible. Alt+Enter on an empty line only acts when the newest result is
an exact form; on a plain decimal result it does nothing (deliberate — silently
re-evaluating an arbitrary past entry would be surprising). The complex-mode
extension means RECT/POLAR now shows amber results where it showed decimals,
a visible change in those modes.
**Revisit when**: Inverse-trig exact values are wanted (the table is already the
right shape to invert); or DEGREE-mode half-degree angles turn up in real use;
or Insert acquires a real binding and the two want reconciling. The
Shift-chord translation behavior is now recorded in `platform/keyboard.hpp`
next to the D12 arrow note, so the next binding does not repeat this.

## D43: Phase 5 Stage 4 exact-form display — always-on, gated by an integers-only input rule plus a numeric-agreement check

**Date**: 2026-08-03
**Status**: Accepted (Phase 5 Stage 4, tasks 4D.23 / 4D.24). Resolves open questions P5-5 and P5-6.
**Context**: `phase5-spec.md` §10.1 wanted home-screen results with a clean closed
form to display that form instead of a truncated decimal (`sqrt(2)` → `√2`,
`sqrt(8)` → `2√2`, `pi*2` → `2π`, `1/3` → `1/3`). Two questions were left open:
whether recognition is always-on or a MODE toggle (P5-5), and whether `pi` gets
the treatment alongside `sqrt` (P5-6). Both were answered "always-on, yes to pi",
which makes the feature touch *every* plain scalar result on the home screen —
so the real design work is bounding what it may change.
**Decision**: Always-on, no MODE row entry; `pi` included. `>dec` is the per-result
opt-out (it already existed and previously did nothing beyond stripping itself).
Recognition lives in a new `src/math/cas/exact.cpp`, **not** in `simplify()`, and
runs as a side-effect-free probe after the numeric result is committed, mirroring
the D30 `complexexpr` pattern. Five gates decide whether the decimal is replaced:

1. The numeric result must exist, be finite, and not be a store (`5->a`).
2. Every numeric literal in the *parsed* input must be an integer.
3. No variables may appear anywhere in the parsed tree.
4. The simplified tree must match a whitelist grammar — rational coefficients,
   `sqrt` of a square-free integer, `pi` — and be "interesting" (a bare integer
   is not upgraded).
5. The recognized form must agree with the numeric result to $10^{-9}$ relative.

Display goes through the existing D42 path (serialize → `render::build_layout`,
amber `kSymbolic`). Two layout-builder changes give the handwritten look the
spec's acceptance text asks for: a single-atom radicand drops its parens (`√2`,
not `√(2)`), and a coefficient before a radical or a symbol glyph multiplies
implicitly (`2√2`, `2π`, not `2*√(2)` / `2*π`).
**Rationale**: Gate 2 is the one that makes "always-on" safe. Without it, `2.5`
would display as `5/2` and `0.1+0.2` as `3/10` — technically the nearest small
rational, but a change to results the user never asked to see reinterpreted.
"The user typed only integers" is a clean, explainable proxy for "an exact answer
was meant", and it also rejects the decimals that `convert()`/`solve()`
substitution splices into the expression buffer. Gate 3 is not optional: the CAS
parser has no `ans` or `e`, so `ans` parses as `a*n*s` and `e` as a variable while
the numeric engine gives both real values — a silent-wrong-answer generator, not
just a missed opportunity. Gate 5 makes the whole class of CAS-vs-`tinyexpr`
parser divergences (implicit multiplication, unary-minus binding, DEG-mode trig)
unable to alter a displayed answer, by construction. Keeping surd extraction out
of `simplify()` matters because `simplify()` runs inside `integrate()`, `solve()`,
`factor()` and the derivative fixed-point loops; rewriting `POW(NUM, 1/2)` there
would change node shape mid-loop for passes that pattern-match on `POW` (§13
Risk 1) for zero Stage-4 benefit. The implementation works in `POW(u, 1/2)` space
rather than `FUNC sqrt(u)` space so the existing simplifier does the factor
collection: `sqrt(2)*sqrt(2)` collapses to `2` and `1/sqrt(2)` becomes
`POW(2,-1/2)`, making denominator- and radicand-rationalization one code path.
**Tradeoffs**: `1/3` now displays as an amber stacked fraction where it used to
show `0.3333333333`, and `pi` displays as `π` — a visible change to
long-standing behavior, deliberate but worth watching on device. `>frac` results
stay white flat text, so `1/3` and `1/3>frac` look different despite meaning the
same thing. Expressions naming a variable or `Ans` never get an exact form
(gate 3), so `5->a` then `a/3` stays decimal. Non-REAL number modes get no exact
forms at all in v1 — the `force_complex` branch is not wired, a ~6-line
follow-up. The grammar is a whitelist, so `pi^2`, `sqrt(pi)`, `2^(1/3)` and
`sqrt(sqrt(2))` all fall back to decimal; each extension is a separate decision.
Radicands are capped at $10^6$ (the trial-division factorizer runs to $d = 1000$,
~0.5 ms worst case on the M0+) and denominators at 10000, matching
`serialize.cpp`. The layout change also alters how a *typed* `2*pi` renders on
the input line, which required updating an existing `test_layout` assertion.
**Revisit when**: The on-device pass judges the `1/3`-as-fraction and `pi`-as-`π`
changes too intrusive (the escape hatch is to require a `sqrt`/`pi` flag rather
than any flag, dropping bare rationals back to decimal); or a MODE toggle is
wanted after all; or non-REAL modes need exact forms; or the whitelist grammar
starts rejecting forms users actually hit.

## D42: Phase 5 CAS result rendering — reuse `render::build_layout` on the serialized string instead of a dedicated `expr_to_layout` tree-walker

**Date**: 2026-08-02
**Status**: Accepted (Phase 5 Stage 3, tasks 4D.4 / 4D.21)
**Context**: Spec task 4D.4 called for `expr_to_layout` — a function that walks a
CAS `Expr` tree directly into `render::LayoutNode` for 2D typeset display of
symbolic results. The plan already hedged this ("or fold `expr_to_layout` into
serialize"). The existing numeric layout builder, `render::build_layout`, is a
recursive-descent typesetter over calculator-expression *strings* that already
produces `kFraction`/`kSuperscript`/`kParen`/`kText` nodes with `√`/`π` glyph
substitution and function-call shaping — everything a CAS-result renderer needs.
**Decision**: CAS results are serialized to an infix string with
`math::cas::expr_to_string` and rendered through `render::build_layout`; no
separate `Expr`-tree layout walker is written. The home screen stores the
serialized result in the history `Entry` (kind `kSymbolic`) and typesets it via
`build_layout` in the accent color, reusing the same path already used for the
input-expression line.
**Rationale**: A tree-walker would duplicate all of build_layout's fraction/
superscript/paren/precedence logic for *identical* visual output — the one case
where a tree-walker could win (a big radical spanning its argument) is
explicitly KIV (`√` stays the inline `kSqrtGlyph`). Serialize→build_layout reuses
a tested, in-firmware path, adds no duplicate layout code or test surface, and
sidesteps the render pool's single-tree-at-a-time constraint (results are held
as strings, not live trees, so they survive `pool_reset` between redraws). The
Expr→string→Node round-trip cost is trivial at Enter-rate.
**Tradeoffs**: Reloaded history results (from `history.txt`) come back as plain
text (kind `kPlain`), not re-typeset in the accent color — acceptable, and it
mirrors how complex/MatAns results already reload as plain strings. Results
longer than the 48-char `Entry.result` truncate on the scrollback (the newest
result keeps its full 128-char form for typesetting).
**Revisit when**: A big-radical (`√` spanning the radicand) or subscript node type
is added to the layout back end, or expression-valued variables (idea F/H) need
a live-tree renderer.

## D41: Phase 5 CAS ExprPool placement — SRAM raw-pointer arena over the shared scratch kCompute region (rejects the spec's PSRAM plan)

**Date**: 2026-08-02
**Status**: Accepted (Phase 5 Stage 0, tasks 4D.1–4D.3)
**Context**: `phase5-spec.md` §3 sketched the CAS node pool ("ExprPool") living in
PSRAM on Pico 1 (64 KB) / SRAM on Pico 2 (128 KB), via `config::kCasPoolSize`,
but §3 itself flagged "re-verify this pool's SRAM-vs-PSRAM placement against
actual headroom before implementation starts." Stage 0 needed the concrete
representation decided before building the tree/parser on top of it.
**Decision**:
1. **The pool is SRAM with raw `Expr*` child/next pointers** (`src/math/cas/expr.{hpp,cpp}`),
   a bump allocator modeled on `render::pool.hpp` (`alloc()`/`reset()`, no
   per-node free, bulk-reclaim per top-level op). `alloc()` uses `std::align`
   over the region and returns `nullptr` when full (the spec §13 Risk-2
   abort-above-capacity path).
2. **PSRAM-backing is rejected.** `platform::Psram` is offset-addressed, not
   memory-mapped (`src/platform/psram.hpp`) — access is `read()/write()` by
   offset. A CAS engine traverses and rewrites nodes constantly; raw-pointer
   trees can't live in PSRAM, and a read/write per node access would be
   pathologically slow. The spec's PSRAM idea does not survive that constraint.
3. **The pool overlays the shared math scratch kCompute region**
   (`math::scratch::compute_region()`, `kComputeBytes = 22528`) rather than
   allocating a dedicated buffer — **zero new bss**. kCompute's existing owners
   (list_expr | stats | infer | matops) are never active during a home-screen
   CAS op, so CAS borrows the whole region; `cas` is added to the owner
   contract in `scratch.hpp`. A CAS op must not re-enter those owners while it
   holds the arena (it doesn't in v1).
4. **`config::kCasPoolSize` is retired** (was unused; superseded by the
   kComputeBytes bound). ~22.5 KB / ~32 B per node ≈ ~700 nodes on device —
   ample for the spec's acceptance sizes; pathological inputs hit the Risk-2
   abort.
**Rationale**: keeps Pico 1's ~68 KB SRAM headroom fully intact (the standing
watch item) while giving the CAS a fast, pointer-native working set; reuses an
already-proven arena rather than inventing a handle/index indirection just to
reach PSRAM that would be far slower and more complex.
**Tradeoffs**: the CAS working set is capped at ~22.5 KB (no PSRAM spill) — a
very large symbolic expansion aborts rather than growing; the kCompute
owner-guard remains convention-only (a debug guard is still the recommended
follow-up from the pre-Phase-5 review). Deviates from the letter of
phase5-spec §3, which is left as-is (per AGENTS.md: specs aren't edited casually;
the as-built reconciliation lives here).
**Revisit when**: a real CAS input overruns ~700 nodes on device (add PSRAM
spill via a handle-based overflow tier, or grow the region); or the shared-arena
coupling causes a re-entrancy bug (move CAS to its own region / add the debug
owner-guard).

## D40: Phase 4D close — F sequenced after Phase 5 CAS, idea H deferred again

**Date**: 2026-08-02
**Status**: Accepted
**Context**: Phase 4D's three-item close checklist (`next-session.md`) needed
resolving: the F-evaluator follow-on check from D37, a revisit of idea H
(polymorphic variables), and the ti-parity.md/README status flip. D37's F
trigger ("2+ of B-E ship and duplication becomes visible") has now fired —
idea B (complex variables/Ans, 4D.15), C (complex lists, 4D.24), D (complex
matrices, 4D.25), E (vector ops, 4D.22 plus the list↔matrix bridge half
4D.12), and G (eigenvectors, 4D.23) have all shipped and are HW-verified
within Phase 4D (worklog's 2026-07-26/27 batch table).
**Decision**:
1. **F (unified evaluator): still committed, now explicitly sequenced after
   Phase 5 (CAS).** The forward order is: pre-Phase-5 code-review + size-
   optimization pass → Phase 5 (CAS, D32/D33) → F.
2. **Idea H (polymorphic variables): deferred again, stays unscheduled.**
   TI's three separate namespaces (`A`-`Z` scalars, `[A]`-`[J]` matrices,
   `l1`-`l6`/named lists) remain as-is. H is revisited only if real usage
   demands it, re-checkpointing after F rather than on any fixed date.
**Rationale**: Rewriting the evaluator (F) immediately before CAS risks
churning code that Phase 5 is about to build on top of; CAS may itself add
a fourth evaluator (symbolic expressions) that F would then need to unify
alongside the existing three, so doing F once CAS's shape is known avoids a
second unification pass later. H is a ~100+ hr effort needing its own design
pass (full scope: `design-departures-matrix-complex.md` §H) and Phase 5 CAS
is the actual planned next milestone — better to spend the design-thinking
budget there first.
**Tradeoffs**: The evaluator duplication F would resolve (engine/
complexexpr/matexpr/listexpr near-parallel logic) persists through all of
Phase 5. Idea H's convenience (one polymorphic variable slot instead of
three namespaces) stays unavailable; users must keep track of which
namespace a value lives in.
**Revisit when**: Phase 5 (CAS) ships — that's F's actual scheduling
trigger now, and the point to check whether CAS added a fourth evaluator
worth folding into the same F pass; H's own revisit trigger is unchanged
from its original framing — real usage demand, checked again after F lands.
**This closes Phase 4D's three-item checklist. Phase 4D is now declared
CLOSED** — see worklog's 2026-08-02 "Phase 4D CLOSED" entry and the same-day
`ti-parity.md`/README updates. Cross-references: D37 (F trigger + scoping),
`design-departures-matrix-complex.md` §H (idea H's full scope).

## D39: MatAns persists across a power cycle — reverses the D38/"by-design" stance

**Date**: 2026-08-02
**Status**: Accepted; implemented and HW-verified same day (Pico 2, `e5f2a10-dev`)
**Context**: Earlier the same day (`c158139`), MatAns not surviving a power
cycle was reclassified from "bug" to "by-design" — `mat_ans()` was a
transient global (`g_mresult`, `mat_expr.cpp:27`) never written to SD, only
the named `[A]..[J]` matrices persisted via `matrices_persist.cpp`. The
developer then decided that stance was wrong: MatAns should persist like the
named matrices do, for the same reason a scalar `ans` and the named
matrices already do — the surprise is in it *not* surviving, not in it
surviving.
**Decision**: MatAns now persists to its own file, `/picocalc/matans.dat`,
using the same PCM2 header/element format as `[A]..[J]`. The single-matrix
save/load logic in `matrices_persist.cpp` was refactored from
index-specific `save_matrix`/`load_matrix` into path-based
`save_matrix_file`/`load_matrix_file` (declared in `matrix.hpp`), so
`MatrixStore` and MatAns share one implementation instead of duplicating
the file format. `math::matexpr::save_ans`/`load_ans` (declared in
`mat_expr.hpp`, defined in the firmware-only `matrices_persist.cpp` so the
host build stays storage-free) wrap that shared code: `save_ans` is called
from `HomeScreen::evaluate_input` after any matrix-result commit;
`load_ans` runs at boot in `main.cpp` alongside the named-matrix load, with
the same late-init retry for the D14 cold-boot PSRAM/SD rail-settle window.
A `g_ans_loaded` latch (mirroring `MatrixStore::loaded_`) stops a delayed
cold-boot retry from clobbering an in-session result.
**Rationale**: Parity with `[A]..[J]` and scalar `ans` — a calculator user
has no reason to expect the *last* matrix result to behave differently from
every other stored value across a reboot. Reusing the existing single-file
PCM2 save/load code (rather than writing a bespoke MatAns format) keeps the
persistence surface uniform and the diff small.
**Tradeoffs**: One more file on the SD card
(`/picocalc/matans.dat`); negligible SD/PSRAM cost, same shape as the
existing `matrixN.dat` files. No format/magic bump — old cards simply have
no `matans.dat` until the first matrix-result commit under this firmware,
so there's no reset transition to call out.
**Revisit when**: never expected — this closes the question raised by the
2026-07-27/2026-08-02 MatAns observations for good, absent a future
persistence-format redesign.

## D38: 4D implementation decisions — open questions resolved, batching fixed, two tasks closed as already-shipped

**Date**: 2026-07-26
**Status**: Accepted (planning decision; implementation starting)
**Context**: Session start for Phase 4D implementation. A planning pass over
`phase4-spec.md` §7/§8 plus a code exploration sweep (engine/storage, graph
subsystem, render/platform HAL) surfaced that two task rows were already
shipped, and the remaining open questions (P4-10, P4-12, P4-13, units UX,
APD depth, two scope adds from the 2026-07-22 device pass) needed answers
before work began. All were put to the developer with implications;
decisions below.
**Decision**:
1. **4D.16 and 4D.21 closed with zero work.** 4D.16 (xyLine + normal
   probability plots) already shipped in Phase 3D (Session 15, D27) — all
   five `StatPlotType`s exist with renderers (`graph/graph_state.hpp`,
   `graph/stat_plot.cpp`); the spec row was written against an outdated
   assumption. 4D.21 (build-id diag label) shipped 2026-07-25 (`f444db9`).
2. **P4-12 resolved: full u/v/w + cross-reference in v1.** The seq
   evaluator iterates forward from `nMin` with memoization (recursion
   can't ride tinyexpr anyway), so all three sequences advance in lockstep
   and `v(n-1)`/`u(n-2)` cross-references are nearly free.
3. **P4-10 resolved: named user lists, full integration** (the bigger
   option). l1–l6 stay as fixed slots; named lists (letter-first, `≤5`
   chars, cap ~20) work everywhere a list token works — listexpr, stats/
   regressions, stat-plot configs, list editor — persisted one file per
   list plus a name directory. 4D.13 re-estimated 4 → ~15 hrs.
4. **P4-13 resolved: rref-nullspace of `(A−λI)`** per real eigenvalue,
   reusing shipped `matops::rref`; repeated/defective eigenvalues return
   an explicit "no unique eigenvector" error rather than guessing a basis.
5. **Units UX: typed `convert(value,"from","to")` only** — a pre-engine
   interceptor (tinyexpr has no string args), matching the project's
   typed-command precedent. A picker screen stays deferred.
6. **APD (4D.19) = soft-sleep v1**: inactivity timer in the main loop →
   backlight 0 (`±` DISPOFF), keep polling the STM32 for wake on any key. No
   deep sleep (core-1 display service + tinyusb + XIP-residency risk, per
   D10). Brightness/kbd-backlight + APD timeout persist in a new
   `/picocalc/settings.dat` with its own magic (`PCS1`) — device settings
   deliberately decoupled from GraphState format bumps.
7. **Two scope adds accepted** (both nest inside existing 4D tasks, so
   Risk 8's scope line holds): home-screen `MatAns` token (into 4D.14) and
   fnInt shading in the curve's palette color, darkened or hatched — no
   true alpha on RGB565 (into 4D.11).
8. **Sequencing: risk-first batches**, one per session: complex
   Variables/Ans + complex lists (4D.15+24) → complex matrices (4D.25) →
   sequence graphing (4D.6-8, carries the single PCG5→PCG6 bump including
   Batch-4's shade-config fields) → zoom/shading (4D.9-11) → data/catalog
   glue (4D.12/14/17/18/22) → named lists (4D.13) → display/formatting
   (4D.1-5) → eigenvectors (4D.23) → device polish (4D.19-20, needs board).
**Rationale**: Risk-first puts the cross-cutting storage work (complex
variables/lists/matrices, ~46 hrs) at the start of the phase where
re-planning room exists; small contained items (ENG, ▶Frac, glyphs) make
good session-filler later. Full u/v/w and full named-list integration were
chosen over thinner v1s because both thin variants ship visibly
half-integrated features (coupled sequences are the textbook use;
compute-but-not-edit named lists feels broken on device).
**Tradeoffs**: 4D subtotal ≈ 165 hrs (4D.13 grew ~11 hrs; 4D.16/21 removed
~7; two scope adds ~3). Complex lists/matrices still always pay the PSRAM
tier (D37, unchanged). Deep sleep and a units picker screen stay unshipped.
**Revisit when**: any batch's implementation contradicts a resolution
(e.g. rref tolerance proves inadequate for clustered eigenvalues —
fall back to inverse iteration per P4-13's alternative); APD soft-sleep
power draw disappoints and deep sleep gets its own scoping.

## D37: Close out the matrix/complex design departures (C, D, F) — all folded into 4D

**Date**: 2026-07-24
**Status**: Accepted (scoping decision; not yet implemented)
**Context**: Immediately after D36 pulled E (vector ops) and G (eigenvectors)
forward into 4D, asked to work through the rest of
`design-departures-matrix-complex.md` (C: complex lists, D: complex
matrices, F: unified evaluator) and close those decisions entirely rather
than leave them gated on a post-4D scoping pass. Concrete numbers were
pulled from `src/math/array.hpp` first: `ArrayStore`'s SRAM slab pool is a
fixed `kSlabCount(28) * kSlabBytes(2048)` = 56 KB of bss already committed
to the real-only small-array tier; Pico 1 bss is ~197 KB of 264 KB as of
D35 (~67 KB headroom, shrinking as 4D lands). PSRAM regions, by contrast,
are bump-allocated on first use — zero bss cost.
**Decision**:
1. **P4-11 resolved: error, not silent truncation.** Any real-only
   consumer of a complex value — matexpr scalar subterms, listexpr
   reductions, the graphing/table hot path — errors rather than silently
   drops the imaginary part. Generalizes the rule from "complex
   variables" (the original P4-11 scope) to complex list/matrix elements
   too, now that C/D are in scope.
2. **C (complex lists): go**, as **4D.24**. Complex-valued lists route
   **exclusively through the PSRAM region tier**, never the 28-slab SRAM
   pool — zero bss growth, even for a 3-element complex list, at the
   cost of losing the SRAM fast path small real lists get. **v1 scope**:
   storage, display, elementwise ops (add/sub/scalar-mul), `sum`/`mean`
   (well-defined componentwise). `stdev`, regression, `sort` — anything
   depending on an ordering or a variance definition — error on complex
   input in v1, not silently promoted.
3. **D (complex matrices): go**, as **4D.25**, reusing 4D.24's
   PSRAM-only storage answer (C and D share a storage model, as the
   design-departures doc anticipated). **Full complex linear algebra in
   v1** (the more ambitious of two scoping options offered — chosen over
   "storage + elementwise only"): det (complex LU), inverse (complex
   Gauss-Jordan, magnitude-based pivoting), rref/ref/rank,
   augment/reshape/identity/power/transpose, and the solver's
   `solve_linear` path all generalize to `Complex`. **Explicitly out of
   scope**: eigenvalues/eigenvectors *of* a complex-valued matrix — a
   complex Hessenberg+QR core is a materially bigger algorithmic lift
   than generalizing arithmetic to `Complex`, and distinct from 4C's
   existing feature (complex eigenvalues *from a real* matrix, D30,
   untouched here). `eigen_core` keeps its real-input assumption;
   4D.23's eigenvectors (idea G) stay real-input-only for the same
   reason.
4. **F (unified evaluator): committed as a real follow-on after 4D
   ships**, not indefinite parking. With B/C/D/E/G all landing in 4D,
   F's own trigger ("2+ of B-E ship and duplication becomes visible")
   is expected to fire once 4D closes — treated as the de facto next
   architecture pass, though not yet given its own phase/week slot.
**Rationale**: PSRAM-only routing sidesteps the SRAM feasibility risk the
design-departures doc flagged entirely, rather than requiring a
speculative bss study before committing — the numbers make the tradeoff
(always pay PSRAM access for complex arrays) knowable up front. Splitting
C/D's v1 scope down to "well-defined operations only" (elementwise,
sum/mean; full linear algebra for matrices but not complex-matrix
eigendecomposition) keeps each task honestly estimated instead of
open-ended. F stays sequenced after 4D because unifying three evaluators
needs real shipped code with real duplication to refactor against, not a
parallel speculative rewrite.
**Tradeoffs**: 4D's subtotal grows ~124 → ~160 hrs (4D.24 ~14 hrs, 4D.25
~22 hrs); Phase 4 total ~259 → ~295 hrs. Complex lists/matrices always
pay the PSRAM tier cost, never the SRAM fast path. Complex-matrix
eigendecomposition remains an open gap after 4D ships — a future item if
ever wanted, not covered by 4D.23 (real-only) or 4D.25 (explicitly
excludes it).
**Revisit when**: 4D.24/4D.25 are implemented and the actual PSRAM-tier
access cost is measured on hardware (informs whether "always PSRAM, even
for 3 elements" needs a small-size exception later); complex-matrix
eigendecomposition gets requested (separate scoping, bigger than 4D.25);
F's trigger condition is checked once 4D actually closes.

## D36: Pull vector ops + eigenvectors into 4D from soak-feedback session

**Date**: 2026-07-24
**Status**: Accepted (scoping decision; not yet implemented)
**Context**: A soak/discussion session after hands-on use of the current
build (both boards) surfaced feedback that lists and matrices feel "walled
off" from each other, wanting vector ops (`dot`/`cross`/norms) usable on
lists/narrow matrices, and asked whether an eigenvector function exists (it
doesn't — 4A/4C only ever shipped eigen*values*). This overlaps directly
with `design-departures-matrix-complex.md` idea E (vector ops — the
list↔matrix bridge half of E already shipped as 4D.12; the vector-ops half
never made it into 4D's task list) and raises a new idea, G (eigenvectors),
not in the original A-F list at all. `next-session.md`'s existing plan was
to scope E's leftover half (and C/D) in a dedicated pass *after* 4D ships.
**Decision**: Pull E's vector-ops half and the new eigenvectors idea (G)
forward into 4D now, rather than waiting for the post-4D scoping pass — as
**4D.22** (`dot`/`cross`/`norm` on vectors, plus matrix Frobenius `norm`)
and **4D.23** (matrix eigenvectors, real-only for v1, mirroring D28's
real-only eigenvalues precedent before D30 added the complex spectrum).
Added open question **P4-13** (`phase4-spec.md` §11) for 4D.23's algorithm
choice (nullspace of `A - λI` via existing `rref` vs. inverse iteration)
and repeated/defective-eigenvalue handling. C/D (complex lists/matrices)
and F (unified evaluator) are unaffected — still deferred to the post-4D
pass per their own gating reasons (Pico 1 memory feasibility; "wait for
duplication pain").
**Rationale**: E was already assessed cheap and storage-model-free in the
design-departures doc ("could land whenever, including opportunistically
inside another matrix-touching session") — no reason to hold it for a
separate pass. G is bigger (a real numeric-methods addition, not a thin
wrapper) but is scoped now, with its algorithmic uncertainty captured as
P4-13 rather than guessed at, so 4D's estimate stays honest.
**Tradeoffs**: 4D's subtotal grows ~109 → ~124 hrs (Phase 4 total ~244 →
~259 hrs). 4D.23 is real-only in v1 — complex eigenvectors (matching
`eigenvalues_complex()`'s existing complex spectrum) are not covered and
would need their own follow-up.
**Revisit when**: 4D.23 is implemented and P4-13 gets resolved against
real code, not guessed; or if complex eigenvectors get requested (separate
scoping, likely bigger than 4D.23 itself).

## D35: Pico 1 perf fixes — bucketed stat-plot point cache, list-editor dirty-band narrowing, one-file-per-list/matrix persistence

**Date**: 2026-07-22
**Status**: Accepted
**Context**: 3D.14 and the Phase 4A-4C Pico 1 pass (same day) found two non-blocking perf findings: a 5000-point scatter plot and the list editor both felt sluggish on the Pico 1. Root-cause investigation (no hardware needed, code-read only) found three distinct causes, all stemming from code that was correct on the Pico 2 full-framebuffer path but paid a hidden multiplier on Pico 1's strip renderer or on every single-value commit: (1) `draw_stat_plots()` streamed a plot's *entire* list from its Array (PSRAM-tier above ~256 elements, D21) on every `render()` call, and `render()` runs once per `config::kStripHeight`-line strip (~20x/frame) on Pico 1 vs. once for the whole screen on Pico 2 (§8); (2) the list editor's `invalidate_grid()` marked all 13 visible rows dirty on every cursor move or single-cell commit, even though only 1-2 rows' highlight actually changed; (3) `ListStore::save()`/`MatrixStore::save()` re-serialized *all six lists* / *all ten matrices'* full contents to SD on every single commit, regardless of which one was actually edited — an I/O cost proportional to total stored data, not the edit size, which turned out to be the dominant cost behind "large lists feel sluggish to enter values into" (the user's own diagnosis, confirmed by code read).
**Decision**:
1. **Bucketed pixel-space point cache for stat plots** (`src/graph/stat_plot.cpp`): `recompute_stat_plots(vp)` now takes the viewport (safe — `GraphScreen::recompute()` already holds one, and `dirty_` guarantees a single recompute per actual data/window change even though `render()`/strip calls happen many times after it) and streams each scatter/xy-line/normprob list *once* into a capped, decimated `PointCache` (`kMaxCachedPoints = 800` int16 px/py pairs — the screen is only `platform::kScreenW` px wide, so a few hundred points already exceeds what's visually distinguishable; decimation takes every stride-th point, preserving order). Scatter and normprob (dots only, order-independent) additionally get counting-sorted into `kStripBuckets` (`= screen_height / config::kStripHeight`, 20) bands, so `render()` only ever visits the bucket(s) overlapping `fb.clip_y0()/clip_y1()` — on Pico 2 that's one range spanning the whole screen (trivially all buckets, same total cost as before); on Pico 1 it's the 1-2 buckets under the current strip. xy-line keeps insertion order (segments depend on it) and just iterates the small capped cache every strip — cheaper than the old PSRAM re-stream even without bucketing. Box-plot outliers got a simpler version of the same idea: since all of a slot's outlier marks share one fixed `cy` row, the streamed fence-scan is skipped outright unless `cy` falls in the current strip's clip range (~19/20 strips skip it entirely now). Pico 1 bss cost: ~8.4 KB (800 x 2 x 2 bytes x 3 slots + shared sort scratch), comfortably inside the ~76 KB headroom watched since D28.
2. **List-editor dirty-band narrowing** (`src/apps/list_editor.cpp`): the screen already used the D13 dirty-band mechanism (`track_dirty()`/`invalidate()`) but only ever invalidated the *whole* 13-row grid. Added `invalidate_row(int)` (one row's band) and `invalidate_header()` (the "l1:N" count band); `kUp`/`kDown` and `commit_edit()` now invalidate just the old+new selected row (plus the header band on a commit, since appending changes the count) when the visible window didn't scroll, falling back to the full `invalidate_grid()` when it did (or for delete/sort/clear, which genuinely touch every row). No render() logic changed — the framebuffer's existing clip machinery already only touches pixels inside whatever band gets invalidated.
3. **One file per list / matrix** (`src/math/lists_persist.cpp`, `src/math/matrices_persist.cpp`): replaced the single concatenated `lists.dat`/`matrices.dat` (header + all six/ten bodies back to back) with `/picocalc/list1.dat`..`list6.dat` and `/picocalc/matrix1.dat`..`matrix10.dat`, magic bumped (PCL1→PCL2, PCM1→PCM2 — old images simply aren't read under the new paths, same "old files ignored, not deleted" precedent as prior format bumps). `ListStore::save`/`MatrixStore::save` now take the index that changed; every call site (`list_editor.cpp`, `matrix_editor.cpp`, `home_screen.cpp`'s matexpr/listexpr store paths) already only ever mutates one list or matrix per operation (a single `->lk`/`->[X]` store target, or one editor slot — verified by reading every call site, not assumed), so this is always the right granularity — there is no "save everything" entry point because nothing needs one. `load()` still reads all six/ten and keeps the old all-or-nothing-per-item contract (false while any item still needs PSRAM, D14), but now tracks a per-item `loaded_[]` latch so a pending retry never re-reads (and clobbers an in-session edit to) an item that already succeeded — a real behavior improvement the old single-file design couldn't express, not just a side effect.
**Rationale**: all three fixes target "the same code path pays a hidden multiplier under strip rendering or full-store persistence" rather than reducing algorithmic work in the abstract; each was verified against the actual code (not guessed) before being written, and each was flashed to the Pico 1 and confirmed by the developer before moving to the next. The persistence fix in particular was *found*, not assigned — the original 3D.14 report was rendering-shaped ("scatter plot slow"), but the developer's own retest of "list editor feels slow" during the dirty-band fix's interview pointed at data entry specifically, which led to reading `ListStore::save()` and finding the real bottleneck was I/O, not rendering, and by a wide margin.
**Tradeoffs**: `kMaxCachedPoints = 800` means very dense scatters (checked with 5000 points) are visually decimated rather than literally rendering every point — accepted as a non-issue at 320px screen width, confirmed by the developer ("looks right") rather than assumed. The per-file persistence change is a real format break (old lists.dat/matrices.dat images go dark) — acceptable and precedented, but means any lists/matrices saved before this session were lost on first boot under the new firmware (confirmed expected by the developer during the interview, not a surprise).
**Revisit when**: `kMaxCachedPoints` feels visually sparse on real dense data (raise the cap, watch Pico 1 bss); a future feature needs to mutate more than one list/matrix in a single operation (would need a real "save several indices" path, not assumed to exist today); Pico 2's own perf for these same paths gets profiled (still outstanding, see `next-session.md`) — the fixes here are Pico-1-motivated but board-generic, so Pico 2 should already benefit, just unverified.

## D34: SD-loadable apps — Python apps and `uf2loader`-based compiled apps both accepted into Phase 6; only in-process dynamic loading deferred

**Date**: 2026-07-21
**Status**: Accepted (same stocktaking session as D32/D33; a follow-on to
phase6-spec.md §9's original "SD-card app loading" candidate, refined
twice more within the same session before landing here)
**Context**: Asked to consider the complexity of letting 6A's app
framework load apps from the SD card and spec it as a Phase 6+ stretch
goal. Three passes within one session:
1. First pass split this into "SD-discovered MicroPython apps"
   (tractable) and "dynamically loaded native apps" (a real
   embedded-systems undertaking — relocator, flash-write safety, ABI
   versioning, fault recovery; ~150–250+ hrs, not recommended).
2. A follow-up question — would scoping compiled apps to Pico 2 only
   reduce that — surfaced that RP2350's MPU genuinely improves the risk
   picture (catchable faults instead of silent corruption) but doesn't
   remove the relocator/ABI/flash-safety work, which is the bulk of the
   estimate. In discussing alternatives, the developer raised `uf2loader`
   and a "reboot into app" model, which turned out to already be scoped
   in this project's own pre-Phase-1 `feasibility.md` (§4.4) — missed on
   the first pass.
3. A further question — can the `uf2loader` reboot path present as a
   launcher menu item indistinguishable from a Python app, rather than a
   separate reboot-to-a-different-menu experience — worked out to be
   yes, via the firmware performing its own UF2-format flash write into
   a reserved app-boot region (reusing the well-specified UF2 block
   format's own robustness, not inventing a new one) rather than relying
   on any programmatic hook into `uf2loader`'s own UI. That's enough of a
   complexity/UX win to promote it out of "deferred future phase" and
   into Phase 6 as a stretch item.
**Decision**:
1. **SD-discovered Python apps are accepted into Phase 6 core scope**, as
   new sub-phase 6B section §4.5 (see
   [phase6-spec.md](../phases/phase6-spec.md) §4.5, tasks 6B.15/6B.16,
   ~12 hrs added to 6B's estimate, 61→73 hrs). A second, SD-scanned tier
   of `AppRegistry` entries, each launching a declared MicroPython script
   — no new execution model beyond what 6B already builds.
2. **Reboot-based compiled apps (`uf2loader`-based) are accepted into
   Phase 6 as a stretch item** — new §3.4 (under 6A, since it generalizes
   the launcher/registry rather than being MicroPython-specific), ~25–35
   hrs, explicitly gated on a feasibility spike (parse one real `.uf2`,
   flash it to a scratch region, reboot into it, confirm the
   untouched-bootloader recovery path actually recovers) before
   committing to the rest. Mechanism: the calculator firmware itself
   parses a selected app's `.uf2` off SD and writes it into a reserved
   app-boot flash region (reusing UF2's own well-specified, robust block
   format rather than a bespoke protocol), then resets — no dependency
   on `uf2loader` exposing a "boot straight into app X" API it doesn't
   document having. `uf2loader` (or a minimal in-firmware bootstrap)
   remains the always-untouched safety net if the self-flash step ever
   has a bug.
3. **True in-process dynamic loading — code running concurrently with
   the calculator firmware, no reboot — stays deferred to a genuinely
   separate future phase**, not Phase 6 in any form, stretch or
   otherwise. This is the one approach where the hardest problem (a
   homegrown relocator) is unavoidable regardless of any of the above.
   Estimate unchanged: 120–200 hrs if scoped Pico-2-only (RP2350's MPU
   turns silent corruption into a catchable fault, and removes the
   "no cheap dual-board answer" objection since Pico 1 was never going
   to be protected either way), 150–250+ hrs for both boards.
**Rationale**: the SD card was never going to be execute-in-place memory
under any approach — something always has to stage code into RAM or
on-chip flash before it runs. Once that's accepted, the real choice is
between inventing a bespoke write-safety-and-relocation stack (the
in-process approach) versus implementing a well-specified, already
field-tested transport format (UF2) for a *whole replacement firmware*
that never needs relocating because it's linked at a fixed address like
every other build in this project already is. The reboot-based approach
being expressible as an ordinary launcher menu item — once it became
clear the firmware could do its own UF2 write rather than needing
`uf2loader` to expose an API — removed the last reason to treat it as
"a separate, worse-UX thing" rather than a first-class stretch feature.
Reboot-based handoff also sidesteps the GPL "combined work" question
in-process linking would raise, the same way this project's own
NOTICE.md already reasons about separately-distributed vs. linked GPL
code.
**Tradeoffs**: §3.4 still needs a real, carefully tested flash-write
step — smaller and better-specified than the in-process approach's, but
not zero risk; the "safety net stays untouched" constraint is
non-negotiable, not an optimization. No state handoff (Ans/variables/
graph state) between the calculator and a launched app either way —
solvable later via the existing SD-persistence pattern
(`lists.dat`-style) if ever needed, not built now. Two real open
questions remain and are tracked as P6-5/P6-6 in phase6-spec.md §8
rather than assumed away: whether §3.4 depends on `uf2loader` being
installed or becomes self-sufficient, and where the calculator's own
`.uf2` comes from at "return" time.
**Revisit when**: 6B is actually implemented (verify §4.5's manifest
scan against real SD hardware timing); before implementing §3.4, run its
~4–8 hr feasibility spike first — parse+write+reboot one real `.uf2` and
confirm the recovery path actually recovers — rather than building on
top of an unverified assumption; if true in-process dynamic loading is
ever seriously considered, it still needs its own dedicated phase and a
standalone relocator feasibility spike before anything else.

---

## D33: Phase re-scoping — Phase 4 = pre-release GC milestone, Phase 6 = non-calculator functions with MicroPython as its first app

**Date**: 2026-07-21
**Status**: Accepted (same stocktaking session as D32; refines it)
**Context**: Immediately after D32 split CAS into Phase 5, the developer
gave a clearer target shape for the remaining phases: Phase 4 should
"roughly provide full GC functionality" as a pre-release milestone, Phase
5 is CAS, and Phase 6 should be "non-calculator functions... ideally with
sub phases that can be completed in any order," with MicroPython as a
candidate first sub-phase ("first base app"). This directly resolves
D32's own open item — MicroPython's phase slot — which D32 had explicitly
left undecided.
**Decision**:
1. **Phase 4 gains a new closing sub-phase, 4D: GC completeness**,
   reusing the `4D` label CAS vacated. Scope is every TI-83/84+ parity
   gap the [parity stocktake](../notes/ti-parity.md) found
   (excluding CAS-tier items) plus the two lowest-risk
   [design-departures](../notes/design-departures-matrix-complex.md)
   ideas (home-screen matrix literals, complex-valued storage). Full
   item list, task table, and rationale in
   [phase4-spec.md](../phases/phase4-spec.md) §7–§8. **Phase 4's
   completion is now the project's pre-release milestone** — the point
   at which the calculator is a complete, TI-83/84+-class graphing
   calculator independent of CAS or programmability.
2. **MicroPython moves out of Phase 4 entirely, into Phase 6** as
   sub-phase 6B, no longer an open question. Phase 6 gains a new
   sub-phase 6A (app framework: a launcher screen + static app-registry
   table) that 6B rides on as its first consumer, so a second
   non-calculator feature later has a landing spot instead of a bespoke
   integration. New file [phase6-spec.md](../phases/phase6-spec.md)
   replaces the MicroPython content that used to be phase4-spec.md §7
   (4E) verbatim, adapted to launch through 6A.
3. **Phase 6's sub-phases are explicitly designed to be order-independent**
   once 6A exists (6B, future 6C+ apps, and release engineering/docs-site
   work all become parallel-safe) — a structural difference from Phases
   1–5's strict week-by-week sequencing, matching the developer's
   "ideally... any order" framing.
4. **Phase ordering is now 4 → 5 → 6** (GC completeness → CAS → apps),
   confirmed explicitly rather than left implicit.
**Rationale**: "full GC functionality" as an explicit pre-release
milestone gives Phase 4 completion real meaning — closing 4A–4C without
closing the parity doc's remaining gaps would leave "Phase 4 done" quietly
meaning "mostly done." Splitting MicroPython into its own app-framework
sub-phase (rather than bolting it directly onto the screen manager, the
original 4E plan) costs a small amount of upfront scaffolding (6A, ~14
hrs) in exchange for not re-solving "how does a non-calculator feature
plug in" from scratch the next time one is wanted.
**Tradeoffs**: 4D is a "grab-bag" sub-phase with ~20 mostly-independent
small items rather than one coherent subsystem (flagged as its own risk —
phase4-spec.md Risk 8, scope creep) — it's a different shape of risk than
4A–4C's deep-but-narrow subsystems. 6A adds a small amount of
indirection (an app registry + launcher) that a single-app MicroPython
plan wouldn't have needed on its own; justified only if a second app
actually shows up later.
**Revisit when**: 4D's scope is being implemented and any single item
(especially APD/brightness persistence, flagged feasibility-unknown) turns
out infeasible — drop it back to the wishlist rather than forcing it.
6A's design should be revisited once a real second app (Phase 6 §9
candidates) is actually picked up, to check the launcher/registry still
fits rather than needing to grow.

---

## D32: CAS split into its own Phase 5; docs-site + design-departures plans (stocktaking session)

**Date**: 2026-07-21
**Status**: Accepted (documentation/reflection session — no code touched)
**Context**: A stock-taking session to assess feature parity against the
TI-83/84+ (and, for the unbuilt CAS, TI-Nspire CX II CAS), plan a public
docs site with TI-guidebook-style workbooks, and consider departures from
TI's design for matrix/vector/complex handling. Along the way, CAS's size
and risk relative to the rest of what was Phase 4 (originally sub-phase
4D, ~124 of Phase 4's ~320 estimated hours — already the largest and
riskiest sub-phase per phase4-spec.md's own §1) made a clean phase split
worth doing now rather than leaving it bundled.
**Decision**:
1. **CAS is now Phase 5**, split out of Phase 4 sub-phase 4D. New file
   [phase5-spec.md](../phases/phase5-spec.md) carries the content
   verbatim (former §6.1–6.9 → top-level §2–§10), plus a new intro tying
   it to the [TI parity stocktake](ti-parity.md) §8
   (TI-Nspire CAS comparison) and the [design-departures doc](design-departures-matrix-complex.md).
   `phase4-spec.md` §6 is now a one-paragraph pointer; its task
   breakdown, performance benchmarks, risks (1, 2, 5), and open
   questions (P4-1/2/3) moved to phase5-spec.md's own §11–§14 (task IDs
   and risk/question numbers kept as originally assigned — `4D.n`,
   `Risk 5`, `P4-n` → `P5-n` — rather than renumbered, to keep any
   existing cross-references from other notes still resolvable by search).
2. **The old "Phase 5" (app framework, polish, release) becomes Phase 6.**
   Still spec-pending, no content change — just the number.
3. ~~**MicroPython (sub-phase 4E) stays put, unrenumbered, for now.**~~
   **Superseded by D33** (same session): MicroPython moves to Phase 6 as
   sub-phase 6B. What follows here is kept for history: its final phase
   slot (stay in Phase 4, follow CAS, or get its own phase) was
   deliberately left open — see `next-session.md`. Renumbering it
   speculatively before that call was made would just have created more
   churn to undo later.
4. **Docs site**: no code/config created this session (by design — see
   [docs-site-plan.md](docs-site-plan.md)). Recommends MkDocs Material,
   hosted via GitHub Pages/Actions, TI-guidebook-shaped workbook
   chapters, public user docs kept separate from the existing
   developer/spec docs tree. Suggested home: Phase 6.
5. **Design departures** (complex-valued variables/lists/matrices,
   home-screen matrix literals, vector ops, list↔matrix bridge, and the
   larger idea of unifying `matexpr`/`complexexpr`/`listexpr` into one
   tagged-value evaluator) are recorded as **ideas, not decisions** — see
   [design-departures-matrix-complex.md](design-departures-matrix-complex.md).
   Nothing there is committed; each would need its own scoping pass and
   its own D-numbered decision if picked up.
**Rationale**: CAS was always going to dominate whichever phase held it
(§1's own effort table made that visible before this session); giving it
a dedicated phase makes the phase-completion signal ("Phase 4 done") mean
something again instead of hiding CAS's much larger remaining scope
behind an already-shipped 4A–4C. Keeping MicroPython's slot open rather
than guessing avoids a second renumbering pass later. Plans-not-code for
the docs site and departures matches the session's own framing (stock-
taking/reflection, not implementation).
**Tradeoffs**: two renumbered phases (5→6) mean any old notes/commit
messages saying "Phase 5" now mean the app-framework phase's predecessor
concept, not CAS — worth reading dates when in doubt. `phase4-spec.md`'s
task/risk/question IDs (`4D.n`, `Risk 5`, `P4-1..3`) now point across a
file boundary into phase5-spec.md rather than staying self-contained.
**Revisit when**: MicroPython's phase slot gets decided (renumber then,
not speculatively now); the docs-site plan gets picked up for real
(Phase 6, or opportunistically earlier); any design-departures idea is
actually scheduled into a phase (gets its own D-number at that point).

---

## D31: Real math glyphs + a swappable 8x16 main font — Terminus default (testdrive)

**Date**: 2026-07-21
**Status**: Accepted (font test-drive session; supersedes D30 item 6's ASCII `<` polar stand-in and D24's pi-only glyph)
**Context**: On-device 4C testdrive (docs/notes/testdrive-2026-07-20-observations.md) flagged the ASCII `<` polar separator and plain `i` as papercuts, and asked to try a real font. Widened into a full pass over ASCII stand-ins used for math symbols across the UI, plus a font comparison.
**Decision**:
1. **The 8x16 main font is now a build-time choice** — `-DPICOCALC_FONT=spleen|juliamono|iosevka|unifont|terminus`, **default `terminus`**. The 5x8 small font stays Spleen always. Every variant ships the **same 32..140 slot map**, so the glyphs below work identically regardless of font. Rasters regenerate via `scripts/gen-<name>.sh`; external fonts are OFL/dual-licensed and vendored under `drivers/{juliamono,iosevka,unifont,terminus}/` (README + license only — the TTF/hex/BDF sources are fetched on demand, not committed).
2. **High-slot glyph map (127..140)**, baked into every font: 127 `π`, 128 ∠, 129 `θ`, 130 `σ`, 131 Σ, 132 χ, 133 `μ`, 134 imaginary-unit `i`, 135 store-arrow ⇒ (U+21D2), 136 `λ`, 137 `≠` (U+2260), 138 … (U+2026), 139 ² (U+00B2), 140 `√` (U+221A). Sourced from Unifont for spleen/terminus/unifont (Unifont sits 2px low, lifted via `--hexshift`/`--shift 2`); JuliaMono/Iosevka use their own TTF glyphs. The imaginary `i` is Unifont's serif **U+2139** for spleen/terminus/unifont (a slanted hand-drawn one "looked horrible" on device); JuliaMono/Iosevka use math-italic **U+1D456**.
3. **Substitutions applied** (see worklog): `format_complex` polar `<`→∠ and `i`→glyph; MODE Number row `a+bi`/`r∠θ`; pretty-print (`render/layout_builder`) rewrites `pi`/`i`/`theta` and the `->` store op up front in a `preprocess_glyphs` pass (so glyphs reach the plain-text fallback too, e.g. `3+2i`), while `sqrt` stays a real function identifier whose **name** renders as `√` (inline `√(x)`; big radical over the argument is KIV); home-screen result store indicator `>`→⇒; truncation `...`→… (`format_list`, matrix/complex text, slot editor); graph-trace/table polar label `th`→`θ`; stats results `σx`/`σy`, `Σx`/`Σx²`/…/`Σxy`, `r²`; inference `!=`→`≠`, `mu`/`sigma`→`μ`/`σ`; distribution `mu`/`lambda`→`μ`/`λ`.
4. **Tooling**: `bdf_to_utft.py` gained `--extra` (hand-drawn glyphs), `--hexfont`/`--hexmap`/`--hexshift` (bake 8-wide Unifont glyphs into a BDF font). New `scripts/ttf_to_utft.py` (freetype raster, `requirements-dev.txt` pins `freetype-py`) and `scripts/hex_to_utft.py` (native Unifont .hex, `--shift`).
**On-device font comparison (user, 2026-07-21)**: **Terminus + glyphs = preferred look.** Unifont looks good too but needed the 2px lift (done). Spleen + glyphs is the best pick if a thicker font is wanted. **JuliaMono looks worst** on the PicoCalc; Iosevka is ok but a little unbalanced from the rastering. The rasterized fonts would likely look good with antialiasing, a higher-res display, or a desktop emulator — all currently unplanned (see wishlist).
**Rationale**: a slot-map shared across fonts keeps every substitution font-agnostic and lets the font be a pure build flag; doing pretty-print glyph substitution as a string pass reaches the fallback path (implicit-multiply expressions like `3+2i`) that per-atom substitution misses; `sqrt` must stay an identifier or `1/sqrt(2)` loses its call/fraction structure (ASan-caught regression).
**Tradeoffs**: five committed 8x16 headers + four vendored license dirs (kept as a real selector, user's call — easy re-comparison); rasterized fonts read worse than the bitmap fonts at 8px with no antialiasing; `√` is inline-only (no radical vinculum yet); the JuliaMono/Iosevka `i`/glyphs use their own TTF shapes, not Unifont's, so the arrow/`i` differ slightly between fonts.
**Revisit when**: antialiasing / a higher-res panel / a desktop emulator makes the rasterized fonts viable (wishlist); the big-radical `√` display is wanted; someone wants to prune the non-default fonts.

## D30: 4C complex numbers as-built — complexexpr scalar-span reuse, i reservation, kText eigenvalues (P4-9, P4-7)

**Date**: 2026-07-20
**Status**: Accepted (Session 18, sub-phase 4C; user decisions taken upfront)
**Context**: Phase 4C needed the two calls the spec left open (P4-9 default number mode; P4-7 complex matrix eigenvalues — user picked "add now" over the spec's own "likely defer" note) plus the usual as-built reconciliation: `Complex` can't flow through tinyexpr (double-only), so the home-screen path needed the same "second small evaluator" treatment 4A gave matrices.
**Decision**:
1. **P4-9: REAL is the default number mode** on first boot (TI parity), matching the existing DEG/FLOAT-style defaults. `NumberMode {kReal, kRectangular, kPolar}` (`math/types.hpp`) mirrors `AngleMode`'s storage pattern exactly (file-local global in `functions.cpp`, `GraphState` shadow field, MODE-screen row) — persisted GraphState bumps to **PCG5**.
2. **`i` is reserved globally**, not just inside complex mode — same tier as `e` (D11): unbound in the real engine's variable table (`build_lookup` skips it), blocked as a store target everywhere a single-letter target is validated (`Engine::evaluate`, `matexpr::parse_store_target`, `listexpr`'s `seq` var, `solve_expr`'s solve var), all with a pointed "i is reserved (imaginary unit)" message. Case-sensitive per D19.
3. **`math::complexexpr`** (`src/math/complex_expr.{hpp,cpp}`) is a recursive-descent evaluator over `Complex`, structurally mirroring `matexpr` (D28) but simpler — no tagged scalar/matrix `Value`, everything is `Complex`. It special-cases exactly two things: the identifier `i` (and the adjacent-literal `2i` shorthand) and the spec's complex-aware function set (sqrt/exp/ln/sin/cos/tan/asin/acos/atan/abs/arg/conj/real/imag). **Everything else — `pi`, `e`, `theta`, `ans`, bare variables, and the entire rest of the real catalog (`ncr`, `factorial`, `round`, the distributions, ...) — is handed to `eval_field` as an opaque real span**, the same scalar-subterm technique `matexpr::parse_scalar_span` uses. This means non-REAL number mode doesn't lose access to the real catalog as long as a given catalog call's own arguments don't need to be complex.
4. **`evaluate()` is side-effect-free** (no Ans/store writes) — a deliberate divergence from `matexpr`/`listexpr`'s self-applying convention. The home-screen dispatch (`HomeScreen::evaluate_input`) needed it as a **probe**: in plain REAL mode with no literal `i`, it still calls `complexexpr::evaluate()` once before the real engine, purely to upgrade a would-be `NaN` (e.g. `sqrt(-4)`) into "Non-real result" — without double-committing Ans/a store, since the probe's own result is simply discarded when it's real or fails to parse (the common case falls through to the unchanged, full-catalog real path). When the mode is non-REAL or `i` appears, `complexexpr` is authoritative and the dispatch applies its `Ans`/store effects itself, exactly once.
5. **Complex results can't be stored** (`5->a` works if real; `2i->a` errors "Complex results can't be stored") — `Variables::vars` stays `calc_t`-only; widening it is out of scope. `Ans` likewise stays real-only: a genuinely complex result updates neither `Ans` nor the stored variable, matching the `Array`/list precedent (D22 §5: "`Ans` stays scalar") rather than adding a parallel complex-Ans cache.
6. **`format_complex`** (`math/format.{hpp,cpp}`): rectangular ("3 + 2i", pure-real/pure-imag/unit-coefficient elision) and polar. **No angle glyph was baked** — the vendored Spleen BDF has no true U+2220 ANGLE codepoint (checked; nearest are angle *quotation marks*, wrong shape), so polar uses **ASCII `<`** (`"2<60"`), the common EE phasor-notation convention, e.g. `2∠60°` written `2<60`. A real glyph is a follow-up if this reads as a papercut on hardware.
7. **P4-7: matrix eigenvalues now return the full spectrum.** The Hessenberg+Wilkinson-QR core (D28) is factored into `eigen_core` (`math/matrix.cpp`), which fills `Complex` (never errors on a conjugate pair now — that's a legitimate spectrum entry). Two public wrappers: `eigenvalues(Array&)` — **unchanged behavior**, still errors "Complex eigenvalues" if any pair is complex, so existing real-only callers/tests are untouched — and the new `eigenvalues_complex(Complex*, int*)`. `mat_expr.cpp`'s `eigenvals([A])` calls the new one: an all-real spectrum is still `Kind::kList` (storable into l1..l6, unchanged); a spectrum with a conjugate pair is a new **`Kind::kText`** (`matexpr::Result` gained a `text` field) — a formatted, unstorable string like `{i,-i}` (always rectangular, independent of the global number mode — matrix results aren't tied to the home-screen a+bi/polar setting). Storing a complex spectrum errors "Complex results can't be stored", same wording as item 5.
**Rationale**: Reusing `eval_field` for "everything not explicitly complex-aware" gets the whole real catalog into complex-mode expressions for free instead of hand-porting ~70 functions; a side-effect-free probe is the only way to get REAL-mode's "Non-real result" wording without either double-evaluating with side effects or duplicating the real engine's full dispatch; keeping `eigenvalues()`'s contract frozen avoids touching 4A's existing test surface while still exposing the richer spectrum through the string-expression layer where D28 already routes eigenvalue results.
**Tradeoffs**: No complex-valued variable storage (would need widening `Variables` — real work, deferred); no baked ∠ glyph (ASCII `<` stand-in); the REAL-mode NaN-upgrade probe re-parses every plain REAL expression once through `complexexpr` on Enter (home-screen-only cost, human interaction speed — never touches the graphing hot path per the spec's own performance note); `eigenvals()`'s complex form can't be stored into l1..l6 (lists are real-only) or nest inside a larger matrix expression (same limitation `dim`/`eigenvals` already had). Pico 1: text +7648 B, bss +68 B (~188.7 KB of 264 KB — unchanged watch item from D28).
**Revisit when**: on-device eval judges the `<` polar stand-in as confusing (bake a real glyph, extending the font by one slot past the D24 pi glyph at 0x7F); complex-valued variable storage gets requested; the REAL-mode probe's extra parse is ever measurable on hardware (it shouldn't be — Enter-rate, not frame-rate).

## D29: 4B graph analysis / CALC menu as-built — cursor-cycle intersect (P4-6), polar fnInt area-only (P4-8)

**Date**: 2026-07-20
**Status**: Accepted (Session 17, sub-phase 4B; resolves phase4-spec P4-6 and P4-8)
**Context**: 4B needed the two calls the spec left open — how CALC intersect picks curves when more than two are graphed, and whether polar `fnInt` is area-only or also offers arc length — plus the numeric calculus primitives (extremum, derivative, integral) that 4B needs and didn't exist yet.
**Decision**:
1. **P4-6: intersect curve picking is cursor-cycle (TI-84 behavior)**, not a list/explicit picker. `graph::AnalysisSession` (`src/graph/analysis_cursor.{hpp,cpp}`) drives it: Up/Down rides curves through "First curve?"/"Second curve?" prompts, ENTER locks each pick, and picking the same curve twice is refused. Once bounds are being collected the cursor locks to the chosen curve (no more slot cycling), matching the rest of the CALC flow.
2. **P4-8: polar `fnInt` computes area only** ($\frac{1}{2}\int r^2\,d\theta$), matching TI; no arc-length option. The integral always runs in radians internally regardless of the active angle mode, so the result is a true area even in DEGREE mode.
3. **Numeric calculus primitives** added to `src/math/numeric_solve.{hpp,cpp}` (the 4A solver file, per the spec's own file plan), each with a callback-based core (`EvalFn`) plus an expr-string wrapper — the callback form is required because parametric/polar integrands (e.g. `Y(t)*X'(t)`) aren't expressible as a single expression string:
   - `numeric_extremum`/`numeric_extremum_fn` — Brent's method (golden section + parabolic interpolation, derivative-free).
   - `numeric_derivative`/`numeric_derivative_fn` — central difference + one Richardson extrapolation step (O(h⁴)).
   - `numeric_integral`/`numeric_integral_fn` — adaptive Gauss-Kronrod G7-K15, depth-capped (`kMaxIntegralDepth` = 12) so oscillatory/singular integrands can't hang rather than converging exactly; Kronrod nodes skip panel endpoints, so endpoint singularities (`1/sqrt(x)`) integrate cleanly.
4. **Graph analysis engine** (`src/graph/analysis.{hpp,cpp}`) is mode-aware: parametric slope = (dy/dt)/(dx/dt); polar slope differentiates the Cartesian forms `r·cos(θ)/r·sin(θ)`, which stays correct in degree mode without a separate formula; intersect only finds same-independent-variable crossings — documented as a limitation for parametric/polar (won't find curves that cross at different parameter values).
5. **UI**: a new F6 softkey labeled "CALC" on the graph screen opens `apps::CalcMenuScreen` (7 ops, form-list); typed commands `calc`/`analyze` jump straight there. The interactive flow reuses the graph screen's existing `TraceCursor`-riding machinery, driven by `AnalysisSession`. Min/max keep the TI "Guess?" step in the UI for parity, but Brent's method underneath only uses the bracket and ignores the guess value — a judgment call, flagged to revisit if it feels wrong on hardware.
6. **Spec correction**: phase4-spec.md §4.3/4.5 assumed a Phase 3 shaded-region primitive existed to reuse for `fnInt` shading — it doesn't exist anywhere in the codebase (verified by exploration). Shading was built new in `graph_screen.cpp`: a column-based fill reading the existing cached plot-y column array (function mode only), respecting the §8 strip-safety idempotent-render rule.
**Rationale**: cursor-cycle intersect and area-only polar `fnInt` match TI-84 muscle memory the rest of the app already follows; callback-based numeric cores are the only way to support parametric/polar integrands without inventing a second expression grammar; depth-capped adaptive quadrature bounds worst-case runtime instead of hanging on pathological integrands.
**Tradeoffs**: intersect can't find parametric/polar curves that cross at different parameter values; the min/max Guess step is UI-only and not fed to the solver; polar `fnInt` has no arc-length option.
**Revisit when**: on-device eval judges the Guess-step cosmetic mismatch as confusing; arc length gets requested; multi-curve intersect at different parameter values becomes a real need.

## D28: 4A matrices + numeric solver as-built — TI [A]-[J] syntax, eigen errors on complex, dual solver surface

**Date**: 2026-07-20
**Status**: Accepted (Session 16, sub-phase 4A; user decisions taken upfront)
**Context**: Phase 4A needed three user calls (matrix reference syntax, real-only eigenvalue behavior on complex pairs, solver UI shape) plus the usual as-built reconciliation with the Phase 3 `Array` reality (get/set streaming, non-copyable — the spec's reference-returning `Matrix` class sketch doesn't fit).
**Decision**:
1. **TI-style `[A]`-`[J]` syntax** (user pick), lowercase `[a]` accepted, uppercase displayed. Matrices can't flow through tinyexpr and their operators aren't element-wise, so `math::matexpr` is a **recursive-descent evaluator** over tagged scalar/matrix values (not a listexpr-style rewrite): `[A]*[B]`, `2*[A]`, `[A]/3`, `[A]^-1`, `[A]^T` (also `^t`), `[A]^n` (n <= 100), `[A](r,c)` element access (1-based), det/rank scalars inline, inverse/transpose/rref/ref/augment/identity matrix-valued, `dim`/`eigenvals` whole-expression list forms, stores `-> [C]` / `-> lk` / `-> a`. Scalar subterms go through `eval_field` (full engine syntax). Routed **first** in `evaluate_input` ([X] tokens are unambiguous; `identity(` is the only no-token trigger). Matrix results land in a persistent **MatAns** buffer; history shows `[[1,2][3,4]]` truncated at ~40 chars.
2. **Matrix layer = `matops` free functions over 2-D `Array`** (`src/math/matrix.{hpp,cpp}`), the same deviation lists made: streaming row buffers (200 doubles), no references. LU det (direct 1x1-3x3), Gauss-Jordan inverse, rref/ref/rank with relative pivot tolerance (1e-12 * max|a|), reshape (row/col-overlap preserving — editor DIM). **Eigenvalues: Givens Hessenberg + Wilkinson-shifted QR, n <= 10, real only; a complex conjugate pair is an error** ("Complex eigenvalues", user pick — a partial answer would mislead; complex support is 4C/P4-7). Output is a 1-D list (descending) so results flow into l1..l6. `MatrixStore` [A]-[J] (10 slots, 99x99 editor cap; total elements <= 10000 per Array), persisted to `/picocalc/matrices.dat` (magic **PCM1**, lists_persist pattern incl. all-or-nothing PSRAM load + late-init retry).
3. **Matrix editor** (`matrix` / `mat` typed command): one matrix at a time, TAB cycles [A]-[J] + read-only Ans view, F7 DIM (`rows,cols` prompt, reshape), F8 clear, ENTER/typing edits cells (advance right-then-down), strip-safe cached render.
4. **Solver = both surfaces** (user pick): `math::numeric_solve` (bisection to a tight bracket + Newton polish; Newton-from-midpoint fallback when no sign change; lo == hi = explicit-guess form; solve variable saved/restored) behind (a) a `solve` form screen (equation with optional top-level `=`, variable cycle, Lower/Upper/optional Guess; root -> variable + Ans, residual + iterations shown) and (b) **inline `solve(f, var, lo, hi)` / `solve(f, var, guess)` / `solve(lhs=rhs, ...)`** substituted to a numeric literal pre-evaluation (composes anywhere; innermost-first like the list reductions).
5. **ArrayStore pools grown** for the matrix population: SRAM slabs 12 -> **28** (+32 KB bss), PSRAM regions 12 -> **24** (bookkeeping only). Pico 1 is now text ~337 KB / **bss ~188 KB of 264 KB** (~76 KB stack/heap headroom — recheck at the 3D.14/4A Pico 1 pass). `kMaxCatalogEntries` 56 -> 72 (12 help-only rows: matrix functions + solve).
**Rationale**: TI muscle memory for syntax; honest errors over silent partial eigen-results; the solver's two surfaces share one engine so 4B's zero/intersect reuse is free; matops-over-Array keeps everything host-testable (199 matrix + 27 solver checks).
**Tradeoffs**: No matrix literals on the home screen (editor is the entry path — watch on device); `dim`/`eigenvals` can't nest inside larger expressions; element *stores* (`5 -> [A](2,3)`) are editor-only; Pico 1 bss headroom narrowed to ~76 KB.
**Revisit when**: 4C complex lands (eigen complex pairs, P4-7); home-screen matrix literals get missed in practice; Pico 1 headroom pinches (shrink slab count or move small-tier matrices to PSRAM).

## D27: 3D inference + stat plots as-built — Alt-driven tests, separate intervals (P3-6), Plot1-3 layer (P3-5)

**Date**: 2026-07-20
**Status**: Accepted (Session 15, sub-phase 3D conventions; resolves phase3-spec P3-5 and P3-6)
**Context**: 3D needed the calls the spec left open: whether tests bundle confidence intervals (P3-6), how stat plots share the graph screen (P3-5), how the alternative hypothesis enters the API, and how 2-D inputs (contingency tables, ANOVA groups) map onto the flat l1..l6 lists.
**Decision**:
1. **P3-6: tests do NOT bundle intervals.** Intervals are their own entries (TI-style) in the same `test` screen — no clutter, clean signatures. `TestResult` carries statistic/p/df/df2/estimate/se; `Interval` carries center/low/high/moe/conf.
2. **P3-5: separate Plot1-3 stat-plot slots** (typed `plot` command, alias `plots`; config persisted in GraphState — magic bump to **PCG4**, one-time state reset on first boot). Plots draw in the graph viewport alongside (under) the mode's functions so regression overlays stay on top; slot colors orange/cyan/magenta; **'Z' on the graph screen = ZoomStat** (5% margins; histogram y from 0).
3. **Inference API** (`math::stats` in `src/math/infer.{hpp,cpp}`): mean/proportion/slope tests take an `Alt` (`!=`, `<`, `>`); p-values use the new one-sided `dist` survival functions directly (far-tail precision — no 1-cdf rounding). Two-sample t defaults to **Welch** (pooled optional, Welch-Satterthwaite fractional df through the real-df `t_inv`); paired t = one-sample on streamed differences; 1-prop z is the score test (se from p0), 2-prop z pooled; intervals use Wald proportion se. Chi-square 2-way and ANOVA take their **columns/groups as l1..lk lists** (2-6) — there is no 2-D Array until the Phase 4 Matrix (deviation from the spec sketch). GOF df = k-1 (no df override). linreg t-test: H0 slope=0, two-pass centered sums, n>=3. A lightweight streaming `mean_sd` replaces `one_var` in the t machinery (skips the 64-pass quartile selection).
4. **`test` command** (alias `infer`) — 15 kinds in one L/R cycle (10 tests + 5 intervals); t kinds get a Data/Stats source toggle (spec UI sketch); z kinds are summary-only (sigma-known problems are summary problems). Count fields reject non-integers. Results are cached text lines (strip-safe §8).
5. **StatPlot strip-safety split**: `recompute_stat_plots()` (called from GraphScreen's recompute) caches histogram bins (<= 64), box five-number summaries + 1.5-IQR fences + within-fence whiskers, and normprob **sorted-copy + Blom-quantile Arrays** (render never calls ndtri — Pico 1 softfloat). `draw_stat_plots()` only streams and draws. Box plots are **modified box plots** (outliers past the fences as marks) drawn in fixed horizontal bands at 1/4, 2/4, 3/4 viewport height, ignoring the y window (TI behavior). Histogram auto bin width = span/10.
6. **Deviations noted**: no freq-list weighting in stat plots v1 (spec sketch had `freq_list`); scatter/normprob draw all points per frame — fine on the Pico 2 full framebuffer, re-judge per-strip cost at the 3D.14 Pico 1 pass.
**Rationale**: TI conventions where users have expectations (separate TESTS/intervals, modified box plot, ZoomStat), Welch as the safer 2-samp default, and the cache/draw split keeps every new render path §8-legal.
**Tradeoffs**: 15-entry kind cycle is long (no submenu); contingency tables live in lists rather than a matrix editor until Phase 4; PCG4 resets saved graph state once; Pico 1 bss now ~147 KB of 264 KB and text ~305 KB (map re-check queued for 3D.14).
**Revisit when**: 4A matrices land (native contingency tables); stat-plot freq weighting or a histogram-of-frequencies is missed on device; the kind cycle grates (add category grouping).

## D26: Storage health — retry-forever heartbeat, SD hot-plug, red status-bar indicators

**Date**: 2026-07-19
**Status**: Accepted (Session 15 — implements the Session 14 observation batch, `session14-observations-verbatim.md`)
**Context**: On-device: SD showed "no card" after an extended power-off and only a reboot recovered it. Root cause: the D14 late-init retries ran every 2 s but stopped for good at 30 s uptime. Also unhandled: card eject/insert while powered (DET pin was only read inside init), and there was no visible signal that a subsystem was down.
**Decision**:
1. **Retries never give up**: the 30 s window is now just the fast phase (2 s cadence, D14 rail settle); after it, an unhealthy SD or PSRAM keeps retrying on a **10 s heartbeat** indefinitely. `run_self_tests()` skips subsystems already green (the PSRAM word test bump-allocates 256 B per run and must not repeat forever; the SD probe stops rewriting its file once OK).
2. **Hot-plug**: the main loop polls the DET pin every ~1 s. **Eject** → `Storage::on_card_removed()` (f_unmount + `sd::invalidate()` so FatFs sees NOINIT), storage marked down, `g_sd_test = kNoCard`. **Insert** → the retry timer resets, so the remount attempt is immediate.
3. **Persisted state loads exactly once** per power-on: a late-mounted card loads then, but an eject + re-insert must NOT reload — the in-memory working state is newer than the files. (Lists already load-once.)
4. **Status-bar indicators**: red `SD` / `PSRAM` after the title while the subsystem is unhealthy (`ui::set_health_flags`, drawn by `draw_status_bar`); the main loop updates on any change and repaints the status band (battery-refresh pattern). Only screens using the shared chrome show them (WINDOW/editors draw their own plain bars — acceptable; the home screen is where you look).
5. Same batch: Y=/PAR/POL editor rows truncate long expressions with `...` before the enable checkbox (stored regression models ran beneath it).
**Rationale**: "Disappear when the retries finally work" (the request) requires retries that never stop; eject-drop-the-mount prevents half-written state files; load-once protects the session from stale reloads.
**Tradeoffs**: A failing-but-present card costs a ~1 s blocking init attempt every 10 s forever (visible as a periodic hitch only in that broken state); DET polling assumes the pin is configured (guaranteed — boot always reaches `sd::init()`'s GPIO setup); mid-write ejects can still corrupt the file being written (poll is 1 s — hardware can't prevent it).
**Revisit when**: the periodic init hitch is noticeable in real use (make the attempt async/backoff), or a future RTC/logging feature needs write-behind flushing on eject.

## D25: 3C distributions as-built — two-sided CDFs (P3-4), real-df wrappers, `dist` guided screen

**Date**: 2026-07-19
**Status**: Accepted (Session 14, sub-phase 3C conventions; resolves phase3-spec P3-4)
**Context**: 3C.2-3C.8 needed the naming/convention calls the spec left open: one- vs two-tailed CDFs (P3-4), how discrete arguments behave, error signalling without exceptions, and the helper-screen shape.
**Decision**:
1. **P3-4: TI-style two-sided CDFs** for the continuous distributions — `cdf(lo, hi, ...)` = P(lo <= X <= hi), `hi < lo` is a domain error; open tails use +/-1e99 (any far value works — `normal_cdf` saturates |z| > 40 before cephes, whose `ndtr` overflows on 1e99). `inv(area, ...)` inverts the **lower tail**, area in (0,1) exclusive (chisq/F additionally accept area = 0 -> 0). Rationale: the two-arg form is what the stats workflows actually use, and it matches the TI the UI imitates; lower-tail inv matches invNorm/invT.
2. **Spec naming kept** (`normal_pdf/cdf/inv`, `t_*`, `chisq_*`, `f_*`, `binomial_pmf/cdf`, `poisson_*`, `geometric_*`), registered **full-arity** (no default-arg shorthands; tinyexpr is fixed-arity — spec §5.3). Deviation from the spec sketch: discrete `k`/`n` parameters are `calc_t`, not `int`, so every function binds directly to the parser; the TI integer rule is enforced at runtime — **pmf arguments must be integers** (within 1e-9, else NaN), **cdf floors k** (P(X <= floor(k))). Geometric counts trials until first success (k >= 1). Domain errors return NaN (project error convention; the engine already displays NaN).
3. **Real-valued degrees of freedom throughout**: t/chisq/F are built on `incbet`/`incbi`/`igam`/`igamc`/`igami` directly (the reason the integer-df cephes wrappers were not vendored, 3C.1); pdfs/pmfs are `std::lgamma` closed forms. No local bisection needed — cephes' own inverses cover all three inverse CDFs (`t_inv` via `incbi` + the symmetric-tail transform, `chisq_inv` = 2·igami(df/2, 1-area), `f_inv` via `incbi` + the beta-to-F transform).
4. **`dist` typed command** (D20) → guided form: Distribution and Function rows (L/R cycle; pdf|pmf/cdf/inv per distribution), the combination's parameters as **InputLine full-expression fields** (WINDOW pattern, ENTER edit / DEL clear-and-edit), Calculate. Parameter values live in shared named slots, so switching pdf -> cdf keeps mu/sd. Calculate builds the equivalent catalog call, **evaluates it through the engine** (so Ans updates — TI DISTR paste-and-run behavior) and shows both the call and the result.
5. **Registration mechanics**: catalog fp3/fp4 casts, `kMaxCatalogEntries` 32 -> 56 (18 new rows, 47 total), help FUNC summaries draw at `max(kSummaryCol, sig_width + 1)` so `normal_cdf(lo,hi,mu,sd)` doesn't overlap. Signatures now use descriptive parameter names; the host test correspondingly builds a numeric call at the declared arity instead of parsing the signature text.
6. **`isfinite` link shim** (`src/math/cephes_support.c`, compiled into the cephes target): cephes `gamma.c` calls `isfinite()` as an extern function, but newlib and macOS libm only provide the macro — the cephes static lib had never been linked into a binary until `lgam` got referenced. Fix lives outside the read-only vendored tree per the AGENTS.md driver-workaround rule.
7. **Reference-value infra**: `tests/host/gen_dist_vectors.py` generates the test vectors at 50-digit precision with mpmath; Python dev-deps go in the gitignored `.venv` and are tracked in `requirements-dev.txt` (developer rule, this session).
**Rationale**: Matches the handheld conventions users know, keeps every function parser-bindable with one signature, and reuses cephes' inverses instead of writing a solver.
**Tradeoffs**: No one-sided CDF shorthand (type `-1e99` for the lower tail); pmf integer strictness means `binomial_pmf(2.0000001,...)` errors rather than rounding; `chisq_inv` computes `1-area` (precision loss for area within ~1e-16 of 1 — irrelevant at calculator precision); Pico 1 text grew ~30 KB now that cephes really links.
**Revisit when**: 3D inference needs additional tail conventions or vectorized (list-argument) distribution calls; a one-sided shorthand is repeatedly missed on device.

## D24: Session 13 usability batch — lift operands (literal broadcast fix), range(), reduction args, aliases, pi glyph

**Date**: 2026-07-19
**Status**: Accepted (Session 13 — dispositions for the on-device observation batch in `phase3A-3B-observations-verbatim.md`)
**Context**: First real usage of the Session 12 firmware produced a verbatim observation list: two outright bugs (brace-literal broadcast rejected; home screen unreachable after HOME/trace use in the graph screen), several direct requests (range(), mean/median/std on the home screen, command shortcuts, a computing indicator, pi glyph, list-editor color), and design questions to park.
**Decision**:
1. **Lift operands**: inside a vector-lifted expression, top-level brace literals and wrapper calls (sort_asc/sort_desc/cumsum/delta_list/seq/range) are evaluated into side arrays (4 slots, handed out monotonically per evaluate() and released per lift, so nesting never aliases) and bound as extra engine variables (`lopa`..`lopd`). Fixes the reported `{1,2,3}+2` / `{1,2,3}+{2,2,2}` errors at the general level and makes wrapper results compose: `cumsum(range(1,4))+1`, `range(1,9)*l1`.
2. **`range(lo, hi[, step])`**: inclusive endpoints, default step of +/-1 toward hi (`range(5,1)` counts down), backed by `listops::seq` with the identity formula; same 10000 cap. The quick generator the large-array testing gap asked for.
3. **Reductions gain `mean`/`median`/`stdev`** (sample Sx, via `stats::one_var`; `std` accepted as an alias), **and reduction arguments generalize** from bare list names to any list expression, substituted innermost-first — this lifts the D22 bare-arg limitation (`sum(range(1,10000))`, `mean(l1*2)` work). NaN reduction results (stdev of 1 element) error as "Undefined result".
4. **Typed-command aliases**: `?` = help, `list` = lists, `stat` = stats (no collisions — none parse as expressions).
5. **Stats Calculate pushes one "Computing..." frame** before the synchronous compute (flag + forced `render_frame()`, render stays idempotent). Closes the D23 revisit — added ahead of the timing-feel eval since it costs one frame.
6. **Pi glyph**: `bdf_to_utft.py` gained `--map DEST:CODEPOINT`; the 8x16 main font bakes U+03C0 at the unused DEL slot (0x7F, `gfx::kGlyphPi`) and the layout builder renders the identifier `pi` as that glyph. The 5x8 BDF has no pi, so the small font is untouched (draws blank if ever asked).
7. **HOME nav invariant**: `ScreenManager::switch_to()` never replaces the root screen — at depth 1 it pushes instead. Root cause of the observed breakage: F4 trace from the home screen went through `switch_to` → `replace()`, overwriting the stack root with the graph screen, after which ESC/HOME had no home screen to return to.
8. **List editor placeholder color** is decided by exact cell text ("_" / "---"), not a leading '-', so negative numbers render white like positive ones.
9. **Parked on the wishlist**: greek letters/subscripts in stats output, JuliaMono font swap (licensing + baking check), scientific constants, unit conversions, >6 lists and SD list-data files (CBL/CBR).
**Rationale**: One general operand mechanism fixes the literal bug and delivers range() composability instead of two special cases; generalized reduction args + range() directly serve the observed "no quick way to generate/test large arrays" gap; the rest are verbatim developer requests from device use.
**Tradeoffs**: ~9 KB more bss (operand chunk buffers + 5 static Arrays; Pico 1 bss now ~135 KB of 264 KB); `lopa`..`lopd` are technically bindable identifiers while a literal is present (harmless, undocumented); reduction substitution evaluates arguments eagerly, so a slow argument computes even when the surrounding expression later errors; literals stay capped at 64 elements, operands at 4 per lift.
**Revisit when**: the 4-operand or 64-element caps pinch in practice; complex dtype (4C) reaches the lift/operand path; or `sum({...})`-style reduction-over-operand syntax confusion shows up on device.

## D23: 3B stats as-built — LM for iterative fits, rank-selection quartiles, TI r conventions

**Date**: 2026-07-19
**Status**: Accepted (Session 12, sub-phase 3B implementation decisions; resolves phase3-spec P3-3)
**Context**: Task 3B needed four calls the spec left open: the iterative solver for logistic/sinusoidal (P3-3), how to get quartiles/medians without mutating or copying a possibly-80 KB PSRAM list (the D22 API has no `data()` to sort through), what r/r² mean per model, and where the results UI lives.
**Decision**:
1. **P3-3: Levenberg-Marquardt** (classic Marquardt damping, analytic Jacobians, <= 100 iterations, ~2 streaming passes per iteration) for logistic and sinusoidal. Seeds: logistic from a linearized logit at ceiling `1.05*max(y)`; sinusoidal from a frequency scan (0.25-cycle grid over the x-span, <= 64 candidates, each solved as a linear sin/cos fit in one shared streaming pass) — LM alone cannot find the frequency basin. `converged=false` (surfaced as a results-screen warning) when the cap is hit; the fit is still returned.
2. **Quartiles/medians by streaming rank selection, not sorting**: binary search over the order-preserving uint64 image of the doubles, one weighted counting pass per bit, all requested ranks advancing in the same passes (<= 64 passes per batch total). No temp region, no allocation, identical code path for plain, frequency-weighted (integer freq >= 0, TI rule; freq 0 excludes the element), and x-range-filtered selections (which is how median-median gets its group y-medians). Med-med caveat: x-ties straddling a group boundary land whole in the outer group (value-based grouping), a documented deviation from a strict positional split.
3. **r/r² per TI convention**: `r` only for linear and the linearized fits (ln/exp/power, where it describes the linearized regression, as on the handheld); polynomial degree >= 2, logistic, sinusoidal, med-med report `r²` only, computed as 1 - SSE/SST on the original data (NaN skips the results line). Polynomial fits standardize x (center+scale) before forming normal equations, then expand coefficients back — quartic on year-scale x stays conditioned.
4. **UI: typed `stats` command** (D20 pattern) → one screen, form + results phases. Form: Analysis (1-Var / 2-Var / 10 regressions), source lists, optional freq list (1-Var), optional Store-to y1..y7 (regressions, task 3B.8 — writes the numeric model via `format_model`, enables the slot, saves graph state; SinReg coefficients are degree-converted when the global mode is DEGREE per spec §10). Results are cached text lines (strip-safe render), scrollable.
**Rationale**: LM is the spec's lean and the robustness matters more than the extra solve code (shared with the polynomial path anyway); rank selection keeps stats allocation-free and O(passes) on PSRAM lists where a pair-sort would have needed new machinery; TI conventions keep results comparable to the handheld the UI imitates.
**Tradeoffs**: Selection costs up to 64 streaming passes (~0.7 s worst case on a full 10000-element PSRAM list — one-shot per Calculate, acceptable); no `r` for the nonlinear fits (TI-consistent); sinusoidal frequency grid caps at ~16 cycles over the x-span (denser oscillations need pre-scaled x).
**Revisit when**: 3C/3D need the same quantile machinery with real-valued weights; a user hits the frequency-grid cap; or the stats screen needs a "computing..." indicator (compute is synchronous in on_key — judge on device with large lists).

## D22: Array as-built API (get/set, tiered store) + home-screen list syntax

**Date**: 2026-07-19
**Status**: Accepted (Session 11, task 3A implementation decisions)
**Context**: Implementing D21's `Array` surfaced two facts the spec sketch (§2.1) didn't account for: (1) the PSRAM is SPI-attached and **not memory-mapped** (`platform::Psram` hands out addresses, access is `read()`/`write()`), so `calc_t& at()` / `calc_t* data()` cannot exist for the PSRAM tier; (2) `Psram::alloc` is bump-only (no free), so resizable lists need an allocation scheme above it. Separately, lists cannot flow through tinyexpr (scalar `double` values only), so §3.2's "callable from the home screen" needed a concrete syntax layer.
**Decision**:
1. **Element access is `get(i)`/`set(i, v)` plus bulk `read_range`/`write_range`** (chunked DMA underneath); no reference-returning accessors, no raw `data()`. This is also the natural shape for D21's tag-aware access rule — future complex elements change the accessor internals, not the callers.
2. **`ArrayStore` = fixed-size recycling on both tiers**: a pool of 12 x 2 KB SRAM slabs (one slab = one small array, <= 256 doubles) and up to 12 x 80 KB PSRAM regions (one region = one large array at full 10000-double capacity) handed out from a free-list over the bump allocator. Fixed sizes make recycling trivial and fragmentation impossible; crossing 256 elements migrates slab→region (and back on shrink, freeing the region).
3. **Home-screen list syntax** (`math::listexpr`, layered above the engine): `{1,2,3}` literals (elements are full expressions), `l1..l6` references (lowercase, D19), `-> lk` store, `sum/prod/length(l1)` **scalar reductions with bare-list args only** (substituted as numeric literals, so they embed in any scalar expression), wrappers `sort_asc/sort_desc/cumsum/delta_list(X)` + `seq(expr, var, lo, hi, step)`, and **vector lift**: any other engine expression mentioning `l1..l6` (e.g. `sin(l1)+2*l2`) is compiled once with `l1..l6` bound as per-element variables and evaluated element-wise in 256-element chunks.
4. **Sort semantics**: `sort_asc(l1)` with a bare list arg sorts **in place** (spec §3.2); compound args (`sort_asc(l1+0)`) sort a copy. Large-list sorts use an external merge sort through one temp PSRAM region (~256-element runs, streaming merges).
5. **`Ans` stays scalar** — list results display but don't set Ans; list persistence (`lists.dat`, magic `PCL1`, per-list dtype+count header + streamed raw elements) saves on every mutating edit/command, all-or-nothing load that waits for PSRAM on cold boot (D14).
6. **Editor entry is the typed `lists` command** (D20 command layer); in-editor ops use non-global keys: ENTER/type to edit, DEL delete row, F6/F7 (Shift+F1/F2) sort, F8 (Shift+F3) clear list. F1-F5 keep the global scheme.
**Rationale**: The seam (`math::psram_backend`) keeps the whole stack host-testable (malloc shim); fixed-size regions bound PSRAM use at 960 KB worst case against 8 MB; the vector lift reuses the engine's compile-once path instead of a second expression grammar; textual reduction substitution keeps tinyexpr untouched.
**Tradeoffs**: Reductions only accept bare list names (`sum(cumsum(l1))` doesn't parse — store the inner result first); list literals can't appear inside element-wise arithmetic (`2*{1,2}` is an error; use a stored list); one 80 KB region per large list even when barely over 256 elements; wrapper nesting capped at 2.
**Revisit when**: 3B stats/regression needs richer expressions (consider promoting list_expr to a real tagged-value evaluator), the complex dtype lands (accessor internals + `lists.dat` tag), or Phase 4 matrices need >80 KB (region size is a constant).

## D21: Phase 3 Array — 999 cap, SRAM-only, double elements with a dtype tag

**Date**: 2026-07-18
**Status**: Accepted (resolves phase3-spec P3-1 and P3-2 ahead of task 3A.1)
**Context**: Phase 3 3A needs the `Array` primitive's shape decided up front. The spec suggested a 10000 cap "given PSRAM", but that predates D10's quarantine of bulk PSRAM transfer (only word r/w is verified), and the complex-numbers wishlist (2026-07-18) raised the element-type stakes for Phase 4's Matrix reconciliation.
**Decision**: (1) **P3-1: max list length 999** (TI parity). (2) **Storage: SRAM-only for Phase 3** — six full lists are ~48 KB, inside even the Pico 1's ~195 KB headroom; `ArrayStore` keeps the backing abstract so PSRAM can be added later without caller churn. (3) **P3-2: elements are `calc_t` (double) only, but `Array` and the `lists.dat` image carry a dtype tag.** The tag is not speculative: **complex-valued lists/matrices are a committed direction** (developer, 2026-07-18) — they land with the unscheduled complex-numbers feature, and the dtype tag + persistence format must make that a non-breaking addition.

**Amended same day (post-D10 fix, developer call): cap raised to 10000 with the PSRAM tier enabled.** The D10 bulk-PSRAM root-cause fix landed hours after this decision (see D10 addendum: ~6.8 MB/s verified), removing the constraint that motivated SRAM-only. Storage now follows the spec's §2.2 design as written: small arrays (<= 256 elements) in the SRAM pool, larger in PSRAM via the chunked bulk path — a full 10000-element list is 80 KB, ~12 ms to stream, six lists 480 KB against 8 MB. Arrays and Phase 4 matrices both use PSRAM. Non-blocking caveat: PSRAM is late on cold boot (D14, unresolved) — lists just aren't loadable until late-init brings it up, which is acceptable since nothing needs PSRAM at boot.
**Rationale**: Zero coupling to D10 — 3A cannot be blocked by a hardware session; fastest stat sweeps (no per-element SPI); TI-parity cap covers the realistic on-device datasets; the dtype tag future-proofs persistence and the Phase 4 `Matrix`-on-`Array` reconciliation for a few bytes now.
**Tradeoffs**: No >999-element lists in Phase 3; ~48 KB of SRAM reserved at full occupancy (acceptable on both boards). Integer lists' space savings forgone.
**Revisit when**: The D10 review un-quarantines bulk PSRAM (raise the cap behind ArrayStore), Phase 4 matrices outgrow SRAM, or the complex-numbers feature is scheduled (the dtype tag then goes live — planned, not conditional; note a full 999-element complex list is ~16 KB, so six lists ~96 KB still fit SRAM, but Phase 4 complex matrices likely force the PSRAM tier).

## D20: Global F-key scheme + typed command layer

**Date**: 2026-07-18
**Status**: Accepted (supersedes the D16 key bindings F4/F9 and the boot-era F6 diag toggle)
**Context**: Test-drive feedback item 7 (inconsistent F-keys across screens, WINDOW unreachable from the graph) plus the wish to demote the diag screen from the prime F6 slot. Settled in a design quiz with the developer.
**Decision**: TI-84-shaped global scheme on every screen: **F1** mode-dependent editor (Y=/PAR/POL), **F2** WINDOW (table screen: table setup), **F3** MODE, **F4** TRACE (opens the graph tracing from other screens; toggles on the graph), **F5** GRAPH / graph↔table toggle (split: pane focus), **Alt+F5** split toggle (HW-verified: Alt reaches F-keys with its flag intact; Shift+F5 is eaten by the STM32). Graph zoom moves to **`-`/`=`** (`+` also zooms in); S/T presets unchanged. Screen-local row/field ops move to non-F keys: **ENTER** edit, **SPACE** toggle slot enable, **DEL** clear (editor rows, WINDOW/setup fields — edit-from-empty; ASK-table row delete). Rarely-used surfaces become **typed commands** on the home screen (lowercase, matched before evaluation): `help`, `diag`, `files`, `cls`, `clrhist`; a grey right-aligned "type help" hint sits on the empty input line. F6-F9 are freed/reserved.
**Rationale**: One muscle-memory map across screens, matching the TI-84 F-row (Y=|WINDOW|·|TRACE|GRAPH); WINDOW finally reachable from the graph; diag demoted without losing access.
**Tradeoffs**: Commands (help included) only work from the home screen; diag lost its toggle-from-anywhere (serial late-init lines cover the cold-boot check). FILES moved out of the diag screen. The old F2-to-Step table shortcut was dropped as low-value.
**Revisit when**: KIV — F3 might become ZOOM (its TI slot, e.g. a preset menu) with MODE moving elsewhere; judge after real use.

## D19: Expression input is case-sensitive

**Date**: 2026-07-18
**Status**: Accepted (refines D11's wording)
**Context**: The typed-command layer (D20) wants exact lowercase matches; the engine blanket-lowercased every expression before tinyexpr, making input case-insensitive. Developer preference: case-sensitive.
**Decision**: Remove the lowercase folds (preprocess + store-op target). Identifiers — functions, variables a-z, `theta`, `ans`, commands — are lowercase only; uppercase input fails with a parse error, and `expr->A` gets a pointed "Variables are lowercase a-z" error. Numeric literals are unaffected (tinyexpr parses via strtod: `1E10` == `1e10`). `e` remains Euler's constant and not a variable; uppercase `E` is now just an unknown identifier.
**Rationale**: Exact matching is simpler to reason about, matches the lowercase-canonical engine internals that already existed, and the STM32 keyboard types lowercase by default so the day-to-day feel is unchanged.
**Tradeoffs**: Previously-persisted uppercase expressions (if any) now fail compile — editor rows render red and need retyping. Caps-lock typing errors instead of silently working.
**Revisit when**: A future need for uppercase identifiers (e.g. distinct A-Z variable bank, TI-style).

## D18: Defer the Pico 1 Phase 2 verification pass to post-Phase 3

**Date**: 2026-07-18
**Status**: Resolved 2026-07-22 (task 3D.14)
**Context**: The Phase 2 test drive (2.24) passed on the Pico 2; the Pico 1 pass was
deferred from Session 8. Both Picos share one PicoCalc mainboard, so a Pico 1 pass
costs a tedious physical module swap. Question: run it before Phase 3, or fold it
into Phase 3's own both-boards pass (task 3D.14)?
**Decision**: Defer. One combined Pico 1 pass after Phase 3 covers the Phase 2 sweep
(split-pane clipping headline, Session 8 fix list) plus Phase 3 acceptance — one
board swap instead of two.
**Rationale**: The board-conditional surface is four files, and the Pico 2 "full
framebuffer" mode is the strip path with one buffer-sized strip — the pane/strip clip
intersection (`set_pixel`/`fill_rect`) is shared code already exercised on the Pico 2,
so the D16 bleed worry is largely covered. RAM is a non-issue: the RP2040 build uses
62.5 KB static of 264 KB. The genuinely Pico-1-only risks — render non-idempotency
across ~20 strip passes per band, and perf feel (strip mode re-renders the scene per
strip; split full-redraws both panes) — produce localized visual/tuning bugs, not
architectural rework.
**Tradeoffs**: Bugs surface farther from their commit (mitigated: rebuild any tagged
firmware, e.g. 079a8b2, to bisect phase-2 vs phase-3 fallout in one flash). If Phase 2
introduced a non-idempotent render pattern, Phase 3 may copy it before hardware
catches it — mitigated by the strip-safety rule added to `phase3-spec.md` §8: new
screen `render()`s must be idempotent (may run ~20x/frame in strip mode).
**Revisit when**: Phase 3 grows new rendering machinery beyond ordinary screens
(animations, new split layouts) — then swap boards *before* that work starts; or any
host-side strip-mode regression harness appears, which would shrink the deferred risk
further.
**Resolution (2026-07-22)**: Task 3D.14 ran — the Pico 1 was reflashed to current
HEAD (Session 19 font/glyph build) and put through the full Phase 2 sweep, the
Session 8+9 fix list, and Phase 3 acceptance. All passed. Two non-blocking findings
carried to backlog, not yet investigated: `!` (factorial) throws a syntax error on
this board (pre-Phase-3 feature, not a regression — possibly a physical-keyboard
mapping quirk specific to this unit), and the list editor / a 5000-point scatter
plot both feel sluggish (not profiled). See `phase3-retro.md` and
`session3D14-pico1-observations-verbatim.md`.

## D17: Licensing — MIT own code, GPL-2.0 combined firmware

**Date**: 2026-07-12
**Status**: Accepted
**Context**: Open-sourcing the project. The firmware links GPL-2.0 vendored drivers (Coyote OS lcdspi/i2ckbd/pwm_sound + font1 bitmap font compiled into gfx::main_font); everything else (FatFs, tinyexpr, rp2040-psram, Pico SDK) is permissive.
**Decision**: Hybrid ("Option 3"): the project's own code is MIT (root LICENSE); the combined firmware binary is distributed under GPL-2.0 (treated as v2-only — Coyote files carry no per-file headers or "or later" language). NOTICE.md carries the component table and the scoped path to a fully permissive release — **kept as a future option, deliberately not on any roadmap**.
**Rationale**: Ships today with zero engineering work; the reusable subsystems (math/graph/render) stay permissively reusable; the door to full-MIT stays open since the GPL surface sits behind the platform/ HAL by design.
**Tradeoffs**: Repo carries two licenses (must stay clearly documented). GPLv2-only firmware means no code may ever be ported from GPLv3 projects (e.g. DB48X, the Phase 4 CAS reference — design reference only). Apache-2.0 was ruled out for the MIT side (incompatible with GPLv2-only).
**Revisit when**: Phase 4 wants GPLv3-licensed code, or the D9 font swap happens anyway (first step of the permissive path), or Coyote upstream clarifies/relicenses.

## D16: Split-screen — horizontal, singleton reuse, nearest-row sync, F4/F9 keys

**Date**: 2026-07-12
**Status**: Accepted (developer decisions, session 7)
**Context**: Task 2.19 needed the P2-1 orientation call plus four implementation choices.
**Decision**: (1) **Horizontal** split (graph top / table bottom) — the graph keeps its full 320px width, so the column caches and trace x-mapping are untouched; only viewport height changes. (2) **Reuse the live GraphScreen/TableScreen singletons** with runtime pane geometry (`set_pane`) — the spec's embedded-instances sketch would fork ~14 KB of caches and trace state. (3) Trace↔table sync is **nearest-row** (option c); "trace steps by table-step in split" (option b) is KIV pending the test drive. (4) **All three modes** supported from the start. (5) Keys: **F4 switches graph↔table** (full-screen: push/pop; split: pane focus), **F9 (Shift+F4) toggles split**, ESC exits.
**Rationale**: Horizontal turns 2.19 into a viewport-height change instead of a cache re-architecture; singleton reuse makes trace sync nearly free; nearest-row keeps round table values while tracing.
**Tradeoffs**: Graph pane is short (138px). Sync is approximate in function mode (pixel-grid x vs table grid). Panes render full logic clipped — ~1.5x frame cost per spec §12.
**Revisit when**: Test drive verdict on sync feel (upgrade to option b) or pane sizes.

## D15: One SlotEditorScreen base, thin per-mode editors

**Date**: 2026-07-12
**Status**: Accepted
**Context**: Task 2.5 needs a parametric editor; polar (2.9) follows. Options: generalize the HW-verified Y= editor into one mode-aware screen (spec §2's implied design), duplicate it per mode, or extract a shared base.
**Decision**: Extract `apps::SlotEditorScreen` (selection, InputLine edit lifecycle, dirty-band row invalidation, key dispatch, render loop) with per-mode virtuals (labels/text/toggle/clear/checkbox, `after_commit`). Y=, parametric, and later polar are thin subclasses. Done in two commits: pure extraction (no behavior change), then the parametric subclass.
**Rationale**: Three variants meet the rule of three. The D13 dirty-band footgun (a missed `invalidate()` = stale rows) lives in exactly one file instead of three; parametric keeps its natural pair-field model (2 fields/slot, checkbox on the X row) without if-mode branches in shared code.
**Tradeoffs**: Virtual-call indirection in the editor (irrelevant: keypress-rate). The extraction touched a HW-verified screen — mitigated by the mechanical two-step and a queued HW spot-check.
**Revisit when**: A mode editor needs a fundamentally different layout (e.g. scrolling lists for more slots) that the base's fixed row model can't express.

## D0: Track decisions in this file

**Date**: TBD (Phase 0)
**Status**: Accepted
**Context**: Solo project, but decisions made early (e.g., expression engine choice, HAL layering) need to be traceable later when their consequences surface.
**Decision**: Maintain `docs/notes/decisions.md` as a chronological log. Append entries as decisions are made, not retrospectively.
**Rationale**: Future-me will not remember why the math engine uses `double` instead of `float`, or why the framebuffer lives in PSRAM on Pico 1. A log is cheaper than re-deriving.
**Tradeoffs**: Minor maintenance overhead. Mitigated by keeping entries short (~10 lines).
**Revisit when**: Project becomes multi-developer and an ADR (Architecture Decision Record) format with separate files might be preferable.

---

## D14: Deferred PSRAM/SD late-init for the RP2350 cold-boot rail settle

**Date**: 2026-07-11
**Status**: Accepted
**Context**: First Pico 2 (RP2350) bring-up: display, keyboard, and battery came up fine, but PSRAM and SD both failed on **cold power-on** and both worked on every warm reboot. Instrumented cold-boot traces (buffered `dbg_log`, dumped over USB serial) measured the failure directly: at 0.5 s the PSRAM reads back zeros; at 0.6-2.5 s it returns almost-correct data (single bit errors, or the whole word shifted one bit — analog-marginal behavior, independent of SPI clock: same at 75 MHz and 18.75 MHz); at 7.5 s it is perfect. The SD card answers CMD0/CMD8 immediately (comms fine, R7 voltage echo clean) but never completes ACMD41 — its power-sensitive init — until, at 7.5 s, it inits instantly. Conclusion: the peripheral rail needs **~5-8 s to settle after cold power-on with the Pico 2 module**; the Pico 1 module doesn't exhibit this (Phase 1 was fully verified on it, same mainboard, same card). Community reports match (RP2350 PSRAM cold-boot failures; fuzix SD failure on PicoCalc Pico 2).
**Decision**: Do not block boot. Boot-time init runs as always (instant home screen); if PSRAM or SD failed, the main loop retries every 2 s for the first 30 s of uptime: PSRAM via `Psram::reinit()` (re-sends the chip reset through the already-configured PIO — deliberately not `psram_spi_init()`, which re-adds the PIO program and claims 2 DMA channels per call), SD via a fresh `Storage::init()` (f_mount re-runs `disk_initialize`). When storage arrives late, the self-tests re-run and history/variables/graph state load then; the current screen is fully invalidated so the UI reflects it.
**Rationale**: A calculator that boots in 0.3 s shouldn't stall 8 s on one board variant. Warm reboots and Pico 1 hit the success path at boot and never enter the retry loop.
**Tradeoffs**: During the first ~10 s of a Pico 2 cold boot, persistence isn't available yet and a failing SD attempt (card inserted, rail still low) blocks the loop up to ~1 s per retry — brief input lag if the user types immediately. History appears a few seconds after boot rather than instantly.
**Revisit when**: The rail settle is understood at the hardware level (measure 3V3 with a scope; possibly a PicoCalc mainboard/Pico 2 SMPS interaction), or a keyboard-firmware/mainboard revision changes the power path. If Phase 3/4 needs PSRAM immediately at boot, reconsider a short blocking wait with a splash.

## D13: Opt-in dirty-band partial redraw (rows, not rectangles)

**Date**: 2026-07-11
**Status**: Accepted; HW-verified same day (typing instant, no stale-row artifacts)
**Context**: With synchronous full-frame rendering (D10), every keypress cost ~200 ms — the SPI push dominates (recompute is only 15-17 ms), and push time is proportional to pixel count. Task 5.6 part 2.
**Decision**: Screens track a dirty **row band** (`[y0, y1)`, full width); `ScreenManager::render_frame()` consumes it and `Framebuffer::render_frame()` renders/pushes only the strips inside the band. Tracking is **opt-in** per screen (`track_dirty()` in the constructor + `invalidate()` on every state change in `on_key`); non-tracking screens keep full-frame redraws. Any screen surfacing to top of the stack is fully invalidated by the manager. Opted in: home screen (typing = input band, ~28 of 320 rows; Enter = everything above the softkeys, which also keeps the battery/mode status fresh) and the Y= editor (per-row bands). An empty band skips the render+push entirely, so unconsumed keys cost nothing.
**Rationale**: A y-band is enough — the hot regions (input line, editor rows) are full-width, so x-cropping would add a strided push path for no measurable win. Opt-in keeps the default safe: a screen that never calls `invalidate()` can't accidentally stop redrawing.
**Tradeoffs**: Tracking screens must invalidate every band their key handler touches — a missed call shows as stale rows on the panel (visible, not corrupting). The battery indicator refreshes only on Enter/screen changes, not per keystroke. Renderers still run their full draw code per band (clipping discards out-of-band work), so CPU cost is unchanged — fine while push time dominates.
**Revisit when**: Graph interactions need help (trace/zoom redraw the ~280-row plot area anyway, so bands don't win there — that wants a faster SPI clock, DMA, or plot-region caching); or a screen needs non-full-width updates.

## D12: Shell-style input recall on UP/DOWN; modifier+arrows scroll the view; HOME pops to root

**Date**: 2026-07-11 (revised same day after HW verification)
**Status**: Accepted; scroll modifier revised to Alt/Ctrl
**Context**: On hardware, UP recalled only the newest expression once, then further UP scrolled the output view — no way to walk back through older inputs. The HOME key did nothing visible.
**Decision**: Plain UP/DOWN walk backward/forward through past inputs (the in-progress line is stashed and restored); **Alt+UP/DOWN or Ctrl+UP/DOWN** scroll the history view. HOME pops to the home screen from any screen (global intercept in the main loop, like F6); on the home screen it falls through to the input line's cursor-to-start. *Revision:* Shift was the original scroll modifier, but HW verification (2026-07-11) showed the STM32 swallows Shift on arrow keys (it emits a shift-release then a plain arrow); Alt and Ctrl pass through with flags intact, so scroll moved to them. Shift is still accepted in case a future keyboard firmware reports it.
**Rationale**: Shell-style recall is the behavior every terminal user expects, and the keyboard has no PgUp/PgDn — shift is the only spare modifier and its state is already tracked in `KeyEvent`.
**Tradeoffs**: Editing a recalled entry then pressing UP discards the edit (bash-like, not zsh-like). View scrolling is now two-handed.
**Revisit when**: a keyboard firmware update reports arrows with shift held. Re-checked on fw v1.6 (2026-07-11): still swallowed — the kShift press arrives with no arrow event at all — so Alt/Ctrl scroll stands.

## D11: `e` is Euler's constant; variable E is reserved

**Date**: 2026-07-11
**Status**: Accepted (test-drive feedback)
**Context**: `e` evaluated to 0 on the device. `build_lookup()` bound all 26 letters as variables, and tinyexpr consults the user lookup before its builtin table — so the variable E shadowed the builtin Euler constant (`pi`, being two letters, never collided).
**Decision**: Do not bind the letter `e` as a variable; `e` reaches tinyexpr's builtin constant. Storing to E (`5->E`) returns "E is reserved (Euler's e)". Convention: single letters = variables, `pi`/`e`/`theta`/`ans` and function names = reserved words.
**Rationale**: A calculator where `e` isn't 2.718... fails the least-surprise test; TI users rarely store to E (on TI it's the exponent token anyway). Case sensitivity (e vs E) was rejected — the preprocessor lowercases everything and the win isn't worth reworking that.
**Tradeoffs**: 25 letter variables instead of 26. The E slot still exists in `Variables` storage (persisted file format unchanged).
**Revisit when**: Someone actually misses variable E.

## D10: Synchronous core-0 rendering; PSRAM bulk path and dual-core display deferred

**Date**: 2026-07-10
**Status**: Accepted (from first hardware bring-up)
**Context**: First flash to real PicoCalc (Pico 1) showed a screen of random colors and a dead keyboard. Bisecting on hardware (vendored-only diagnostic + USB-serial boot tracing) found three distinct bugs:
1. **Boot hang** — `run_self_tests()` called the vendored *bulk* PSRAM transfer (`psram_read`/`psram_write`, 1 KB), which hangs on this hardware, even though single-word `psram_read32`/`write32` work. Boot froze after display init but before the first draw, so the panel showed power-on noise ("random colors").
2. **Dual-core display stall** — routing strip pushes through a core-1 service over the multicore FIFO stalled on the first frame.
3. **Dead keyboard** — the I2C read/write timeouts (2 ms) were shorter than a 2-byte transfer on the 10 kHz keyboard bus (~3.5 ms), so every read timed out.
**Decision**:
- Render **synchronously on core 0** using the vendored blocking `spi_write_fast` path (proven good by the diagnostic). Core 1 is left idle; `display_service_main` and `push_rect_dma` are retained but unused, as the basis for a future revisit.
- Quarantine the **bulk PSRAM** API (`Psram::read`/`write`) as known-hanging; expose and use only single-word `read_word`/`write_word`. Phase 1 needs no bulk PSRAM (framebuffer is line-buffered in SRAM).
- Set the keyboard I2C timeout to 100 ms (`kI2cTimeoutUs`), comfortably above the 10 kHz transfer time.
- Rendering is **event-driven**: a full-frame push is ~200 ms (5 fps), so redraw only after a key press, not every loop.
**Rationale**: Get a correct, working calculator on hardware first. The DMA push, dual-core split, and bulk PSRAM are all optimizations/future-phase needs, not Phase 1 requirements; each is a separate investigation.
**Tradeoffs**: ~200 ms full-screen redraw latency per keypress (single-threaded, full-frame). Acceptable for a calculator; the fix is dirty-rectangle / partial updates (and possibly a faster SPI clock or revisiting DMA), tracked for task 5.6.
**Revisit when**: task 5.6 performance work — profile, then add partial updates and re-evaluate DMA/dual-core (the bulk PSRAM leg is resolved).

**Dual-core display leg ROOT-CAUSED AND FIXED 2026-07-25 (HW-verified on the Pico 1).** The D10 "core-1 FIFO stall on frame 1" was never the FIFO handshake and never DMA — both are healthy in isolation (a raw FIFO echo round-trips in us with USB connected; `push_rect_dma` renders correctly on core 0, warm and cold boot, ~160 ms/frame). The real fault: core 1 executing the display push path **from flash (XIP)** hard-faults (whole chip wedges, USB drops) when core 0's tinyusb/`stdio_usb` stack is active — the shared XIP cache can't serve both. Necessary conditions are *both* core-1 display access *and* USB plugged (the crashing firmware boots fine with USB unplugged). The original bring-up misattributed this to the FIFO because the dead core-1 service happened to call the DMA push, and a hung push never acks, so core 0 blocked on `drain_acks()` forever — indistinguishable from a FIFO stall. **Fix**: mark the entire core-1 display call path `__not_in_flash_func` (RAM-resident) — `Display::push_rect_dma`/`dma_push`/`dma_wait`/`convert_565_666` (`display.cpp`) and `define_region_spi`/`hw_send_spi`/`lcd_spi_raise_cs`/`lcd_spi_lower_cs` (`lcdspi.c`), extending the pattern the vendored driver already applied to `spi_write_fast`/`spi_finish`. Verified: core 1 runs `push_rect_dma` + acks reliably with USB connected (11+ consecutive pushes, ~2 ms/band, heartbeats intact, color-cycling test band renders correctly). The RAM-residency fix landed first as its own commit (dormant — nothing launched core 1 yet); the production dual-core display pipeline followed immediately (core 0 renders the next dirty strip while core 1 DMAs the current one — `gfx::display_service_main` + a two-buffer pipeline in strip-mode `render_frame`, launched by `start_display_service()` at boot, Pico 1 only; Pico 2's full-framebuffer push stays synchronous, untested-board caution). **Measured on the Pico 1** (A/B vs the pre-session synchronous blocking path, full-frame redraw): light render 173.6→146.5 ms (−16%), medium render 190.3→147.8 ms (−22%), status band 15.4→13.5 ms (−12%). Pipeline frame time is flat ~146-148 ms regardless of render load (compute hides under the push), so the win grows with screen complexity; push floor ~146 ms is the SPI wire time. Compute-bound screens (render > ~146 ms) get ~0 benefit — those want the secondary candidate (parallelize `recompute_function` onto a second engine), still open.

**Leg A (extend the pipeline to Pico 2) DONE + HW-VERIFIED 2026-08-02 on the RP2350.** `start_display_service()` now launches the core-1 service on both boards (was gated Pico-1-only via `if constexpr (!config::kUseFullFramebuffer)`; the `service_running` latch still prevents a double launch). The Pico 2 full-framebuffer path in `render_frame()` hands its band push to core 1 asynchronously through the existing `submit`/`drain_acks` machinery instead of blocking core 0 with a synchronous `push_rect` — since it's a single `frame_buf`, each frame calls `drain_acks()` first to wait for the previous frame's push before reusing the buffer; a synchronous `push_rect` fallback remains for the pre-service boot window (`service_running == false`). No new static state. The original risk this leg carried over from the Pico 1 fix — core 1 hard-faulting from XIP while core 0's USB stack is active (chip wedge, USB drop) — had never been exercised on the RP2350; flashing confirmed sustained boot with USB enumerated throughout, steady core-0 heartbeats, and `graph recompute:`-triggered core-1 pushes with no wedge/fault/USB-drop. Developer follow-up interactive pass (rapid screen navigation, fast typing, graph pan/zoom under key-repeat) came back clean: no tearing, no corruption, no freeze. Both `build/pico` and `build/pico2` build clean; full host suite green (the multicore TU isn't in the host build, so host behavior is unchanged). **Leg B (compute-parallelize `recompute_function` onto a second engine/vars context) remains the one open D10 follow-up** — still needed for compute-bound screens (render > ~146 ms push budget) where the async push offload gives ~0 benefit.

**Bulk-PSRAM leg RESOLVED 2026-07-18 (Session 10 round 3, HW-verified on the Pico 2).** Root cause: the PIO program takes 8-bit transfer counts (`out x, 8` / `out y, 8`), so one transaction maxes at 255 bits (31 bytes); the vendored `psram_write()`/`psram_read()` let the count byte wrap above 27/31 data bytes — `(4+count)*8 mod 256` — desyncing the PIO from the DMA byte stream (a wrapped count of 0 underflows `jmp x--` into a ~2^32-bit shift loop), wedging the blocking DMA wait forever. That was the Phase 1 boot hang; the upstream driver's own 4-byte-and-under fast paths never hit it. Fix: `Psram::read`/`write` now chunk internally (27-byte writes / 31-byte reads — also keeps CS-low under the chip's ~8 µs tCEM). Un-quarantined; guarded by a watchdog-armed boot self-test (hang → 2 s reboot → scratch-marker skip, no boot-loop) covering cap-straddling sizes, unaligned starts, and cross-chunk addressing. Measured on HW: 1 KB write 150 µs / read 156 µs (~6.8 MB/s). Dual-core display service remains deferred as before.

## D3: Trace coordinate readout at the bottom of the viewport

**Date**: 2026-07-08
**Status**: Accepted
**Context**: Open decision — show the trace `(x, y)` at the top or bottom of the graph? Top risks overlapping the plotted curves near the peak; bottom risks the softkey bar.
**Decision**: Bottom of the viewport, in a dark strip just above the softkey bar, matching the TI-84.
**Rationale**: Curves cluster around the top/middle more often than the very bottom edge; TI users expect it there.
**Tradeoffs**: A curve that dips to the bottom edge is briefly obscured by the readout. Acceptable.
**Revisit when**: A cleaner overlay (semi-transparent, or auto-repositioning away from the cursor) is worth the code.

## D5: Keep `double` for graph evaluation (float deferred)

**Date**: 2026-07-08
**Status**: Deferred (revisit after hardware profiling)
**Context**: Open decision — use `float` instead of `double` for graph point evaluation on Pico 1 (no FPU) to roughly halve softfloat cost?
**Decision**: Keep `double` (`math::calc_t`) everywhere for now, including the graph sweep. The compile-once/eval-many path already removes the dominant cost (re-parsing per point), so evaluation is 320 `te_eval`s per function, not 320 compiles.
**Rationale**: Correctness first; can't profile without hardware. `calc_t` is a single typedef, so a `float` graph-eval variant is a localized change if profiling shows plotting is too slow.
**Tradeoffs**: Softfloat `double` is ~2x slower than `float` on RP2040; may matter with 7 functions. Measured lever, not a guess.
**Revisit when**: Task 5.6 profiling on real Pico 1 hardware shows graph render missing the <50 ms target.

## D2: Fractions stack only for "simple" operands

**Date**: 2026-07-08
**Status**: Accepted
**Context**: Open decision — should `a/b` always render as a stacked fraction, or only when the operands are simple? Always-stacked is less code; a heuristic reads better for messy expressions.
**Decision**: Stack `a/b` into a `FractionNode` only when both sides are "simple" — a number, a variable, a parenthesized group, an already-built fraction, **a function call, or a power** (the last two added 2026-07-11). Otherwise render inline with a text `/`. Also require the division to be the first operator in its term (no chaining an inline `*` into a stacked fraction), so `a*b/c` stays inline.
**Rationale**: Matches the spec's section 6.2 guidance and TI behavior; `(x+1)/(x-1)` stacks (operands are parens) while `1+2/3+4` keeps `2/3` inline-sized within the sum. Keeps trees shallow and predictable.
**Tradeoffs**: A few expressions a user might expect stacked stay inline; acceptable and consistent.
**Revisit when**: User feedback, or when an equation editor needs full 2D editing (Phase 2+).
**Revision (2026-07-11)**: HW test drive hit the tradeoff — `1/sqrt(2)` rendered inline because a function call parses to an HBox. Calls (recognized structurally: `HBox[alpha-name, paren]`, which excludes unary-minus HBoxes) and superscripts now count as simple, so `1/sqrt(2)` and `x^2/2` stack.

## D1: Variable store operator is `->` (arrow)

**Date**: 2026-07-08
**Status**: Accepted
**Context**: Open decision from the spec — how to store a value into A-Z/theta. Options: TI `→`, `=`, `:=`, or a dedicated STO key.
**Decision**: Use ASCII `->` typed as two chars (e.g. `2->A`, `x^2->B`). The engine splits on the last `->` whose right side is a bare variable name; `=` stays free for future comparison/equation use.
**Rationale**: No special key mapping or font glyph needed now; reads clearly; avoids the `=` ambiguity the spec flagged. A dedicated STO key can emit `->` later without changing the engine.
**Tradeoffs**: Two keystrokes vs. one; `->` can't appear elsewhere in an expression (fine — it has no other meaning).
**Revisit when**: A physical STO/→ key is added, or equation solving needs `=`.

## D4: History persisted as plaintext TSV

**Date**: 2026-07-08
**Status**: Resolved 2026-08-03 (history-persistence bugfix session)
**Context**: Open decision — history storage format: plaintext vs binary.
**Decision**: Append `expr\tresult\n` lines to `/picocalc/history.txt`. On boot, read the last 8 KB and parse backwards into the ring buffer. Variables persist separately as a binary blob (`variables.dat`, 28 doubles).
**Rationale**: Plaintext history is debuggable and hand-editable; parsing cost is trivial at 50 entries. Variables are fixed-size binary because they're not meant to be edited and round-trip exactly.
**Tradeoffs**: History file grows unbounded (append-only) — a compaction pass is a future cleanup; 8 KB tail read caps what's loaded regardless.
**Revisit when**: History file size becomes a concern, or results need structured metadata.
**Resolution (2026-08-03)**: Both revisit triggers fired the same session. A Phase 5 regression (symbolic CAS results losing their `ResultKind` on reload — always came back `kPlain`) led to auditing the whole load/save path, which also turned up two latent pre-Phase-5 bugs: `load_state` read from the file *head* via `Storage::read_file`, not the tail its own comment claimed, so once `history.txt` outgrew the 8 KB window a reboot restored the oldest entries, not the newest; and the promised compaction pass had never been written, so the file really did grow unbounded. Fixed all three in one pass: a third tab-separated column (`expr\tresult\tS|P\n`, backward compatible) carries the kind; a new `Storage::file_size()` lets `load_state` seek to the true tail; and `HomeScreen::compact_history()` rewrites the file down to its last 8 KB once it exceeds 24576 bytes. See worklog's 2026-08-03 entry for full detail. The plaintext-TSV format itself is unchanged and still the right call — only the read offset, growth bound, and column count needed fixing.

## D6: RGB565 framebuffers, RGB666 on the wire

**Date**: 2026-07-08
**Status**: Accepted
**Context**: The Coyote OS panel init programs COLMOD 0x66 (18-bit color, 3 bytes/pixel over SPI) — the ILI9488-family serial interface does not accept RGB565. The spec assumed RGB565 end-to-end.
**Decision**: Keep all render buffers RGB565 (as spec'd); convert to 3-byte RGB666 in `platform::Display` during push, using 5-to-8/6-to-8 bit LUTs, chunked through two 4-scanline staging buffers so conversion overlaps DMA.
**Rationale**: Preserves the spec's memory budget (2 B/px buffers) and the proven panel init. Conversion is a few cycles/pixel on core 1, which is otherwise idle waiting on SPI.
**Tradeoffs**: 50% more SPI traffic than true 565 (~98 ms/full frame @ 25 MHz — partial updates and/or a higher SPI clock are the perf levers; see worklog).
**Revisit when**: Profiling (task 5.6) shows the panel accepts COLMOD 0x55 at speed, or SPI overclocking changes the math.

## D7: Non-blocking keyboard poll state machine

**Date**: 2026-07-08
**Status**: Accepted
**Context**: Vendored `read_i2c_kbd()` sleeps 16 ms between the FIFO register select and the data read — unacceptable in a per-frame poll loop.
**Decision**: `platform::Keyboard::poll()` reimplements the same I2C protocol (reg 0x09, addr 0x1F) as a two-phase non-blocking state machine (select, then read at least 10 ms later). The vendored driver still provides bus init and scan-code reference.
**Rationale**: Keeps the main loop responsive; drivers stay unmodified.
**Tradeoffs**: Two places know the STM32 protocol (vendored driver + wrapper).
**Revisit when**: STM32 firmware changes its register map, or an interrupt-driven design is needed.

## D8: FatFs local config — LFN enabled, CP437

**Date**: 2026-07-08
**Status**: Accepted
**Context**: Spec filenames (`variables.dat`) exceed 8.3; the FatFs default config has LFN off and Shift-JIS codepage tables (large flash cost).
**Decision**: `ffconf.h`: `FF_USE_LFN=1` (static buffer), `FF_CODE_PAGE=437`. Documented as a local modification (ffconf.h is FatFs's designated user-config file).
**Rationale**: Smallest change that supports the spec's file layout.
**Tradeoffs**: LFN=1 is not thread-safe — fine, all file I/O happens on core 0.
**Revisit when**: File I/O moves off core 0.

## D9: Interim 8x12 font (Coyote font1) instead of 8x16

**Date**: 2026-07-08
**Status**: Resolved 2026-07-18 (Session 10)
**Context**: Spec calls for an 8x16 font generated from a public-domain BDF; that conversion needs font tooling not yet in the repo.
**Decision**: Ship milestone 1 with the vendored Coyote OS `font1` (8x12, UTFT layout) behind `gfx::Font`, which reads any UTFT-format header. Generate proper 8x16 + 6x8 fonts before milestone 5.
**Rationale**: Unblocks all text rendering now; the Font abstraction makes the swap a data change.
**Tradeoffs**: Slightly smaller glyphs than designed; layout metrics tuned later.
**Resolution (2026-07-18)**: Swapped to **Spleen** (BSD-2-Clause, one family for both sizes): 8x16 main + **5x8 small** (`gfx::small_font()`, in place of the spec's 6x8 — Spleen has no 6x8 and 5x8 suits axis labels better). Tooling: `scripts/bdf_to_utft.py`; sources vendored in `drivers/spleen/`. This was also step 3 of the D17 permissive path — `font1` is no longer compiled in. Layout impact was a data change plus three row-height constants, as designed.

---

<!-- New decisions go above this line. Below: pre-Phase-0 decisions captured retrospectively from the spec & feasibility report. -->

## D-prelude-3: Use C++17 with the Pico SDK

**Status**: Accepted (pre-Phase-0)
**Decision**: C++17 in `src/`, plain C in vendored `drivers/`.
**Rationale**: C++17 gives `std::optional`, `std::variant`, `constexpr if`, structured bindings, and inline variables — all useful for the architecture. The Pico SDK is C with C++ wrappers; both languages mix cleanly. C++20 modules are not yet practical with the SDK.
**Tradeoffs**: Slightly larger binaries than C-only, but well within our 2 MB Pico 1 flash budget. Some templates and STL features are off-limits because they allocate; this is documented in `AGENTS.md`.

## D-prelude-2: Layered architecture with strict HAL discipline

**Status**: Accepted (pre-Phase-0)
**Decision**: `apps → ui → math/render → platform → drivers + Pico SDK`. Application code never calls Pico SDK functions directly.
**Rationale**: Dual-target support (Pico 1 + Pico 2) is the project's tightest constraint. Without HAL discipline, target-specific code metastasizes and the dual build becomes unmaintainable.
**Tradeoffs**: Some duplication in trivial wrappers. Worth it for testability and target portability.
**Revisit when**: Adding a third target (e.g., desktop simulator).

## D-prelude-1: Coyote OS as driver foundation

**Status**: Accepted (pre-Phase-0)
**Decision**: Vendor Coyote OS's C drivers (`lcdspi`, `i2ckbd`, `rp2040-psram`, `pwm_sound`) as read-only third-party code under `drivers/`.
**Rationale**: Coyote OS is the only known PicoCalc-native firmware with working drivers for our target hardware. Reimplementing them from scratch costs weeks and gains nothing.
**Tradeoffs**: We inherit any bugs in those drivers. Mitigated by wrapping them in `platform/` so fixes/workarounds happen at one layer.
**Revisit when**: A driver bug is unfixable from the wrapper layer.

## D-prelude-0: Pico SDK + CMake + Ninja

**Status**: Accepted (pre-Phase-0)
**Decision**: Use the official Raspberry Pi Pico SDK with CMake (Ninja generator). `CMAKE_GENERATOR=Ninja` is set in shell environment.
**Rationale**: Standard, well-supported, dual-target ready (`-DPICO_BOARD=pico` / `pico2`). Ninja is faster than Make for incremental builds and integrates better with clangd's `compile_commands.json`.
**Tradeoffs**: Requires Ninja installation. Negligible.
