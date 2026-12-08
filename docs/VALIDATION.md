## F4 ship-follow camera

- PASS: all four Release core test suites. A render probe checks the ship nose stays at (160,149), corresponding to ship center (160,156), on all 30 surfaces at four angular positions and in each Tab drawing mode (480 views).
- PASS: isolated SDL integration test with dummy video/audio verifies F4 persists immediately, leaves simulation position/angle unchanged, and survives application restart. Configuration round-trip tests include `follow_camera`.
- Inspected: `build/core-release/camera-comparison.png` compares fixed and following views at the same simulation state. HUD stays upright; the ship moves from the side to bottom center as the corridor rotates.
- PASS: Windows x86/x64, DOS32 and Web/WASM Release builds. A missing two-argument hypot overload in the DOS library was replaced with sqrt(x*x+y*y); render tests passed again afterward.
- NOT RUN: manual flight with the new camera, audio listening, actual DOS/browser runtime and benchmarks. Offline render probes do not establish visibility/reaction fairness from the offset follow-camera viewpoint.

## Percentage-based medal thresholds

- Nominal score includes ring points at the map's required speed plus the fixed 500-point clear bonus. Silver requires 125%, gold 150%, rounded up to integer points. Thresholds cannot exceed the score for all crossings at 4x plus the bonus. Saved medal ranks are recalculated from existing record scores on load.
- Maps 27-30 exceed the 4x ceiling at the unmodified 150% threshold. Their gold thresholds are respectively 33,300 / 34,100 / 34,900 / 35,700 points.
- PASS: automated max-speed steering pilots clear each of maps 27-30 and earn gold across 16 seeds per map (64 completed runs). These pilots know upcoming gate angles; this verifies simulation reachability and scoring, not human reaction or visibility at 4x.
- PASS: Windows x64 Release rebuild, including the previously locked executable, after the game closed.
- NOT RUN: manual gold attempts, audio listening or actual DOS/browser runtime.

## Portable config, next-map resume and medal presentation

- PASS: all four Release core suites. Progress resumes the next unlocked map, including the new-player and final-map bounds. Render tests distinguish all four medal drawing modes and check twelve rotation angles for changes outside the medal slot.
- PASS: Windows x86 isolated SDL application integration test with dummy video/audio, including next-map resume after restart.
- Inspected: `build/core-release/medal-revision.png`: smooth, facet, flat and wireframe convex-disc medals stay inside the completion panel; the ready screen has records without a trophy or medal-speed thresholds.
- PASS: Windows x86, DOS32 and Web/WASM Release builds. Windows x64 initially hit a running-executable lock; a subsequent rebuild succeeded after the game closed.
- Config now uses `CONFIG.CFG` beside the executable on Windows and DOS; browser storage remains localStorage. Existing local Windows settings were copied from the old preference location to the x86/x64 build folders only where no local config existed. Campaign progress remains in its compatible existing storage.
- NOT RUN: manual playthrough, audio listening, actual DOS/browser runtime and performance benchmarks.

## Player progression and settings (1.7)

- PASS: Release core tests (`build.bat --target core --test`), all four suites. Coverage includes 0.25x/1x/1.5x/4x crossing scores, unchanged earlier points after speed changes, exact deadline scoring, session-stable retries and map revisits across 64 seeds, independent new-seed variation, reactive campaign pilots, configuration round trips and malformed fields, medal thresholds and persistent records.
- PASS: isolated Windows x86 SDL integration test (`appinputtest.exe`, dummy video/audio). Checks normal completion saves, tutorial/help sequencing with frozen flight, launch after three lessons, dismissal after first-map clear, immediate settings saves and application restart restoration. Storage is in memory; no player preferences are touched.
- Inspected: shared software-renderer frames for all three tutorial pages, bronze/silver/gold parametric medal figures, ready-screen records and collision details. Frames are under `build/core-release/`; `player-features.png` is a contact sheet. These are not SDL window captures.
- PASS: Windows x86/x64, DOS32 and Web/WASM Release compilation (`build.bat --target all`). Toolchains were bootstrapped from the project lock.
- NOT RUN: manual playthrough, listening, browser/device runtime checks and performance benchmarks. No packages or hosted releases were published in this update.

## Thirty-course campaign (1.6)

