# VFUNC: Phase Runner

A thirty-course tunnel runner based on Kamil Korolkiewicz's VFUNC 0.1 and fEval. The ship moves forward automatically. Rotate it around the wall and line up with the cyan opening in the next ring.

| Action | Keyboard | Browser |
|---|---|---|
| Steer | Left/Right or A/D | Left/Right buttons |
| Mouse steering | Move left/right; F3 toggles (on by default) | Move left/right; F3 toggles |
| Forward speed | Hold Up / Down (0.25x-4x) | Hold Up / Down buttons |
| Mouse wheel speed | Up speeds up, down slows down; 0.25x per notch | Mouse wheel; 0.25x per notch |
| Start, resume, or retry | Enter or Space | Start / Wznów |
| Pause or resume | Esc | Pauza |
| Drawing mode | Tab: smooth light / facet light / flat / wireframe | Rysowanie / Tab |
| Select course | Ctrl+N / Ctrl+M | Ctrl+N / Ctrl+M or Shift+N / Shift+M |
| Select a completed course before launch | Arrow keys | Arrow keys |
| Help | F1, or Esc to close | Pomoc |
| Toggle sound | F2 | F2 |
| Toggle fixed / ship-follow camera | F4 | F4 |
| Fullscreen | F11 on Windows | Pełny ekran |
| Quit | Q on Windows and DOS | Close or leave the page |

| # | Course | Geometry | Time at 1x | Rings | Required mean | Time limit |
|---:|---|---|---:|---:|---:|---:|
| 1 | Cylinder | Circular cross-section | 60.000 s | 30 | 0.600x | 100.000 s |
| 2 | Ellipse | Wide oval cross-section | 65.417 s | 32 | 0.644x | 101.517 s |
| 3 | Twisted Square | Rotating rounded square | 70.958 s | 34 | 0.689x | 103.008 s |
| 4 | Iris Rosette | Four-lobed cross-section that widens and contracts | 76.633 s | 36 | 0.733x | 104.500 s |
| 5 | Helical Core | Elliptical cross-section on a helical centerline | 82.450 s | 38 | 0.778x | 106.008 s |
| 6 | Serpent Gallery | Winding gallery with alternating bends and elevation | 88.392 s | 40 | 0.822x | 107.508 s |
| 7 | Crystal Folds | Rotating four-sided facets on a winding centerline | 94.467 s | 42 | 0.867x | 109.000 s |
| 8 | Knot Labyrinth | Six-lobed twisted tube with compound bends | 100.683 s | 44 | 0.911x | 110.508 s |
| 9 | Triangular Prism | Regular triangular prism on a bent guide | 107.025 s | 46 | 0.956x | 112.008 s |
| 10 | Pentagon Vault | Rotating regular pentagonal prism | 113.500 s | 48 | 1.000x | 113.500 s |
| 11 | Superellipse | Lame superellipse with exponent 10/3 | 126.500 s | 50 | 1.100x | 115.000 s |
| 12 | Hexagon Maze | Twisting hexagonal prism | 139.800 s | 52 | 1.200x | 116.500 s |
| 13 | Diamond Twist | Diamond (L1) section with axial twist | 153.400 s | 54 | 1.300x | 118.000 s |
| 14 | Cassini Oval | Affine Cassini quartic oval | 167.300 s | 56 | 1.400x | 119.500 s |
| 15 | Squircle | Squircle (L4) section | 181.500 s | 58 | 1.500x | 121.000 s |
| 16 | Trefoil Flower | Three-lobed polar rose | 196.000 s | 60 | 1.600x | 122.500 s |
| 17 | Octagon Spiral | Rotating regular octagon | 210.800 s | 62 | 1.700x | 124.000 s |
| 18 | Astroid Vault | Astroid section | 225.900 s | 64 | 1.800x | 125.500 s |
| 19 | Pentafolium | Five-lobed polar rose | 241.300 s | 66 | 1.900x | 127.000 s |
| 20 | Sixfold Rose | Sixfold harmonic rose | 257.000 s | 68 | 2.000x | 128.500 s |
| 21 | Lissajous Tube | Perturbed 1:2 Lissajous guide | 273.000 s | 70 | 2.100x | 130.000 s |
| 22 | Gear Gallery | Eight-tooth harmonic gear | 289.300 s | 72 | 2.200x | 131.500 s |
| 23 | Helical Flutes | Six helical flutes | 305.900 s | 74 | 2.300x | 133.000 s |
| 24 | Dodecagon | Rotating regular dodecagon | 322.800 s | 76 | 2.400x | 134.500 s |
| 25 | Seven Point Star | Seven-point polar star | 340.000 s | 78 | 2.500x | 136.000 s |
| 26 | Accordion | Longitudinal accordion with six lobes | 357.500 s | 80 | 2.600x | 137.500 s |
| 27 | Eightfold Rose | Eightfold rotating rose | 375.300 s | 82 | 2.700x | 139.000 s |
| 28 | Fourier Crown | Combined 3/5/7 Fourier harmonics | 393.400 s | 84 | 2.800x | 140.500 s |
| 29 | Superformula | Sixfold Gielis superformula | 411.800 s | 86 | 2.900x | 142.000 s |
| 30 | Harmonic Knot | Compound guide with eightfold harmonic ribs | 430.500 s | 88 | 3.000x | 143.500 s |

