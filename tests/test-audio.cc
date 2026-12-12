#include <map>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <utility>
#include <vector>

extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/samplefmt.h>
}

#include <libavcodec/version.h>
#include <libavformat/version.h>

#include "spek-audio.h"
#include "spek-audio-packet-pump.h"
#include "spek-audio-frame.h"
#include "spek-audio-timing.h"
#include "spek-audio-cancellation.h"
#include <limits>

#include "test.h"

struct FileInfo
{
    AudioError error;
    std::string codec_name;
    int bit_rate;
    int sample_rate;
    int bits_per_sample;
    int channels;
    double duration;
    int samples;
};

static void test_info(AudioFile *file, const FileInfo& info)
{
    test("error", info.error, file->get_error());
    test(file->get_codec_name(), true, !file->get_codec_name().compare(
        0, info.codec_name.length(), info.codec_name
    ));
    test("bit rate", info.bit_rate, file->get_bit_rate());
    test("sample rate", info.sample_rate, file->get_sample_rate());
    test("bps", info.bits_per_sample, file->get_bits_per_sample());
    test("channels", info.channels, file->get_channels());
    test("duration", info.duration, file->get_duration());
}

static void test_read(AudioFile *file, int samples)
{
    if (!file->get_error()) {
        file->start(0, 1024);
    }

    int samples_read = 0;
    double power = 0.0;
    int len;
    while ((len = file->read()) > 0) {
        samples_read += len;
        for (int i = 0; i < len; ++i) {
            const double level = file->get_buffer()[i];
            power += level * level;
        }
    }

    test("samples", samples, samples_read);

    if (samples > 0) {
        power /= samples_read;
        test("error", 0, len);
        test("power", 0.0, power);
    } else {
        test("error", -1, len);
    }
}

// The fixtures contain 96 samples per channel at 48 kHz. A frequency of
// zero denotes silence; all other frequencies are expressed in kHz.
static void test_channels(const std::string& name, AVSampleFormat format,
    std::initializer_list<int> frequencies)
{
    const std::string path = SAMPLES_DIR "/" + name;

    // Confirm the fixture's sample format rather than assuming that a file
    // extension identifies a packed or planar decoder output.
    AVFormatContext *context = nullptr;
    int actual_format = AV_SAMPLE_FMT_NONE;
    if (avformat_open_input(&context, path.c_str(), nullptr, nullptr) == 0) {
        if (avformat_find_stream_info(context, nullptr) >= 0) {
            for (unsigned int i = 0; i < context->nb_streams; ++i) {
                const auto *parameters = context->streams[i]->codecpar;
                if (parameters->codec_type == AVMEDIA_TYPE_AUDIO) {
                    actual_format = parameters->format;
                    break;
                }
            }
        }
        avformat_close_input(&context);
    }
    test("fixture sample format", static_cast<int>(format), actual_format);

    Audio audio;
    int channel = 0;
    for (int frequency : frequencies) {
        const int selected = channel++;
        run(name + " channel " + std::to_string(selected), [&] () {
            auto file = audio.open(path, 0);
            test("open", AudioError::OK, file->get_error());
            if (!!file->get_error()) {
                return;
            }
            test("channels", static_cast<int>(frequencies.size()), file->get_channels());
            test("sample rate", 48000, file->get_sample_rate());
            if (file->get_channels() != static_cast<int>(frequencies.size())) {
                return;
            }
            file->start(selected, 1024);

            constexpr int count = 96;
            constexpr double pi = 3.14159265358979323846;
            int total = 0;
            int len = 0;
            bool matches = true;
            while ((len = file->read()) > 0) {
                if (len > count - total) {
                    matches = false;
                    total += len;
                    break;
                }
                for (int i = 0; i < len; ++i) {
                    const double expected = std::round(12000.0 * std::sin(
                        2.0 * pi * frequency * ((total + i) % 48) / 48.0
                    )) / 32767.0;
                    const double actual = file->get_buffer()[i];
                    if (!std::isfinite(actual) || std::abs(actual - expected) > 1e-5) {
                        matches = false;
                    }
                }
                total += len;
            }
            test("decoded samples", count, total);
            test("EOF", 0, len);
            test("selected channel waveform", true, matches && total == count);
        });
    }
}

