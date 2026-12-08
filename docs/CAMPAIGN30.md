# Thirty-course campaign (1.6)

The requested expansion retains the first eight courses and adds 22 bounded parametric surfaces. Every course is a swept closed cross-section with a periodic guide; this keeps the tunnel and angular gap rules consistent. These are traversable open tubes, not sealed solids. All resources are expressions evaluated once by fEval at startup on the shared 48x48 mesh.

## Time progression

For one-based course number L:

```
target real-time budget = 100 + 1.5*(L-1) seconds
rings = 30 + 2*(L-1)
required multiplier = .6 + .4*(L-1)/9  (L <= 10)
required multiplier = L/10            (L >= 10)
nominal course time at 1x = target budget * required multiplier
limit = nominal course time / required multiplier
```

The implementation uses exact integer ratios and rounds nominal distance and deadline upward to 120 Hz steps. Limits grow from 100 to 143.5 seconds (intermediate rounding adds at most a few hundredths). Closed tracks require one complete geometric lap. The speed control still caps at 4x and each attempt starts at 1x; higher speed permits an earlier finish. See [spatial tracks](../doc/spatial-tracks.md) for the current six chapters, arc-length mapping and rendering modes. The profile catalog below records the original profile families; the current exact surface expressions are shipped in assets/*.TXT.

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

## Geometry

Regular n-gon prisms use the polar radius `cos(pi/n) / cos(t - 2*pi/n*floor((t+pi/n)/(2*pi/n)))`. Signed powers of sine/cosine produce Lame profiles; exponent 2 produces a diamond, exponent 3 produces an astroid and exponent 0.5 produces a squircle. The Cassini section uses the positive radial branch of its quartic. Polar roses and harmonic combinations produce closed lobed profiles; the superformula uses a bounded positive denominator. Guides combine sine/cosine harmonics in s. Their scale and period bound curvature while allowing corners to hide distant rings.

Each section center is now the mean of all 48 samples, interpolated longitudinally. The old opposite-vertex midpoint works for centrally symmetric profiles but biases triangles and odd-lobed shapes. Renderer and independent ray checks now both support these asymmetric profiles. Signed fractional powers amplify trig roundoff near cusps; seam tests allow 1e-6 world units, while retaining the original analytic cylinder checks at their original precision.

The shape expressions and sampling period for all courses are listed below. The third expression is s and the forward mapping is distance / period * 2*pi.

### 1. Cylinder (TUNNEL.TXT, period 48)

```text
x = cos(t)
y = sin(t)
```

### 2. Ellipse (ELLIPSE.TXT, period 54)

```text
x = 1.18*cos(t)
y = 0.83*sin(t)
```

### 3. Twisted Square (SQUARE.TXT, period 64)

```text
x = (1-0.15*cos(4*(t+s)))*cos(t)
y = (1-0.15*cos(4*(t+s)))*sin(t)
```

### 4. Iris Rosette (IRIS.TXT, period 60)

```text
x = (1+0.16*cos(4*t)+0.08*cos(2*s))*cos(t)
y = (1+0.16*cos(4*t)+0.08*cos(2*s))*sin(t)
```

### 5. Helical Core (HELIX.TXT, period 56)

```text
x = 0.56*cos(s)+1.08*cos(t)
y = 0.46*sin(s)+0.91*sin(t)
```

### 6. Serpent Gallery (SERPENT.TXT, period 52)

```text
x = 2.5*sin(s)+0.4*sin(3*s)+1.08*cos(t)
y = 1.1*sin(2*s)+(0.9+0.12*cos(3*s))*sin(t)
```

### 7. Crystal Folds (CRYSTAL.TXT, period 96)

```text
x = 2.4*cos(s)+0.35*cos(3*s)+(cos(t)+0.13*cos(3*t))*cos(s)-(sin(t)-0.13*sin(3*t))*sin(s)
y = 1.4*sin(2*s)+(cos(t)+0.13*cos(3*t))*sin(s)+(sin(t)-0.13*sin(3*t))*cos(s)
```

### 8. Knot Labyrinth (KNOT.TXT, period 120)

```text
x = 2.3*sin(s)+0.7*sin(3*s)+(1+0.16*cos(6*t+2*s))*cos(t+s)
y = 1.7*cos(2*s)+(0.86+0.14*cos(6*t+2*s))*sin(t+s)
```

### 9. Triangular Prism (TRIANGLE.TXT, period 84)

```text
x = 0.8*sin(s)+1.3*(cos(pi/3)/cos((t)-2*pi/3*floor(((t)+pi/3)/(2*pi/3))))*cos(t)
y = 0.3*sin(2*s)+1.3*(cos(pi/3)/cos((t)-2*pi/3*floor(((t)+pi/3)/(2*pi/3))))*sin(t)
```

### 10. Pentagon Vault (PENTAGON.TXT, period 90)

```text
x = 1.2*cos(s)+1.16*(cos(pi/5)/cos((t+s)-2*pi/5*floor(((t+s)+pi/5)/(2*pi/5))))*cos(t+s)
y = 0.5*sin(s)+1.16*(cos(pi/5)/cos((t+s)-2*pi/5*floor(((t+s)+pi/5)/(2*pi/5))))*sin(t+s)
```

### 11. Superellipse (LAME.TXT, period 94)

```text
x = 1.3*sin(s)+1.07*sgn(cos(t))*abs(cos(t))^.6
y = 0.6*sin(2*s)+0.92*sgn(sin(t))*abs(sin(t))^.6
```

### 12. Hexagon Maze (HEXAGON.TXT, period 98)

```text
x = 1.5*sin(s)+1.13*(cos(pi/6)/cos((t+s)-2*pi/6*floor(((t+s)+pi/6)/(2*pi/6))))*cos(t+s)
y = 0.6*cos(2*s)+1.13*(cos(pi/6)/cos((t+s)-2*pi/6*floor(((t+s)+pi/6)/(2*pi/6))))*sin(t+s)
```

### 13. Diamond Twist (DIAMOND.TXT, period 104)

```text
x = 1.4*cos(s)+1.35*sgn(cos(t+s))*abs(cos(t+s))^2
y = 0.7*sin(s)+1.35*sgn(sin(t+s))*abs(sin(t+s))^2
```

### 14. Cassini Oval (CASSINI.TXT, period 108)

```text
x = 1.5*sin(s)+1*((0.36*cos(2*t)+(1.4641-0.1296*sin(2*t)^2)^0.5)^0.5)*cos(t)
y = 0.6*sin(2*s)+0.9*((0.36*cos(2*t)+(1.4641-0.1296*sin(2*t)^2)^0.5)^0.5)*sin(t)
```

### 15. Squircle (SQUIRCLE.TXT, period 112)

```text
x = 1.6*cos(s)+1*sgn(cos(t))*abs(cos(t))^.5
y = 0.7*sin(2*s)+1*sgn(sin(t))*abs(sin(t))^.5
```

### 16. Trefoil Flower (TREFOIL.TXT, period 116)

```text
x = 1.7*sin(s)+1.08*(1+0.12*cos(3*t+s))*cos(t)
y = 0.8*cos(2*s)+1.02*(1+0.12*cos(3*t+s))*sin(t)
```

### 17. Octagon Spiral (OCTAGON.TXT, period 120)

```text
x = 1.8*cos(s)+1.12*(cos(pi/8)/cos((t+s)-2*pi/8*floor(((t+s)+pi/8)/(2*pi/8))))*cos(t+s)
y = 0.8*sin(s)+1.12*(cos(pi/8)/cos((t+s)-2*pi/8*floor(((t+s)+pi/8)/(2*pi/8))))*sin(t+s)
```

### 18. Astroid Vault (ASTROID.TXT, period 126)

```text
x = 1.7*sin(s)+1.5*sgn(cos(t))*abs(cos(t))^3
y = 0.7*sin(2*s)+1.5*sgn(sin(t))*abs(sin(t))^3
```

### 19. Pentafolium (PETAL5.TXT, period 130)

```text
x = 1.8*cos(s)+1.1*(1+0.13*cos(5*t+2*s))*cos(t)
y = 0.9*sin(2*s)+1.04*(1+0.13*cos(5*t+2*s))*sin(t)
```

### 20. Sixfold Rose (ROSE6.TXT, period 134)

```text
x = 1.9*sin(s)+1.08*(1+0.12*cos(6*t+s)+0.03*cos(12*t))*cos(t)
y = 0.9*cos(2*s)+1.03*(1+0.12*cos(6*t+s)+0.03*cos(12*t))*sin(t)
```

### 21. Lissajous Tube (LISSA.TXT, period 140)

```text
x = 2*sin(s)+0.2*sin(3*s)+1.13*(1+0.07*cos(4*t+2*s))*cos(t)
y = 1.1*sin(2*s)+0.97*(1+0.07*cos(4*t+2*s))*sin(t)
```

### 22. Gear Gallery (GEAR.TXT, period 144)

```text
x = 2*cos(s)+1.12*(1+0.10*cos(8*t)+0.03*cos(4*s))*cos(t)
y = 1*sin(2*s)+1.03*(1+0.10*cos(8*t)+0.03*cos(4*s))*sin(t)
```

### 23. Helical Flutes (FLUTED.TXT, period 148)

```text
x = 2.1*cos(s)+1.08*(1+0.12*cos(6*t+2*s))*cos(t+s)
y = 1.1*sin(s)+1.08*(1+0.12*cos(6*t+2*s))*sin(t+s)
```

### 24. Dodecagon (POLY12.TXT, period 152)

```text
x = 2.1*sin(s)+1.1*(cos(pi/12)/cos((t+s)-2*pi/12*floor(((t+s)+pi/12)/(2*pi/12))))*cos(t+s)
y = 1.1*cos(2*s)+1.1*(cos(pi/12)/cos((t+s)-2*pi/12*floor(((t+s)+pi/12)/(2*pi/12))))*sin(t+s)
```

### 25. Seven Point Star (STAR7.TXT, period 158)

```text
x = 2.2*cos(s)+1.12*(1+0.14*cos(7*t+s))*cos(t)
y = 1.1*sin(2*s)+1.06*(1+0.14*cos(7*t+s))*sin(t)
```

### 26. Accordion (BELLOWS.TXT, period 162)

```text
x = 2.2*sin(s)+1.12*(0.99+0.1*cos(3*s)+0.08*cos(6*t+s))*cos(t)
y = 1.2*cos(2*s)+1.08*(0.99+0.1*cos(3*s)+0.08*cos(6*t+s))*sin(t)
```

### 27. Eightfold Rose (ROSE8.TXT, period 166)

```text
x = 2.3*cos(s)+1.1*(1+0.12*cos(8*t+2*s))*cos(t)
y = 1.2*sin(2*s)+1.04*(1+0.12*cos(8*t+2*s))*sin(t)
```

### 28. Fourier Crown (FOURIER.TXT, period 172)

```text
x = 2.3*sin(s)+1.1*(1+0.08*cos(3*t)+0.06*sin(5*t+s)+0.04*cos(7*t))*cos(t)
y = 1.2*cos(2*s)+1.05*(1+0.08*cos(3*t)+0.06*sin(5*t+s)+0.04*cos(7*t))*sin(t)
```

### 29. Superformula (SUPER.TXT, period 176)

```text
x = 2.4*cos(s)+1.04*((abs(cos(1.5*t))^4+abs(sin(1.5*t))^4)^(-0.3))*cos(t)
y = 1.3*sin(2*s)+0.98*((abs(cos(1.5*t))^4+abs(sin(1.5*t))^4)^(-0.3))*sin(t)
```

### 30. Harmonic Knot (FINAL.TXT, period 180)

```text
x = 2.4*sin(s)+0.25*sin(3*s)+1.1*(1+0.10*cos(8*t+s)+0.04*cos(3*s))*cos(t+s)
y = 1.3*cos(2*s)+1.04*(1+0.10*cos(8*t+s)+0.04*cos(3*s))*sin(t+s)
```

## Reachability and difficulty

The first eight courses retain their gate counts, spacing and exact opening-width progression. Courses 7 and 8 have longer curve periods (96 and 120 instead of 48 and 60), because the old tight bends left no viable random continuation under the new speed policy. Their equations and width progression are preserved. The 22 new courses each have 29 rings; their opening half-widths narrow progressively from 29-to-20 degrees on course 9 to 22-to-14.5 on course 30. The ship still has a 7-degree half-width and rotates at 240 degrees per real second.

For each course, `validationSpeed = min(4, ceil((requiredAverage + 0.15) * 4) / 4)`. Randomization reserves 0.2 seconds of reaction time both in the interval between rings and in visible approach time at that speed. The offline table checks the target rail and at least one cyan edge, rejects directions outside the bounded rendered depth, and keeps only candidates that admit a complete continuation. Later courses therefore use stricter turn constraints instead of requesting impossible full-circle changes at high speed. Unchanged RNG rules still give new positions on retries and preserve layout during pause/help.

The rule test checks 64 seeds across all 30 courses and retries. Sixteen seeded campaigns use the course validation speeds and finish within the calculated deadlines. A separate four-seed pilot starts steering only after the current gap is visible and 0.2 seconds have elapsed, sampling visibility every four simulation steps. It clears all 30 courses, including 4x on the last courses. This is automated geometry/rules validation; a human campaign playthrough and physical-device performance are not claimed.

The expanded campaign has 850 rings, 2,122 nominal seconds and a maximum score of 100,000. Mesh storage is approximately 1.65 MiB; the precomputed random-gap table is 62,640 bytes. Rendering still uses the same bounded number of wall panels and does not evaluate formulas per frame. Eight wall color schemes repeat across the thirty geometries.
