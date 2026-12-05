#pragma once

#include <wx/file.h>
#include <wx/filename.h>
#include <wx/image.h>
#include <wx/log.h>
#include <wx/wfstream.h>

// Do not open any existing path for writing, even if it has a PNG suffix.
// wxFile::Create(false) uses exclusive creation; checking existence alone
// would leave a race between validation and opening the destination.
inline bool spek_new_png_path(const wxString& path)
{
    return wxFileName(path).GetExt().CmpNoCase("png") == 0 &&
        !wxFileName::Exists(path, wxFILE_EXISTS_ANY);
}

// Suggest a visibly distinct export name while preserving the source format.
// This is only a suggestion; the exclusive writer remains the safety gate.
inline wxString spek_png_stem(const wxString& source, const wxString& fallback)
{
    if (source.IsEmpty()) return fallback;
    const wxFileName file(source);
    wxString stem = file.GetName();
    if (file.HasExt()) stem += "-" + file.GetExt();
    return stem.IsEmpty() ? fallback : stem;
}

inline wxString spek_suggest_png_name(const wxString& directory, const wxString& stem)
{
    for (int number = 1; number <= 10000; ++number) {
        wxString name = stem;
        if (number > 1) name += wxString::Format("-%d", number);
        name += ".png";
        if (spek_new_png_path(wxFileName(directory, name).GetFullPath())) return name;
    }
    return wxEmptyString;
}

inline bool spek_write_new_png(const wxString& path, const wxImage& image)
{
    if (!image.IsOk() || wxFileName(path).GetExt().CmpNoCase("png") != 0) {
        return false;
    }
    wxLogNull quiet;
    wxFile file;
    if (!file.Create(path, false)) {
        return false;
    }
    bool saved;
    {
        wxFileOutputStream stream(file);
        saved = image.SaveFile(stream, wxBITMAP_TYPE_PNG) && stream.IsOk();
    }
    const bool closed = file.Close();
    // Do not unlink a path on failure: it might have been replaced by
    // another process. A failed write can leave a partial new file.
    return saved && closed;
}

// Automatic export is unsuccessful until the writer confirms success.
extern int spek_export_exit_status;
