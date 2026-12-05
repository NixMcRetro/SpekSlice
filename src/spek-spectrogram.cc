#include <cmath>
#include <exception>
#include <new>

#include <wx/dcbuffer.h>
#include <wx/filename.h>
#include <wx/choicdlg.h>
#include <wx/numdlg.h>

#include "spek-audio.h"
#include "spek-events.h"
#include "spek-export.h"
#include "spek-fft.h"
#include "spek-platform.h"
#include "spek-preferences.h"
#include "spek-ruler.h"
#include "spek-utils.h"
#include "spek-text-layout.h"

#include "spek-spectrogram.h"

BEGIN_EVENT_TABLE(SpekSpectrogram, wxWindow)
    EVT_CHAR(SpekSpectrogram::on_char)
    EVT_PAINT(SpekSpectrogram::on_paint)
    EVT_SIZE(SpekSpectrogram::on_size)
    EVT_TIMER(wxID_ANY, SpekSpectrogram::on_completion_timer)
    SPEK_EVT_HAVE_SAMPLE(SpekSpectrogram::on_have_sample)
END_EVENT_TABLE()

// Constants
const int SpekSpectrogram::MIN_RANGE = -140;
const int SpekSpectrogram::MAX_RANGE = 0;
const int SpekSpectrogram::URANGE = 0;
const int SpekSpectrogram::LRANGE = -120;
const int SpekSpectrogram::FFT_BITS = 11;
const int SpekSpectrogram::MIN_FFT_BITS = 8;
const int SpekSpectrogram::MAX_FFT_BITS = 14;
const int SpekSpectrogram::LPAD = 60 * spek_platform_dpi_scale();
const int SpekSpectrogram::TPAD = 60 * spek_platform_dpi_scale();
const int SpekSpectrogram::RPAD = 92 * spek_platform_dpi_scale();
const int SpekSpectrogram::BPAD = 40 * spek_platform_dpi_scale();
const int SpekSpectrogram::GAP = 10 * spek_platform_dpi_scale();
const int SpekSpectrogram::RULER = 10 * spek_platform_dpi_scale();

// Forward declarations.
static int bits_to_bands(int bits);

SpekSpectrogram::SpekSpectrogram(wxFrame *parent) :
    wxWindow(
        parent, -1, wxDefaultPosition, wxDefaultSize,
        wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS
    ),
    audio(new Audio()), // TODO: refactor
    fft(new FFT()),
    pipeline(NULL),
    completion_timer(this),
    resize_timer(this),
    streams(0),
    stream(0),
    channels(0),
    channel(0),
    window_function(WINDOW_DEFAULT),
    duration(0.0),
    sample_rate(0),
    palette(PALETTE_DEFAULT),
    palette_image(),
    image(1, 1),
    prev_width(-1),
    fft_bits(FFT_BITS),
    urange(URANGE),
    lrange(LRANGE)
{
    this->create_palette();

    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetFocus();
}

SpekSpectrogram::~SpekSpectrogram()
{
    this->resize_timer.Stop();
    this->stop();
}

void SpekSpectrogram::open(const wxString& path, const wxString& pngpath)
{
    this->path = path;
    this->pngpath = pngpath;
    this->stream = 0;
    this->channel = 0;
    this->streams = 0;
    this->channels = 0;
    this->sample_rate = 0;
    start();
    Refresh();
}

void SpekSpectrogram::set_frequency_gridlines(bool enabled)
{
    if (frequency_gridlines == enabled) return;
    frequency_gridlines = enabled;
    Refresh();
}

bool SpekSpectrogram::can_save() const
{
    return !resize_pending && !resize_preview.IsOk() && analysis_complete && !analysis_failed;
}

void SpekSpectrogram::set_export_status(const wxString& message, bool failed)
{
    export_status = message;
    export_failed = failed;
    Refresh();
}

bool SpekSpectrogram::save(const wxString& path, const SpekPngReplacement* replacement,
    wxString* recovery)
{
    if (!can_save() || (!replacement && !spek_new_png_path(path))) {
        return false;
    }
    wxSize size = GetClientSize();
    if (size.GetWidth() <= 0 || size.GetHeight() <= 0) {
        return false;
    }
    wxBitmap bitmap(size.GetWidth(), size.GetHeight());
    if (!bitmap.IsOk()) {
        return false;
    }
    {
        wxMemoryDC dc(bitmap);
        render(dc, true);
    }
    if (replacement && recovery) {
        return spek_replace_png(path, bitmap.ConvertToImage(), this->path, *replacement, *recovery);
    }
    return !replacement && spek_write_new_png(path, bitmap.ConvertToImage());
}

