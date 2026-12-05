#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <stdint.h>

class AudioFile;
enum class AudioError;

class Audio
{
public:
    Audio();
    ~Audio();

    std::unique_ptr<AudioFile> open(const std::string& file_name, int stream);
};

class AudioFile
{
public:
    virtual ~AudioFile() {}

    virtual void start(int channel, int samples) = 0;
    virtual int read() = 0;
    // Thread-safe, non-blocking request; decoder reads are cooperative.
    virtual void cancel() noexcept {}

    virtual AudioError get_error() const = 0;
    virtual std::string get_codec_name() const = 0;
    virtual int get_bit_rate() const = 0;
    virtual int get_sample_rate() const = 0;
    virtual int get_bits_per_sample() const = 0;
    virtual int get_streams() const = 0;
    virtual int get_channels() const = 0;
    virtual double get_duration() const = 0;
    virtual const float *get_buffer() const = 0;
    virtual int64_t get_frames_per_interval() const = 0;
    virtual int64_t get_error_per_interval() const = 0;
    virtual int64_t get_error_base() const = 0;
};

enum class AudioError
{
    OK,
    CANNOT_OPEN_FILE,
    NO_STREAMS,
    NO_AUDIO,
    NO_DECODER,
    NO_DURATION,
    NO_CHANNELS,
    CANNOT_OPEN_DECODER,
    BAD_SAMPLE_FORMAT,
    INVALID_ANALYSIS_SIZE,
    DECODER_READ_ERROR,
    DECODER_NOT_STARTED,
    OUT_OF_MEMORY,
    INVALID_AUDIO_FRAME,
    FFT_INIT_ERROR,
    PIPELINE_INIT_ERROR,
    INVALID_AUDIO_TIMING,
    DECODER_CANCELLED,
    NO_DECODED_AUDIO,
    CALLBACK_ERROR,
};

inline bool operator!(AudioError error) {
    return error == AudioError::OK;
}

inline std::ostream& operator<<(std::ostream& os, AudioError error) {
    return os << static_cast<int>(error);
}