- PASS: Release fast rule, random-gap and software-render tests (`build.bat --target core --test`). The suite checks all 30 surfaces, periodic seams including signed-power cusps, 64 seeds and retries, exact width/tick preservation, steering reachability and visibility at each course's validation speed. The time anchors are 2x at level 10, 3x at 20 and 3.8x at 28-30.
- PASS: sixteen seeded campaigns clear all 30 levels within their deadlines. Four additional campaigns steer only after a gap is visible plus 0.2 seconds of reaction, with visibility checked every four simulation steps; these also clear the whole campaign, including 4x on the last courses. The maximum score remains ring/clear based and is now 100,000.
- Inspected: software-rendered frames for all thirty geometries, including triangular/pentagonal prisms, Lame profiles, Cassini oval, astroid, roses and harmonic surfaces. These are shared-renderer frames, not SDL window captures.
- Courses 7 and 8 needed longer curve periods to admit safe random continuations at the new speed targets; their width progression and equations remain unchanged.
- PASS: Windows x86/x64, DOS32 and Web/WASM Release compilation; fresh packages using package.bat; project-specific verify.verify(project, True) validates the five archives, all thirty track assets, checksums, PE targets, original snapshot bytes and web links. The native gap generator reproduces the 30-course table byte for byte. The pre-existing shared-tooling sync mismatch recorded under 1.2 remains outside this update.
- NOT RUN for 1.6: manual campaign playthrough, interactive Windows/DOS/browser sessions, audio listening, benchmarking, physical DOS/XP/mobile checks and fresh standalone dependency bootstrap.

## Randomized gap positions (1.5)

- PASS: Release fast tests (`build.bat --target core --test`), three suites. Added checks cover 64 seeds across all courses and retries, unchanged width progression/ticks, variation of every ring, deterministic seeded streams, stable ready/pause/help/focus layouts, and reachable continuations. Four seeds additionally check each gate's 1x visibility against independent ray tests. Sixteen seeded campaigns clear all courses before their deadlines for 25,200 points.
- PASS: software-rendered first/retry ring geometry and frames differ. Inspected shared-renderer frames showing different cyan opening directions with unchanged widths.
- PASS: native gapgen target rebuild and regeneration reproduce the checked-in visibility table byte for byte.
- PASS: Windows x86/x64, DOS32 and Web/WASM Release compilation; fresh packages using package.bat; project-specific verify.verify(project, True) validates the five archives, checksums, desktop assets and PE targets, original snapshot bytes and web links. The pre-existing shared-tooling sync mismatch recorded under 1.2 remains outside this update.
- NOT RUN for 1.5: interactive desktop/DOS/browser sessions, human campaign playthroughs, audio listening, benchmarking, physical DOS/XP/mobile checks and fresh standalone dependency bootstrap.

## Calculated time budgets (1.4)

- PASS: Release fast rule and renderer tests (`build.bat --target core --test`). Added calculated deadline/rounding checks, first/last mean speed, real-time countdown at different forward speeds, pause/help/focus freeze, retry/navigation reset, finish just before/exactly at the deadline, a quarter-tick miss and final-level failure at 1x. The full eight-course deterministic test clears at 2.25x with the unchanged 25,200 maximum score.
- PASS: offline HUD pixel checks for the full initial budget, time-independent countdown at 4x, red low-time warning and empty expiry gauge. Inspected shared-renderer frames showing 120 seconds initially, the red warning and TIME EXPIRED. These are software-rendered test images, not captures of SDL windows.
- PASS: Windows x86/x64, DOS32 and Web/WASM Release compilation using build.bat; fresh local packages using package.bat; project-specific verify.verify(project, True) validates the five archives, checksums, PE targets, original bytes and web links. The pre-existing shared-tooling sync mismatch recorded under 1.2 remains outside this update.
- NOT RUN for 1.4: interactive Windows/DOS/browser sessions, human campaign playthrough, audio listening, benchmarking, physical DOS/XP/mobile checks or a fresh standalone bootstrap.

## Speed and HUD update (1.3)

