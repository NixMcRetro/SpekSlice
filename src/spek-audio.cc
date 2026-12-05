#include <assert.h>
#include <atomic>

extern "C" {
#define __STDC_CONSTANT_MACROS
#define __STDC_LIMIT_MACROS
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/mathematics.h>
}

#include "spek-audio.h"
#include "spek-audio-packet-pump.h"
#include "spek-audio-frame.h"
#include "spek-audio-timing.h"
#include "spek-audio-cancellation.h"

class AudioFileImpl : public AudioFile
{
public:
    AudioFileImpl(
        AudioError error, AVFormatContext *format_context, AVCodecContext *codec_context,
        int audio_stream, const std::string& codec_name, int bit_rate, int sample_rate,
        int bits_per_sample, int streams, int channels, double duration
    );
    ~AudioFileImpl() override;
    void start(int channel, int samples) override;
    int read() override;
    void cancel() noexcept override { cancellation.cancel(); }

    AudioError get_error() const override { return this->error.load(); }
    std::string get_codec_name() const override { return this->codec_name; }
    int get_bit_rate() const override { return this->bit_rate; }
    int get_sample_rate() const override { return this->sample_rate; }
    int get_bits_per_sample() const override { return this->bits_per_sample; }
    int get_streams() const override { return this->streams; }
    int get_channels() const override { return this->channels; }
    double get_duration() const override { return this->duration; }
    const float *get_buffer() const override { return this->buffer; }
    int64_t get_frames_per_interval() const override { return this->frames_per_interval; }
    int64_t get_error_per_interval() const override { return this->error_per_interval; }
    int64_t get_error_base() const override { return this->error_base; }

private:
    std::atomic<AudioError> error;
    AVFormatContext *format_context;
    AVCodecContext *codec_context;
    int audio_stream;
    std::string codec_name;
    int bit_rate;
    int sample_rate;
    int bits_per_sample;
    int streams;
    int channels;
    double duration;

    int channel = 0;
    bool started = false;

    AudioReadCancellation cancellation;
    AVPacket *packet;
    AVFrame *frame;
    AudioPacketPump packet_pump;
    int buffer_len;
    float *buffer;
    // TODO: these guys don't belong here, move them somewhere else when revamping the pipeline
    int64_t frames_per_interval;
    int64_t error_per_interval;
    int64_t error_base;
};


Audio::Audio()
{}

Audio::~Audio()
{}

