#include <atomic>
#include <new>
#include <stdexcept>
#include <cstdlib>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>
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

// Synthetic decoder with an exact frame count and configurable read chunks.
// Exercise the production reader, ring, worker, window and FFT together.
class SyntheticAudio : public AudioFile
{
public:
    SyntheticAudio(int count, int chunk, int reported = -1) : chunk(chunk), reported(reported < 0 ? count : reported)
    {
        for (int i = 0; i < count; ++i) {
            const double phase = 2.0 * 3.14159265358979323846 * i / 16;
            values.push_back(static_cast<float>(0.3 + 0.25 * std::sin(3 * phase)
                + 0.08 * std::cos(5 * phase) + 0.1 * ((i % 11) - 5) / 5.0));
        }
    }
    void start(int, int width) override { columns = width; }
    int read() override {
        begin = pos;
        const int count = std::min(chunk, static_cast<int>(values.size()) - pos);
        pos += count;
        return count;
    }
    AudioError get_error() const override { return AudioError::OK; }
    std::string get_codec_name() const override { return "Synthetic PCM"; }
    int get_bit_rate() const override { return 0; }
    int get_sample_rate() const override { return 48000; }
    int get_bits_per_sample() const override { return 32; }
    int get_streams() const override { return 1; }
    int get_channels() const override { return 1; }
    double get_duration() const override { return reported / 48000.0; }
    const float *get_buffer() const override { return values.data() + begin; }
    int64_t get_frames_per_interval() const override { return reported / columns; }
    int64_t get_error_per_interval() const override { return reported % columns; }
    int64_t get_error_base() const override { return columns; }
    std::vector<float> values;
private:
    int chunk, reported, columns = 1, begin = 0, pos = 0;
};

struct SliceResults
{
    std::mutex mutex;
    std::condition_variable cv;
    int terminals = 0;
    bool ordered = true;
    std::vector<std::vector<float>> columns;
};

static void slice_callback(int bands, int sample, float *values, void *data)
{
    auto& r = *static_cast<SliceResults *>(data);
    std::lock_guard<std::mutex> lock(r.mutex);
    if (sample == -1) {
        ++r.terminals;
    } else {
        r.ordered = r.ordered && r.terminals == 0 && sample == static_cast<int>(r.columns.size());
        if (bands != 9 || !values) r.ordered = false;
        else r.columns.emplace_back(values, values + bands);
    }
    r.cv.notify_all();
}

// Independent direct DFT of the trailing, zero-padded Hann window.
// Preserve existing averaging of dB magnitudes, not linear power.
static double reference_bin(const std::vector<float>& values, int end, int bin)
{
    constexpr double pi = 3.14159265358979323846;
    std::complex<double> sum(0, 0);
    for (int n = 0; n < 16; ++n) {
        int pos = end - 16 + n;
        double value = pos >= 0 ? values[pos] : 0.0;
        const double window = 0.5 * (1 - std::cos(2 * pi * n / 15));
        const double angle = -2 * pi * bin * n / 16;
        sum += value * window * std::complex<double>(std::cos(angle), std::sin(angle));
    }
    return 20 * std::log10(std::abs(sum) / 16);
}

static void check_slices(int count, int width, int chunk)
{
    FFT fft;
    auto audio = std::unique_ptr<SyntheticAudio>(new SyntheticAudio(count, chunk));
    const auto values = audio->values;
    SliceResults result;
    auto *p = spek_pipeline_open(std::move(audio), fft.create(4), 0, 0,
        WINDOW_HANN, width, slice_callback, &result);
    const std::string label = std::to_string(count) + " frames / " +
        std::to_string(width) + " columns / chunk " + std::to_string(chunk);
    test(label + " open", AudioError::OK, spek_pipeline_error(p));
    spek_pipeline_start(p);
    bool complete;
    {
        std::unique_lock<std::mutex> lock(result.mutex);
        complete = result.cv.wait_for(lock, std::chrono::seconds(3),
            [&] { return result.terminals > 0; });
    }
    test(label + " completed", true, complete);
    test(label + " status", AudioError::OK, spek_pipeline_error(p));
    spek_pipeline_close(p);
    test(label + " ordered", true, result.ordered && result.terminals == 1);
    test(label + " column count", width, static_cast<int>(result.columns.size()));
    // Pixel boundaries are floor(i * frames / width). A zero-length
    // column uses the nearest already consumed trailing window (or silence).
    bool matches = static_cast<int>(result.columns.size()) == width;
    for (int column = 0; matches && column < width; ++column) {
        const int begin = static_cast<int>(static_cast<int64_t>(column) * count / width);
        const int end = static_cast<int>(static_cast<int64_t>(column + 1) * count / width);
        const int transforms = std::max(1, (end - begin) / 16);
        for (int bin = 0; bin < 9; ++bin) {
            double expected = 0;
            for (int t = 1; t <= transforms; ++t) {
                const int fft_end = transforms == 1 && end - begin < 16 ? end : begin + 16 * t;
                expected += reference_bin(values, fft_end, bin);
            }
            expected /= transforms;
            const double actual = result.columns[column][bin];
            if (std::isinf(expected) && expected < 0) matches = matches && actual == expected;
            else matches = matches && std::isfinite(actual) && std::abs(actual - expected) < 0.02;
        }
    }
    test(label + " independent DFT columns", true, matches);
}