- PASS: Release fast tests (`build.bat --target core --test`). Added coverage for 0.25x/4x limits, quarter-tick motion, held-input repeat and new presses, timestep partition, real-time steering, pause/help/focus freeze, retry/course speed reset, accelerated gate crossing/scoring, finish clamping and speed-dependent ETA. Existing campaign, collision, geometry and occlusion checks still pass.
- PASS: software-rendered HUD pixel checks for 1x = 14/56 pixels, 4x = 56/56 pixels, distance progression and shrinking ETA at 4x. Inspected shared-renderer frames at both speeds for text, gauge placement and ship clearance. These are offline test frames, not SDL window captures.
- PASS: Windows x86/x64, DOS32 and Web/WASM Release compilation (`build.bat`).
- PASS: fresh local packages using package.bat; project-specific verify.verify(project, True) validates the five archives, checksums, desktop assets and PE targets, original snapshot bytes and web download links. The pre-existing shared-tooling sync mismatch recorded under 1.2 remains outside this update.
- NOT RUN for 1.3: interactive desktop/browser/DOS sessions, human playthrough, audio listening, benchmarking, physical DOS/XP/mobile checks and a fresh standalone bootstrap. The 1.2 line-of-sight reaction margin is validated at 1x; choosing higher speed intentionally reduces the available reaction time.

## Geometry and lighting update (1.2)

- PASS: `build.bat --target core --test` (Release). The rules test loads all eight surfaces, checks periodic seams, collision boundaries, timing, level navigation, and pilots the 450-second / 212-ring campaign to 25,200 points. This is a fast deterministic rules test, not a manual playthrough.
- PASS: the independent software-raster test renders visible gates in a straight fixture and confirms zero hazard pixels behind a full corner in Lit, Flat and Wireframe modes. It checks distinct mode outputs and multiple directional-light intensity banks. It also checks line of sight to every new gap for the required steering time plus 0.3 seconds, including at least one cyan edge.
- PASS: Release compilation for Windows x86, Windows x64, DOS32 and Web/WASM using `build.bat`.
- Inspected: eight software-rendered course frames from the test, showing the diagonal face shading, facets and compound bends. These are shared-renderer frames, not captures of SDL windows or physical DOS hardware.
- NOT RUN for this incremental update: interactive Windows/DOS/browser sessions, audio listening, human campaign playthrough and performance benchmarking. Earlier runtime evidence below refers to earlier releases. Physical DOS, XP and mobile device operation remain unverified.

# Validation

## Campaign update (1.1)

- All four Release targets build. The standard release verifier checks the full local site, both Windows PE targets and five downloadable archives. Each desktop archive includes all five track assets.
- The Release core test loads all five surfaces, checks their seams and distinguishing geometry, verifies both directions of map switching with wraparound and attempt reset, and pilots the entire 270-second campaign to 15,300 points. The existing collision, timing, parser, pause and restart checks also run.
- In headless Chrome, keyboard event checks exercised both map navigation directions, wraparound and the alternate browser binding. Captured flights show the ellipse, twisting square, four-lobed iris and helical centerline.
- The DOSBox-X smoke uses the same fixed 486 profile as 1.0 and drives the first track in the packaged game. The map chords themselves are exercised in the shared core and browser tests.
- Windows x86 and x64 are compiled and checked for packaging. Physical hardware and manual campaign completion were not run.

## Original release (1.0)


| Check | Result | Coverage |
|---|---|---|
| Original VFUNC 0.1 | Started | The original executable opened a window titled `VFUNC 0.1 [cylinder]` on the modern Windows host. Window capture did not recover its WGL content. The original source build was not run. |
| Frozen original | Pass | Each SHA-256 entry matches both the supplied project and the preserved copy. The package uses the preserved bytes. |
| Core Release tests | Pass | Inclusive edges, angular wrap, swept interpolation, elapsed-time partitioning, pause and help, restart, single scoring, automatic traversal of the 60-second course, and completion scoring at 3,400 points. Surface tests compare the supplied cylinder with its analytic coordinates, check the one-cell and maximum bounds, and reject malformed or nonfinite expressions. |
| DOS32 Release compile and DOSBox-X smoke | Pass | DJGPP with CWSDPMI. The packaged executable started and returned success under DOSBox-X 2026.10.01, normal core, 486old, 23,880 fixed cycles. Captured VGA frames show the title, F1 help, play, pause, 100 points after passing one ring, impact at the second ring, and successful restart. |
| Windows x86 and x64 Release | Built | Both executables opened windows on the modern Windows host. PE and static runtime import checks passed. The desktop visual and interactive smoke was interrupted when Computer Use was stopped. |
| Browser WASM Release | Pass | The packaged site loaded its HTML, JavaScript, WASM and geometry data from localhost. In Chrome, desktop F1 and web controls opened help, started and paused play, and retried after a ring impact. Touch emulation confirmed that a steering contact was held and that touch cancellation released it. A HEAD request succeeded for each download. |
| Standalone source | Pass | The source ZIP was extracted into a fresh root with no workspace tooling or dependencies. The pinned bootstrap used locally cached archives to install the tools and the native Release core test passed there. |
| Release archives and site | Pass | The project verifier checked five ZIPs, links, SHA-256, archive contents, GUI subsystems, and the original snapshot. |

