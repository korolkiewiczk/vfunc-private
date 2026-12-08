# Spatial tracks

`src/core/track.h` defines six chapters of five world-space centerlines:

| Maps | Chapter | Geometry |
| --- | --- | --- |
| 1–5 | First bends | Straight, horizontal and vertical waves, combined wave, open helix |
| 6–10 | Spatial loops | Circle, saddle, triple wave loop, spatial figure eight, toroidal coil |
| 11–15 | Braids | Closed toroidal coils with 3 through 7 minor turns |
| 16–20 | Torus knots | (2,3), (2,5), (2,7), (2,9), (2,11) windings |
| 21–25 | Harmonic knots | (3,5), (3,7), (3,8), (3,10), (3,11), with radial modulation |
| 26–30 | Labyrinths | (4,5) through (4,13), odd minor windings and two extra harmonics |

Curves use arc-length lookup tables. Parallel transport and distributed loop
closure correction keep frames continuous through vertical tangents and lap
seams. Closed-curve scale is derived from its arc length so one complete lap
equals the course's flight distance.
The existing surface expressions supply the local cross-section and its
offset within the moving frame.

## Campaign pacing

Map `i` (zero based) has `30 + 2*i` rings. Required average speed ramps linearly
through maps 1=.6x, 10=1x, 20=2x and 30=3x. A target real-time budget of
`100 + 1.5*i` seconds determines distance: budget times required speed, rounded
up to one simulation step. The actual deadline is the distance divided by
required speed, rounded up again (at most a few hundredths above the target).
Closed maps finish after exactly one complete geometric lap. Open maps retain
at least sixty seconds at 1x. Higher throttle can finish a course sooner.
Gate widths retain room to react. Offline visibility analysis and the reactive
pilot use a quarter-step speed above the required average, including the
initial acceleration from 1x.

The bottom-right HUD shows schedule balance as a percentage of the total time
budget: `100 * (progress - elapsed / limit)`. Zero has no colored bar; time
gained fills green to the right of center, and time lost fills red to the left.
The value rounds to one decimal without negative zero. Both bar halves saturate
at 25% of the budget; the number continues to show the actual margin. The upper
clock still shows remaining seconds, and a timed-out run retains its deficit.

Tab cycles through smooth lighting (default), the original facet lighting,
flat colors and wireframe. Smooth lighting interpolates vertex intensities from
normals sampled across and along the world-space tunnel. Windows and web use
continuous RGB interpolation; DOS uses the existing indexed shade banks.

The renderer places each cross-section in a tangent frame, positions the
camera inside that frame, and aims at the ship's world-space position.
Perspective uses camera-space depth. Frame evaluation is cached per slice.
The ship's screen orientation follows its projected radial position.

Offline gate analysis uses the same centerlines and frames. Visibility rays
intersect intermediate section planes in 3D before testing containment in
the section polygon. Regenerate `src/game/gap_options.h` with `gapgen` after
editing either centerlines or surface assets.

The renderer retains ordered tunnel strips rather than a general scene depth
buffer. It renders the forward corridor. Walls and ribs are clipped against
the camera near plane; a close first strip covers the viewport boundaries.
The ready screen shows a rotating centerline about 20 pixels high: one complete
loop for closed tracks and a 160-unit fragment for open tracks. Its animation
clock is independent of gameplay and refreshes at 30 Hz.

Windows and web replace the centerline sketch with a separate native-resolution
surface preview (`render/track_preview.cpp`). Like the original VFUNC surface
renderer, it samples a parametric mesh and interpolates vertex lighting from
surface normals. The material is red with directional lighting, fill light and
a specular highlight. A depth buffer resolves crossings. Rendering at twice the
physical thumbnail dimensions and downsampling smooths silhouettes. Tube width
is exaggerated for legibility; open fragments have end caps. The desktop/web
canvas maps geometry directly to output pixels, and the preview texture is
never routed through a 320x200 framebuffer. DOS uses the same surface renderer
with a 128-by-12 mesh, the same depth-buffer visibility, and a dedicated 32-shade
red VGA material. Its 36x24 preview refreshes at 10 Hz on the existing 486
profile; gameplay's update rate is unchanged. Trigonometric rotation values are
computed once per frame, and the specular power uses repeated multiplication.
