#include <wx/aboutdlg.h>
#include <wx/artprov.h>
#include <wx/dnd.h>
#include <wx/filename.h>
#include <wx/protocol/http.h>
#include <wx/sstream.h>

// WX on WIN doesn't like it when pthread.h is included first.
#include <pthread.h>

#include <spek-utils.h>

#include "spek-artwork.h"
#include "spek-export.h"
#include "spek-preferences-dialog.h"
#include "spek-preferences.h"
#include "spek-spectrogram.h"

#include "spek-window.h"

DECLARE_EVENT_TYPE(SPEK_NOTIFY_EVENT, -1)
DEFINE_EVENT_TYPE(SPEK_NOTIFY_EVENT)

BEGIN_EVENT_TABLE(SpekWindow, wxFrame)
    EVT_MENU(wxID_OPEN, SpekWindow::on_open)
    EVT_MENU(wxID_SAVE, SpekWindow::on_save)
    EVT_MENU(wxID_EXIT, SpekWindow::on_exit)
    EVT_MENU(wxID_PREFERENCES, SpekWindow::on_preferences)
    EVT_MENU(wxID_HELP, SpekWindow::on_help)
    EVT_MENU(wxID_ABOUT, SpekWindow::on_about)
    EVT_COMMAND(-1, SPEK_NOTIFY_EVENT, SpekWindow::on_notify)
END_EVENT_TABLE()

#ifdef SPEK_CHECK_VERSION
// Forward declarations.
static void * check_version(void *);
#endif

class SpekDropTarget : public wxFileDropTarget
{
public:
    SpekDropTarget(SpekWindow *window) : wxFileDropTarget(), window(window) {}

protected:
    virtual bool OnDropFiles(wxCoord, wxCoord, const wxArrayString& filenames){
        if (filenames.GetCount() == 1) {
            window->open(filenames[0]);
            return true;
        }
        return false;
    }

private:
    SpekWindow *window;
};

SpekWindow::SpekWindow(int width, int height, const wxString& path, const wxString& pngpath, bool gridlines) :
    wxFrame(NULL, -1, wxEmptyString, wxDefaultPosition, wxSize(width, height)),
    spectrogram(nullptr), path(path), pngpath(pngpath)
{
    this->description = _("SpekSlice - Acoustic Spectrum Analyser");
    SetTitle(this->description);

#ifndef OS_OSX
    SetIcons(wxArtProvider::GetIconBundle(ART_SPEK, wxART_FRAME_ICON));
#endif

    wxMenuBar *menu = new wxMenuBar();

    wxMenu *menu_file = new wxMenu();
    wxMenuItem *menu_file_open = new wxMenuItem(menu_file, wxID_OPEN);
    menu_file->Append(menu_file_open);
    wxMenuItem *menu_file_save = new wxMenuItem(menu_file, wxID_SAVE);
    menu_file->Append(menu_file_save);
    menu_file->AppendSeparator();
    menu_file->Append(wxID_EXIT);
    menu->Append(menu_file, _("&File"));

    wxMenu *menu_edit = new wxMenu();
    wxMenuItem *menu_edit_prefs = new wxMenuItem(menu_edit, wxID_PREFERENCES);
    menu_edit_prefs->SetItemLabel(menu_edit_prefs->GetItemLabelText() + "\tCtrl-E");
    menu_edit->Append(menu_edit_prefs);
    menu->Append(menu_edit, _("&Edit"));

    wxMenu *menu_view = new wxMenu();
    const int grid_id = menu_view->AppendCheckItem(wxID_ANY, _("Frequency Gridlines"))->GetId();
    Bind(wxEVT_MENU, [this](wxCommandEvent& event) {
        if (!spectrogram || !this->pngpath.IsEmpty()) return;
        spectrogram->set_frequency_gridlines(event.IsChecked());
        SpekPreferences::get().set_frequency_gridlines(event.IsChecked());
        spectrogram->SetFocus();
    }, grid_id);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) {
        event.Enable(spectrogram && this->pngpath.IsEmpty());
        event.Check(spectrogram && spectrogram->get_frequency_gridlines());
    }, grid_id);
    menu->Append(menu_view, _("&View"));

    // Plain-letter shortcuts cycle values in the spectrogram; menu items
    // offer a direct selection instead of taking those keys as accelerators.
    wxMenu *menu_analysis = new wxMenu();
    const SpekAnalysisControl controls[] = {
        SpekAnalysisControl::Channel, SpekAnalysisControl::Stream,
        SpekAnalysisControl::FFTSize, SpekAnalysisControl::Window,
        SpekAnalysisControl::Palette, SpekAnalysisControl::LowerRange,
        SpekAnalysisControl::UpperRange
    };
    const wxString labels[] = {
        _("Channel..."), _("Stream..."),
        _("FFT Size..."), _("Window Function..."),
        _("Palette..."), _("Lower Limit..."),
        _("Upper Limit...")
    };
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
        if (i == 2 || i == 5) menu_analysis->AppendSeparator();
        const auto control = controls[i];
        const int id = menu_analysis->Append(wxID_ANY, labels[i])->GetId();
        Bind(wxEVT_MENU, [this, control](wxCommandEvent&) {
            if (spectrogram) {
                spectrogram->choose_analysis(control);
                spectrogram->SetFocus();
            }
        }, id);
        Bind(wxEVT_UPDATE_UI, [this, control](wxUpdateUIEvent& event) {
            if (!spectrogram) { event.Enable(false); return; }
            event.Enable(spectrogram->analysis_control_available(control));
            event.SetText(spectrogram->analysis_menu_label(control));
        }, id);
    }
    menu->Append(menu_analysis, _("&Analysis"));

    wxMenu *menu_help = new wxMenu();
    wxMenuItem *menu_help_contents = new wxMenuItem(
        menu_help, wxID_HELP, wxString(_("&Help")) + "\tF1");
    menu_help->Append(menu_help_contents);
    const int shortcuts_id = menu_help->Append(wxID_ANY, _("Keyboard Shortcuts…"))->GetId();
    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
