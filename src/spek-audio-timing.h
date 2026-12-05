#pragma once

#include <cmath>
#include <cstdint>
#include <limits>

extern "C" {
#include <libavutil/mathematics.h>
}

#include "spek-audio.h"

struct AudioIntervals
{
    int64_t frames = 0;
    int64_t remainder = 0;
    int64_t base = 0;
};

inline AudioError spek_audio_intervals(double seconds, int rate, AVRational time_base,
    int samples, AudioIntervals& result)
{
    result = AudioIntervals{};
    if (samples <= 0) return AudioError::INVALID_ANALYSIS_SIZE;
    if (!std::isfinite(seconds) || seconds < 0.0) return AudioError::NO_DURATION;
    if (rate <= 0 || time_base.num <= 0 || time_base.den <= 0) {
        return AudioError::INVALID_AUDIO_TIMING;
    }
    // Preserve the inherited truncation of duration to stream ticks.
    const double ticks = seconds * time_base.den / time_base.num;
    if (!std::isfinite(ticks) || ticks >= std::ldexp(1.0, 63)) {
        return AudioError::INVALID_AUDIO_TIMING;
    }
    const int64_t duration = static_cast<int64_t>(ticks);
    const int64_t scaled_rate = static_cast<int64_t>(rate) * time_base.num;
    const int64_t base = static_cast<int64_t>(samples) * time_base.den;
    const int64_t frames = av_rescale_rnd(duration, scaled_rate, base, AV_ROUND_DOWN);
    if (frames < 0 || frames == std::numeric_limits<int64_t>::max()) {
        return AudioError::INVALID_AUDIO_TIMING;
    }
    // FFmpeg computes the quotient without overflowing signed multiplication.
    // The true remainder is in [0, base). Unsigned arithmetic modulo 2^64
    // recovers that same remainder even if either intermediate product wraps.
    const uint64_t remainder = static_cast<uint64_t>(duration) * scaled_rate
        - static_cast<uint64_t>(frames) * base;
    if (remainder >= static_cast<uint64_t>(base)) {
        return AudioError::INVALID_AUDIO_TIMING;
    }
    result.frames = frames;
    result.remainder = static_cast<int64_t>(remainder);
    result.base = base;
    return AudioError::OK;
}