static void test_invalid_start()
{
    Audio audio;
    // An open failure must retain its original error, even if start is called.
    {
        auto file = audio.open(SAMPLES_DIR "/no.file", 0);
        test("missing file error", AudioError::CANNOT_OPEN_FILE, file->get_error());
        file->start(0, 1024);
        test("preserve open error", AudioError::CANNOT_OPEN_FILE, file->get_error());
        test("missing file read", -1, file->read());
    }

    const int invalid[][2] = {{-1, 1024}, {2, 1024}, {0, 0}, {0, -1}};
    for (const auto& args : invalid) {
        auto file = audio.open(SAMPLES_DIR "/channel-stereo.wav", 0);
        test("open stereo", AudioError::OK, file->get_error());
        if (!!file->get_error()) {
            continue;
        }
        file->start(args[0], args[1]);
        test("reject invalid start", true, !!file->get_error());
        test("invalid start read", -1, file->read());
        test("no interval configured", static_cast<int64_t>(0), file->get_error_base());
    }

    // A failed stream selection is not a valid stream to initialise.
    auto missing_stream = audio.open(SAMPLES_DIR "/channel-stereo.wav", 1);
    test("missing stream error", AudioError::NO_AUDIO, missing_stream->get_error());
    missing_stream->start(0, 1024);
    test("preserve stream error", AudioError::NO_AUDIO, missing_stream->get_error());
    test("missing stream read", -1, missing_stream->read());

    // A subsequent independently opened valid file still decodes normally.
    auto valid = audio.open(SAMPLES_DIR "/channel-stereo.wav", 0);
    test("reopen valid file", AudioError::OK, valid->get_error());
    if (!valid->get_error()) {
        valid->start(1, 1024);
        test("valid start", AudioError::OK, valid->get_error());
        int total = 0;
        int len = 0;
        while ((len = valid->read()) > 0) {
            total += len;
        }
        test("valid sample count", 96, total);
        test("valid EOF", 0, len);
        test("repeated EOF", 0, valid->read());
    }
}

// Test file-level robustness without assuming every demuxer reports
// truncated input as an error. A complete PCM prefix must stay intact.
static void test_read_before_start()
{
    Audio audio;
    auto file = audio.open(SAMPLES_DIR "/channel-stereo.wav", 0);
    test("open before start", AudioError::OK, file->get_error());
    if (!!file->get_error()) return;
    // No decoded buffer may be exposed before a channel is selected.
    test("read before start rejected", -1, file->read());
    test("read before start reports error", AudioError::DECODER_NOT_STARTED, file->get_error());
    test("no buffer before start", true, file->get_buffer() == nullptr);
    test("repeated unstarted read rejected", -1, file->read());
}