static void check_slice_scheduling()
{
    check_slices(96, 16, 7);       // Exact short intervals, final frame.
    check_slices(97, 16, 31);      // Fractional interval boundaries.
    check_slices(8, 17, 3);        // More columns than decoded samples.
    check_slices(1043, 3, 17);     // Partial FFT at reader batch boundary.
    check_slices(5177, 37, 193);   // Repeated ring wrap and fractional intervals.
    check_slices(5177, 37, 4096);  // Identical signal, different decoder chunks.
}

struct BlockedReadState
{
    std::mutex mutex;
    std::condition_variable cv;
    bool entered = false;
    std::atomic<bool> cancelled{false};
    std::atomic<bool> timed_out{false};
};

class BlockedAudio : public SyntheticAudio
{
public:
    explicit BlockedAudio(BlockedReadState& state) : SyntheticAudio(96, 16), state(state) {}
    int read() override
    {
        std::unique_lock<std::mutex> lock(state.mutex);
        state.entered = true;
        state.cv.notify_all();
        if (!state.cv.wait_for(lock, std::chrono::seconds(2),
            [&] { return state.cancelled.load(); })) state.timed_out = true;
        return -1;
    }
    void cancel() noexcept override
    {
        // The condition-variable predicate is changed under the same lock.
        std::lock_guard<std::mutex> lock(state.mutex);
        state.cancelled.store(true);
        state.cv.notify_all();
    }
private:
    BlockedReadState& state;
};

class TerminalAudio : public SyntheticAudio
{
public:
    explicit TerminalAudio(int status) : SyntheticAudio(96, 16), status(status) {}
    int read() override { return status; }
private:
    int status;
};

static void check_decoder_interruption()
{
    FFT fft;
    BlockedReadState blocked;
    LifecycleResults result;
    auto *p = spek_pipeline_open(std::unique_ptr<AudioFile>(new BlockedAudio(blocked)),
        fft.create(8), 0, 0, WINDOW_HANN, 16, lifecycle_callback, &result);
    test("blocked decoder pipeline open", AudioError::OK, spek_pipeline_error(p));
    spek_pipeline_start(p);
    bool entered;
    {
        std::unique_lock<std::mutex> lock(blocked.mutex);
        entered = blocked.cv.wait_for(lock, std::chrono::seconds(3),
            [&] { return blocked.entered; });
    }
    test("decoder actually entered blocked read", true, entered);
    spek_pipeline_close(p);
    test("cancel propagated to blocked decoder", true, blocked.cancelled.load());
    test("blocked read released without timeout", false, blocked.timed_out.load());
    test("no cancelled analysis terminal", 0, result.terminals);
    test("no cancelled analysis columns", 0, result.columns);

    for (int status : {0, -1}) {
        LifecycleResults terminal;
        auto *q = spek_pipeline_open(std::unique_ptr<AudioFile>(new TerminalAudio(status)),
            fft.create(8), 0, 0, WINDOW_HANN, 16, lifecycle_callback, &terminal);
        test("terminal test opens", AudioError::OK, spek_pipeline_error(q));
        spek_pipeline_start(q);
        bool done;
        {
            std::unique_lock<std::mutex> lock(terminal.mutex);
            done = terminal.cv.wait_for(lock, std::chrono::seconds(3),
                [&] { return terminal.terminals > 0; });
        }
        test("terminal delivered", true, done);
        test("terminal failure status", status == 0 ? AudioError::NO_DECODED_AUDIO :
            AudioError::DECODER_READ_ERROR, spek_pipeline_error(q));
        spek_pipeline_close(q);
        test("one failure terminal", 1, terminal.terminals);
        test("no invented columns", 0, terminal.columns);
    }
}

static bool wait_until_finished(const spek_pipeline *p)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!spek_pipeline_finished(p) && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return spek_pipeline_finished(p);
}