static wxString window_name(int value)
{
    switch (value) {
    case WINDOW_HANN: return _("Hann");
    case WINDOW_HAMMING: return _("Hamming");
    case WINDOW_BLACKMAN_HARRIS: return _("Blackman-Harris");
    default: return wxEmptyString;
    }
}

static wxString palette_name(int value)
{
    switch (value) {
    case PALETTE_SPECTRUM: return _("Spectrum");
    case PALETTE_SOX: return _("SoX");
    case PALETTE_MONO: return _("Monochrome");
    default: return wxEmptyString;
    }
}

// Cycling shortcuts are hints, not menu accelerators. Registering them as
// accelerators would open the chooser instead of cycling the spectrogram.
static wxString cycle_hint(const wxString& key)
{
#ifdef OS_OSX
    return wxString::FromUTF8(" ") + key + " / " + wxString::FromUTF8("⇧") + key;
#else
    return "  (" + key + " / Shift-" + key + ")";
#endif
}

wxString SpekSpectrogram::analysis_menu_label(SpekAnalysisControl control) const
{
    switch (control) {
    case SpekAnalysisControl::Channel:
        return (channels > 0 ? wxString::Format(_("Channel %d of %d…"),
            channel + 1, channels) : _("Channel…")) + cycle_hint("C");
    case SpekAnalysisControl::Stream:
        return (streams > 0 ? wxString::Format(_("Stream %d of %d…"),
            stream + 1, streams) : _("Stream…")) + cycle_hint("S");
    case SpekAnalysisControl::FFTSize:
        return wxString::Format(_("FFT Size: %d samples…"), 1 << fft_bits) + cycle_hint("W");
    case SpekAnalysisControl::Window:
        return wxString::Format(_("Window Function: %s…"), window_name(window_function)) + cycle_hint("F");
    case SpekAnalysisControl::Palette:
        return wxString::Format(_("Palette: %s…"), palette_name(palette)) + cycle_hint("P");
    case SpekAnalysisControl::LowerRange:
        return wxString::Format(_("Lower Limit: %d dBFS…"), lrange) + cycle_hint("L");
    case SpekAnalysisControl::UpperRange:
        return wxString::Format(_("Upper Limit: %d dBFS…"), urange) + cycle_hint("U");
    }
    return wxEmptyString;
}

bool SpekSpectrogram::analysis_control_available(SpekAnalysisControl control) const
{
    if (control == SpekAnalysisControl::Channel) return channels > 1;
    if (control == SpekAnalysisControl::Stream) return streams > 1;
    return true;
}

void SpekSpectrogram::set_analysis_value(SpekAnalysisControl control, int value)
{
    // Menu selections and keyboard cycling use the same bounds and restart
    // path. Selecting the existing value never restarts the analysis.
    switch (control) {
    case SpekAnalysisControl::Channel:
        if (value < 0 || value >= channels || value == channel) return;
        // Same stream, FFT, palette, and axes: the completed image is a
        // valid preview of the old channel, never the newly selected one.
        capture_preview();
        channel_preview = resize_preview.IsOk();
        channel = value;
        break;
    case SpekAnalysisControl::Stream:
        if (value < 0 || value >= streams || value == stream) return;
        stream = value;
        // The new stream may have fewer channels than the old one.
        channel = 0;
        break;
    case SpekAnalysisControl::FFTSize:
        if (value < MIN_FFT_BITS || value > MAX_FFT_BITS || value == fft_bits) return;
        fft_bits = value;
        create_palette();
        break;
    case SpekAnalysisControl::Window:
        if (value < 0 || value >= WINDOW_COUNT || value == window_function) return;
        window_function = static_cast<enum window_function>(value);
        break;
    case SpekAnalysisControl::Palette:
        if (value < 0 || value >= PALETTE_COUNT || value == palette) return;
        palette = static_cast<enum palette>(value);
        create_palette();
        break;
    case SpekAnalysisControl::LowerRange:
        if (value < MIN_RANGE || value >= urange || value == lrange) return;
        lrange = value;
        break;
    case SpekAnalysisControl::UpperRange:
        if (value > MAX_RANGE || value <= lrange || value == urange) return;
        urange = value;
        break;
    }
    start(control == SpekAnalysisControl::Channel && channel_preview);
    Refresh();
}

