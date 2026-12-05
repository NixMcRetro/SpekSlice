#include <wx/cmdline.h>
#include <wx/log.h>
#include <wx/socket.h>

#include "spek-artwork.h"
#include "spek-export.h"
#include "spek-platform.h"
#include "spek-preferences.h"

#include "spek-window.h"

class Spek: public wxApp
{
public:
    Spek() : wxApp(), window(NULL), quit(false) {}

protected:
    virtual bool OnInit();
    virtual int OnRun();
#ifdef OS_OSX
    virtual void MacOpenFiles(const wxArrayString& files);
#endif

private:
    SpekWindow *window;
    wxString path;
    wxString pngpath;
#ifdef OS_OSX
    bool cmdcall = false;
#endif
    bool quit;
};

int spek_export_exit_status = 0;

IMPLEMENT_APP(Spek)

bool Spek::OnInit()
{
    SetAppName("SpekSlice");
    SetAppDisplayName("SpekSlice");
    wxLog::SetLogLevel(wxLOG_Error);
    wxInitAllImageHandlers();
    wxSocketBase::Initialize();

    spek_artwork_init();
    spek_platform_init();

    SpekPreferences& prefs = SpekPreferences::get();
    prefs.init();
    long width = prefs.get_window_width();
    long height = prefs.get_window_height();

    static const wxCmdLineEntryDesc desc[] = {{
            wxCMD_LINE_SWITCH,
            "h",
            "help",
            "Show this help message",
            wxCMD_LINE_VAL_NONE,
            wxCMD_LINE_OPTION_HELP,
        }, {
            wxCMD_LINE_SWITCH,
            "V",
            "version",
            "Display the version and exit",
            wxCMD_LINE_VAL_NONE,
            wxCMD_LINE_PARAM_OPTIONAL,
        }, {
            wxCMD_LINE_SWITCH,
            NULL,
            "gridlines",
            "Include frequency gridlines in automatic PNG exports",
            wxCMD_LINE_VAL_NONE,
            0,
        }, {
            wxCMD_LINE_PARAM,
            NULL,
            NULL,
            "FILE",
            wxCMD_LINE_VAL_STRING,
            wxCMD_LINE_PARAM_OPTIONAL,
        }, {
            wxCMD_LINE_PARAM,
            NULL,
            NULL,
            "PNG",
            wxCMD_LINE_VAL_STRING,
            wxCMD_LINE_PARAM_OPTIONAL
        },{
            wxCMD_LINE_PARAM,
            NULL,
            NULL,
            "WIDTH",
            wxCMD_LINE_VAL_NUMBER,
            wxCMD_LINE_PARAM_OPTIONAL
        },{
            wxCMD_LINE_PARAM,
            NULL,
            NULL,
            "HEIGHT",
            wxCMD_LINE_VAL_NUMBER,
            wxCMD_LINE_PARAM_OPTIONAL
        },
        wxCMD_LINE_DESC_END,
    };

    wxCmdLineParser parser(desc, argc, argv);
    int ret = parser.Parse(true);
    if (ret == 1) {
        return false;
    }
    if (ret == -1) {
        this->quit = true;
        return true;
    }
    if (parser.Found("version")) {
        // TRANSLATORS: the %s is the package version.
        wxPrintf(_("SpekSlice version %s"), PACKAGE_VERSION);
        wxPrintf("\n");
        this->quit = true;
        return true;
    }
    if (parser.GetParamCount()) {
        this->path = parser.GetParam();
    }
    if (parser.GetParamCount() > 1) {
        wxString pngpath = parser.GetParam(1);
        if (!spek_new_png_path(pngpath)) {
            wxFprintf(stderr, _("PNG output must be a new .png file: %s"), pngpath);
#ifndef OS_WIN
            wxPrintf("\n");
#endif
            this->quit = true;
            return false;
        }
        if (!wxFileName::FileExists(this->path)) {
            wxFprintf(stderr, _("Audio input does not exist: %s\n"), this->path);
            return false;
        }
        this->pngpath = pngpath;
#ifdef OS_OSX
        // Finder events must not change an automatic CLI export's input.
        this->cmdcall = true;
#endif
        spek_export_exit_status = 1;
    }
    if (parser.GetParamCount() > 3) {
        wxString width_str = parser.GetParam(2);
        wxString height_str = parser.GetParam(3);

        if (!(width_str.ToLong(&width) && height_str.ToLong(&height))) {
            width = prefs.get_window_width();
            height = prefs.get_window_height();
        }
    }

    // Automated exports are reproducible, independent of the GUI preference.
    const bool gridlines = parser.Found("gridlines") ||
        (this->pngpath.IsEmpty() && prefs.get_frequency_gridlines());
    this->window = new SpekWindow(width, height, this->path, this->pngpath, gridlines);
#ifdef OS_OSX
    this->window->Bind(wxEVT_DESTROY, [this](wxWindowDestroyEvent& event) {
        if (event.GetEventObject() == this->window) this->window = nullptr;
        event.Skip();
    });
#endif
    this->window->Show(true);
    SetTopWindow(this->window);
    return true;
}

int Spek::OnRun()
{
    if (quit) {
        return 0;
    }

    const int result = wxApp::OnRun();
    return spek_export_exit_status ? spek_export_exit_status : result;
}

#ifdef OS_OSX
void Spek::MacOpenFiles(const wxArrayString& files)
{
    if (this->cmdcall || files.GetCount() != 1) return;
    // Launch Services may deliver the first file before the window exists.
    if (!this->window) {
        this->path = files[0];
    } else if (!this->window->IsBeingDeleted()) {
        this->window->open(files[0]);
    }
}
#endif
