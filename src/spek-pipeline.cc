#include <wx/intl.h>

#include <assert.h>
#include <atomic>
#include <new>
#include <limits>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "spek-audio.h"
#include "spek-audio-timing.h"
#include "spek-fft.h"

#include "spek-pipeline.h"
#include "spek-window-function.h"

#define ngettext wxPLURAL

enum
{
    NFFT = 64 // Number of FFTs to pre-fetch.
};

struct spek_pipeline
{
    std::atomic<AudioError> error{AudioError::OK};
    std::unique_ptr<AudioFile> file;
    std::unique_ptr<FFTPlan> fft;
    int stream;
    int channel;
    enum window_function window_function;
    int samples;
    spek_pipeline_cb cb;
    void *cb_data;

    float *coss; // Pre-computed cos table.
    int nfft = 0; // Size of the FFT transform.
    int input_size = 0;
    int input_pos;
    float *input;
    float *output;

    pthread_t reader_thread;
    bool has_reader_thread;
    pthread_mutex_t reader_mutex;
    bool has_reader_mutex;
    pthread_cond_t reader_cond;
    bool has_reader_cond;
    pthread_t worker_thread;
    bool has_worker_thread;
    pthread_mutex_t worker_mutex;
    bool has_worker_mutex;
    pthread_cond_t worker_cond;
    bool has_worker_cond;
    bool worker_done;
    std::atomic<bool> quit{false};
    SpekAnalysisResult result;
    std::atomic<bool> result_ready{false};
    std::atomic<bool> finished{false};
    std::atomic<bool> callback_failed{false};
    bool finish_partial = false; // Published to worker with termination sentinel.
};

// Forward declarations.
static void * reader_func(void *);
static void * worker_func(void *);
static void reader_sync(struct spek_pipeline *p, int pos);

struct spek_pipeline * spek_pipeline_open(
    std::unique_ptr<AudioFile> file,
    std::unique_ptr<FFTPlan> fft,
    int stream,
    int channel,
    enum window_function window_function,
    int samples,
    spek_pipeline_cb cb,
    void *cb_data,
    void *(*allocate)(size_t, size_t)
)
{
    spek_pipeline *p = new (std::nothrow) spek_pipeline();
    if (!p) return nullptr;
    p->file = std::move(file);
    p->fft = std::move(fft);
    p->stream = stream;
    p->channel = channel;
    p->window_function = window_function;
    p->samples = samples;
    p->cb = cb;
    p->cb_data = cb_data;

    p->coss = NULL;
    p->input = NULL;
    p->output = NULL;
    p->has_reader_thread = false;
    p->has_reader_mutex = false;
    p->has_reader_cond = false;
    p->has_worker_thread = false;
    p->has_worker_mutex = false;
    p->has_worker_cond = false;

    if (!p->file) {
        p->error = AudioError::OUT_OF_MEMORY;
    } else if (!!p->file->get_error()) {
        // Keep the original decoder error and avoid unnecessary allocations.
        return p;
    } else if (!p->fft) {
        p->error = AudioError::FFT_INIT_ERROR;
    } else if (samples <= 0 || window_function < WINDOW_HANN ||
               window_function >= WINDOW_COUNT || !cb || !allocate) {
        p->error = AudioError::INVALID_ANALYSIS_SIZE;
    } else {
        p->file->start(channel, samples);
        if (!!p->file->get_error()) return p;
        // A decoder can legitimately return samples without a known duration,
        // but a time-labelled spectrogram needs a usable positive interval.
        if (p->file->get_duration() <= 0.0 ||
            (p->file->get_frames_per_interval() == 0 &&
             p->file->get_error_per_interval() == 0)) {
            p->error = AudioError::NO_DURATION;
            return p;
        }
        // The inherited time ruler takes integer seconds.
        if (p->file->get_duration() > std::numeric_limits<int>::max()) {
            p->error = AudioError::INVALID_AUDIO_TIMING;
            return p;
        }
        if (p->file->get_error_base() <= 0 ||
            p->file->get_error_per_interval() < 0 ||
            p->file->get_error_per_interval() >= p->file->get_error_base() ||
            p->file->get_frames_per_interval() < 0 ||
            p->file->get_frames_per_interval() == std::numeric_limits<int64_t>::max()) {
            p->error = AudioError::INVALID_AUDIO_TIMING;
            return p;
        }
        const int64_t extra = av_rescale_rnd(p->file->get_error_per_interval(),
            samples, p->file->get_error_base(), AV_ROUND_DOWN);
        const int64_t whole = p->file->get_frames_per_interval();
        if (extra < 0 || whole > (std::numeric_limits<int64_t>::max() - extra) / samples) {
            p->error = AudioError::INVALID_AUDIO_TIMING;
            return p;
        }
        p->result.expected_frames = whole * samples + extra;
        if (p->result.expected_frames == 0) {
            p->error = AudioError::NO_DURATION;
            return p;
        }
        p->nfft = p->fft->get_input_size();
        p->input_size = p->nfft * (NFFT * 2 + 1);
        // Zero the ring before the first window: short leading intervals
        // must not include uninitialised heap samples.
        p->coss = static_cast<float*>(allocate(p->nfft, sizeof(float)));
        if (p->coss) {
            p->input = static_cast<float*>(allocate(p->input_size, sizeof(float)));
        }
        if (p->input) {
            p->output = static_cast<float*>(allocate(p->fft->get_output_size(), sizeof(float)));
        }
        if (!p->coss || !p->input || !p->output) {
            p->error = AudioError::OUT_OF_MEMORY;
        } else {
            fill_window_cosines(p->coss, p->nfft);
        }
    }

    return p;
}