#ifdef OS_OSX
        const wxString primary = wxString::FromUTF8("⌘");
        const wxString shift = wxString::FromUTF8("⇧");
#else
        const wxString primary = "Ctrl+";
        const wxString shift = "Shift+";
#endif
        wxString shortcuts = _("File and Help") + "\n\n";
        shortcuts += primary + "O  " + _("Open audio") + "\n";
        shortcuts += primary + "S  " + _("Save new PNG") + "\n";
        shortcuts += "F1  " + _("User guide") + "\n";
        shortcuts += "\n" + _("Analysis (with the spectrogram focused)") + "\n\n";
        shortcuts += "C / " + shift + "C  " + _("Next / previous channel") + "\n";
        shortcuts += "S / " + shift + "S  " + _("Next / previous stream") + "\n";
        shortcuts += "W / " + shift + "W  " + _("Increase / decrease FFT size") + "\n";
        shortcuts += "F / " + shift + "F  " + _("Next / previous window function") + "\n";
        shortcuts += "P / " + shift + "P  " + _("Next / previous palette") + "\n";
        shortcuts += "L / " + shift + "L  " + _("Raise / lower lower limit by 1 dB") + "\n";
        shortcuts += "U / " + shift + "U  " + _("Raise / lower upper limit by 1 dB") + "\n\n";
        shortcuts += _("Choose any item in the Analysis menu to select a value directly.");
        wxMessageBox(shortcuts, _("Keyboard Shortcuts"), wxOK | wxICON_INFORMATION, this);
        if (spectrogram) spectrogram->SetFocus();
    }, shortcuts_id);
    wxMenuItem *menu_help_about = new wxMenuItem(menu_help, wxID_ABOUT);
    menu_help_about->SetItemLabel(menu_help_about->GetItemLabelText() + "\tShift-F1");
    menu_help->Append(menu_help_about);
    menu->Append(menu_help, _("&Help"));

    SetMenuBar(menu);

#ifdef OS_OSX
    // Use wxWidgets' platform art instead of inherited resource-only PNGs.
    // Explicit text labels keep actions discoverable in an unbundled build too.
    wxToolBar *toolbar = CreateToolBar(wxTB_HORIZONTAL | wxTB_TEXT | wxNO_BORDER);
    const wxArtID open_art = wxART_FILE_OPEN;
    const wxArtID save_art = wxART_FILE_SAVE;
    const wxArtID help_art = wxART_HELP;
#else
    wxToolBar *toolbar = CreateToolBar();
    const wxArtID open_art = ART_OPEN;
    const wxArtID save_art = ART_SAVE;
    const wxArtID help_art = ART_HELP;
#endif
#if wxCHECK_VERSION(3, 1, 6)
    const auto artwork = [](const wxArtID& id) {
        return wxArtProvider::GetBitmapBundle(id, wxART_TOOLBAR);
    };
#else
    const auto artwork = [](const wxArtID& id) {
        return wxArtProvider::GetBitmap(id, wxART_TOOLBAR);
    };