static void test_malformed_inputs()
{
    Audio audio;
    const char *bad[] = {"malformed-empty.wav", "malformed-header.wav",
        "malformed-text.bin", "no-audio.srt"};
    for (const auto name : bad) {
        run(name, [&] () {
            auto file = audio.open(std::string(SAMPLES_DIR "/") + name, 0);
            const auto error = file->get_error();
            test("reject input without audio", true, !!error);
            file->start(0, 1024);
            test("preserve open error", true, !!error && file->get_error() == error);
            test("read rejected file", -1, file->read());
            test("repeat rejected read", -1, file->read());
        });
    }

    const char *truncated[] = {"truncated-stereo.wav", "truncated-stereo-tail.wav"};
    for (const auto name : truncated) {
        run(name, [&] () {
            auto file = audio.open(std::string(SAMPLES_DIR "/") + name, 0);
            test("open partial PCM", AudioError::OK, file->get_error());
            if (!!file->get_error()) {
                return;
            }
            test("stereo channels", 2, file->get_channels());
            if (file->get_channels() != 2) {
                return;
            }
            file->start(1, 1024);
            test("start partial PCM", AudioError::OK, file->get_error());
            int total = 0;
            int len = 0;
            bool matches = true;
            // The file declares 96 frames but contains 48 complete frames.
            // Bound the loop and never inspect data beyond the real prefix.
            constexpr double pi = 3.14159265358979323846;
            for (int calls = 0; calls < 100; ++calls) {
                len = file->read();
                if (len <= 0) {
                    break;
                }
                if (len > 48 - total || !file->get_buffer()) {
                    matches = false;
                    break;
                }
                for (int i = 0; i < len; ++i) {
                    const double expected = std::round(12000.0 *
                        std::sin(2.0 * pi * 7 * ((total + i) % 48) / 48.0)) / 32767.0;
                    const double actual = file->get_buffer()[i];
                    matches = matches && std::isfinite(actual) &&
                        std::abs(actual - expected) <= 1e-5;
                }
                total += len;
            }
            test("no invented samples", true, matches && total <= 48);
            // A decoder may reject an incomplete final PCM frame; do not
            // prescribe identical salvage behaviour across FFmpeg versions.
            if (std::string(name) == "truncated-stereo.wav") {
                test("complete prefix", 48, total);
            } else {
                test("partial frame bounded", true, total >= 0 && total <= 48);
            }
            test("terminal read", true, len == 0 || len == -1);
            test("stable terminal read", true, len <= 0 && file->read() == len);
        });
    }

    // Repeat normal open/decode/destroy after malformed inputs.
    for (int i = 0; i < 16; ++i) {
        auto file = audio.open(SAMPLES_DIR "/channel-stereo.wav", 0);
        test("recovery open", AudioError::OK, file->get_error());
        if (!!file->get_error()) {
            continue;
        }
        file->start(i % 2, 1024);
        int total = 0;
        int len = 0;
        for (int calls = 0; calls < 100; ++calls) {
            len = file->read();
            if (len <= 0 || len > 96 - total) {
                break;
            }
            total += len;
        }
        test("recovery count", 96, total);
        test("recovery EOF", 0, len);
    }
}

// Script the documented FFmpeg return values. Exercise the same pump
// used by AudioFileImpl without needing a codec to misbehave on demand.
static void check_packet_pump(const std::string& name,
    std::initializer_list<std::pair<char, int>> script,
    std::initializer_list<int> expected)
{
    const std::vector<std::pair<char, int>> steps(script);
    size_t pos = 0;
    bool order = true;
    auto call = [&] (char op) {
        if (pos >= steps.size() || steps[pos].first != op) {
            order = false;
            return AVERROR(EINVAL);
        }
        return steps[pos++].second;
    };
    AudioPacketPump pump;
    bool results = true;
    for (const int value : expected) {
        const int actual = pump.next(
            [&] () { return call('r'); },
            [&] () { return call('p'); },
            [&] (bool drain) { return call(drain ? 'f' : 's'); },
            [&] () { call('u'); }
        );
        results = results && actual == value;
    }
    test(name + " results", true, results);
    test(name + " operation order", true, order);
    test(name + " consumed script", steps.size(), pos);
}

static void test_packet_pump()
{
    const int again = AVERROR(EAGAIN);
    const int eof = AVERROR_EOF;
    const int io = AVERROR(EIO);
    const int invalid = AVERROR_INVALIDDATA;
    check_packet_pump("multiple and delayed frames",
        {{'r', again}, {'p', 0}, {'s', 0}, {'u', 0}, {'r', 0}, {'r', 0},
         {'r', again}, {'p', eof}, {'f', 0}, {'r', 0}, {'r', eof}},
        {1, 1, 1, 0, 0});
    check_packet_pump("rejected corrupt packet then valid packet",
        {{'r', again}, {'p', 0}, {'s', invalid}, {'u', 0},
         {'r', again}, {'p', 0}, {'s', 0}, {'u', 0}, {'r', 0},
         {'r', again}, {'p', eof}, {'f', 0}, {'r', eof}},
        {1, 0, 0});
    check_packet_pump("demux read error",
        {{'r', again}, {'p', io}}, {-1, -1});
    check_packet_pump("fatal send error",
        {{'r', again}, {'p', 0}, {'s', AVERROR(ENOMEM)}, {'u', 0}}, {-1, -1});
    check_packet_pump("contradictory send EAGAIN",
        {{'r', again}, {'p', 0}, {'s', again}, {'u', 0}}, {-1, -1});
    check_packet_pump("receive error",
        {{'r', invalid}}, {-1, -1});
    check_packet_pump("flush error",
        {{'r', again}, {'p', eof}, {'f', io}}, {-1, -1});
    check_packet_pump("unexpected EAGAIN during drain",
        {{'r', again}, {'p', eof}, {'f', 0}, {'r', again}}, {-1, -1});
    check_packet_pump("already drained",
        {{'r', again}, {'p', eof}, {'f', eof}}, {0, 0});
}