void SpekSpectrogram::choose_analysis(SpekAnalysisControl control)
{
    if (!analysis_control_available(control)) return;
    wxArrayString choices;
    wxString title, message;
    int selection = 0;
    int offset = 0;
    switch (control) {
    case SpekAnalysisControl::Channel:
        title = _("Audio Channel");
        message = _("Choose the channel to analyse.");
        for (int i = 0; i < channels; ++i) choices.Add(wxString::Format(_("Channel %d"), i + 1));
        selection = channel;
        break;
    case SpekAnalysisControl::Stream:
        title = _("Audio Stream");
        message = _("Choose an audio stream. Channel selection resets to channel 1.");
        for (int i = 0; i < streams; ++i) choices.Add(wxString::Format(_("Stream %d"), i + 1));
        selection = stream;
        break;
    case SpekAnalysisControl::FFTSize:
        title = _("FFT Size");
        message = _("FFT (Fast Fourier Transform) separates audio into frequencies.\n"
            "Smaller windows show timing more precisely; larger windows separate nearby frequencies.");
        for (int bits = MIN_FFT_BITS; bits <= MAX_FFT_BITS; ++bits) {
            int samples = 1 << bits;
            choices.Add(sample_rate > 0 ?
                wxString::Format(_("%d samples (%.1f Hz bin spacing)"), samples,
                    static_cast<double>(sample_rate) / samples) :
                wxString::Format(_("%d samples"), samples));
        }
        offset = MIN_FFT_BITS;
        selection = fft_bits - offset;
        break;
    case SpekAnalysisControl::Window:
        title = _("Window Function");
        message = _("Choose how each FFT interval is weighted. Hann is the default; "
            "Hamming and Blackman-Harris offer different leakage and resolution trade-offs.");
        for (int i = 0; i < WINDOW_COUNT; ++i) choices.Add(window_name(i));
        selection = window_function;
        break;
    case SpekAnalysisControl::Palette:
        title = _("Colour Palette");
        message = _("Choose the spectrogram colours.");
        for (int i = 0; i < PALETTE_COUNT; ++i) choices.Add(palette_name(i));
        selection = palette;
        break;
    case SpekAnalysisControl::LowerRange:
    case SpekAnalysisControl::UpperRange: {
        const bool lower = control == SpekAnalysisControl::LowerRange;
        wxNumberEntryDialog dialog(this,
            _("Adjust the displayed signal level range, without changing the source audio."),
            _("Level (dBFS):"), lower ? _("Lower Limit") : _("Upper Limit"),
            lower ? lrange : urange, lower ? MIN_RANGE : lrange + 1,
            lower ? urange - 1 : MAX_RANGE);
        if (dialog.ShowModal() == wxID_OK) set_analysis_value(control, static_cast<int>(dialog.GetValue()));
        return;
    }
    }
    wxSingleChoiceDialog dialog(this, message, title, choices);
    if (selection >= 0 && selection < static_cast<int>(choices.GetCount())) dialog.SetSelection(selection);
    if (dialog.ShowModal() == wxID_OK && dialog.GetSelection() >= 0) {
        set_analysis_value(control, dialog.GetSelection() + offset);
    }
}