#endif
#ifdef OS_OSX
    const wxString open_tip = _("Open an audio file to analyse") + wxString::FromUTF8(" (⌘O)");
    const wxString save_tip = _("Save the completed spectrogram as a new PNG") + wxString::FromUTF8(" (⌘S)");
#else
    const wxString open_tip = _("Open an audio file to analyse (Ctrl-O)");
    const wxString save_tip = _("Save the completed spectrogram as a new PNG (Ctrl-S)");
#endif
    toolbar->AddTool(wxID_OPEN, _("Open"), artwork(open_art), open_tip);
    toolbar->AddTool(wxID_SAVE, _("Save"), artwork(save_art), save_tip);
    toolbar->AddStretchableSpace();
    toolbar->AddTool(wxID_HELP, _("Help"), artwork(help_art),
        _("Open the SpekSlice user guide in your browser (F1)"));
    toolbar->Realize();

    wxSizer *sizer = new wxBoxSizer(wxVERTICAL);

    // wxInfoBar is too limited, construct a custom one.
    wxPanel *info_bar = new wxPanel(this);
    info_bar->Hide();
    info_bar->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_INFOTEXT));
    info_bar->SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_INFOBK));
    wxSizer *info_sizer = new wxBoxSizer(wxHORIZONTAL);
    wxStaticText *label = new wxStaticText(
        info_bar, -1, _("A new version of Spek is available, click to download."));
    label->SetCursor(*new wxCursor(wxCURSOR_HAND));
    label->Connect(wxEVT_LEFT_DOWN, wxCommandEventHandler(SpekWindow::on_visit));
    // This second Connect() handles clicks on the border
    info_bar->Connect(wxEVT_LEFT_DOWN, wxCommandEventHandler(SpekWindow::on_visit));
    info_sizer->Add(label, 1, wxALIGN_CENTER_VERTICAL | wxALL, 6);
    wxBitmapButton *button = new wxBitmapButton(
        info_bar, -1, wxArtProvider::GetBitmap(ART_CLOSE, wxART_BUTTON),
        wxDefaultPosition, wxDefaultSize, wxNO_BORDER);
    button->Connect(wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler(SpekWindow::on_close));
    info_sizer->Add(button, 0, wxALIGN_CENTER_VERTICAL);
    info_bar->SetSizer(info_sizer);
    sizer->Add(info_bar, 0, wxEXPAND);

    this->spectrogram = new SpekSpectrogram(this);
    this->spectrogram->set_frequency_gridlines(gridlines);
    sizer->Add(this->spectrogram, 1, wxEXPAND);

    this->cur_dir = wxGetHomeDir();
    // Keep image exports independent of the most recently opened audio folder.
    this->save_dir = this->cur_dir;
    for (const auto& folder : {wxString("Downloads"), wxString("Desktop")}) {
        const wxString candidate = wxFileName(this->cur_dir, folder).GetFullPath();
        if (wxFileName::DirExists(candidate)) {
            this->save_dir = candidate;
            break;
        }
    }

    SetSizer(sizer);
    // Interactive windows must leave room for the plot, rulers and toolbar.
    // Preserve explicitly requested command-line export dimensions.
    if (this->pngpath.IsEmpty()) {
        const wxSize minimum(640, 480);
        SetMinSize(minimum);
        const wxSize size = GetSize();
        SetSize(wxSize(wxMax(size.GetWidth(), minimum.GetWidth()),
                       wxMax(size.GetHeight(), minimum.GetHeight())));
    }

    if (!path.IsEmpty()) {
        open(path);
    }

    SetDropTarget(new SpekDropTarget(this));

#ifdef SPEK_CHECK_VERSION
    pthread_t thread;
    pthread_create(&thread, NULL, &check_version, this);
#endif
}

void SpekWindow::open(const wxString& path)
{
    wxFileName file_name(path);
    if (file_name.FileExists()) {
        this->path = path;
        wxString full_name = file_name.GetFullName();
        // TRANSLATORS: window title, %s is replaced with the file name
        wxString title = wxString::Format(_("SpekSlice - %s"), full_name.c_str());
        SetTitle(title);

        this->spectrogram->open(path, this->pngpath);
    }
}

// TODO: s/audio/media/
static const char *audio_extensions[] = {
    "3gp",
    "aac",
    "ac3",
    "aif",
    "aifc",
    "aiff",
    "amr",
    "awb",
    "ape",
    "au",
    "dts",
    "flac",
    "flv",
    "gsm",
    "m4a",
    "m4p",
    "m4r",
    "mka",
    "mp3",
    "mp4",
    "mp+",
    "mpc",
    "mpp",
    "oga",
    "ogg",
    "opus",
    "ra",
    "ram",
    "snd",
    "wav",
    "wma",
    "wv",
    NULL
};

