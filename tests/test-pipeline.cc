#include <atomic>
#include <cstdlib>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <wx/event.h>
#include "spek-events.h"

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

struct LifecycleResults
{
    std::mutex mutex;
    std::condition_variable cv;
    int columns = 0;
    int terminals = 0;
    bool ordered = true;
};

static void lifecycle_callback(int bands, int sample, float *values, void *data)
{
    auto& results = *static_cast<LifecycleResults *>(data);
    std::lock_guard<std::mutex> lock(results.mutex);
    if (sample == -1) {
        ++results.terminals;
        results.ordered = results.ordered && values == nullptr;
    } else {
        results.ordered = results.ordered && sample == results.columns &&
            results.terminals == 0 && bands == 129 && values != nullptr;
        ++results.columns;
    }
    results.cv.notify_all();
}

static void check_pipeline_lifecycle()
{
    Audio audio;
    FFT fft;
    const std::string path = SAMPLES_DIR "/channel-stereo.wav";
    for (int i = 0; i < 8; ++i) {
        LifecycleResults result;
        auto *p = spek_pipeline_open(audio.open(path, 0), fft.create(8),
            0, i % 2, WINDOW_HANN, 16, lifecycle_callback, &result);
        test("lifecycle open", AudioError::OK, spek_pipeline_error(p));
        spek_pipeline_start(p);
        bool completed;
        {
            std::unique_lock<std::mutex> lock(result.mutex);
            completed = result.cv.wait_for(lock, std::chrono::seconds(3),
                [&] { return result.terminals > 0; });
        }
        test("normal completion before deadline", true, completed);
        test("normal completion status", AudioError::OK, spek_pipeline_error(p));
        spek_pipeline_close(p);
        test("one terminal event", 1, result.terminals);
        test("ordered nonempty columns", true, result.ordered && result.columns > 0 && result.columns <= 16);
    }

    for (int i = 0; i < 32; ++i) {
        LifecycleResults result;
        auto *p = spek_pipeline_open(audio.open(path, 0), fft.create(8),
            0, i % 2, WINDOW_HANN, 16, lifecycle_callback, &result);
        test("cancellation open", AudioError::OK, spek_pipeline_error(p));
        spek_pipeline_start(p);
        spek_pipeline_cancel(p);
        spek_pipeline_close(p);
        test("cancelled pipeline joins with valid callback order", true,
            result.ordered && result.terminals <= 1 && result.columns <= 16);
        const int columns = result.columns, terminals = result.terminals;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        test("no callback after close", true, columns == result.columns && terminals == result.terminals);
    }
    spek_pipeline_cancel(nullptr);
}

static void check_event_ownership()
{
    float values[] = {1.25f, -3.5f};
    SpekHaveSampleEvent original(2, 7, values, 42);
    values[0] = 99.0f;
    std::unique_ptr<wxEvent> clone(original.Clone());
    auto *copy = dynamic_cast<SpekHaveSampleEvent *>(clone.get());
    test("event clone type", true, copy != nullptr);
    if (!copy) return;
    test("generation preserved", uint64_t(42), copy->get_generation());
    test("column preserved", 7, copy->get_sample());
    test("band count preserved", 2, copy->get_bands());
    test("payload independent", true, copy->get_values() &&
        copy->get_values()[0] == 1.25f && copy->get_values()[1] == -3.5f);
    SpekHaveSampleEvent complete(2, -1, nullptr, 43);
    test("completion has no payload", true, complete.get_values() == nullptr);
    test("old and new generations distinguishable", true,
        original.get_generation() != complete.get_generation());
}

void test_pipeline()
{
    run("pipeline allocation failures and recovery", check_pipeline_allocations);
    run("pipeline completion and cancellation", check_pipeline_lifecycle);
    run("owned sample event and generation", check_event_ownership);
}
