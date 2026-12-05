#include "spek-fft.h"
#include "spek-window-function.h"

#include <algorithm>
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
            if (plan->get_output(i) > -1e12f) {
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
            if (plan->get_output(i) > -1e12f) {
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
            test("sine", -602, static_cast<int>(plan->get_output(k) * 100));
            bool silence = true;
            for (int i = 0; i < plan->get_output_size(); ++i) {
                if (i == k) {
                    continue;
                }
                if (plan->get_output(i) > -150.0f) {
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

void test_fft()
{
    run("fft const", test_const);
    run("fft sine", test_sine);
    run("fft nyquist", test_nyquist);
    run("window coefficients", test_windows);
}