static void test_frame_validation()
{
    AVFrame *frame = av_frame_alloc();
    test("allocate synthetic frame", true, frame != nullptr);
    if (!frame) return;
    frame->format = AV_SAMPLE_FMT_S16;
    frame->sample_rate = 48000;
    frame->nb_samples = 32;
    av_channel_layout_default(&frame->ch_layout, 2);
#if LIBAVUTIL_VERSION_MAJOR < 59
    frame->channels = 2;
    frame->channel_layout = AV_CH_LAYOUT_STEREO;
#endif
    const int allocated = av_frame_get_buffer(frame, 0);
    test("allocate packed plane", 0, allocated);
    if (allocated < 0) {
        av_frame_free(&frame);
        return;
    }
    const uint8_t *data = nullptr;
    size_t stride = 0;
    auto validate = [&](int channels, int channel, int rate) {
        return spek_validate_audio_frame(frame, channels, channel, rate, data, stride);
    };
    test("valid packed frame", AudioError::OK, validate(2, 1, 48000));
    test("packed data", true, data == frame->data[0]);
    test("packed stride", size_t(2), stride);
    test("changed channel count", AudioError::INVALID_AUDIO_FRAME, validate(1, 0, 48000));
    test("changed sample rate", AudioError::INVALID_AUDIO_FRAME, validate(2, 0, 44100));
    test("negative channel", AudioError::INVALID_AUDIO_FRAME, validate(2, -1, 48000));
    test("out of range channel", AudioError::INVALID_AUDIO_FRAME, validate(2, 2, 48000));
    frame->format = AV_SAMPLE_FMT_U8;
    test("unsupported frame format", AudioError::BAD_SAMPLE_FORMAT, validate(2, 0, 48000));
    frame->format = AV_SAMPLE_FMT_S16;
    frame->nb_samples = -1;
    test("negative frame size", AudioError::INVALID_AUDIO_FRAME, validate(2, 0, 48000));
    frame->nb_samples = 32;
    const int linesize = frame->linesize[0];
    frame->linesize[0] = 1;
    test("short plane stride", AudioError::INVALID_AUDIO_FRAME, validate(2, 0, 48000));
    frame->linesize[0] = linesize;
    auto *plane = frame->extended_data[0];
    frame->extended_data[0] = nullptr;
    test("missing packed plane", AudioError::INVALID_AUDIO_FRAME, validate(2, 0, 48000));
    frame->extended_data[0] = plane;
    const auto size = frame->buf[0]->size;
    frame->buf[0]->size = 1;
    test("short backing buffer", AudioError::INVALID_AUDIO_FRAME, validate(2, 0, 48000));
    frame->buf[0]->size = size;
    av_frame_free(&frame);
}

static void test_sample_allocation()
{
    float *buffer = nullptr;
    int capacity = 0;
    int calls = 0;
    auto fail = [&](void *, size_t, size_t) -> void * { ++calls; return nullptr; };
    test("initial allocation failure", false, spek_grow_sample_buffer(buffer, capacity, 4, fail));
    test("initial failure unchanged", true, !buffer && capacity == 0);
    const bool grown = spek_grow_sample_buffer(buffer, capacity, 4, av_realloc_array);
    test("successful allocation", true, grown);
    if (grown) {
        buffer[0] = 0.25f;
        auto *original = buffer;
        test("growth failure", false, spek_grow_sample_buffer(buffer, capacity, 8, fail));
        test("retain original allocation", true, buffer == original && capacity == 4);
        test("retain original data", true, buffer == original && buffer[0] == 0.25f);
        test("reuse capacity", true, spek_grow_sample_buffer(buffer, capacity, 2, fail));
        test("no redundant allocation", 2, calls);
        test("successful growth", true, spek_grow_sample_buffer(buffer, capacity, 8, av_realloc_array));
        test("new capacity", 8, capacity);
    }
    av_freep(&buffer);
}