void SpekSpectrogram::on_char(wxKeyEvent& evt)
{
    const int key_code = evt.GetKeyCode();
#ifdef OS_OSX
    // Preserve Command-W window closing.
    if (evt.GetModifiers() == wxMOD_CONTROL && key_code == 'W') {
        this->GetParent()->Close(true);
        return;
    }
#endif
    // Do not mistake Command/Ctrl/Alt shortcuts for unmodified analysis keys.
    if (evt.GetModifiers() & ~wxMOD_SHIFT) {
        evt.Skip();
        return;
    }
    switch (key_code) {
    case 'c': if (channels > 1) set_analysis_value(SpekAnalysisControl::Channel, (channel + 1) % channels); break;
    case 'C': if (channels > 1) set_analysis_value(SpekAnalysisControl::Channel, (channel - 1 + channels) % channels); break;
    case 's': if (streams > 1) set_analysis_value(SpekAnalysisControl::Stream, (stream + 1) % streams); break;
    case 'S': if (streams > 1) set_analysis_value(SpekAnalysisControl::Stream, (stream - 1 + streams) % streams); break;
    case 'f': set_analysis_value(SpekAnalysisControl::Window, (window_function + 1) % WINDOW_COUNT); break;
    case 'F': set_analysis_value(SpekAnalysisControl::Window, (window_function - 1 + WINDOW_COUNT) % WINDOW_COUNT); break;
    case 'p': set_analysis_value(SpekAnalysisControl::Palette, (palette + 1) % PALETTE_COUNT); break;
    case 'P': set_analysis_value(SpekAnalysisControl::Palette, (palette - 1 + PALETTE_COUNT) % PALETTE_COUNT); break;
    case 'l': set_analysis_value(SpekAnalysisControl::LowerRange, lrange + 1); break;
    case 'L': set_analysis_value(SpekAnalysisControl::LowerRange, lrange - 1); break;
    case 'u': set_analysis_value(SpekAnalysisControl::UpperRange, urange + 1); break;
    case 'U': set_analysis_value(SpekAnalysisControl::UpperRange, urange - 1); break;
    case 'w': set_analysis_value(SpekAnalysisControl::FFTSize, fft_bits + 1); break;
    case 'W': set_analysis_value(SpekAnalysisControl::FFTSize, fft_bits - 1); break;
    default: evt.Skip(); return;
    }
}

void SpekSpectrogram::on_paint(wxPaintEvent&)
{
    wxAutoBufferedPaintDC dc(this);
    render(dc);
}

void SpekSpectrogram::on_size(wxSizeEvent&)
{
    const wxSize size = GetClientSize();
    const bool width_changed = this->prev_width != size.GetWidth();
    this->prev_width = size.GetWidth();
    if (width_changed && !this->path.IsEmpty() && !this->analysis_failed) {
        // Keep automatic command-line PNG export on the existing immediate
        // path: it must not finish at a stale initial window width.
        if (!this->pngpath.IsEmpty()) {
            start();
        } else {
            // A completed image is immutable. Keep its reference for the
            // preview; subsequent Create() calls allocate a new image.
            capture_preview();
            this->resize_pending = true;
            // Restart only once the stream of width events settles.
            if (!this->resize_timer.StartOnce(180)) restart_after_resize();
        }
    }
    Refresh();
}

void SpekSpectrogram::restart_after_resize()
{
    if (!this->resize_pending) return;
    // The old analysis may have completed while we waited for resizing.
    capture_preview();
    this->resize_pending = false;
    start(true);
    Refresh();
}

void SpekSpectrogram::capture_preview()
{
    if (!resize_preview.IsOk() && analysis_complete && image.IsOk() &&
        image.GetWidth() > 1) {
        resize_preview = image;
        resize_preview_warning = duration_warning;
        preview_description = desc;
        preview_channel = channel;
    }
}

void SpekSpectrogram::clear_resize_preview()
{
    this->resize_preview.Destroy();
    this->resize_preview_warning.clear();
    this->preview_description.clear();
    this->preview_channel = -1;
    this->channel_preview = false;
}

void SpekSpectrogram::on_have_sample(wxEvent& event)
{
    SpekHaveSampleEvent *ev = dynamic_cast<SpekHaveSampleEvent *>(&event);
    if (!ev || ev->get_generation() != this->generation || !this->pipeline) {
        return;
    }

    int bands = ev->get_bands();
    int sample = ev->get_sample();
    const float *values = ev->get_values();

    if (sample == -1) {
        this->terminal_seen = true;
        this->finish_analysis();
        return;
    }

    if (!this->image.IsOk() || !values || sample < 0 ||
        sample != this->received_columns || sample >= this->image.GetWidth() ||
        bands != this->image.GetHeight()) {
        this->stop();
        this->fail_analysis(_("Missing or invalid analysis data"));
        return;
    }
    ++this->received_columns;
    double range = this->urange - this->lrange;
    for (int y = 0; y < bands; y++) {
        double value = fmin(this->urange, fmax(this->lrange, values[y]));
        double level = (value - this->lrange) / range;
        uint32_t color = spek_palette(this->palette, level);
        this->image.SetRGB(
            sample,
            bands - y - 1,
            color >> 16,
            (color >> 8) & 0xFF,
            color & 0xFF
        );
    }

    // TODO: refresh only one pixel column
    this->Refresh();
}

