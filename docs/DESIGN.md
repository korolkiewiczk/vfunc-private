# Design and fidelity

## Game rules

- At 1x the ship advances at 8 track units per second; Up/Down changes forward speed between 0.25x and 4x. A fixed 120 Hz simulation consumes elapsed nanoseconds while retaining the fractional step.
- Left and right rotate at 240 degrees per second, or two degrees per step. Simultaneous left and right cancel. The ship starts at the bottom at 0 degrees; right initially moves it toward screen right.
- The ship occupies 14 degrees. Openings narrow along each course and across the campaign. The inclusive clearance is the opening half-angle minus 7 degrees. The comparison allows a 1e-9 degree tolerance.
- Each attempt has randomized gap angles while retaining every gate tick and opening half-width. A bounded lookahead chooses reachable continuations using precomputed visibility constraints; see [Random gaps](RANDOM_GAPS.md).
- Rings use a zero-thickness scoring plane. The simulation tests the ship angle at the longitudinal crossing, using the shortest angular interpolation. Collision and score use the game course and are independent of rendered triangles.
- Clearance awards 100 points multiplied by the speed at the crossing, once; impact ends the attempt. Completion awards 500 points per course. Enter advances from the result screen. A retry preserves the score banked on completed courses. The current campaign has 1,770 rings; its theoretical 4x score ceiling is 723,000 including completion bonuses.
- Each course has a calculated active-time deadline: required average speed follows the anchors 0.6x at course 1, 1x at 10, 2x at 20 and 3x at 30; the deadline is nominal length / required speed, rounded up to one 120 Hz step. Time expiry ends the attempt without a completion bonus. Reaching the finish exactly at the deadline succeeds. See [Time limits](TIME_LIMITS.md).
- F1 overlays help and stops active simulation. Escape closes help while preserving the previous state. Loss of focus clears held keys and pauses. A single elapsed sample is capped at 250 ms to avoid a long catch-up after an external stall.
- The Ctrl+N / Ctrl+M map switch wraps at the ends, clears steering and the accumulated score, and loads the destination's ready screen.

## Course geometry

Cylinder uses the original circular profile byte for byte. Ellipse changes the axis scales. Twisted Square uses a fourfold radial term whose phase advances down the tunnel. Iris Rosette uses a fourfold profile whose width changes along the track. Helical Core translates an oval profile along a shallow helix. The 29 added surfaces are new expressions in VFUNC's file format. Serpent Gallery adds alternating bends and elevation. Crystal Folds twists faceted sections along a winding centerline. Knot Labyrinth combines six lobes, cross-section rotation and compound bends.

fEval samples each surface onto a 48 by 48 periodic grid at startup. The projection interpolates the same grid for the walls, obstacle edges, and ship rail. The camera follows its own section center and aims toward the ship section using a four-unit lookahead. Angles, gate spacing, clearances and score remain in the shared simulation. The renderer retains 24 visible strips of 24 panels, split additionally at each visible gate depth, and stores about 1.65 MiB of sampled geometry for all thirty tracks.

## Original preservation

`original-game/` contains the exact bytes of the supplied VFUNC executable, Polish README, scene examples, icon, Code::Blocks project and source files, and fEval materials including the separate example application. The snapshot excludes the implementation brief, IDE layouts, dependency lists, backups, and the per-user Visual Studio settings file. The original workspace directory remains intact. `original-sha256.txt` records SHA-256 for each included relative path.

| Original | Phase Runner | Evidence and scope |
|---|---|---|
| Free Win32/WGL camera with keyboard and mouse controls | Fixed axial camera, automatic forward travel, circumferential steering | Requested game rules replace visualizer navigation. Original executable startup observed separately. |
| Parametric curves and surfaces with configurable bounds and sampling | Thirty bounded single-surface resources evaluated at startup using fEval | The first scene is the original `cylinder.txt`. The analytic cylinder test verifies coordinates and dimensions. |
| x/y/z expressions and variable `time` | Original x/y form the radial section, with positive y down on screen. The s parameter selects the longitudinal section. `time` is held at zero. | The camera follows the current section along the forward axis. The first and last angular columns close the seam. The renderer repeats a short sampled section. |
| Wireframe, light, transparency, animation, and hot reload | Lit, flat-color and hidden-line wireframe strips with ribs and bright gaps | Requested Tab mode switching and diagonal directional light. Scene editing, arbitrary curves, transparency and live expression animation remain in the original application. |
| Frame-dependent movement and manual mesh/context lifetime | Elapsed-time simulation, bounded mesh allocation, RAII and SDL lifecycle | Legacy camera order, normals, reload and resize code are outside the new presentation path. The new game renderer computes normals for directional face lighting; original legacy normals remain untouched. |

