#include <cmath>
#include <new>
#include <stdexcept>

#define __STDC_CONSTANT_MACROS
extern "C" {
#include <libavutil/version.h>
#if LIBAVUTIL_VERSION_INT >= AV_VERSION_INT(58, 18, 100)
#define USE_LIBAVUTIL_TX_API
#include <libavutil/tx.h>
#else
#include <libavcodec/avfft.h>
#endif
}

#include "spek-fft.h"

class FFTPlanImpl : public FFTPlan
{
public:
    FFTPlanImpl(int nbits);
    ~FFTPlanImpl() override;

    void execute() override;

private:
#ifdef USE_LIBAVUTIL_TX_API
    struct AVTXContext *cx = nullptr;
    av_tx_fn tx_func = nullptr;
    double *buffer = nullptr;
#else
    struct RDFTContext *cx;
#endif
};

std::unique_ptr<FFTPlan> FFT::create(int nbits)
{
    return std::unique_ptr<FFTPlan>(new FFTPlanImpl(nbits));
}

FFTPlanImpl::FFTPlanImpl(int nbits) : FFTPlan(nbits)
{
#ifdef USE_LIBAVUTIL_TX_API
    // Keep the existing float sample interface, but perform the transform
    // in double precision. ARM64 reference tests showed float RDFT roundoff
    // exceeding the inherited -150 dB sine leakage threshold.
    const double scale = 1.0;
    this->buffer = static_cast<double*>(
        av_malloc_array(static_cast<size_t>(this->get_input_size()) + 2, sizeof(double)));
    if (!this->buffer) {
        throw std::bad_alloc();
    }
    if (av_tx_init(&this->cx, &this->tx_func, AV_TX_DOUBLE_RDFT, 0,
                   this->get_input_size(), &scale, AV_TX_INPLACE) < 0) {
        av_freep(&this->buffer);
        throw std::runtime_error("Cannot initialise RDFT");
    }
#else
    this->cx = av_rdft_init(nbits, DFT_R2C);
    if (!this->cx) {
        throw std::runtime_error("Cannot initialise legacy RDFT");
    }
#endif
}

FFTPlanImpl::~FFTPlanImpl()
{
#ifdef USE_LIBAVUTIL_TX_API
    av_tx_uninit(&this->cx);
    av_freep(&this->buffer);
#else
    av_rdft_end(this->cx);
#endif
}

void FFTPlanImpl::execute()
{
#ifdef USE_LIBAVUTIL_TX_API
    const int n = this->get_input_size();
    for (int i = 0; i < n; ++i) {
        this->buffer[i] = this->get_input(i);
    }
    this->buffer[n] = this->buffer[n + 1] = 0.0;
    this->tx_func(this->cx, this->buffer, this->buffer, sizeof(double));

    // Modern FFmpeg returns N/2+1 complex values, unlike the legacy
    // packed RDFT layout. Nyquist is at buffer[N], not buffer[1].
    // See hannesbraun's original Spek PR #338 for the layout investigation:
    // https://github.com/alexkay/spek/pull/338
    for (int i = 0; i <= n / 2; ++i) {
        const double re = this->buffer[2 * i];
        const double im = this->buffer[2 * i + 1];
        this->set_output(i, static_cast<float>(
            20.0 * std::log10(std::hypot(re, im) / n)));
    }
#else
    av_rdft_calc(this->cx, this->get_input());

    // Calculate magnitudes.
    int n = this->get_input_size();
    float n2 = static_cast<float>(n) * n;
    this->set_output(0, 10.0f * log10f(this->get_input(0) * this->get_input(0) / n2));
    this->set_output(n / 2, 10.0f * log10f(this->get_input(1) * this->get_input(1) / n2));
    for (int i = 1; i < n / 2; i++) {
        float re = this->get_input(i * 2);
        float im = this->get_input(i * 2 + 1);
        this->set_output(i, 10.0f * log10f((re * re + im * im) / n2));
    }
#endif
}