static wxString time_formatter(int unit)
{
    // TODO: i18n
    return wxString::Format("%d:%02d", unit / 60, unit % 60);
}

static wxString freq_formatter(int unit)
{
    return wxString::Format(_("%d kHz"), unit / 1000);
}

static wxString density_formatter(int unit)
{
    return wxString::Format(_("%d dB"), -unit);
}

void SpekSpectrogram::on_completion_timer(wxTimerEvent& event)
{
    if (event.GetId() == this->resize_timer.GetId()) {
        restart_after_resize();
        return;
    }
    if (event.GetId() != this->completion_timer.GetId()) {
        event.Skip();
        return;
    }
    this->finish_analysis();
}

void SpekSpectrogram::finish_analysis()
{
    if (!this->pipeline || !spek_pipeline_finished(this->pipeline)) return;

    // A terminal callback can fail before it queues an event. Poll the
    // finished/error state as a fallback. For successful analysis, allow
    // queued columns to arrive before deciding whether data is missing.
    SpekAnalysisResult pending;
    if (!this->terminal_seen && !spek_pipeline_error(this->pipeline) &&
        spek_pipeline_result(this->pipeline, pending) &&
        this->received_columns != pending.completed_columns) {
        // A normally queued terminal event follows the column events. If
        // both are lost, fail closed rather than wait forever. Allow about
        // five seconds of GUI timer ticks for pending data to arrive.
        if (++this->completion_wait_ticks < 100) return;
    }
    if (!!spek_pipeline_error(this->pipeline)) {
        const auto message = wxString::FromUTF8(spek_pipeline_desc(this->pipeline,
            SpekPreferences::get().get_show_detailed_description()).c_str());
        this->stop();
        this->fail_analysis(message);
        return;
    }
    SpekAnalysisResult result;
    if (!spek_pipeline_result(this->pipeline, result) ||
        this->received_columns != result.completed_columns) {
        this->stop();
        this->fail_analysis(_("Analysis did not complete"));
        return;
    }
    this->analysis_complete = true;
    if (result.decoded_frames != result.expected_frames) {
        const double seconds = static_cast<double>(result.decoded_frames) / this->sample_rate;
        this->duration_warning = wxString::Format(
            result.decoded_frames < result.expected_frames ?
                _("Shorter than duration estimate (%.3f s decoded)") :
                _("Longer than duration estimate (%.3f s decoded)"), seconds);
        if (!this->pngpath.IsEmpty()) {
            wxFprintf(stderr, _("Warning: %s\n"), this->duration_warning);
        }
    }
    this->stop();
    // While another resize is pending, this result is still only a preview.
    if (!this->resize_pending) clear_resize_preview();
    this->Refresh();

    if (!this->pngpath.IsEmpty()) {
        const wxString output = this->pngpath;
        this->pngpath.clear();
        const bool saved = this->save(output);
        spek_export_exit_status = saved ? 0 : 1;
        if (!saved) {
            wxFprintf(stderr, _("Cannot save new PNG: %s\n"), output);
        }
        this->GetParent()->Close(true);
    }

    return;
}