std::unique_ptr<AudioFile> Audio::open(const std::string& file_name, int stream)
{
    AudioError error = AudioError::OK;

    AVFormatContext *format_context = nullptr;
    if (avformat_open_input(&format_context, file_name.c_str(), nullptr, nullptr) < 0) {
        error = AudioError::CANNOT_OPEN_FILE;
    }

    if (!error && avformat_find_stream_info(format_context, nullptr) < 0) {
        // 24-bit APE returns an error but parses the stream info just fine.
        // TODO: old comment, verify
        if (format_context->nb_streams <= 0) {
            error = AudioError::NO_STREAMS;
        }
    }

    int audio_stream = -1;
    int streams = 0;
    if (!error) {
        for (unsigned int i = 0; i < format_context->nb_streams; i++) {
            if (format_context->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
                if (stream == streams) {
                    audio_stream = i;
                }
                streams++;
            }
        }
        if (audio_stream == -1) {
            error = AudioError::NO_AUDIO;
        }
    }

    AVStream *avstream = nullptr;
    AVCodecParameters *codecpar = nullptr;
    const AVCodec *codec = nullptr;
    if (!error) {
        avstream = format_context->streams[audio_stream];
        codecpar = avstream->codecpar;
        codec = avcodec_find_decoder(codecpar->codec_id);
        if (!codec) {
            error = AudioError::NO_DECODER;
        }
    }

    std::string codec_name;
    int bit_rate = 0;
    int sample_rate = 0;
    int bits_per_sample = 0;
    int channels = 0;
    double duration = 0;
    if (!error) {
        // We can already fill in the stream info even if the codec won't be able to open it.
        if (codec->long_name) {
            codec_name = codec->long_name;
        } else if (codec->name) {
            codec_name = codec->name;
        }
        bit_rate = codecpar->bit_rate;
        sample_rate = codecpar->sample_rate;
        bits_per_sample = codecpar->bits_per_raw_sample;
        if (!bits_per_sample) {
            // APE uses bpcs, FLAC uses bprs.
            bits_per_sample = codecpar->bits_per_coded_sample;
        }
        if (codecpar->codec_id == AV_CODEC_ID_AAC ||
            codecpar->codec_id == AV_CODEC_ID_MUSEPACK8 ||
            codecpar->codec_id == AV_CODEC_ID_WMAV1 ||
            codecpar->codec_id == AV_CODEC_ID_WMAV2) {
            // These decoders set both bps and bitrate.
            bits_per_sample = 0;
        }
        if (bits_per_sample) {
            bit_rate = 0;
        }
#if (LIBAVFORMAT_VERSION_MAJOR) < 61
        channels = codecpar->channels;
#else
        channels = codecpar->ch_layout.nb_channels;
#endif
        if (avstream->duration != AV_NOPTS_VALUE) {
            duration = avstream->duration * av_q2d(avstream->time_base);
        } else if (format_context->duration != AV_NOPTS_VALUE) {
            duration = format_context->duration / (double) AV_TIME_BASE;
        } else {
            error = AudioError::NO_DURATION;
        }

        if (!error && channels <= 0) {
            error = AudioError::NO_CHANNELS;
        }
    }

    AVCodecContext *codec_context = nullptr;
    if (!error) {
        error = AudioError::CANNOT_OPEN_DECODER;
        // Allocate a codec context for the decoder.
        codec_context = avcodec_alloc_context3(codec);
        if (codec_context) {
            // Copy codec parameters from input stream to output codec context.
            if (avcodec_parameters_to_context(codec_context, codecpar) == 0) {
                // Finally, init the decoder.
                if (avcodec_open2(codec_context, codec, nullptr) == 0) {
                    error = AudioError::OK;
                }
            }
        }
    }

    if (!error) {
        if (!spek_supported_sample_format(codecpar->format)) {
            error = AudioError::BAD_SAMPLE_FORMAT;
        }
    }

    return std::unique_ptr<AudioFile>(new AudioFileImpl(
        error, format_context, codec_context,
        audio_stream, codec_name, bit_rate, sample_rate,
        bits_per_sample, streams, channels, duration
    ));
}

AudioFileImpl::AudioFileImpl(
    AudioError error, AVFormatContext *format_context, AVCodecContext *codec_context,
    int audio_stream, const std::string& codec_name, int bit_rate, int sample_rate,
    int bits_per_sample, int streams, int channels, double duration
) :
    error(error), format_context(format_context), codec_context(codec_context),
    audio_stream(audio_stream), codec_name(codec_name), bit_rate(bit_rate),
    sample_rate(sample_rate),
    bits_per_sample(bits_per_sample), streams(streams), channels(channels), duration(duration)
{
    if (this->format_context) {
        this->format_context->interrupt_callback.callback = AudioReadCancellation::interrupt;
        this->format_context->interrupt_callback.opaque = &this->cancellation;
    }
    this->packet = nullptr;
    this->frame = nullptr;
    if (!error) {
        this->packet = av_packet_alloc();
        this->frame = av_frame_alloc();
        if (!this->packet || !this->frame) {
            this->error = AudioError::OUT_OF_MEMORY;
        }
    }
    this->buffer_len = 0;
    this->buffer = nullptr;
    this->frames_per_interval = 0;
    this->error_per_interval = 0;
    this->error_base = 0;
}

AudioFileImpl::~AudioFileImpl()
{
    if (this->buffer) {
        av_freep(&this->buffer);
    }
    if (this->frame) {
        av_frame_free(&this->frame);
    }
    if (this->packet) {
        av_packet_free(&this->packet);
    }
    if (this->codec_context) {
        avcodec_free_context(&codec_context);
    }
    if (this->format_context) {
        avformat_close_input(&this->format_context);
    }
}