Each application launch seeds a new challenge from the platform's high-resolution clock. Each map derives its own random stream from that session seed: retries, campaign replays and returning to a map keep identical gaps for the whole application session. Restarting the application creates a new challenge. Gap widths narrow gradually while retaining room to react. Positions use a 5-degree grid and reachable continuations, validated for visibility and steering at each map's validation speed.

Tab cycles smooth directional lighting (default), facet lighting, flat colors and hidden-line wireframe. Smooth lighting interpolates vertex intensities across each triangle using surface normals. Opaque walls hide rings and gap markers around corners in every mode; this is directional shading, without cast shadows. Drawing modes preserve collision rules and timing.

The thirty courses contain 1,770 rings. Each successive course adds two rings; its distance grows with the required speed to retain a gradually increasing real-time budget. Closed figures require exactly one full lap; open courses last at least sixty seconds at 1x. Each cleared ring earns 100 multiplied by the speed at the crossing (0.25x = 25, 1.5x = 150, 4x = 400). Earlier points never change when throttle changes. Each course clear adds a fixed 500 points. The theoretical campaign ceiling is 723,000 points; random layouts are not guaranteed safe at 4x. Enter advances after a course clear, retries the current course after impact, and replays the campaign after the final result. Focus loss pauses an active run and releases steering. On the Web, audio starts after a game action. If the audio device fails, play continues silently.

Speed starts at 1x on each launch/retry/course and changes by 0.25x on press and every 125 ms while Up or Down is held. Steering stays at 240 degrees per real second. High speed makes gaps harder; slow down before blind bends. Pause, help and focus loss freeze the run.

Mouse steering is on by default and F3 toggles it. Horizontal relative movement
steers the ship with the same 240-degree-per-second limit as keyboard input;
the cursor is captured only during active play. Pausing, help and focus loss
release it and discard queued motion. The small M beside the speed readout
indicates that mouse steering is enabled.

Progress is saved immediately after a course clear. After clearing map 4,
the next application launch selects map 5. Arrow keys on the ready
screen select earlier completed maps and return up to the next unlocked
map; continuing after a clear still advances normally. Replaying earlier maps
never lowers the saved milestone. Windows saves in the user's
`VFUNC/PhaseRunner` preference directory, DOS uses `PROGRESS.SAV` beside the
executable, and web uses this site's local storage. Invalid saves start at map 1.

Ctrl+M (next) and Ctrl+N (previous) remain unrestricted course-skip cheats,
including wraparound between maps 1 and 30. They ignore the saved milestone;
selecting a course alone does not save it as completed.

The footer has three gauges: speed at left (1x = quarter full, 4x = full), distance completed in the middle, and schedule balance at right. Balance is `100 * (distance fraction - elapsed time / total time limit)`: +0.0% means exactly on required pace, positive values grow a green bar to the right, and negative values grow a red bar to the left. Each half reaches full scale at a 25% budget margin. The top clock retains the remaining seconds. Time and balance stop during pause/help/focus loss. Running out of time ends the attempt with TIME EXPIRED. Tab still changes drawing modes; Q still quits on desktop.

The required average rises linearly from .6x on map 1 to 1x on map 10, then 2x on map 20 and 3x on map 30. Real-time budgets grow from 100 to 143.5 seconds. Distance is derived from that budget multiplied by the required speed, rounded up to one 120 Hz step; each actual deadline is then calculated as `nominal course time / required speed`. Faster throttle can finish a course sooner. The ready screen shows the limit and required average. Finishing exactly at the deadline counts as a clear. See [spatial tracks and pacing](doc/spatial-tracks.md) for the six chapters and full-lap geometry.

