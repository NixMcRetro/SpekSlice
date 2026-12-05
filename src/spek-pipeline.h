#pragma once

#include <cstdlib>
#include <cstdint>
#include <memory>
#include <string>

class AudioFile;
enum class AudioError;
class FFTPlan;
struct spek_pipeline;

enum window_function {
    WINDOW_HANN,
    WINDOW_HAMMING,
    WINDOW_BLACKMAN_HARRIS,
    WINDOW_COUNT,
    WINDOW_DEFAULT = WINDOW_HANN,
};

typedef void (*spek_pipeline_cb)(int bands, int sample, float *values, void *cb_data);

// Optional allocator must behave like calloc and return free-compatible memory.
// It allows deterministic allocation-failure tests without exhausting RAM.
struct spek_pipeline * spek_pipeline_open(
    std::unique_ptr<AudioFile> file,
    std::unique_ptr<FFTPlan> fft,
    int stream,
    int channel,
    enum window_function window_function,
    int samples,
    spek_pipeline_cb cb,
    void *cb_data,
    void *(*allocate)(size_t, size_t) = std::calloc
);

struct SpekAnalysisResult
{
    int64_t expected_frames = 0;
    int64_t decoded_frames = 0;
    int completed_columns = 0;
};

// Available only after successful completion. Safe to query from the GUI.
bool spek_pipeline_result(const struct spek_pipeline *pipeline, SpekAnalysisResult& result);

// True once the reader has joined the worker and attempted terminal delivery.
bool spek_pipeline_finished(const struct spek_pipeline *pipeline);
AudioError spek_pipeline_error(const struct spek_pipeline *pipeline);
void spek_pipeline_start(struct spek_pipeline *pipeline);
// Request cooperative cancellation; close joins before freeing resources.
void spek_pipeline_cancel(struct spek_pipeline *pipeline);
void spek_pipeline_close(struct spek_pipeline *pipeline);

std::string spek_pipeline_desc(const struct spek_pipeline *pipeline, bool detailed);
int spek_pipeline_streams(const struct spek_pipeline *pipeline);
int spek_pipeline_channels(const struct spek_pipeline *pipeline);
double spek_pipeline_duration(const struct spek_pipeline *pipeline);
int spek_pipeline_sample_rate(const struct spek_pipeline *pipeline);