bool spek_pipeline_result(const struct spek_pipeline *p, SpekAnalysisResult& result)
{
    if (!p || !p->finished.load() || !p->result_ready.load()) return false;
    result = p->result;
    return true;
}

bool spek_pipeline_finished(const struct spek_pipeline *p)
{
    return p && p->finished.load();
}

AudioError spek_pipeline_error(const struct spek_pipeline *p)
{
    if (!p) return AudioError::OUT_OF_MEMORY;
    const auto error = p->error.load();
    if (!!error) return error;
    return p->file ? p->file->get_error() : AudioError::OUT_OF_MEMORY;
}

void spek_pipeline_start(struct spek_pipeline *p)
{
    if (!!spek_pipeline_error(p) || p->has_reader_thread) {
        return;
    }

    p->input_pos = 0;
    p->worker_done = false;
    p->quit = false;

    p->has_reader_mutex = !pthread_mutex_init(&p->reader_mutex, NULL);
    p->has_reader_cond = p->has_reader_mutex && !pthread_cond_init(&p->reader_cond, NULL);
    p->has_worker_mutex = p->has_reader_cond && !pthread_mutex_init(&p->worker_mutex, NULL);
    p->has_worker_cond = p->has_worker_mutex && !pthread_cond_init(&p->worker_cond, NULL);

    p->has_reader_thread = p->has_worker_cond &&
        !pthread_create(&p->reader_thread, NULL, &reader_func, p);
    if (!p->has_reader_thread) {
        // The caller owns the pipeline, including partially initialised state.
        p->error = AudioError::PIPELINE_INIT_ERROR;
    }
}

void spek_pipeline_cancel(struct spek_pipeline *p)
{
    if (p) {
        p->quit.store(true);
        if (p->file) p->file->cancel();
    }
}

void spek_pipeline_close(struct spek_pipeline *p)
{
    if (!p) return;
    if (p->has_reader_thread) {
        spek_pipeline_cancel(p);
        pthread_join(p->reader_thread, NULL);
        p->has_reader_thread = false;
    }
    if (p->has_worker_cond) {
        pthread_cond_destroy(&p->worker_cond);
        p->has_worker_cond = false;
    }
    if (p->has_worker_mutex) {
        pthread_mutex_destroy(&p->worker_mutex);
        p->has_worker_mutex = false;
    }
    if (p->has_reader_cond) {
        pthread_cond_destroy(&p->reader_cond);
        p->has_reader_cond = false;
    }
    if (p->has_reader_mutex) {
        pthread_mutex_destroy(&p->reader_mutex);
        p->has_reader_mutex = false;
    }
    if (p->output) {
        free(p->output);
        p->output = NULL;
    }
    if (p->input) {
        free(p->input);
        p->input = NULL;
    }
    if (p->coss) {
        free(p->coss);
        p->coss = NULL;
    }

    p->file.reset();

    delete p;
}