New geometry includes regular prisms, Lame superellipses, a Cassini oval, an astroid, polar roses, Lissajous guides, Fourier profiles and a Gielis superformula. See [the course and equation catalog](docs/CAMPAIGN30.md).

## Run locally

From this directory on a Windows 10/11 x64 build host:

```bat
build.bat
run_windows.bat --arch x64
run_windows.bat --arch x86
run_dos.bat
run_web.bat
```

The project includes its build scripts, pinned dependency lock and SDL source. On first build, the selected CMake, compiler and platform toolchains are downloaded into this directory.

Double-click **run_windows.vbs** for console-free Windows startup. In an extracted Windows ZIP, launch **VFUNC.exe** with the supplied track **.TXT** files beside it. In an extracted DOS ZIP with a 486-class FPU, 16 MiB RAM, VGA and DPMI available, run **PLAY.BAT**. **CWSDPMI.EXE** is included. The workspace DOS launcher starts the pinned DOSBox-X using the project profile.

The Web launcher serves a fresh localhost server. Use `run_web.bat --no-browser` to print its URL without opening a browser, or `run_web.bat --release` for the packaged site and its downloads.

## Build and package

```bat
build.bat --target core --test
build.bat --target windows-x64 --config Debug
build_dist.bat
```

`build.bat` defaults to the four Release targets. `package.bat` assembles an existing set of Release outputs under `dist/`. The standalone source ZIP includes the pinned bootstrap and builds with no second game or installed skill. The Windows x86 build targets XP SP3/SSE2. See the validation report for runtime coverage.

- [Design and fidelity](docs/DESIGN.md)
- [Validation](docs/VALIDATION.md)
- [Original snapshot hashes](docs/original-sha256.txt)

Original application, scenes and fEval by **Kamil Korolkiewicz**. See [NOTICE](NOTICE.txt) and the original Polish credits in [README.TXT](original-game/README.TXT).

## Medals, records and configuration

Bronze rewards completing a course. Nominal points are
`ring count * 100 * required speed + 500`. Silver requires 125% of nominal
points and gold 150%, rounded up to whole points. Both thresholds are capped
at `ring count * 400 + 500`, so a completed run crossing every gate at 4x
always earns gold. Maps 27-30 use this gold cap. The fixed completion bonus
is included when calculating both percentages and the maximum.
A rotating, shallow convex 3D medal appears only after course completion;
Tab selects smooth lighting, facet lighting, flat fill or hidden-line wireframe.
The ready screen shows the best medal name, highest completed-run
score and fastest completion time. These records are independent and persist
across application sessions; each session has a new layout, so they are overall
personal records rather than comparisons against an identical course seed.

Map 1 offers a three-page flight school before launch until the first successful
completion of map 1. Enter/Space (or the web Start button) advances lessons;
Escape closes them. Later maps do not show flight school. Deleting the config
restores it, independently of the existing campaign progress file.

`CONFIG.CFG` stores mouse steering (F3), sound (F2), drawing mode (Tab), desktop
fullscreen (F11), camera mode (F4), tutorial completion and all map records. Windows and DOS store it beside the executable, and web in local storage
under `vfunc.config.v1`. Settings are saved immediately when changed; records are
saved on completion. Missing configuration uses defaults and invalid fields are
ignored. Existing `progress.sav`/`PROGRESS.SAV` remains compatible.

Collision results show the ring number, angular miss beyond safe clearance and
crossing speed. Timeout results show completed distance and pacing advice.

F4 switches between the original fixed camera and a ship-follow view. The
follow view rolls the camera around the forward axis using the actual ship
rail (including twisted sections), then follows its radial offset to keep the
ship at the bottom center. The tunnel rotates around the player; HUD and result
panels stay upright. This is a presentation option: collision angles, controls,
random layouts, scores and timing are unchanged. `follow_camera` is saved in
`CONFIG.CFG` (or browser local storage); missing values use the fixed camera.

The UI uses Phase TeX Atlas, derived from Latin Modern Roman (the Computer
Modern family used by TeX/LaTeX). Glyphs are rasterized at 8x resolution with
alpha coverage. Windows/web draw the detailed atlas at the display scale; DOS
uses area-filtered glyphs in its native indexed 320x200 buffer. Font assets,
licenses and offline regeneration instructions are in `assets/fonts/`.
