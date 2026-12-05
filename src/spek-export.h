#pragma once

#include <wx/file.h>
#include <wx/filename.h>
#include <wx/image.h>
#include <wx/log.h>
#include <wx/wfstream.h>
#include <wx/filefn.h>

#ifdef OS_OSX
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#endif

// Do not open any existing path for writing, even if it has a PNG suffix.
// wxFile::Create(false) uses exclusive creation; checking existence alone
// would leave a race between validation and opening the destination.
inline bool spek_new_png_path(const wxString& path)
{
    return wxFileName(path).GetExt().CmpNoCase("png") == 0 &&
        !wxFileName::Exists(path, wxFILE_EXISTS_ANY | wxFILE_EXISTS_NO_FOLLOW);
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
    for (int number = 0; number < 10000; ++number) {
        wxString name = stem;
        if (number > 0) name += wxString::Format(" (%d)", number);
        name += ".png";
        if (spek_new_png_path(wxFileName(directory, name).GetFullPath())) return name;
    }
    return wxEmptyString;
}

// Resolve a GUI-selected destination without changing the strict CLI policy.
inline wxString spek_unused_png_path(const wxString& requested)
{
    const wxFileName file(requested);
    if (file.GetExt().CmpNoCase("png") != 0) return wxEmptyString;
    if (spek_new_png_path(requested)) return requested;
    const wxString name = spek_suggest_png_name(file.GetPath(), file.GetName());
    return name.IsEmpty() ? wxString() : wxFileName(file.GetPath(), name).GetFullPath();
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

// GUI-only replacement. The explicit approval is bound to the reviewed
// file identity, not just a name. Other platforms retain exclusive creation
// until an equivalent replacement implementation has been validated.
struct SpekPngReplacement {
#ifdef OS_OSX
    struct stat identity{};
#endif
    bool ready = false;
};

#ifdef OS_OSX
inline bool spek_same_png_identity(const struct stat& a, const struct stat& b, bool check_ctime = true)
{
    return S_ISREG(a.st_mode) && S_ISREG(b.st_mode) &&
        a.st_nlink == 1 && b.st_nlink == 1 &&
        a.st_dev == b.st_dev && a.st_ino == b.st_ino &&
        a.st_size == b.st_size &&
        a.st_mtimespec.tv_sec == b.st_mtimespec.tv_sec &&
        a.st_mtimespec.tv_nsec == b.st_mtimespec.tv_nsec &&
        (!check_ctime || (a.st_ctimespec.tv_sec == b.st_ctimespec.tv_sec &&
                         a.st_ctimespec.tv_nsec == b.st_ctimespec.tv_nsec));
}
#endif

inline SpekPngReplacement spek_review_png(const wxString& path, const wxString& source)
{
    SpekPngReplacement result;
#ifdef OS_OSX
    if (wxFileName(path).GetExt().CmpNoCase("png") != 0 || source.IsEmpty()) return result;
    wxLogNull quiet;
    struct stat named{}, audio{}, opened{}, after{};
    if (lstat(path.fn_str(), &named) != 0 || !S_ISREG(named.st_mode) ||
        named.st_nlink != 1 || stat(source.fn_str(), &audio) != 0 ||
        (named.st_dev == audio.st_dev && named.st_ino == audio.st_ino)) return result;
    const int fd = ::open(path.fn_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return result;
    wxFile file(fd);
    if (fstat(fd, &opened) != 0 || !spek_same_png_identity(named, opened) ||
        opened.st_size < 45 || opened.st_size > 128 * 1024 * 1024) return result;
    // Check actual PNG signature, bounded dimensions and an exact final IEND.
    // A renamed audio file, truncated PNG or appended payload is not eligible.
    unsigned char header[24], tail[12];
    const unsigned char signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
    const unsigned char iend[] = {0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130};
    if (file.Read(header, sizeof(header)) != sizeof(header) ||
        std::memcmp(header, signature, sizeof(signature)) != 0 ||
        std::memcmp(header + 12, "IHDR", 4) != 0 ||
        file.Seek(-12, wxFromEnd) == wxInvalidOffset ||
        file.Read(tail, sizeof(tail)) != sizeof(tail) ||
        std::memcmp(tail, iend, sizeof(iend)) != 0) return result;
    const auto be32 = [](const unsigned char* p) {
        return (static_cast<unsigned long>(p[0]) << 24) |
            (static_cast<unsigned long>(p[1]) << 16) |
            (static_cast<unsigned long>(p[2]) << 8) | p[3];
    };
    const auto width = be32(header + 16), height = be32(header + 20);
    if (!width || !height || width > 16384 || height > 16384 ||
        width * height > 32000000 || file.Seek(0) == wxInvalidOffset) return result;
    wxImage existing;
    {
        wxFileInputStream stream(file);
        if (!existing.LoadFile(stream, wxBITMAP_TYPE_PNG) || !existing.IsOk() ||
            existing.GetWidth() != static_cast<int>(width) ||
            existing.GetHeight() != static_cast<int>(height)) return result;
    }
    if (fstat(fd, &after) != 0 || !spek_same_png_identity(opened, after) ||
        lstat(path.fn_str(), &named) != 0 || !spek_same_png_identity(after, named)) return result;
    result.identity = after;
    result.ready = true;
#else
    (void)path;
    (void)source;
#endif
    return result;
}

inline bool spek_replace_png(const wxString& path, const wxImage& image,
    const wxString& source, const SpekPngReplacement& approved, wxString& recovery)
{
    recovery.clear();
#ifdef OS_OSX
    if (!approved.ready || !image.IsOk()) return false;
    const auto reviewed = spek_review_png(path, source);
    if (!reviewed.ready || !spek_same_png_identity(approved.identity, reviewed.identity)) return false;
    // Stage beside the target in a private directory on the same filesystem.
    // Never truncate the old file. Swap atomically so even an unexpected
    // displaced entry is retained, not deleted, if the pathname races.
    wxFileName target(path);
    if (!target.IsAbsolute()) return false;
    const wxString pattern = wxFileName(target.GetPath(), ".spekslice-replace-XXXXXX").GetFullPath();
    const auto bytes = pattern.fn_str();
    std::vector<char> temp(bytes.data(), bytes.data() + std::strlen(bytes.data()) + 1);
    if (!mkdtemp(temp.data())) return false;
    const wxString directory = wxString::FromUTF8(temp.data());
    const wxString staged = wxFileName(directory, "replacement.png").GetFullPath();
    const auto discard_staged = [&]() {
        if (wxFileName::Exists(staged, wxFILE_EXISTS_ANY | wxFILE_EXISTS_NO_FOLLOW))
            wxRemoveFile(staged);
        wxFileName::Rmdir(directory);
    };
    if (!spek_write_new_png(staged, image)) {
        discard_staged();
        return false;
    }
    // Check again immediately before swap. A pathname cannot be compared and
    // swapped in one operation; inspect the displaced file afterwards too.
    const auto final_review = spek_review_png(path, source);
    if (!final_review.ready || !spek_same_png_identity(approved.identity, final_review.identity) ||
        renameatx_np(AT_FDCWD, staged.fn_str(), AT_FDCWD, path.fn_str(), RENAME_SWAP) != 0) {
        discard_staged();
        return false;
    }
    struct stat displaced{};
    if (lstat(staged.fn_str(), &displaced) != 0 ||
        !spek_same_png_identity(approved.identity, displaced, false)) {
        recovery = staged;
        return false; // Preserve the displaced entry; never blindly swap back.
    }
    if (!wxRemoveFile(staged)) {
        recovery = staged;
        return false;
    }
    wxFileName::Rmdir(directory);
    return true;
#else
    (void)path; (void)image; (void)source; (void)approved;
    return false;
#endif
}

// Automatic export is unsuccessful until the writer confirms success.
extern int spek_export_exit_status;