void AudioFileImpl::start(int channel, int samples)
{
    // Preserve the original open error and never access an invalid stream.
    if (!!this->get_error()) {
        return;
    }
    if (channel < 0 || channel >= this->channels) {
        this->error = AudioError::NO_CHANNELS;
        return;
    }
    if (samples <= 0) {
        this->error = AudioError::INVALID_ANALYSIS_SIZE;
        return;
    }
    AVStream *stream = this->format_context->streams[this->audio_stream];
    AudioIntervals intervals;
    const auto status = spek_audio_intervals(this->duration, this->sample_rate,
        stream->time_base, samples, intervals);
    if (!!status) {
        this->error = status;
        return;
    }
    this->channel = channel;
    this->error_base = intervals.base;
    this->frames_per_interval = intervals.frames;
    this->error_per_interval = intervals.remainder;
    this->started = true;
}

int AudioFileImpl::read()
{
    if (!!this->get_error()) {
        // Stop on error.
        return -1;
    }
    if (this->cancellation.requested()) {
        this->error = AudioError::DECODER_CANCELLED;
        return -1;
    }
    if (!this->started) {
        this->error = AudioError::DECODER_NOT_STARTED;
        return -1;
    }

    for (;;) {
        const int status = this->packet_pump.next(
            [&] () {
                if (this->cancellation.requested()) return AVERROR_EXIT;
                return avcodec_receive_frame(this->codec_context, this->frame);
            },
            [&] () {
                int ret;
                for (;;) {
                    if (this->cancellation.requested()) return AVERROR_EXIT;
                    ret = av_read_frame(this->format_context, this->packet);
                    if (ret < 0) break;
                    if (this->packet->stream_index == this->audio_stream) {
                        break;
                    }
                    av_packet_unref(this->packet);
                }
                return ret;
            },
            [&] (bool drain) {
                if (this->cancellation.requested()) return AVERROR_EXIT;
                return avcodec_send_packet(this->codec_context, drain ? nullptr : this->packet);
            },
            [&] () { av_packet_unref(this->packet); }
        );
        if (this->cancellation.requested()) {
            av_frame_unref(this->frame);
            this->error = AudioError::DECODER_CANCELLED;
            return -1;
        }
        if (status < 0) {
            this->error = AudioError::DECODER_READ_ERROR;
            return -1;
        }
        if (status == 0) {
            return 0;
        }

        int samples = this->frame->nb_samples;
        if (samples == 0) {
            // Occasionally the frame has no samples, move on to the next one.
            av_frame_unref(this->frame);
            continue;
        }
        const uint8_t *data;
        size_t stride;
        const auto validation = spek_validate_audio_frame(this->frame,
            this->channels, this->channel, this->sample_rate, data, stride);
        if (!!validation) {
            this->error = validation;
            av_frame_unref(this->frame);
            return -1;
        }
        if (!spek_grow_sample_buffer(this->buffer, this->buffer_len, samples, av_realloc_array)) {
            this->error = AudioError::OUT_OF_MEMORY;
            av_frame_unref(this->frame);
            return -1;
        }

        const auto format = static_cast<AVSampleFormat>(this->frame->format);
        const size_t first = av_sample_fmt_is_planar(format) ? 0 : this->channel;
        for (int sample = 0; sample < samples; ++sample) {
            if ((sample & 1023) == 0 && this->cancellation.requested()) {
                av_frame_unref(this->frame);
                this->error = AudioError::DECODER_CANCELLED;
                return -1;
            }
            const size_t offset = static_cast<size_t>(sample) * stride + first;
            float value;
            switch (format) {
            case AV_SAMPLE_FMT_S16:
            case AV_SAMPLE_FMT_S16P:
                value = reinterpret_cast<const int16_t*>(data)[offset]
                    / static_cast<float>(INT16_MAX);
                break;
            case AV_SAMPLE_FMT_S32:
            case AV_SAMPLE_FMT_S32P:
                value = reinterpret_cast<const int32_t*>(data)[offset]
                    / static_cast<float>(INT32_MAX);
                break;
            case AV_SAMPLE_FMT_FLT:
            case AV_SAMPLE_FMT_FLTP:
                value = reinterpret_cast<const float*>(data)[offset];
                break;
            case AV_SAMPLE_FMT_DBL:
            case AV_SAMPLE_FMT_DBLP:
                value = reinterpret_cast<const double*>(data)[offset];
                break;
            default:
                this->error = AudioError::BAD_SAMPLE_FORMAT;
                av_frame_unref(this->frame);
                return -1;
            }
            this->buffer[sample] = value;
        }
        av_frame_unref(this->frame);
        return samples;
    }
}
