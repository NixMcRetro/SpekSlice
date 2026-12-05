#include "spek-fft.h"
#include "spek-window-function.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

#include "test.h"

// FFT sizes that avfft can actually handle.
static const int FFT_BITS_MIN = 4;
static const int FFT_BITS_MAX = 15;

static void test_const()
{
    FFT fft;
    for (int nbits = FFT_BITS_MIN; nbits <= FFT_BITS_MAX; ++nbits) {
        auto plan = fft.create(nbits);
        test("input size", 1 << nbits, plan->get_input_size());
        test("output size", (1 << nbits) / 2 + 1, plan->get_output_size());

        // Test zero input.
        for (int i = 0; i < plan->get_input_size(); ++i) {
            plan->set_input(i, 0.0f);
        }
        plan->execute();
        bool silence = true;
        for (int i = 0; i < plan->get_output_size(); ++i) {
            if (!(plan->get_output(i) <= -1e12f)) {
                silence = false;
                break;
            }
        }
        test("silence", true, silence);

        // Test DC input.
        for (int i = 0; i < plan->get_input_size(); ++i) {
            plan->set_input(i, 1.0f);
        }
        plan->execute();
        test("dc component", 0.0f, plan->get_output(0));
        silence = true;
        for (int i = 1; i < plan->get_output_size(); ++i) {
            if (!(plan->get_output(i) <= -1e12f)) {
                silence = false;
                break;
            }
        }
        test("silence", true, silence);
    }
}

static void test_sine()
{
    FFT fft;
    for (int nbits = FFT_BITS_MIN; nbits <= FFT_BITS_MAX; ++nbits) {
        auto plan = fft.create(nbits);
        int n = plan->get_input_size();
        for (int k = 1; k < n / 2; k *= 2) {
            for (int i = 0; i < n; ++i) {
                plan->set_input(i, sin(k * i * 2.0 * M_PI / n));
            }
            plan->execute();
            const float peak = plan->get_output(k);
            // Preserve the inherited truncation-based -6.02 dB check without
            // converting NaN, infinity or an out-of-range float to int.
            test("sine", true, std::isfinite(peak) &&
                peak * 100 <= -602.0f && peak * 100 > -603.0f);
            bool silence = true;
            for (int i = 0; i < plan->get_output_size(); ++i) {
                if (i == k) {
                    continue;
                }
                if (!(plan->get_output(i) <= -150.0f)) {
                    silence = false;
                    break;
                }
            }
            test("silence", true, silence);
        }
    }
}

// Alternating signs form an exact unit-amplitude Nyquist tone.
static void test_nyquist()
{
    FFT fft;
    for (int nbits = FFT_BITS_MIN; nbits <= FFT_BITS_MAX; ++nbits) {
        auto plan = fft.create(nbits);
        const int n = plan->get_input_size();
        for (int i = 0; i < n; ++i) {
            plan->set_input(i, i % 2 ? -1.0f : 1.0f);
        }
        plan->execute();
        test("nyquist amplitude", 0.0f, plan->get_output(n / 2));
        bool silence = true;
        for (int i = 0; i < n / 2; ++i) {
            // A NaN is not silence.
            if (!(plan->get_output(i) <= -150.0f)) {
                silence = false;
                break;
            }
        }
        test("nyquist other bins silent", true, silence);
    }
}

// Independent double-precision reference; no lookup table or modulo indexing.
static double reference_window(enum window_function f, int i, int n)
{
    constexpr double pi = 3.14159265358979323846;
    const double x = 2.0 * pi * i / (n - 1);
    switch (f) {
    case WINDOW_HANN:
        return 0.5 * (1.0 - std::cos(x));
    case WINDOW_HAMMING:
        return 0.53836 - 0.46164 * std::cos(x);
    case WINDOW_BLACKMAN_HARRIS:
        return 0.35875 - 0.48829 * std::cos(x)
            + 0.14128 * std::cos(2.0 * x) - 0.01168 * std::cos(3.0 * x);
    default:
        assert(false);
        return 0.0;
    }
}

