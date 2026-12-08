#include "../window_scale.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(remake_window_scale(320, 200, 640, 480) == 1);
    assert(remake_window_scale(320, 200, 800, 600) == 2);
    assert(remake_window_scale(320, 200, 1024, 768) == 2);
    assert(remake_window_scale(320, 200, 1280, 1024) == 3);
    assert(remake_window_scale(320, 200, 1200, 720) == 3);
    assert(remake_window_scale(320, 200, 1200, 719) == 2);
    assert(remake_window_scale(320, 200, 1920, 1080) == 4);
    assert(remake_window_scale(320, 200, 2560, 1440) == 6);
    assert(remake_window_scale(320, 200, 3840, 2160) == 9);
    assert(remake_window_scale(800, 600, 1920, 1080) == 1);
    assert(remake_window_scale(800, 600, 2560, 1440) == 2);
    assert(remake_window_scale(320, 200, 200, 100) == 1);
    // For every desktop where 1x fits the budget, all larger scales must
    // respect the cap, and the next scale must fail an area or fit constraint.
    for (int w = 640; w <= 3840; w += 37)
        for (int h = 480; h <= 2160; h += 29) {
            const int scale = remake_window_scale(320, 200, w, h);
            assert(3LL * 320 * 200 * scale * scale <= 2LL * w * h);
            const int next = scale + 1;
            assert(320 * next > w - 32 || 200 * next > h - 64 ||
                   3LL * 320 * 200 * next * next > 2LL * w * h);
        }
    puts("Window scales: uncapped integers, two-thirds area cap and boundaries, decorations, 1440p/4K: PASS");
}