The initial DOS run hit a SIGILL at the CPUID opcode inside SDL's feature detection. In the pinned SDL source, an output-only asm constraint allowed the compiler to remove the initialized zero that was required when the CPU reported no CPUID. The port applies the matching read/write-constraint fix to a generated DOS build-tree copy. The next iteration exposed SDL's default fullscreen mode selection; specifying the 320x200 indexed mode and assigning a palette to its window surface completed the native VGA path. The shared SDL checkout was not modified.

Windows XP SP3, physical DOS hardware, physical mobile devices, manual completion of the full course, audio listening, and extended performance measurements were **not run**. All publishing is local.

1.2 release delivery: PASS for fresh local packages and the project-specific release verifier (five archives, checksums, required assets, original bytes, Windows PE targets and web links). The aggregate verifier's preliminary shared-tooling sync check is BLOCKED by the pre-existing workspace package.py differing from the installed skill copy; shared tooling was not changed. The same verifier's verify(project, True) release checks ran separately and passed. Independent source bootstrap was not repeated for this incremental update.


## 2026-12-08: LaTeX-style bitmap typography, revised atlas

- PASS: unchanged core rules, random-course and input/progress suites from
  the full core run. The old monochrome-only glyph assertion was updated to
  recognize interpolated edge shades.
- PASS: rebuilt `core-release` and reran `ctest --test-dir build/core-release
  -R phase-render --output-on-failure` with the final 8x atlas. This checks
  visible printable ASCII, measured bounds, centered text, stable digit widths,
  panel label fit and intermediate VGA coverage shades.
- PASS: `build.bat --target all` with the final generated assets; Windows x86,
  Windows x64, DOS32 and web Release builds complete. Final log:
  `build/font-preview/build-all.log`.
- PASS: built the explicit, unpackaged `fontnativetest` target in
  `windows-x64-release` and ran it with `assets build/font-preview`. The actual
  desktop renderer draws its alpha texture onto SDL software surfaces at
  320x200 and 1280x800. This opens no window and uses no real save files.
- PASS: visually inspected native 4x ready/help frames and indexed DOS ready
  frames. Native serif curves remain detailed; DOS headings and small text
  use area-filtered coverage. Text fits existing panels and the full indexed
  palette remains below 256 entries (253).
- Previews: `build/font-preview/font-ready-native-4x.png`,
  `font-help-native-4x.png`, `ready.png`, `help.png` and `alphabet.png`.
- NOT RUN: interactive Windows, DOSBox or browser acceptance, physical DOS
  hardware and performance benchmarking. Offscreen SDL execution validates
  the desktop font draw path, not a particular GPU or physical display.

### Text panel padding follow-up

Ready-panel labels (including NO RECORD YET/BEST) and all F1 manual labels
move up four logical pixels. The top map label moves up three pixels. Panel
geometry and text metrics remain unchanged.

- PASS: affected renderer test (`phase-render`) after rebuilding core-release.
- PASS: Windows x86/x64, DOS32 and web Release builds.
- Native offscreen fixtures cover ready with/without a personal record and
  the F1 manual at 1x and 4x display scales.

### Compact map caption and collision advice

The map caption uses an 80% glyph scale at y=16, centering its visible capital
letters between the clock and the y=26 header divider. DOS receives a separate
area-filtered 0.8x coverage cache from the 8x source; Windows/web use fractional
atlas scaling. Collision advice is shortened to SLOW DOWN BEFORE HARD TURNS
to retain the existing font size with horizontal padding.

Native fixtures include the Ellipse map caption and an actual ring-impact
state at 1x/4x. Layout checks cover the shorter advice and compact metrics.
The DJGPP rounding path uses floor(x+0.5), avoiding its missing std::round
wrapper.

- PASS: final phase-render suite, native offscreen caption/collision fixtures
  and all four Release builds (Windows x86/x64, DOS32, web).
- PASS: visually inspected native Ellipse caption/collision and indexed DOS
  ready frames; caption spacing and collision advice stay inside the panels.