static void test_audio_timing()
{
    AudioIntervals i;
    auto check = [&](const std::string& name, double seconds, int rate,
        AVRational tb, int samples, AudioError expected, int64_t frames,
        int64_t remainder, int64_t base) {
        i.frames = i.remainder = i.base = -1;
        test(name + " status", expected, spek_audio_intervals(seconds, rate, tb, samples, i));
        test(name + " frames", frames, i.frames);
        test(name + " remainder", remainder, i.remainder);
        test(name + " base", base, i.base);
    };
    check("normal timing", 1.0, 48000, {1,48000}, 1000, AudioError::OK, 48, 0, 48000000);
    check("fractional interval", 1.0, 48000, {1,48000}, 7, AudioError::OK, 6857, 48000, 336000);
    check("truncated ticks", 0.25, 48000, {1,10}, 3, AudioError::OK, 3200, 0, 30);
    check("zero duration raw decode", 0.0, 48000, {1,48000}, 1024, AudioError::OK, 0, 0, 49152000);
    check("sub-frame interval", 0.002, 48000, {1,48000}, 1024, AudioError::OK, 0, 4608000, 49152000);
    check("large product", 1048576.0, 192000, {1,1000000000}, 7,
        AudioError::OK, 28760941714LL, 2000000000LL, 7000000000LL);
    check("zero width", 1.0, 48000, {1,48000}, 0, AudioError::INVALID_ANALYSIS_SIZE, 0, 0, 0);
    check("negative width", 1.0, 48000, {1,48000}, -1, AudioError::INVALID_ANALYSIS_SIZE, 0, 0, 0);
    check("negative duration", -1.0, 48000, {1,48000}, 1, AudioError::NO_DURATION, 0, 0, 0);
    check("NaN duration", std::numeric_limits<double>::quiet_NaN(), 48000, {1,48000}, 1, AudioError::NO_DURATION, 0, 0, 0);
    check("infinite duration", std::numeric_limits<double>::infinity(), 48000, {1,48000}, 1, AudioError::NO_DURATION, 0, 0, 0);
    check("zero rate", 1.0, 0, {1,48000}, 1, AudioError::INVALID_AUDIO_TIMING, 0, 0, 0);
    check("zero numerator", 1.0, 48000, {0,48000}, 1, AudioError::INVALID_AUDIO_TIMING, 0, 0, 0);
    check("zero denominator", 1.0, 48000, {1,0}, 1, AudioError::INVALID_AUDIO_TIMING, 0, 0, 0);
    check("negative time base", 1.0, 48000, {-1,48000}, 1, AudioError::INVALID_AUDIO_TIMING, 0, 0, 0);
    check("unrepresentable ticks", std::ldexp(1.0,63), 1, {1,1}, 1, AudioError::INVALID_AUDIO_TIMING, 0, 0, 0);
    check("unrepresentable quotient", std::ldexp(1.0,62), 48000, {1,1}, 1, AudioError::INVALID_AUDIO_TIMING, 0, 0, 0);
}

static void test_decoder_cancellation()
{
    AudioReadCancellation cancellation;
    test("interrupt initially clear", 0, AudioReadCancellation::interrupt(&cancellation));
    cancellation.cancel();
    test("interrupt after request", 1, AudioReadCancellation::interrupt(&cancellation));

    Audio audio;
    auto file = audio.open(SAMPLES_DIR "/channel-stereo.wav", 0);
    test("open before cancellation", AudioError::OK, file->get_error());
    file->start(0, 16);
    file->cancel();
    test("cancelled decoder read", -1, file->read());
    test("cancelled decoder status", AudioError::DECODER_CANCELLED, file->get_error());
    test("cancelled decoder repeated read", -1, file->read());

    auto fresh = audio.open(SAMPLES_DIR "/channel-stereo.wav", 0);
    fresh->start(0, 16);
    test("new decoder not cancelled", true, fresh->read() > 0);
}