static void test_windows()
{
    const char *names[] = {"Hann", "Hamming", "Blackman-Harris"};
    const double endpoints[] = {0.0, 0.07672, 0.00006};
    // Float cosine-table rounding is allowed; the reference uses double.
    constexpr double tolerance = 1e-6;
    for (int nbits = FFT_BITS_MIN; nbits <= FFT_BITS_MAX; ++nbits) {
        const int n = 1 << nbits;
        std::vector<float> coss(n);
        fill_window_cosines(coss.data(), n);
        for (int type = 0; type < WINDOW_COUNT; ++type) {
            const auto f = static_cast<enum window_function>(type);
            const std::string label = std::string(names[type]) + " N=" + std::to_string(n);
            double max_error = 0.0;
            double max_asymmetry = 0.0;
            bool finite = true;
            for (int i = 0; i < n; ++i) {
                const double actual = get_window(f, i, coss.data(), n);
                const double mirror = get_window(f, n - 1 - i, coss.data(), n);
                finite = finite && std::isfinite(actual) && std::isfinite(mirror);
                max_error = std::max(max_error, std::abs(actual - reference_window(f, i, n)));
                max_asymmetry = std::max(max_asymmetry, std::abs(actual - mirror));
            }
            if (!finite || max_error > tolerance || max_asymmetry > tolerance) {
                std::cerr << label << ": maximum reference error " << max_error
                          << ", maximum asymmetry " << max_asymmetry << std::endl;
            }
            test(label + " all coefficients", true, finite && max_error <= tolerance);
            test(label + " symmetry", true, finite && max_asymmetry <= tolerance);
            const double first = get_window(f, 0, coss.data(), n);
            const double last = get_window(f, n - 1, coss.data(), n);
            test(label + " endpoints", true,
                std::abs(first - endpoints[type]) <= tolerance &&
                std::abs(last - endpoints[type]) <= tolerance);
        }
    }
}

// Direct O(N^2) DFT of the actual float input, independent of FFmpeg's
// transform and packed output representation. Compare the one-sided spectrum
// using the existing magnitude/N convention (no doubling of interior bins).
static void check_dft(FFTPlan& plan, const std::vector<float>& input,
    const std::string& label)
{
    constexpr double pi = 3.14159265358979323846;
    constexpr double amplitude_tolerance = 1e-7;
    constexpr double db_tolerance = 0.01;
    constexpr double db_reference_floor = 1e-4;
    const int n = plan.get_input_size();
    double time_energy = 0.0;
    for (int i = 0; i < n; ++i) {
        plan.set_input(i, input[i]);
        time_energy += static_cast<double>(input[i]) * input[i] / n;
    }
    plan.execute();
    bool amplitude_ok = true;
    bool db_ok = true;
    double frequency_energy = 0.0;
    double max_error = 0.0;
    double max_db_error = 0.0;
    for (int k = 0; k <= n / 2; ++k) {
        double re = 0.0;
        double im = 0.0;
        for (int i = 0; i < n; ++i) {
            // Reduce the phase before evaluating trig functions.
            const double phase = 2.0 * pi * ((k * i) % n) / n;
            re += input[i] * std::cos(phase);
            im -= input[i] * std::sin(phase);
        }
        const double expected = std::hypot(re, im) / n;
        const double db = plan.get_output(k);
        const bool valid = std::isfinite(db) ||
            db == -std::numeric_limits<double>::infinity();
        const double actual = valid ? std::pow(10.0, db / 20.0) :
            std::numeric_limits<double>::infinity();
        const double error = std::abs(expected - actual);
        amplitude_ok = amplitude_ok && valid && error <= amplitude_tolerance;
        max_error = std::max(max_error, error);
        if (expected >= db_reference_floor) {
            const double db_error = std::abs(db - 20.0 * std::log10(expected));
            db_ok = db_ok && std::isfinite(db) && db_error <= db_tolerance;
            max_db_error = std::max(max_db_error, db_error);
        }
        // Parseval: account for the negative-frequency partners of interior bins.
        frequency_energy += (k == 0 || k == n / 2 ? 1.0 : 2.0) * actual * actual;
    }
    if (!amplitude_ok || !db_ok) {
        std::cerr << label << ": max amplitude error " << max_error
                  << ", max dB error " << max_db_error << std::endl;
    }
    test(label + " all-bin magnitude", true, amplitude_ok);
    test(label + " significant-bin dB", true, db_ok);
    test(label + " Parseval energy", true,
        std::isfinite(frequency_energy) &&
        std::abs(frequency_energy - time_energy) <= 1e-7);
}