std::string spek_pipeline_desc(const struct spek_pipeline *pipeline, bool detailed)
{
    if (!pipeline || !pipeline->file) {
        return std::string(wxString(_("Not enough memory")).utf8_str());
    }
    std::vector<std::string> items;

    if (!pipeline->file->get_codec_name().empty()) {
        items.push_back(pipeline->file->get_codec_name());
    }

    if (pipeline->file->get_bit_rate()) {
        items.push_back(std::string(
            wxString::Format(_("%d kbps"), (pipeline->file->get_bit_rate() + 500) / 1000).utf8_str()
        ));
    }

    if (pipeline->file->get_sample_rate()) {
        items.push_back(std::string(
            wxString::Format(_("%d Hz"), pipeline->file->get_sample_rate()).utf8_str()
        ));
    }

    // Include bits per sample only if there is no bitrate.
    if (pipeline->file->get_bits_per_sample() && !pipeline->file->get_bit_rate()) {
        items.push_back(std::string(
            wxString::Format(
                ngettext("%d bit", "%d bits", pipeline->file->get_bits_per_sample()),
                pipeline->file->get_bits_per_sample()
            ).utf8_str()
        ));
    }

    if (pipeline->file->get_channels()) {
        items.push_back(std::string(
            wxString::Format(
                // TRANSLATORS: first %d is the current channel, second %d is the total number.
                "channel %d / %d", pipeline->channel + 1, pipeline->file->get_channels()
            ).utf8_str()
        ));
    }

    if (detailed) {
        if (spek_pipeline_error(pipeline) == AudioError::OK) {
            items.push_back(std::string(wxString::Format(wxT("W:%i"), pipeline->nfft).utf8_str()));

            std::string window_function_name;
            switch (pipeline->window_function) {
            case WINDOW_HANN:
                window_function_name = std::string("Hann");
                break;
            case WINDOW_HAMMING:
                window_function_name = std::string("Hamming");
                break;
            case WINDOW_BLACKMAN_HARRIS:
                window_function_name = std::string("Blackman-Harris");
                break;
            default:
                assert(false);
            }
            if (window_function_name.size()) {
                items.push_back("F:" + window_function_name);
            }
        }
    }

    std::string desc;
    for (const auto& item : items) {
        if (!desc.empty()) {
            desc.append(", ");
        }
        desc.append(item);
    }

    wxString error;
    switch (spek_pipeline_error(pipeline)) {
    case AudioError::CANNOT_OPEN_FILE:
        error = _("Cannot open input file");
        break;
    case AudioError::NO_STREAMS:
        error = _("Cannot find stream info");
        break;
    case AudioError::NO_AUDIO:
        error = _("The file contains no audio streams");
        break;
    case AudioError::NO_DECODER:
        error = _("Cannot find decoder");
        break;
    case AudioError::NO_DURATION:
        error = _("Unknown duration");
        break;
    case AudioError::NO_CHANNELS:
        error = _("No audio channels");
        break;
    case AudioError::CANNOT_OPEN_DECODER:
        error = _("Cannot open decoder");
        break;
    case AudioError::BAD_SAMPLE_FORMAT:
        error = _("Unsupported sample format");
        break;
    case AudioError::INVALID_ANALYSIS_SIZE:
        error = _("Invalid analysis size");
        break;
    case AudioError::DECODER_READ_ERROR:
        error = _("Cannot decode audio");
        break;
    case AudioError::DECODER_NOT_STARTED:
        error = _("Decoder not initialised");
        break;
    case AudioError::OUT_OF_MEMORY:
        error = _("Not enough memory");
        break;
    case AudioError::INVALID_AUDIO_FRAME:
        error = _("Invalid decoded audio frame");
        break;
    case AudioError::FFT_INIT_ERROR:
        error = _("Cannot initialise FFT");
        break;
    case AudioError::PIPELINE_INIT_ERROR:
        error = _("Cannot initialise analysis pipeline");
        break;
    case AudioError::DECODER_CANCELLED:
        error = _("Analysis cancelled");
        break;
    case AudioError::NO_DECODED_AUDIO:
        error = _("No decodable audio for analysis");
        break;
    case AudioError::INVALID_AUDIO_TIMING:
        error = _("Invalid audio timing");
        break;
    case AudioError::CALLBACK_ERROR:
        error = _("Cannot deliver analysis results");
        break;
    case AudioError::OK:
        break;
    }

    auto error_string = std::string(error.utf8_str());
    if (desc.empty()) {
        desc = error_string;
    } else if (!error_string.empty()) {
        desc = std::string(wxString::Format(_("%s: %s"), error_string.c_str(), desc.c_str()).utf8_str());
    } else if (pipeline->stream < pipeline->file->get_streams() && pipeline->file->get_streams() != 1) {
        desc = std::string(
            wxString::Format(
                // TRANSLATORS: first %d is the stream number, second %d is the
                // total number of streams, %s is the stream description.
                _("Stream %d / %d: %s"),
                pipeline->stream + 1, pipeline->file->get_streams(), desc.c_str()
            ).utf8_str()
        );
    }

    return desc;
}