static void test_codec_regression_fixtures()
{
    const char *directory = std::getenv("SPEKSLICE_CODEC_FIXTURES");
    if (!directory || !*directory) {
        std::cerr << "Codec fixtures not requested (use macOS baseline script)." << std::endl;
        return;
    }
    struct Case {
        std::string name;
        std::string reference;
        int bits;
        bool duration_exact;
        int frames;
        int rate;
    };
    std::vector<Case> cases = {
        {"pcm16.wav", "pcm16", 16, true, 4800, 48000},
        {"tagged.wav", "pcm16", 16, true, 4800, 48000},
        {"plain.aiff", "pcm16", 16, true, 4800, 48000},
        {"tagged.aiff", "pcm16", 16, true, 4800, 48000},
        {"plain.flac", "pcm16", 16, true, 4800, 48000},
        {"cover.flac", "pcm16", 16, true, 4800, 48000},
        {"pcm32.wav", "pcm32", 32, true, 4800, 48000},
        {"pcm32.flac", "pcm32", 32, true, 4800, 48000},
        {"priming.opus", "opus", 0, false, 4800, 48000},
        {"stereo.dsf", "dsf", 0, true, 12288, 352800},
        {"plain.mp3", "mp3", 0, false, 4800, 48000},
        {"cover.mp3", "mp3", 0, false, 4800, 48000},
        {"lossless32.wv", "pcm32", 32, true, 4800, 48000},
    };
    const std::string root = std::string(directory) + "/";
    const bool hybrid_ready = std::ifstream(root + "hybrid-ready").good();
    const char *ci = std::getenv("GITHUB_ACTIONS");
    if (ci && std::string(ci) == "true") {
        test("CI hybrid WavPack fixtures present", true, hybrid_ready);
    }
    if (hybrid_ready) {
        cases.push_back({"hybrid-int.wv", "hybrid-int", 0, true, 4800, 48000});
        cases.push_back({"hybrid-float.wv", "hybrid-float", 0, true, 4800, 48000});
    } else {
        std::cerr << "Hybrid WavPack cases not requested (wavpack CLI absent)." << std::endl;
    }
    std::ifstream gapless(root + "gapless-cases.txt");
    std::string name, prefix;
    int count, rate, source_count, gapless_count = 0;
    while (gapless >> name >> prefix >> count >> rate >> source_count) {
        cases.push_back({name, prefix, 0, false, count, rate});
        ++gapless_count;
    }
    test("all gapless cases available", 12, gapless_count);
    Audio audio;
    for (const auto& item : cases) {
        const int frames = item.frames;
        for (int channel = 0; channel < 2; ++channel) {
            run(std::string("codec regression: ") + item.name + " channel " +
                std::to_string(channel + 1), [&] () {
                std::ifstream reference(root + item.reference + "-" +
                    std::to_string(channel) + ".f32", std::ios::binary);
                std::vector<float> expected(frames);
                reference.read(reinterpret_cast<char*>(expected.data()),
                    static_cast<std::streamsize>(expected.size() * sizeof(float)));
                const bool reference_ok = reference.gcount() ==
                    static_cast<std::streamsize>(expected.size() * sizeof(float)) &&
                    reference.peek() == std::char_traits<char>::eof();
                test("reference length", true, reference_ok);
                if (!reference_ok) return;
                auto file = audio.open(root + item.name, 0);
                test("codec open", AudioError::OK, file->get_error());
                if (!!file->get_error()) return;
                test("audio stream count", 1, file->get_streams());
                test("sample rate", item.rate, file->get_sample_rate());
                test("channels", 2, file->get_channels());
                if (item.name.find("gapless-") == 0) {
                    const double estimate = file->get_duration();
                    std::cerr << "GAPLESS TIMING: " << item.name << " channel=" << channel + 1
                        << " estimated=" << estimate << " decoded="
                        << static_cast<double>(frames) / item.rate << std::endl;
                    test("finite positive duration estimate", true, std::isfinite(estimate) && estimate > 0);
                }
                if (item.bits) test("bit depth", item.bits, file->get_bits_per_sample());
                if (item.duration_exact) test("duration", static_cast<double>(frames) / item.rate, file->get_duration());
                file->start(channel, 37);
                test("decoder start", AudioError::OK, file->get_error());
                if (!!file->get_error()) return;
                int total = 0, len;
                double max_error = 0.0;
                bool finite = true;
                while ((len = file->read()) > 0) {
                    if (len > frames - total) {
                        total += len;
                        break;
                    }
                    for (int i = 0; i < len; ++i) {
                        const double actual = file->get_buffer()[i];
                        finite = finite && std::isfinite(actual);
                        max_error = std::max(max_error,
                            std::abs(actual - expected[total + i]));
                    }
                    total += len;
                }
                test("decoded sample count", frames, total);
                test("clean EOF", 0, len);
                test("finite samples", true, finite);
                // Compare every sample, including the first and last. The
                // lossy reference is decoded, not the original PCM waveform.
                const double tolerance = item.bits == 32 ? 1e-7 : 1e-5;
                if (max_error > tolerance) std::cerr << "max sample error: " << max_error << std::endl;
                test("decoded samples match reference", true,
                    total == frames && finite && max_error <= tolerance);
            });
        }
    }
    run("MP3 album art duration invariance", [&] () {
        auto plain = audio.open(root + "plain.mp3", 0);
        auto cover = audio.open(root + "cover.mp3", 0);
        test("plain MP3 open", AudioError::OK, plain->get_error());
        test("cover MP3 open", AudioError::OK, cover->get_error());
        if (!plain->get_error() && !cover->get_error()) {
            test("cover art does not extend duration", plain->get_duration(),
                cover->get_duration());
        }
    });

}