void SpekSpectrogram::render(wxDC& dc, bool exporting)
{
    wxSize size = GetClientSize();
    int w = size.GetWidth();
    int h = size.GetHeight();

    // Initialise.
    dc.SetBackground(*wxBLACK_BRUSH);
    dc.SetBackgroundMode(wxTRANSPARENT);
    dc.SetPen(*wxWHITE_PEN);
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.SetTextForeground(wxColour(255, 255, 255));
    wxFont normal_font = wxFont(
        (int)round(9 * spek_platform_font_scale()),
        wxFONTFAMILY_SWISS,
        wxFONTSTYLE_NORMAL,
        wxFONTWEIGHT_NORMAL
    );
    wxFont normal_bold_font = wxFont(normal_font);
    normal_bold_font.SetWeight(wxFONTWEIGHT_BOLD);
    wxFont large_font = wxFont(normal_font);
    large_font.SetPointSize((int)round(10 * spek_platform_font_scale()));
    large_font.SetWeight(wxFONTWEIGHT_BOLD);
    wxFont small_font = wxFont(normal_font);
    small_font.SetPointSize((int)round(8 * spek_platform_font_scale()));
    dc.SetFont(normal_font);
    int normal_height = dc.GetTextExtent("dummy").GetHeight();
    dc.SetFont(large_font);
    int large_height = dc.GetTextExtent("dummy").GetHeight();
    dc.SetFont(small_font);
    int small_height = dc.GetTextExtent("dummy").GetHeight();

    // Clean the background.
    dc.Clear();

    // Two measured, right-aligned brand lines; reserve their maximum width
    // for both the filename and audio description. Status uses the full row.
    const wxString package_name(PACKAGE_NAME);
    const wxString version = wxString("v") + wxString(PACKAGE_VERSION);
    dc.SetFont(normal_bold_font);
    const int package_name_width = dc.GetTextExtent(package_name).GetWidth();
    dc.SetFont(small_font);
    const int version_width = dc.GetTextExtent(version).GetWidth();
    const auto header = spek_header_layout(w, LPAD, GAP,
        spek_max(package_name_width, version_width));
    const int title_y = GAP;
    const int title_height = spek_max(large_height, normal_height);
    const int detail_y = title_y + title_height + GAP;
    const int status_y = detail_y + spek_max(normal_height, small_height) + GAP;
    const int plot_top = spek_max(TPAD, status_y + normal_height + GAP);
    const int plot_width = w - LPAD - RPAD;
    const int plot_height = h - plot_top - BPAD;
    const bool has_preview = this->resize_preview.IsOk();
    const bool updating = this->resize_pending || has_preview;
    const wxString warning = has_preview ? this->resize_preview_warning : this->duration_warning;

    auto fit = [&](const wxString& value, int width, SpekTextTrim mode) {
        return spek_fit_text(value, width, mode, [&](const wxString& candidate) {
            return dc.GetTextExtent(candidate).GetWidth();
        });
    };
    if (header.show_version && detail_y + small_height <= h) {
        dc.SetFont(normal_bold_font);
        dc.DrawText(package_name, header.right - package_name_width,
            title_y + title_height - normal_height);
        dc.SetFont(small_font);
        dc.SetTextForeground(wxColour(181, 181, 181));
        dc.DrawText(version, header.right - version_width, detail_y);
        dc.SetTextForeground(wxColour(255, 255, 255));
    }

    wxString file_name = this->path;
    if (SpekPreferences::get().get_hide_full_path()) {
        file_name = wxFileName(this->path).GetFullName();
    }
    if (title_y + title_height <= h) {
        dc.SetFont(large_font);
        dc.DrawText(fit(file_name, header.title_width, SpekTextTrim::Middle), LPAD,
            title_y + title_height - large_height);
    }
    dc.SetFont(normal_font);
    if (detail_y + normal_height <= h) {
        const wxString detail = this->analysis_failed ? _("Audio information unavailable") :
            (has_preview ? this->preview_description : this->desc);
        dc.DrawText(fit(detail, header.title_width, SpekTextTrim::End), LPAD, detail_y);
    }

    // Always reserve one status row. Preview identity takes precedence over
    // a retained warning so that old channel data cannot be mistaken for new.
    wxString status;
    wxColour status_colour(255, 210, 120);
    if (this->analysis_failed) {
        status = wxString::Format(_("Cannot analyse audio: %s"), this->desc);
        status_colour = wxColour(255, 121, 121);
    } else if (this->path.IsEmpty()) {
        status = _("Open or drop an audio file");
        status_colour = wxColour(181, 181, 181);
    } else if (updating) {
        status = has_preview && this->channel_preview ?
            wxString::Format(_("Showing channel %d - updating channel %d"),
                this->preview_channel + 1, this->channel + 1) :
            (has_preview ? _("Resize preview - analysis updating") : _("Resizing - analysis will update"));
        if (!warning.IsEmpty()) status += " | " + warning;
    } else if (!exporting && this->export_failed) {
        status = this->export_status;
        status_colour = wxColour(255, 121, 121);
        if (!warning.IsEmpty()) status += " | " + warning;
    } else if (!this->analysis_complete) {
        status = _("Analysing audio...");
    } else if (!warning.IsEmpty()) {
        status = warning;
    } else {
        status = !exporting && !this->export_status.IsEmpty() ?
            this->export_status : _("Analysis complete");
        status_colour = wxColour(131, 214, 155);
    }
    if (status_y + normal_height <= h) {
        dc.SetTextForeground(status_colour);
        dc.DrawText(fit(status, header.detail_width, SpekTextTrim::End), LPAD, status_y);
        dc.SetTextForeground(wxColour(255, 255, 255));
    }

    if (plot_width <= 0 || plot_height <= 0 || this->analysis_failed) return;

    const wxImage& display_image = has_preview ? this->resize_preview : this->image;
    if (display_image.IsOk() && display_image.GetWidth() > 1 && display_image.GetHeight() > 1) {
        // The grid is a presentation overlay on a temporary scaled image.
        // Both on-screen painting and PNG rendering use this same path.
        dc.SetFont(small_font);
        const int freq = this->sample_rate > 1 ? this->sample_rate / 2 : 1;
        int freq_factors[] = {1000, 2000, 5000, 10000, 20000, 0};
        SpekRuler freq_ruler(
            LPAD, plot_top, SpekRuler::LEFT,
            // TRANSLATORS: keep "00" unchanged, it's used to calc the text width
            _("00 kHz"), freq_factors, 0, freq, 3.0,
            plot_height / static_cast<double>(freq), 0.0, freq_formatter);
        wxImage scaled = display_image.Scale(plot_width, plot_height);
        if (frequency_gridlines && this->sample_rate > 1)
            freq_ruler.blend_frequency_grid(dc, scaled);
        wxBitmap bmp(scaled);
        dc.DrawBitmap(bmp, LPAD, plot_top);

        if (this->duration) {
            // Time ruler.
            int time_factors[] = {1, 2, 5, 10, 20, 30, 1*60, 2*60, 5*60, 10*60, 20*60, 30*60, 0};
            SpekRuler time_ruler(
                LPAD,
                h - BPAD,
                SpekRuler::BOTTOM,
                // TODO: i18n
                "00:00",
                time_factors,
                0,
                (int)this->duration,
                1.5,
                (plot_width) / this->duration,
                0.0,
                time_formatter
                );
            time_ruler.draw(dc);
        }

        if (this->sample_rate > 1) freq_ruler.draw(dc);
    }

    // Border around the spectrogram.
    dc.DrawRectangle(LPAD, plot_top, plot_width, plot_height);

    // The palette.
    if (plot_height > 0) {
        wxBitmap bmp(this->palette_image.Scale(RULER, plot_height + 1));
        dc.DrawBitmap(bmp, w - RPAD + GAP, plot_top);

        // Prepare to draw the ruler.
        dc.SetFont(small_font);

        // Spectral density.
        int density_factors[] = {1, 2, 5, 10, 20, 50, 0};
        SpekRuler density_ruler(
            w - RPAD + GAP + RULER,
            plot_top,
            SpekRuler::RIGHT,
            // TRANSLATORS: keep "-00" unchanged, it's used to calc the text width
            _("-00 dB"),
            density_factors,
            -this->urange,
            -this->lrange,
            3.0,
            (plot_height) / (double)(this->lrange - this->urange),
            plot_height,
            density_formatter
        );
        density_ruler.draw(dc);
    }
}