void SpekWindow::on_open(wxCommandEvent&)
{
    static wxString filters = wxEmptyString;
    static int filter_index = 1;

    if (filters.IsEmpty()) {
        filters.Alloc(1024);
        filters += _("All files");
        filters += "|*.*|";
        filters += _("Audio files");
        filters += "|";
        for (int i = 0; audio_extensions[i]; ++i) {
            if (i) {
                filters += ";";
            }
            filters += "*.";
            filters += wxString::FromAscii(audio_extensions[i]);
        }
        filters.Shrink();
    }

    wxFileDialog *dlg = new wxFileDialog(
        this,
        _("Open File"),
        this->cur_dir,
        wxEmptyString,
        filters,
        wxFD_OPEN
    );
    dlg->SetFilterIndex(filter_index);

    if (dlg->ShowModal() == wxID_OK) {
        this->cur_dir = dlg->GetDirectory();
        filter_index = dlg->GetFilterIndex();
        open(dlg->GetPath());
    }

    dlg->Destroy();
}

void SpekWindow::on_save(wxCommandEvent&)
{
    // The current analysis status already explains why saving is unavailable.
    if (!this->spectrogram->can_save()) return;
    static wxString filters = wxEmptyString;

    if (filters.IsEmpty()) {
        filters = _("PNG images");
        filters += "|*.png";
    }

    const wxString stem = spek_png_stem(this->path, _("Untitled"));
    wxString suggested = spek_suggest_png_name(this->save_dir, stem);
    if (suggested.IsEmpty()) {
        this->spectrogram->set_export_status(_("Cannot save PNG: No unused filename available"), true);
        return;
    }

    for (;;) {
        wxString requested;
        {
            wxFileDialog dlg(this, _("Save Spectrogram"), this->save_dir,
                suggested, filters, wxFD_SAVE);
            if (dlg.ShowModal() != wxID_OK) return;
            this->save_dir = dlg.GetDirectory();
            requested = dlg.GetPath();
        }

        // A native Replace confirmation is not sufficient authorisation.
        // Only a verified, single-link PNG other than the source is eligible.
        wxString destination = requested;
        SpekPngReplacement replacement;
        bool replace = false;
        if (!spek_new_png_path(requested)) {
            const wxString alternative = spek_unused_png_path(requested);
            if (alternative.IsEmpty()) {
                this->spectrogram->set_export_status(_("Cannot save PNG: No unused .png filename available"), true);
                return;
            }
            replacement = spek_review_png(requested, this->path);
            const wxString message = replacement.ready ?
                wxString::Format(_("A PNG named %s already exists.\n\nReplace it, or keep both by saving as:\n%s"),
                    wxFileName(requested).GetFullName().c_str(),
                    wxFileName(alternative).GetFullName().c_str()) :
                wxString::Format(_("The requested file cannot safely be replaced:\n%s\n\nSave a separate copy as:\n%s"),
                    wxFileName(requested).GetFullName().c_str(),
                    wxFileName(alternative).GetFullName().c_str());
            wxMessageDialog confirm(this, message, _("Save Spectrogram"),
                wxYES_NO | wxCANCEL | wxNO_DEFAULT | wxICON_INFORMATION);
            if (replacement.ready) {
                confirm.SetYesNoCancelLabels(_("Replace"), _("Keep Both"), _("Cancel"));
            } else {
                confirm.SetYesNoCancelLabels(_("Keep Both"), _("Choose Another"), _("Cancel"));
            }
            const int answer = confirm.ShowModal();
            if (!replacement.ready && answer == wxID_NO) {
                suggested = wxFileName(alternative).GetFullName();
                continue;
            }
            if (answer != wxID_YES && answer != wxID_NO) return;
            replace = replacement.ready && answer == wxID_YES;
            if (!replace) destination = alternative;
        }

        wxString recovery;
        if (!this->spectrogram->save(destination, replace ? &replacement : nullptr, &recovery)) {
            if (!recovery.IsEmpty()) {
                wxMessageBox(wxString::Format(_("Replacement needs review. The displaced file was preserved at:\n%s"),
                    recovery.c_str()), _("Save Spectrogram"), wxOK | wxICON_WARNING, this);
                this->spectrogram->set_export_status(_("PNG replacement needs review"), true);
            } else {
                this->spectrogram->set_export_status(_("Cannot save PNG: Destination changed or is not writable; choose a new filename"), true);
            }
        } else {
            this->spectrogram->set_export_status(
                wxString::Format(_("PNG saved: %s"), wxFileName(destination).GetFullName().c_str()), false);
        }
        return;
    }
}

