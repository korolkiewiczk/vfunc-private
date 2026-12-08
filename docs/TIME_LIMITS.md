# Calculated course deadlines (1.6)

The top clock and right gauge count down an active-time budget, independently of forward speed. The right bar is remaining / initial budget and turns red at or below one quarter. The ready screen displays the calculated limit and required mean speed. Time expiry shows TIME EXPIRED and offers retry; pause/help/focus suspension freeze the clock.

The 30-course progression uses exact rational speed targets: `(L+2)/6` on courses 1-10, `(L+10)/10` on courses 11-28, and `38/10` on courses 29-30. Limits are `ceil(nominalCourseTicks / requiredSpeed) / 120` seconds. This gives the requested 2x at course 10, 3x at course 20, and 3.8x on the last three courses. Course lengths differ, so absolute seconds are calculated from each actual length rather than forced into an arbitrary descending list.

Restart and course switching reset elapsed time and failure reason. A 250 ms sample cap retains the existing stall behavior: discarded stall time advances neither movement nor clock. Each step resolves the earliest gate, finish or deadline crossing, retaining fractional end times. Collision on a boundary fails. A clean finish at exactly zero remaining budget wins; being a quarter track tick short times out without the completion bonus. Unspent budget is preserved on an early clear.

See [the full campaign catalog](CAMPAIGN30.md) for all 30 times, required means, equations and reachability validation at the relevant speeds.
