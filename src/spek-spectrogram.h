#pragma once

#include <memory>
#include <cstdint>

#include <wx/wx.h>
#include <wx/timer.h>

#include "spek-palette.h"
#include "spek-pipeline.h"

struct SpekPngReplacement;
class Audio;
class FFT;
class SpekHaveSampleEvent;
struct spek_pipeline;

enum class SpekAnalysisControl {
    Channel, Stream, FFTSize, Window, Palette, LowerRange, UpperRange
};

class SpekSpectrogram : public wxWindow
{
public:
    SpekSpectrogram(wxFrame *parent);
    ~SpekSpectrogram();
    void open(const wxString& path, const wxString& pngpath);
    bool save(const wxString& path, const SpekPngReplacement* replacement = nullptr,
        wxString* recovery = nullptr);
    bool can_save() const;
    bool get_frequency_gridlines() const { return frequency_gridlines; }
    void set_frequency_gridlines(bool enabled);
    void set_export_status(const wxString& message, bool failed);
    wxString analysis_menu_label(SpekAnalysisControl control) const;
    bool analysis_control_available(SpekAnalysisControl control) const;
    void choose_analysis(SpekAnalysisControl control);

private:
    void on_char(wxKeyEvent& evt);
    void set_analysis_value(SpekAnalysisControl control, int value);
    void on_paint(wxPaintEvent& evt);
    void on_size(wxSizeEvent& evt);
    void on_have_sample(wxEvent& evt);
    void on_completion_timer(wxTimerEvent& evt);
    void finish_analysis();
    void render(wxDC& dc, bool exporting = false);

    static void pipeline_cb(int bands, int sample, float *values, void *cb_data);
    void start(bool retain_resize_preview = false);
    void restart_after_resize();
    void clear_resize_preview();
    void capture_preview();
    void stop();
    void fail_analysis(const wxString& message);

    void create_palette();

    static const int MIN_RANGE;
    static const int MAX_RANGE;
    static const int URANGE;
    static const int LRANGE;
    static const int FFT_BITS;
    static const int MIN_FFT_BITS;
    static const int MAX_FFT_BITS;
    static const int LPAD;
    static const int TPAD;
    static const int RPAD;
    static const int BPAD;
    static const int GAP;
    static const int RULER;

    std::unique_ptr<Audio> audio;
    std::unique_ptr<FFT> fft;
    spek_pipeline *pipeline;
    wxTimer completion_timer;
    wxTimer resize_timer;
    bool resize_pending = false;
    wxImage resize_preview;
    wxString resize_preview_warning;
    wxString preview_description;
    int preview_channel = -1;
    bool channel_preview = false;
    int received_columns = 0;
    bool terminal_seen = false;
    int completion_wait_ticks = 0;
    uint64_t generation = 0;
    struct CallbackContext {
        SpekSpectrogram *owner;
        uint64_t generation;
    } callback_context{this, 0};
    int streams;
    int stream;
    int channels;
    int channel;
    enum window_function window_function;
    wxString path;
    wxString pngpath;
    wxString desc;
    double duration;
    int sample_rate;
    enum palette palette;
    wxImage palette_image;
    wxImage image;
    bool frequency_gridlines = false;
    bool analysis_failed = false;
    bool analysis_complete = false;
    wxString duration_warning;
    wxString export_status;
    bool export_failed = false;
    int prev_width;
    int fft_bits;
    int urange;
    int lrange;

    DECLARE_EVENT_TABLE()
};