void SpekSpectrogram::pipeline_cb(int bands, int sample, float *values, void *cb_data)
{
    const auto *context = static_cast<const CallbackContext *>(cb_data);
    // The context is immutable until the old pipeline is joined. QueueEvent
    // transfers ownership of an independent copy of the spectral values.
    wxQueueEvent(context->owner, new SpekHaveSampleEvent(bands, sample, values, context->generation));
}

void SpekSpectrogram::start(bool retain_resize_preview)
{
    this->resize_timer.Stop();
    this->resize_pending = false;
    if (!retain_resize_preview) clear_resize_preview();
    if (this->path.IsEmpty()) {
        return;
    }

    this->stop();

    // The number of samples is the number of pixels available for the image.
    // The number of bands is fixed, FFT results are very different for
    // different values but we need some consistency.
    wxSize size = GetClientSize();
    this->prev_width = size.GetWidth();
    int samples = size.GetWidth() - LPAD - RPAD;
    this->analysis_complete = false;
    this->received_columns = 0;
    this->terminal_seen = false;
    this->completion_wait_ticks = 0;
    this->duration_warning.clear();
    this->export_status.clear();
    this->export_failed = false;
    this->analysis_failed = false;
    if (samples > 0) {
        try {
            if (!this->image.Create(samples, bits_to_bands(this->fft_bits))) {
                this->fail_analysis(_("Not enough memory"));
                return;
            }
            // Grey is reserved for columns not yet analysed (or not present).
            // A decoded silent column is coloured by the selected palette.
            this->image.SetRGB(wxRect(0, 0, this->image.GetWidth(), this->image.GetHeight()), 96, 96, 96);
            auto file = this->audio->open(std::string(this->path.utf8_str()), this->stream);
            // A failed audio open should retain its own error rather than
            // attempting an unnecessary FFT allocation.
            std::unique_ptr<FFTPlan> plan;
            if (file && !file->get_error()) plan = this->fft->create(this->fft_bits);
            this->callback_context = {this, this->generation};
            this->pipeline = spek_pipeline_open(std::move(file), std::move(plan),
                this->stream, this->channel, this->window_function, samples, pipeline_cb, &this->callback_context);
            if (!this->completion_timer.Start(50)) {
                this->stop();
                this->fail_analysis(_("Cannot initialise completion timer"));
                return;
            }
            spek_pipeline_start(this->pipeline);
            this->desc = wxString::FromUTF8(spek_pipeline_desc(this->pipeline,
                SpekPreferences::get().get_show_detailed_description()).c_str());
            this->streams = spek_pipeline_streams(this->pipeline);
            this->channels = spek_pipeline_channels(this->pipeline);
            this->duration = spek_pipeline_duration(this->pipeline);
            this->sample_rate = spek_pipeline_sample_rate(this->pipeline);
            if (!!spek_pipeline_error(this->pipeline)) {
                const auto message = this->desc;
                this->stop();
                this->fail_analysis(message);
            }
        } catch (const std::bad_alloc&) {
            this->stop();
            this->fail_analysis(_("Not enough memory"));
        } catch (const std::exception&) {
            this->stop();
            this->fail_analysis(_("Cannot initialise analysis"));
        }
    } else {
        this->image.Create(1, 1);
    }
}