The fEval adapter validates the supported expression grammar, caps the file to 2 KiB, checks finite bounds and coordinates, and limits each mesh dimension to 128 cells. The game samples 48 cells around and 48 along. It evaluates nonrandom arithmetic expressions in its supported grammar and the thirty bundled periodic surfaces are the supported game assets. The adapted parser uses pointer-sized symbol entries and explicit `CEval<double>` template instantiation in its own translation unit. It checks token and numeric sizes and clears partial trees when compilation fails. The frozen original retains its original compiler assumptions and private members.

## Rendering and DOS budget

The draw order is background, a merged far-to-near stream of wall strips and rings, then ship and HUD. Nearer wall faces cover distant rings, including gap cues around corners. The bounded forward view and shallow changes in profile allow a bounded painter pass. Windows uses SDL's batched geometry renderer and browser uses SDL's OpenGL ES 2 renderer under WebGL. Both share the DOS triangle stream and use aspect-preserving placement. This replaces a custom 3D shader and per-pixel z-buffer with a fixed projection and explicit depth order.

DOS uses SDL's DOS video driver, explicitly selects mode 13h, and draws directly into an indexed 320x200 surface. The VGA transfer is 64,000 bytes per frame, without a render-time RGB conversion. The working budget is a 486-class FPU, 16 MiB RAM, VGA mode 13h and DPMI. The DOSBox-X profile fixes normal core, 486old, 23,880 cycles, and 32 MiB guest RAM. The display callback is capped at 30 Hz; simulation remains 120 Hz. The scene uses 24 visible strips of 24 wall panels, subdivided at visible obstacle planes. Diagonal lighting uses six shade banks alongside the original colors, totaling 203 VGA entries. Gap and ring unit vectors are precomputed for all gates; no expression trees are traversed while drawing. The renderer allocates no per-frame heap storage on DOS. The profile is a validation target and a physical frame rate has not been measured.

TinyGL was investigated at the API level. Its z-buffer is 16-bit. The candidate's SDL3 example presents a true-color buffer and does not demonstrate a direct indexed mode 13h path. True-color presentation would require a compatible VESA path or another conversion pass, while this fixed-view track can render in depth order. The selected native indexed SDL3 backend keeps the smaller transfer and avoids adding an unused dependency. See the [TinyGL z-buffer](https://github.com/erysdren/TinyGL/blob/main/source/zbuffer.h), [TinyGL SDL3 example](https://github.com/erysdren/TinyGL/blob/main/examples/ui_sdl3.c), and [SDL DOS notes](https://wiki.libsdl.org/SDL3/README-dos).

## Build infrastructure

The project carries its own build tooling and dependency lock. SDL revision `4a17e772ea9a4ff77dd10fa6ea6f45fc6731eb01` is included under `dependencies/sdl`; the pinned compiler and platform toolchains are installed into this project on demand. Its web content supplies the four download cards, including the original Windows visualizer.

See [Geometry and lighting](GEOMETRY_LIGHTING.md) for the 1.2 drawing and corner-visibility changes.

See [Thirty-course campaign](CAMPAIGN30.md) for the equation catalog, time anchors, width progression and validation at the actual course speeds.

## Player features

Requested changes add session-stable randomized layouts, speed-weighted scoring, parametric 3D medal figures, personal records, first-map flight school and persistent settings. These extend Phase Runner; the original visualizer and its frozen assets remain unchanged. See README for the current rules and storage locations.

## Bitmap typography

| Previous feature | Current equivalent | Deviation and reason | Evidence |
|---|---|---|---|
| Handwritten 5x7 uppercase bitmap font | Phase TeX Atlas, derived offline from Latin Modern Roman 7 Bold | Requested LaTeX-style typography; revised to at least 4x glyph resolution after the first low-resolution attempt | Alpha atlas, filtered DOS coverage and native/indexed renderer fixtures |

The source face is rasterized directly at 72 px, eight times the logical 9 px
size in both axes. `assets/fonts/phase-tex-atlas.png` holds 95 printable ASCII
glyphs in a 1600x552 grayscale alpha atlas with transparent gutters. The
committed headers embed its pixels and metrics, so game builds and runtime
need neither a font engine nor external font files. Proportional spacing and
tabular digit advances retain the existing panel dimensions.

Windows and web queue textured glyphs over panel geometry, drawing the alpha
atlas with linear filtering at the actual viewport scale. A 4x window filters
the 8x source for body text; headings at twice the logical size use the source
at its native resolution. Font texture upload happens once per renderer.

DOS retains its 320x200 indexed surface. Offline area filtering produces
coverage maps at logical 0.8x, 1x and 2x, including proper filtered headings, avoiding
per-frame resampling. Six text colors each receive three intermediate shades
against the HUD panel background, keeping the complete VGA palette at 253
entries. This replaces hard thresholded pixel outlines with five coverage
levels including transparent and opaque. The high-resolution alpha atlas is
excluded from the DOS executable.

Regenerate with `python tools/generate_tex_font.py`, using Pillow 12.3.0 /
FreeType 2.14.3. The original OTF and licenses are in `assets/fonts/`.
