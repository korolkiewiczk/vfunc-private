# Speed and footer (1.3; superseded by 1.4)

The ETA design below records 1.3 behavior. Version 1.4 replaces ETA with a real, calculated time budget; see [Time limits](TIME_LIMITS.md).

Requested change: Up accelerates and Down slows forward motion from 0.25x through 4x. Every attempt/course starts at 1x. A press changes speed by 0.25x; holding repeats every 15 real simulation steps (125 ms), independent of keyboard repeat and frame rate. Opposite inputs cancel. Browser held buttons use the same normalized throttle input and release on cancellation, blur and course navigation.

The 120 Hz clock remains real simulation time. Track position is measured in exact quarter-tick units, while steering remains 2 degrees per real step. Every gate crossed in a step is tested with interpolation at its crossing fraction. Forward motion is clamped to the finish, so accelerated steps cannot miss completion or leave a negative ETA. Pause/help/focus loss freeze progress and speed changes. Restart/course change resets speed and repeat state.

Footer: the left gauge is speed / 4, with a numeric multiplier; 1x fills 14 of 56 pixels. The center retains distance completed / course length, with a percentage. The right replaces Q QUIT with ETA seconds, calculated as remaining distance / current forward speed. Its bar is ETA / nominal 1x duration, capped at full. Slowing below 1x can therefore fill the bar while the numeric ETA still shows the entire estimate. The top timer uses the same estimate. The nominal campaign duration is 450 seconds at 1x; speed does not change ring counts or scores.

Tab drawing modes, F1 help and desktop Q remain available. New held speed inputs are cleared with steering on focus loss and map changes. Existing 1.2 visibility validation describes 1x operation: higher chosen speeds reduce reaction time deliberately.
