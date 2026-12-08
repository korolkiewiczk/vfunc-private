# Random gap positions (1.6)

Requested change: every ring receives a randomized opening direction, preserving the existing opening-size progression. Each generated course copies all metadata and gates from the course template, then replaces angle only. Half-gaps, ring ticks/counts, course length, calculated deadline, steering, and speed controls remain unchanged. Scoring now depends on crossing speed; see README.

The pure core owns the current course and a private xorshift32 stream with rejection-sampled bounded draws. The platform seeds the initial game from SDL's high-resolution timing counters after loading assets. Tests supply explicit seeds for reproducibility; production exposes no seed or diagnostic options. RNG is consumed only during course generation, independently of frames, input cadence, lighting and audio.

A session seed is chosen once at application launch. Each map resets its RNG to a stream derived from this seed and its map index before generation. Ready/start, collision or timeout retries, campaign replay, navigation, pause, help and focus loss all preserve that map's layout. Restarting the application supplies a new seed. Navigation order cannot change a map's gaps.

Positions use 72 five-degree directions around the entire circumference. Selection respects the time between rings at the course-specific validation speed, capped at 4x, with 0.2 seconds of steering reaction margin. Offline ray tests restrict each angle's maximum approach turn so the rail and at least one cyan edge are visible at the same validation speed for the turn plus 0.2 seconds of reaction and sampling margin. The 35.5-unit depth bound also prevents relying on a ring outside the rendered view. Speeds above a course's validation speed can reduce reaction time further.

A backward viability pass rejects random choices that would leave no valid continuation later in the course. The run then draws uniformly from eligible next directions. This is conditional randomness, not a uniform draw over all full-course sequences. The bundled tables admit paths on every course. A defensive authored-course fallback exists for malformed replacement tables; it is not used by the bundled content tested across the seed suite.

The visibility table is 62,640 bytes and is compiled into the core. Generation uses bounded stack arrays, without per-frame RNG, expression evaluation, ray casting or heap allocation. The platform now caches only the current ring geometry and rebuilds it when the course revision changes, keeping rendering and collision data synchronized after retries. This replaces the former cache of all eight courses.

## Regenerating geometry constraints

`tools/generate_gaps.cpp` is an offline developer tool and is not linked into the game or desktop packages. It reads the bundled mesh files and template gate widths/ticks and emits `src/game/gap_options.h`. After changing surface geometry, period, sampling or gate widths/ticks, regenerate it and run the random-course tests.

From the project directory on the supported Windows build host, first run `build.bat --target core --test`, then use PowerShell:

```powershell
$env:PATH = (Resolve-Path 'dependencies\windows-x64\bin').Path + ';' + $env:PATH
& '.\dependencies\cmake\bin\cmake.exe' --build build/core-release --target gapgen
& '.\build\core-release\gapgen.exe' assets src/game/gap_options.h
.\build.bat --target core --test
```

The same files and commands are included in standalone sources. The generator is an excluded native target; it never runs during a normal game build.

## Validation

The seeded test suite checks all thirty courses over 64 seeds and real retries, exact preservation of each gap width and gate tick, variation of every ring across seeds, steering reachability and stable preview/pause/help/focus behavior. Independent ray checks inspect every generated gate for four seeds. Sixteen seeded campaigns clear all courses at their validation speeds before the deadlines. Four further campaigns steer only after visibility plus 0.2 seconds, and also clear all courses. Scoring now multiplies ring points by crossing speed. Software-rendered frames and ring geometry are identical after retry. Tests also revisit maps to verify navigation-independent layouts. Rebuilding the native generator reproduces the checked-in table byte for byte. These are automated rule/geometry tests, not human playthroughs or timing benchmarks.
