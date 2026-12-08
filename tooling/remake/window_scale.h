#ifndef REMAKE_WINDOW_SCALE_H
#define REMAKE_WINDOW_SCALE_H

/* Choose the largest fitting integer scale within two thirds of usable area.
   Reserve space for decorations; keep 1x when even the minimum exceeds the budget. */
static inline int remake_window_scale(int width, int height, int usable_width, int usable_height)
{
    int best = 1;
    const long long target = 2LL * usable_width * usable_height;
    const int horizontal = (usable_width - 32) / width;
    const int vertical = (usable_height - 64) / height;
    const int maximum = horizontal < vertical ? horizontal : vertical;
    for (int scale = 1; scale <= maximum; ++scale) {
        if (3LL * width * height * scale * scale > target)
            break;
        best = scale;
    }
    return best;
}
#endif
