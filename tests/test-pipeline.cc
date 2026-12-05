#include <atomic>
#include <cstdlib>

#include "spek-audio.h"
#include "spek-fft.h"
#include "spek-pipeline.h"
#include "test.h"

static int allocation_calls;
static int fail_at;

static void *allocate_test(size_t count, size_t size)
{
    ++allocation_calls;
    if (allocation_calls == fail_at) return nullptr;
    return std::calloc(count, size);
}

static void callback(int, int, float *, void *data)
{
    static_cast<std::atomic<bool> *>(data)->store(true);
}

static void check_pipeline_allocations()
{
    Audio audio;
    FFT fft;
    const std::string path = SAMPLES_DIR "/channel-stereo.wav";
    std::atomic<bool> called{false};
    for (int failure = 1; failure <= 3; ++failure) {
        allocation_calls = 0;
        fail_at = failure;
        called = false;
        auto *p = spek_pipeline_open(audio.open(path, 0), fft.create(8),
            0, 0, WINDOW_HANN, 16, callback, &called, allocate_test);
        test("allocation failure has owned pipeline", true, p != nullptr);
        test("allocation failure status", AudioError::OUT_OF_MEMORY, spek_pipeline_error(p));
        test("stop allocating at first failure", failure, allocation_calls);
        spek_pipeline_start(p);
        test("allocation error preserved on start", AudioError::OUT_OF_MEMORY, spek_pipeline_error(p));
        spek_pipeline_close(p);
        test("failed allocation never starts worker", false, called.load());
    }

    allocation_calls = 0;
    fail_at = 0;
    auto *valid = spek_pipeline_open(audio.open(path, 0), fft.create(8),
        0, 1, WINDOW_HANN, 16, callback, &called, allocate_test);
    test("successful allocation", AudioError::OK, spek_pipeline_error(valid));
    test("all three buffers allocated", 3, allocation_calls);
    spek_pipeline_close(valid);

    allocation_calls = 0;
    auto *missing = spek_pipeline_open(audio.open(SAMPLES_DIR "/no.file", 0), nullptr,
        0, 0, WINDOW_HANN, 16, callback, &called, allocate_test);
    test("preserve missing file error", AudioError::CANNOT_OPEN_FILE, spek_pipeline_error(missing));
    test("no buffers for missing file", 0, allocation_calls);
    spek_pipeline_close(missing);

    auto *no_fft = spek_pipeline_open(audio.open(path, 0), nullptr,
        0, 0, WINDOW_HANN, 16, callback, &called, allocate_test);
    test("missing FFT rejected", AudioError::FFT_INIT_ERROR, spek_pipeline_error(no_fft));
    test("no buffers without FFT", 0, allocation_calls);
    spek_pipeline_close(no_fft);

    auto *no_audio = spek_pipeline_open(nullptr, fft.create(8),
        0, 0, WINDOW_HANN, 16, callback, &called, allocate_test);
    test("missing audio rejected", AudioError::OUT_OF_MEMORY, spek_pipeline_error(no_audio));
    test("no buffers without audio", 0, allocation_calls);
    spek_pipeline_close(no_audio);

    auto *invalid = spek_pipeline_open(audio.open(path, 0), fft.create(8),
        0, 0, WINDOW_HANN, 0, callback, &called, allocate_test);
    test("invalid sample count rejected", AudioError::INVALID_ANALYSIS_SIZE, spek_pipeline_error(invalid));
    test("no buffers for invalid size", 0, allocation_calls);
    spek_pipeline_close(invalid);

    auto *channel = spek_pipeline_open(audio.open(path, 0), fft.create(8),
        0, 2, WINDOW_HANN, 16, callback, &called, allocate_test);
    test("invalid channel rejected", AudioError::NO_CHANNELS, spek_pipeline_error(channel));
    test("no buffers for invalid channel", 0, allocation_calls);
    spek_pipeline_close(channel);

    auto *unknown_duration = spek_pipeline_open(audio.open(SAMPLES_DIR "/2ch-44100Hz-std.mpc", 0),
        fft.create(8), 0, 0, WINDOW_HANN, 16, callback, &called, allocate_test);
    test("unknown duration analysis rejected", AudioError::NO_DURATION, spek_pipeline_error(unknown_duration));
    test("no buffers for unknown duration", 0, allocation_calls);
    spek_pipeline_close(unknown_duration);

    test("null pipeline error", AudioError::OUT_OF_MEMORY, spek_pipeline_error(nullptr));
    spek_pipeline_start(nullptr);
    spek_pipeline_close(nullptr);
}

void test_pipeline()
{
    run("pipeline allocation failures and recovery", check_pipeline_allocations);
}