void SpekWindow::on_exit(wxCommandEvent&)
{
    Close(true);
}

void SpekWindow::on_preferences(wxCommandEvent&)
{
    SpekPreferencesDialog dlg(this);
    dlg.ShowModal();
}

void SpekWindow::on_help(wxCommandEvent&)
{
    wxLaunchDefaultBrowser("https://github.com/NixMcRetro/SpekSlice/blob/main/docs/MANUAL.md");
}

void SpekWindow::on_about(wxCommandEvent&)
{
    wxAboutDialogInfo info;
    info.AddDeveloper("Alexander Kojevnikov");
    info.AddDeveloper("Andreas Cadhalpun");
    info.AddDeveloper("Colin Watson");
    info.AddDeveloper("Daniel Hams");
    info.AddDeveloper("Elias Ojala");
    info.AddDeveloper("Fabian Deutsch");
    info.AddDeveloper("Guillaume Fourrier");
    info.AddDeveloper("Jakov Smolic");
    info.AddDeveloper("Jonathan Gonzalez V");
    info.AddDeveloper("Matteo Bini");
    info.AddDeveloper("Mike Wang");
    info.AddDeveloper("Nix McRetro");
    info.AddDeveloper("Simon Ruderich");
    info.AddDeveloper("Stefan Kost");
    info.AddDeveloper("Thibault North");
    info.AddDeveloper("Wyatt J. Brown");
    info.AddArtist("Olga Vasylevska");
    // TRANSLATORS: Add your name here
    wxString translator = _("translator-credits");
    if (translator != "translator-credits") {
        info.AddTranslator(translator);
    }
    info.SetName("SpekSlice");
    info.SetVersion(PACKAGE_VERSION);
    info.SetCopyright(_("Copyright (c) 2010-2013 Alexander Kojevnikov and contributors"));
    info.SetDescription(_("A modern acoustic spectrum analyser for Mac. A fresh slice of Spek. Based on Spek-X 0.9.4 and the original Spek."));
    info.SetWebSite("https://github.com/NixMcRetro/SpekSlice", _("SpekSlice Website"));
#ifdef OS_UNIX
    info.SetIcon(wxArtProvider::GetIcon("spek", wxART_OTHER, wxSize(128, 128)));
#endif
    wxAboutBox(info);
}

void SpekWindow::on_notify(wxCommandEvent&)
{
    this->GetSizer()->Show((size_t)0);
    this->Layout();
}

void SpekWindow::on_visit(wxCommandEvent&)
{
    wxLaunchDefaultBrowser("https://github.com/MikeWang000000/spek-X/releases");
}

void SpekWindow::on_close(wxCommandEvent& event)
{
    wxWindow *self = ((wxWindow *)event.GetEventObject())->GetGrandParent();
    self->GetSizer()->Hide((size_t)0);
    self->Layout();
}

#ifdef SPEK_CHECK_VERSION
static void * check_version(void *p)
{
    // Does the user want to check for updates?
    SpekPreferences& prefs = SpekPreferences::get();
    if (!prefs.get_check_update()) {
        return NULL;
    }

    // Calculate the number of days since 0001-01-01, borrowed from GLib.
    wxDateTime now = wxDateTime::Now();
    int year = now.GetYear() - 1;
    int days = year * 365;
    days += (year >>= 2); // divide by 4 and add
    days -= (year /= 25); // divides original # years by 100
    days += year >> 2; // divides by 4, which divides original by 400
    days += now.GetDayOfYear();

    // When was the last update?
    int diff = days - prefs.get_last_update();
    if (diff < 7) {
        return NULL;
    }

    // Get the version number.
    wxString version;
    wxHTTP http;
    if (http.Connect("morten.with.de")) {
        wxInputStream *stream = http.GetInputStream("/spek");
        if (stream) {
            wxStringOutputStream out(&version);
            stream->Read(out);
            version.Trim();
            delete stream;
        }
    }

    if (version.IsEmpty()) {
        return NULL;
    }

    if (1 == spek_vercmp(version.mb_str(wxConvLibc), PACKAGE_VERSION)) {
        SpekWindow *self = (SpekWindow *)p;
        wxCommandEvent event(SPEK_NOTIFY_EVENT, -1);
        event.SetEventObject(self);
        wxPostEvent(self, event);
    }

    // Update the preferences.
    prefs.set_check_update(true);
    prefs.set_last_update(days);
    return NULL;
}
#endif
