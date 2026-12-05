#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

extern "C" {
#include <libavutil/frame.h>
#include <libavutil/mem.h>
#include <libavutil/samplefmt.h>
#include <libavutil/version.h>
}

#include "spek-audio.h"

inline bool spek_supported_sample_format(int format)
{
    switch (format) {
    case AV_SAMPLE_FMT_S16: case AV_SAMPLE_FMT_S16P:
    case AV_SAMPLE_FMT_S32: case AV_SAMPLE_FMT_S32P:
    case AV_SAMPLE_FMT_FLT: case AV_SAMPLE_FMT_FLTP:
    case AV_SAMPLE_FMT_DBL: case AV_SAMPLE_FMT_DBLP:
        return true;
    default:
        return false;
    }
}

// FFmpeg supplies refcounted decoded audio frames. Validate the actual
// frame, not only the stream header, before reading the selected plane.
inline AudioError spek_validate_audio_frame(AVFrame *frame, int channels,
    int channel, int sample_rate, const uint8_t *&data, size_t &stride)
{
    data = nullptr;
    stride = 0;
    if (!frame || frame->nb_samples <= 0 || channels <= 0 ||
        channel < 0 || channel >= channels || sample_rate <= 0 ||
        frame->sample_rate != sample_rate) {
        return AudioError::INVALID_AUDIO_FRAME;
    }
#if LIBAVUTIL_VERSION_MAJOR < 59
    const int actual_channels = frame->channels;
#else
    const int actual_channels = frame->ch_layout.nb_channels;
#endif
    if (actual_channels != channels) {
        return AudioError::INVALID_AUDIO_FRAME;
    }
    if (!spek_supported_sample_format(frame->format)) {
        return AudioError::BAD_SAMPLE_FORMAT;
    }
    const auto format = static_cast<AVSampleFormat>(frame->format);
    const bool planar = av_sample_fmt_is_planar(format);
    const int plane = planar ? channel : 0;
    const size_t step = planar ? 1 : static_cast<size_t>(channels);
    const size_t bytes = av_get_bytes_per_sample(format);
    const size_t samples = static_cast<size_t>(frame->nb_samples);
    if (!frame->extended_data || !frame->extended_data[plane] ||
        samples > std::numeric_limits<size_t>::max() / step / bytes) {
        return AudioError::INVALID_AUDIO_FRAME;
    }
    const size_t required = samples * step * bytes;
    if (frame->linesize[0] <= 0 ||
        required > static_cast<size_t>(frame->linesize[0])) {
        return AudioError::INVALID_AUDIO_FRAME;
    }
    const uint8_t *plane_data = frame->extended_data[plane];
    AVBufferRef *buffer = av_frame_get_plane_buffer(frame, plane);
    if (!buffer || !buffer->data) {
        return AudioError::INVALID_AUDIO_FRAME;
    }
    const uintptr_t begin = reinterpret_cast<uintptr_t>(buffer->data);
    const uintptr_t address = reinterpret_cast<uintptr_t>(plane_data);
    if (address < begin || address - begin > buffer->size ||
        required > buffer->size - (address - begin)) {
        return AudioError::INVALID_AUDIO_FRAME;
    }
    data = plane_data;
    stride = step;
    return AudioError::OK;
}

// Retain the original allocation and capacity on failure. The callback
// permits deterministic allocation-failure tests without exhausting RAM.
template<typename Reallocate>
bool spek_grow_sample_buffer(float *&buffer, int &capacity, int samples,
    Reallocate reallocate)
{
    if (samples <= 0) return false;
    if (samples <= capacity) return buffer != nullptr;
    auto *next = static_cast<float *>(reallocate(buffer,
        static_cast<size_t>(samples), sizeof(float)));
    if (!next) return false;
    buffer = next;
    capacity = samples;
    return true;
}