int spek_pipeline_streams(const struct spek_pipeline *pipeline)
{
    return pipeline && pipeline->file ? pipeline->file->get_streams() : 0;
}

int spek_pipeline_channels(const struct spek_pipeline *pipeline)
{
    return pipeline && pipeline->file ? pipeline->file->get_channels() : 0;
}

double spek_pipeline_duration(const struct spek_pipeline *pipeline)
{
    return pipeline && pipeline->file ? pipeline->file->get_duration() : 0;
}

int spek_pipeline_sample_rate(const struct spek_pipeline *pipeline)
{
    return pipeline && pipeline->file ? pipeline->file->get_sample_rate() : 0;
}

// No callback exception may cross a pthread entry point. A data-delivery
// failure interrupts decoding but is not a user cancellation: the reader
// must still join the worker and attempt to report terminal failure.
static bool deliver(struct spek_pipeline *p, int bands, int sample, float *values) noexcept
{
    try {
        p->cb(bands, sample, values, p->cb_data);
        return true;
    } catch (const std::bad_alloc&) {
        p->error.store(AudioError::OUT_OF_MEMORY);
    } catch (...) {
        p->error.store(AudioError::CALLBACK_ERROR);
    }
    p->result_ready.store(false);
    p->callback_failed.store(true);
    if (sample >= 0) p->file->cancel();
    return false;
}

static void * reader_func(void *pp)
{
    struct spek_pipeline *p = (spek_pipeline*)pp;

    struct Finished {
        spek_pipeline *pipeline;
        ~Finished() { pipeline->finished.store(true); }
    } finished{p};

    if (p->quit.load()) return NULL;
    p->has_worker_thread = !pthread_create(&p->worker_thread, NULL, &worker_func, p);
    if (!p->has_worker_thread) {
        p->error = AudioError::PIPELINE_INIT_ERROR;
        if (!p->quit.load()) deliver(p, p->fft->get_output_size(), -1, nullptr);
        return NULL;
    }

    int pos = 0, prev_pos = 0;
    int len = 0;
    int64_t decoded_frames = 0;
    while (!p->quit.load() && !p->callback_failed.load() && (len = p->file->read()) > 0) {
        if (p->quit.load() || p->callback_failed.load()) break;
        if (decoded_frames > std::numeric_limits<int64_t>::max() - len) {
            p->error = AudioError::INVALID_AUDIO_TIMING;
            break;
        }
        decoded_frames += len;

        const float *buffer = p->file->get_buffer();
        if (!buffer) {
            p->error = AudioError::DECODER_READ_ERROR;
            break;
        }
        while (len-- > 0 && !p->quit.load() && !p->callback_failed.load()) {
            p->input[pos] = *buffer++;
            pos = (pos + 1) % p->input_size;

            // Wake up the worker if we have enough data.
            if ((pos > prev_pos ? pos : pos + p->input_size) - prev_pos == p->nfft * NFFT) {
                reader_sync(p, prev_pos = pos);
            }
        }
        if (p->quit.load() || p->callback_failed.load()) break;
        assert(len == -1);
    }

    if (!p->quit.load() && !p->callback_failed.load() && pos != prev_pos) {
        // Process the remaining data.
        reader_sync(p, pos);
    }

    // Finish a nonempty partial column only on clean EOF, not decoder failure.
    p->finish_partial = !p->quit.load() && len == 0 && !spek_pipeline_error(p);
    reader_sync(p, -1);
    pthread_join(p->worker_thread, NULL);

    if (!p->quit.load() && !spek_pipeline_error(p)) {
        if (len < 0) p->error = AudioError::DECODER_READ_ERROR;
        else if (decoded_frames == 0 || p->result.completed_columns == 0) p->error = AudioError::NO_DECODED_AUDIO;
        else {
            p->result.decoded_frames = decoded_frames;
            p->result_ready.store(true);
        }
    }

    // Only an uncancelled analysis produces a completion event.
    // A callback already in flight may finish before close joins this thread.
    if (!p->quit.load()) deliver(p, p->fft->get_output_size(), -1, nullptr);
    return NULL;
}

