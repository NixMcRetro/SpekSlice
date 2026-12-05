#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

// One tick-selection calculation for labels, tick marks and grid guides.
inline std::vector<int> spek_ruler_ticks(const int* factors, int minimum,
    int maximum, double spacing, double scale, int label_size)
{
    std::vector<int> ticks{minimum, maximum};
    if (maximum <= minimum || !std::isfinite(scale) || scale == 0 || label_size <= 0)
        return ticks;
    int factor = 0;
    for (int i = 0; factors[i]; ++i) {
        if (std::abs(scale * factors[i]) >= spacing * label_size) {
            factor = factors[i];
            break;
        }
    }
    if (factor > 0) {
        for (int64_t tick = static_cast<int64_t>(minimum) + factor;
             tick < maximum; tick += factor) {
            if (std::abs(scale * (maximum - tick)) < label_size * 1.2) break;
            ticks.push_back(static_cast<int>(tick));
        }
    }
    return ticks;
}

inline double spek_ruler_offset(int tick, int minimum, int maximum,
    bool vertical, double scale, double offset)
{
    const double value = vertical ? static_cast<double>(maximum) + minimum - tick : tick;
    return offset + scale * (value - minimum);
}

// Blend a dotted guide into a disposable display-sized RGB image, not the
// stored analysis image. 25% white keeps the guide visible on Retina displays
// while retaining spectral contrast; leave gaps and preserve the border.
inline void spek_blend_frequency_row(unsigned char* rgb, int width, int height, int row)
{
    if (!rgb || width <= 2 || row <= 0 || row >= height - 1) return;
    for (int x = 1; x < width - 1; ++x) {
        if ((x - 1) % 6 >= 3) continue;
        auto* pixel = rgb + (static_cast<size_t>(row) * width + x) * 3;
        for (int c = 0; c < 3; ++c)
            pixel[c] = static_cast<unsigned char>((75 * pixel[c] + 25 * 255 + 50) / 100);
    }
}