static void check_duration_mismatch()
{
    FFT fft;
    int case_number = 0;
    for (const auto& shape : std::vector<std::vector<int>>{
        {96, 96, 16, 16}, {50, 96, 16, 9}, {1, 96, 16, 1},
        {120, 96, 16, 16}, {0, 96, 16, 0}, {96, 96, 16, 16}}) {
        const int count = shape[0], reported = shape[1], width = shape[2];
        const int columns = shape[3];
        const bool silent = ++case_number == 6;
        auto source = std::unique_ptr<SyntheticAudio>(new SyntheticAudio(count, 13, reported));
        if (silent) std::fill(source->values.begin(), source->values.end(), 0.0f);
        const auto values = source->values;
        SliceResults observed;
        const std::string label = "duration case " + std::to_string(case_number);
        auto *p = spek_pipeline_open(std::move(source), fft.create(4),
            0, 0, WINDOW_HANN, width, slice_callback, &observed);
        SpekAnalysisResult result;
        test(label + " open", AudioError::OK, spek_pipeline_error(p));
        test(label + " result unavailable before start", false, spek_pipeline_result(p, result));
        spek_pipeline_start(p);
        bool complete;
        {
            std::unique_lock<std::mutex> lock(observed.mutex);
            complete = observed.cv.wait_for(lock, std::chrono::seconds(3),
                [&] { return observed.terminals > 0; });
        }
        test(label + " completed", true, complete);
        test(label + " status", count ? AudioError::OK : AudioError::NO_DECODED_AUDIO, spek_pipeline_error(p));
        test(label + " reader finished", true, wait_until_finished(p));
        const bool ready = spek_pipeline_result(p, result);
        test(label + " result ready", count > 0, ready);
        spek_pipeline_close(p);
        test(label + " callback order", true, observed.ordered && observed.terminals == 1);
        test(label + " actual column count", columns, static_cast<int>(observed.columns.size()));
        if (count) {
            test(label + " expected frames", int64_t(reported), result.expected_frames);
            test(label + " decoded frames", int64_t(count), result.decoded_frames);
            test(label + " completed columns", columns, result.completed_columns);
            bool accurate = ready && static_cast<int>(observed.columns.size()) == columns;
            // All tested intervals are shorter than one FFT. The final partial
            // column must end at the actual EOF, without adding future samples.
            for (int col = 0; accurate && col < columns; ++col) {
                const int end = std::min(count, (col + 1) * reported / width);
                for (int bin = 0; bin < 9; ++bin) {
                    double expected = reference_bin(values, end, bin);
                    double actual = observed.columns[col][bin];
                    accurate = accurate && (std::isinf(expected) ? actual == expected :
                        std::isfinite(actual) && std::abs(expected - actual) < 0.02);
                }
            }
            test(label + " spectral data, not invented silence", true, accurate);
        }
    }
}

struct ThrowingCallbackState
{
    ThrowingCallbackState(int fail_at, bool allocation_failure)
        : fail_at(fail_at), allocation_failure(allocation_failure) {}
    int fail_at;
    bool allocation_failure;
    int data_attempts = 0;
    int terminal_attempts = 0;
};

static void throwing_callback(int, int sample, float *, void *opaque)
{
    auto& state = *static_cast<ThrowingCallbackState *>(opaque);
    if (sample < 0) ++state.terminal_attempts;
    else ++state.data_attempts;
    if (sample == state.fail_at) {
        if (state.allocation_failure) throw std::bad_alloc();
        throw std::runtime_error("simulated event delivery failure");
    }
}

static void check_callback_failures()
{
    FFT fft;
    for (int fail_at : {2, -1}) {
        for (bool allocation_failure : {true, false}) {
            ThrowingCallbackState state{fail_at, allocation_failure};
            auto *p = spek_pipeline_open(
                std::unique_ptr<AudioFile>(new SyntheticAudio(5177, 193)),
                fft.create(4), 0, 0, WINDOW_HANN, 37, throwing_callback, &state);
            SpekAnalysisResult result;
            const std::string label = std::string(fail_at < 0 ? "terminal" : "column") +
                (allocation_failure ? " allocation failure" : " exception");
            test(label + " open", AudioError::OK, spek_pipeline_error(p));
            test(label + " not finished before start", false, spek_pipeline_finished(p));
            spek_pipeline_start(p);
            test(label + " finishes without throwing across thread", true, wait_until_finished(p));
            test(label + " explicit error", allocation_failure ? AudioError::OUT_OF_MEMORY :
                AudioError::CALLBACK_ERROR, spek_pipeline_error(p));
            test(label + " success result unavailable", false, spek_pipeline_result(p, result));
            spek_pipeline_close(p);
            test(label + " no further column callbacks after failure", fail_at < 0 ? 37 : fail_at + 1,
                state.data_attempts);
            test(label + " one terminal attempt", 1, state.terminal_attempts);
        }
    }
}

void test_pipeline()
{
    run("pipeline allocation failures and recovery", check_pipeline_allocations);
    run("pipeline completion and cancellation", check_pipeline_lifecycle);
    run("owned sample event and generation", check_event_ownership);
    run("independent spectral slice reference", check_slice_scheduling);
    run("decoder interruption and terminal failures", check_decoder_interruption);
    run("decoded duration and partial final column", check_duration_mismatch);
    run("callback allocation and terminal delivery failures", check_callback_failures);
}