void test_audio()
{
    test_codec_regression_fixtures();
    run("decoder cancellation request", test_decoder_cancellation);
    run("audio timing arithmetic", test_audio_timing);
#if LIBAVFORMAT_VERSION_MAJOR >= 62
    // FFmpeg 8.0+ (since 5a526fd) subtracts the encoder start/end padding from
    // the Xing duration.
    const double MP3_T = 0.1;
#else
    const double MP3_T = 5.0 * 1152 / 44100; // 5 frames * duration per mp3 frame
#endif
#if LIBAVCODEC_VERSION_MAJOR >= 63
    // FFmpeg 9.0+ (since 2153c67) discards the AAC encoder priming samples.
    const int AAC_SAMPLES = 4410;
#else
    const int AAC_SAMPLES = 5120;
#endif
    const double AAC_T = (10240 + 628) / 2.0 / 44100;
    const double DCA_T = 8.0 * 21180 / 1411216; // file size / bit rate
    const double AC3_T = 8.0 * 2490 / 190764; // file size / bit rate

    std::map<std::string, FileInfo> files = {
        {"no.file",
            {AudioError::CANNOT_OPEN_FILE, "", 0, 0, 0, 0, 0.0, 0}},
        {"1ch-96000Hz-24bps.flac",
            {AudioError::OK, "FLAC", 0, 96000, 24, 1, 0.1, 96000 / 10}},
        {"2ch-48000Hz-16bps.flac",
            {AudioError::OK, "FLAC", 0, 48000, 16, 2, 0.1, 48000 / 10}},
        {"1ch-96000Hz-24bps.ape",
            {AudioError::OK, "Monkey", 0, 96000, 24, 1, 0.1, 96000 / 10}},
        {"2ch-48000Hz-16bps.ape",
            {AudioError::OK, "Monkey", 0, 48000, 16, 2, 0.1, 48000 / 10}},
        {"2ch-44100Hz-16bps.m4a",
            {AudioError::OK, "ALAC", 0, 44100, 16, 2, 0.1, 44100 / 10}},
        {"1ch-96000Hz-24bps.wv",
            {AudioError::OK, "WavPack", 0, 96000, 24, 1, 0.1, 96000 / 10}},
        {"2ch-48000Hz-16bps.wv",
            {AudioError::OK, "WavPack", 0, 48000, 16, 2, 0.1, 48000 / 10}},
        {"2ch-44100Hz-16bps.wav",
            {AudioError::OK, "PCM", 0, 44100, 16, 2, 0.1, 44100 / 10}},
        {"2ch-44100Hz-128cbr.mp3",
            {AudioError::OK, "MP3", 128000, 44100, 0, 2, MP3_T, 44100 / 10}},
        {"2ch-44100Hz-320cbr.mp3",
            {AudioError::OK, "MP3", 320000, 44100, 0, 2, MP3_T, 44100 / 10}},
        {"2ch-44100Hz-V0.mp3",
            {AudioError::OK, "MP3", 201329, 44100, 0, 2, MP3_T, 44100 / 10}},
        {"2ch-44100Hz-V2.mp3",
            {AudioError::OK, "MP3", 150124, 44100, 0, 2, MP3_T, 44100 / 10}},
        {"2ch-44100Hz-q100.m4a",
            {AudioError::OK, "AAC", 159649, 44100, 0, 2, AAC_T, AAC_SAMPLES}},
        {"2ch-44100Hz-q5.ogg",
            {AudioError::OK, "Vorbis", 160000, 44100, 0, 2, 0.1, 4282}},
        {"2ch-44100Hz.dts",
            {AudioError::OK, "DCA", 1411200, 44100, 0, 2, DCA_T, 5120}},
        {"2ch-44100Hz.ac3",
            {AudioError::OK, "ATSC A/52", 192000, 44100, 0, 2, AC3_T, 4608}},
        {"2ch-44100Hz-std.mpc",
            {AudioError::OK, "Musepack", 0, 44100, 0, 2, 0.0, 5760}},
        {"2ch-44100Hz-v1.wma",
            {AudioError::OK, "Windows Media Audio 1", 128000, 44100, 0, 2, 0.138, 4 * 1024}},
        {"2ch-44100Hz-v2.wma",
            {AudioError::OK, "Windows Media Audio 2", 128000, 44100, 0, 2, 0.138, 4 * 1024}},
    };

    run("packed mono", [] () { test_channels("channel-mono.wav", AV_SAMPLE_FMT_S16, {1}); });
    run("packed stereo", [] () { test_channels("channel-stereo.wav", AV_SAMPLE_FMT_S16, {1, 7}); });
    run("packed left silence", [] () { test_channels("channel-left-silent.wav", AV_SAMPLE_FMT_S16, {0, 7}); });
    run("packed right silence", [] () { test_channels("channel-right-silent.wav", AV_SAMPLE_FMT_S16, {1, 0}); });
    run("packed four channels", [] () { test_channels("channel-four.wav", AV_SAMPLE_FMT_S16, {1, 3, 5, 7}); });
    run("planar stereo", [] () { test_channels("channel-stereo.m4a", AV_SAMPLE_FMT_S16P, {1, 7}); });
    run("planar ten channels", [] () { test_channels("channel-ten-planar.nut", AV_SAMPLE_FMT_S16P,
        {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}); });

    run("invalid decoder start and recovery", test_invalid_start);
    run("read before decoder start", test_read_before_start);
    run("decoded frame validation", test_frame_validation);
    run("sample allocation failure and recovery", test_sample_allocation);
    run("malformed and truncated inputs", test_malformed_inputs);
    run("decoder packet state", test_packet_pump);

    Audio audio;
    for (const auto& item : files) {
        auto name = item.first;
        auto info = item.second;
        auto file = audio.open(SAMPLES_DIR "/" + name, 0);
        run(
            "audio info: " + name,
            [&] () { test_info(file.get(), info); }
        );
        run(
            "audio read: " + name,
            [&] () { test_read(file.get(), info.samples); }
        );
    }
}