static void reader_sync(struct spek_pipeline *p, int pos)
{
    pthread_mutex_lock(&p->reader_mutex);
    while (!p->worker_done) {
        pthread_cond_wait(&p->reader_cond, &p->reader_mutex);
    }
    p->worker_done = false;
    pthread_mutex_unlock(&p->reader_mutex);

    pthread_mutex_lock(&p->worker_mutex);
    p->input_pos = pos;
    pthread_cond_signal(&p->worker_cond);
    pthread_mutex_unlock(&p->worker_mutex);
}

static void * worker_func(void *pp)
{
    struct spek_pipeline *p = (spek_pipeline*)pp;

    int sample = 0;
    int64_t frames = 0;
    int64_t num_fft = 0;
    int64_t acc_error = 0;
    int head = 0, tail = 0;

    const int64_t base = p->file->get_error_base();
    const int64_t remainder = p->file->get_error_per_interval();
    const int64_t whole = p->file->get_frames_per_interval();
    // Floor boundaries: the sum of the first k interval lengths is
    // floor(k * (whole + remainder/base)), without multiplying k.
    auto next_interval = [&]() -> int64_t {
        if (acc_error >= base - remainder) {
            acc_error -= base - remainder;
            return whole + 1;
        }
        acc_error += remainder;
        return whole;
    };
    int64_t interval = next_interval();

    const int bands = p->fft->get_output_size();
    memset(p->output, 0, sizeof(float) * bands);

    auto transform = [&]() {
        // head is the next unread frame; the trailing window ends just
        // before it. The ring retains N frames of history across batches.
        for (int i = 0; i < p->nfft; ++i) {
            float val = p->input[(p->input_size + head - p->nfft + i) % p->input_size];
            val *= get_window(p->window_function, i, p->coss, p->nfft);
            p->fft->set_input(i, val);
        }
        p->fft->execute();
        ++num_fft;
        for (int i = 0; i < bands; ++i) {
            p->output[i] += p->fft->get_output(i);
        }
    };
    auto emit = [&]() {
        // Retain the inherited dB-domain averaging of complete transforms.
        // A shorter interval (including zero new frames) uses one trailing
        // window, padded with zeros before the beginning of the stream.
        if (num_fft == 0) transform();
        for (int i = 0; i < bands; ++i) {
            p->output[i] /= num_fft;
        }
        if (p->quit.load()) return;
        if (!deliver(p, bands, sample, p->output)) return;
        ++sample;
        memset(p->output, 0, sizeof(float) * bands);
        frames = 0;
        num_fft = 0;
        interval = next_interval();
    };

    while (true) {
        pthread_mutex_lock(&p->reader_mutex);
        p->worker_done = true;
        pthread_cond_signal(&p->reader_cond);
        pthread_mutex_unlock(&p->reader_mutex);

        pthread_mutex_lock(&p->worker_mutex);
        while (tail == p->input_pos) {
            pthread_cond_wait(&p->worker_cond, &p->worker_mutex);
        }
        tail = p->input_pos;
        pthread_mutex_unlock(&p->worker_mutex);

        if (tail == -1) {
            if (p->finish_partial && !p->quit.load() && !p->callback_failed.load() && frames > 0 && sample < p->samples) {
                emit();
            }
            p->result.completed_columns = sample;
            return NULL;
        }

        // Never rewind head or the interval counters at batch boundaries.
        // The reader publishes an exclusive tail, so consume the last
        // available frame too. Keep the shutdown handshake on cancellation.
        while (!p->quit.load() && !p->callback_failed.load() && sample < p->samples) {
            if (interval == 0) {
                emit();
                continue;
            }
            if (head == tail) break;
            head = (head + 1) % p->input_size;
            ++frames;
            if (frames % p->nfft == 0) transform();
            if (frames == interval) emit();
        }
        // Once all requested columns are complete, continue the reader
        // handshake without reanalysing data beyond the requested duration.
        if (sample == p->samples) head = tail;
    }
}
