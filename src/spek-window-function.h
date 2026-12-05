#pragma once

#include <assert.h>
#include <math.h>

#include "spek-pipeline.h"

// Shared with the regression suite; retain the inherited float cosine table.
static inline void fill_window_cosines(float *coss, int n)
{
    const float cf = 2.0f * (float)M_PI / (n - 1.0f);
    for (int i = 0; i < n; ++i) {
        coss[i] = cosf(cf * i);
    }
}

static inline float get_window(enum window_function f, int i, const float *coss, int n) {
    switch (f) {
    case WINDOW_HANN:
        return 0.5f * (1.0f - coss[i]);
    case WINDOW_HAMMING:
        return 0.53836f - 0.46164f * coss[i];
    case WINDOW_BLACKMAN_HARRIS:
    {
        // The symmetric cosine table has period N-1, not N.
        const int period = n - 1;
        return 0.35875f - 0.48829f * coss[i] + 0.14128f * coss[2*i % period]
            - 0.01168f * coss[3*i % period];
    }
    default:
        assert(false);
        return 0.0f;
    }
}