void SpekSpectrogram::fail_analysis(const wxString& message)
{
    this->analysis_complete = false;
    this->analysis_failed = true;
    this->resize_timer.Stop();
    this->resize_pending = false;
    clear_resize_preview();
    this->desc = message;
    this->image.Destroy();
    this->Refresh();
    if (!this->pngpath.IsEmpty()) {
        // Startup can run during window construction. Close after it returns.
        const auto failed_generation = this->generation;
        this->CallAfter([this, failed_generation] {
            if (failed_generation != this->generation || !this->analysis_failed || this->pngpath.IsEmpty()) return;
            this->pngpath.clear();
            spek_export_exit_status = 1;
            wxFprintf(stderr, _("Cannot analyse audio: %s\n"), this->desc);
            this->GetParent()->Close(true);
        });
    }
    // Interactive failures stay visible in render(); no modal alert.
}

void SpekSpectrogram::stop()
{
    // Invalidate queued data and completion events before joining. Do not
    // dispatch arbitrary GUI events while changing pipeline ownership.
    this->completion_timer.Stop();
    ++this->generation;
    auto *old = this->pipeline;
    this->pipeline = nullptr;
    spek_pipeline_close(old);
}

void SpekSpectrogram::create_palette()
{
    this->palette_image.Create(RULER, bits_to_bands(this->fft_bits));
    for (int y = 0; y < bits_to_bands(this->fft_bits); y++) {
        uint32_t color = spek_palette(this->palette, y / (double)bits_to_bands(this->fft_bits));
        this->palette_image.SetRGB(
            wxRect(0, bits_to_bands(this->fft_bits) - y - 1, RULER, 1),
            color >> 16,
            (color >> 8) & 0xFF,
            color & 0xFF
        );
    }
}

// Trim `s` so that it fits into `length`.
// TODO: test
static int bits_to_bands(int bits) {
    return (1 << (bits - 1)) + 1;
}
