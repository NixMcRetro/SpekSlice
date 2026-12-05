// Measure the real decode/FFT/callback pipeline, never write to the source tree.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <thread>
#include <vector>
#include "spek-audio.h"
#include "spek-fft.h"
#include "spek-pipeline.h"

struct Measurement {
    int columns = 0, terminals = 0, bands = 0;
    bool ordered = true;
    double checksum = 0;
};
static void receive(int bands, int sample, float *values, void *opaque)
{
    auto& m = *static_cast<Measurement*>(opaque);
    if (sample == -1) {
        ++m.terminals;
        m.ordered = m.ordered && !values;
    } else {
        m.ordered = m.ordered && sample == m.columns && m.terminals == 0 && values;
        ++m.columns;
        m.bands = bands;
        if (values) for (int i = 0; i < bands; ++i) {
            if (std::isnan(values[i]) || values[i] > 0) m.ordered = false;
            if (std::isfinite(values[i])) m.checksum += values[i];
        }
    }
}
int main()
{
    const char *directory = std::getenv("SPEKSLICE_CODEC_FIXTURES");
    if (!directory || !*directory) {
        std::cout << "PIPELINE BENCHMARK: NOT REQUESTED (no generated fixtures)" << std::endl;
        return 0;
    }
    const std::string root = std::string(directory) + "/";
    constexpr int width = 800;
    constexpr int64_t frames = 30 * 48000;
    for (const char *format : {"wav", "flac", "mp3"}) for (int bits : {11, 13}) {
        std::vector<double> seconds;
        for (int repeat = 0; repeat < 3; ++repeat) {
            Measurement m;
            Audio audio;
            FFT fft;
            const auto start = std::chrono::steady_clock::now();
            auto *p = spek_pipeline_open(audio.open(root + "benchmark." + format, 0),
                fft.create(bits), 0, 0, WINDOW_HANN, width, receive, &m);
            if (!!spek_pipeline_error(p)) {
                spek_pipeline_close(p);
                std::cerr << "PIPELINE BENCHMARK: open failed " << format << std::endl;
                return 1;
            }
            spek_pipeline_start(p);
            const auto deadline = start + std::chrono::seconds(30);
            while (!spek_pipeline_finished(p) && std::chrono::steady_clock::now() < deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            SpekAnalysisResult result;
            const bool ok = spek_pipeline_finished(p) && !spek_pipeline_error(p)
                && spek_pipeline_result(p, result);
            spek_pipeline_close(p);
            const double elapsed = std::chrono::duration<double>(
                std::chrono::steady_clock::now() - start).count();
            if (!ok || !m.ordered || m.terminals != 1 || m.bands != (1 << (bits - 1)) + 1
                || result.decoded_frames != frames || result.completed_columns != width
                || m.columns != width || !std::isfinite(m.checksum) || m.checksum == 0) {
                std::cerr << "PIPELINE BENCHMARK: invalid result " << format
                          << " decoded=" << result.decoded_frames
                          << " columns=" << result.completed_columns << std::endl;
                return 1;
            }
            seconds.push_back(elapsed);
            std::cout << "PIPELINE RUN " << format << " fft=" << (1 << bits)
                      << " columns=" << width << " repeat=" << repeat + 1
                      << " seconds=" << std::fixed << std::setprecision(4) << elapsed << std::endl;
        }
        std::sort(seconds.begin(), seconds.end());
        std::cout << "PIPELINE MEDIAN " << format << " fft=" << (1 << bits)
                  << " columns=" << width << " seconds=" << seconds[1]
                  << " realtime_factor=" << 30.0 / seconds[1] << std::endl;
    }
    std::cout << "PIPELINE BENCHMARK: PASS" << std::endl;
    return 0;
}