static void test_dft_reference()
{
    constexpr double pi = 3.14159265358979323846;
    FFT fft;
    // Bound the quadratic reference cost; existing tests still cover N=32768.
    for (int nbits = FFT_BITS_MIN; nbits <= 10; ++nbits) {
        auto plan = fft.create(nbits);
        const int n = plan->get_input_size();
        const std::string prefix = "DFT N=" + std::to_string(n) + " ";
        std::vector<float> input(n, 0.0f);
        input[0] = 0.75f;
        check_dft(*plan, input, prefix + "impulse");
        input[0] = 0.0f;
        input[n / 3] = -0.75f;
        check_dft(*plan, input, prefix + "shifted impulse");

        for (int i = 0; i < n; ++i) {
            const double phase = 2.0 * pi * i / n;
            input[i] = static_cast<float>(0.0625 + 0.125 * std::cos(phase)
                + 0.25 * std::sin(3.0 * phase) + (i % 2 ? -0.0625 : 0.0625));
        }
        check_dft(*plan, input, prefix + "mixed DC, tones and Nyquist");
        for (int i = 0; i < n; ++i) {
            input[i] = static_cast<float>(0.5 * std::sin(2.0 * pi * 2.375 * i / n));
        }
        check_dft(*plan, input, prefix + "off-bin tone");

        // Fixed unsigned LCG: deterministic across platforms.
        uint32_t state = 0x12345678u;
        for (int i = 0; i < n; ++i) {
            state = 1664525u * state + 1013904223u;
            input[i] = static_cast<float>((static_cast<int>(state >> 16) - 32768) / 65536.0);
        }
        check_dft(*plan, input, prefix + "irregular input");
        std::fill(input.begin(), input.end(), 0.0f);
        check_dft(*plan, input, prefix + "silence after signal");
        input[0] = 0.75f;
        check_dft(*plan, input, prefix + "repeated impulse");
    }
}

static void test_fft_reuse()
{
    FFT fft;
    // Analytic references cover all inherited FFT sizes, not only small DFTs.
    for (int nbits = FFT_BITS_MIN; nbits <= FFT_BITS_MAX; ++nbits) {
        auto plan = fft.create(nbits);
        const int n = plan->get_input_size();
        const std::string label = "reuse N=" + std::to_string(n);
        for (int i = 0; i < n; ++i) {
            plan->set_input(i, i == n / 3 ? 0.5f : 0.0f);
        }
        plan->execute();
        const double expected = 20.0 * std::log10(0.5 / n);
        std::vector<float> first(plan->get_output_size());
        bool flat = true;
        for (int k = 0; k < plan->get_output_size(); ++k) {
            first[k] = plan->get_output(k);
            flat = flat && std::isfinite(first[k]) && std::abs(first[k] - expected) <= 1e-4;
        }
        test(label + " flat impulse magnitude", true, flat);
        for (int i = 0; i < n; ++i) {
            plan->set_input(i, 0.0f);
        }
        plan->execute();
        bool silent = true;
        for (int k = 0; k < plan->get_output_size(); ++k) {
            silent = silent && plan->get_output(k) == -std::numeric_limits<float>::infinity();
        }
        test(label + " exact negative-infinity silence", true, silent);
        for (int i = 0; i < n; ++i) {
            plan->set_input(i, i == n / 3 ? 0.5f : 0.0f);
        }
        plan->execute();
        bool repeated = true;
        for (int k = 0; k < plan->get_output_size(); ++k) {
            const double actual = plan->get_output(k);
            repeated = repeated && std::isfinite(actual) &&
                std::abs(actual - first[k]) <= 1e-5;
        }
        test(label + " repeat after silence", true, repeated);
    }
}

static void test_fft_invalid_size()
{
    FFT fft;
    for (int bits : {-1, 0, 3, 16, 31, 100}) {
        bool rejected = false;
        try {
            fft.create(bits);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        test("invalid FFT exponent " + std::to_string(bits), true, rejected);
    }
    auto plan = fft.create(4);
    test("valid FFT after rejection", 16, plan->get_input_size());
}

void test_fft()
{
    run("FFT size validation", test_fft_invalid_size);
    run("fft const", test_const);
    run("fft sine", test_sine);
    run("fft nyquist", test_nyquist);
    run("window coefficients", test_windows);
    run("direct DFT reference", test_dft_reference);
    run("FFT plan reuse", test_fft_reuse);
}
