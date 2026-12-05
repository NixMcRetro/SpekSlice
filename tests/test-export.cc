#include <wx/filefn.h>
#include <wx/imagpng.h>
#include "spek-export.h"
#include "test.h"

#if defined(OS_UNIX) || defined(OS_OSX)
#include <unistd.h>
#endif

static std::string read_bytes(const wxString& path)
{
    wxFile file(path);
    if (!file.IsOpened()) return {};
    const auto size = file.Length();
    if (size <= 0 || size > 65536) return {};
    std::string bytes(static_cast<size_t>(size), '\0');
    if (file.Read(&bytes[0], bytes.size()) != size) return {};
    return bytes;
}

static void check_export()
{
    wxLogNull quiet;
    const wxString temp = wxFileName::CreateTempFileName("spekslice-export-");
    const bool ready = !temp.empty() && wxRemoveFile(temp) && wxFileName::Mkdir(temp, 0700);
    test("private disposable export directory", true, ready);
    if (!ready) return;
    const wxString root = temp + wxFileName::GetPathSeparator();
    const wxString audio = root + "source.wav";
    const wxString other = root + "other.png";
    const wxString fresh = root + "new.PNG";
    const wxString fixture = wxString::FromUTF8(SAMPLES_DIR "/channel-stereo.wav");
    const bool copied = wxCopyFile(fixture, audio, false) && wxCopyFile(fixture, other, false);
    test("synthetic audio copies", true, copied);
    if (copied) {
        const std::string original = read_bytes(audio);
        test("fixture bytes present", true, !original.empty());
        wxImage::AddHandler(new wxPNGHandler);
        wxImage image(2, 2);
        image.SetRGB(wxRect(0, 0, 2, 2), 20, 40, 60);
        test("WAV suggestion stem", std::string("track-wav"),
            spek_png_stem("track.wav", "Untitled").ToStdString());
        test("multiple dots preserved", std::string("track.mix-flac"),
            spek_png_stem("track.mix.flac", "Untitled").ToStdString());
        test("extensionless source", std::string("track"),
            spek_png_stem("track", "Untitled").ToStdString());
        test("empty source fallback", std::string("Untitled"),
            spek_png_stem(wxEmptyString, "Untitled").ToStdString());
        test("first unused suggestion", std::string("other (1).png"),
            spek_suggest_png_name(temp, "other").ToStdString());
        test("non-conflicting suggestion", std::string("source-wav.png"),
            spek_suggest_png_name(temp, "source-wav").ToStdString());
        test("selected existing name gets numbered sibling", (root + "other (1).png").ToStdString(),
            spek_unused_png_path(other).ToStdString());
        test("selected fresh uppercase PNG preserved", fresh.ToStdString(),
            spek_unused_png_path(fresh).ToStdString());
        test("selected non-PNG rejected", true, spek_unused_png_path(audio).IsEmpty());
        const wxString numbered = root + "other (1).png";
        test("numbered PNG created exclusively", true, spek_write_new_png(numbered, image));
        test("next unused suggestion", std::string("other (2).png"),
            spek_suggest_png_name(temp, "other").ToStdString());
        test("selected collision advances past numbered PNG", (root + "other (2).png").ToStdString(),
            spek_unused_png_path(other).ToStdString());
        test("numbered PNG keeps existing audio bytes", original, read_bytes(other));
        test("numbered test PNG removed", true, wxRemoveFile(numbered));
        const wxString occupied = root + "occupied.png";
        test("occupied directory created", true, wxFileName::Mkdir(occupied));
        test("directory collision skipped", (root + "occupied (1).png").ToStdString(),
            spek_unused_png_path(occupied).ToStdString());
        test("occupied directory removed", true, wxFileName::Rmdir(occupied));
        test("preflight rejects existing destination", false, spek_new_png_path(other));
        test("preflight rejects audio suffix", false, spek_new_png_path(root + "new.wav"));
        test("preflight accepts new PNG", true, spek_new_png_path(fresh));
        test("invalid image rejected", false, spek_write_new_png(root + "invalid.png", wxImage()));
        test("invalid image creates no file", false, wxFileName::Exists(root + "invalid.png"));
        test("non-PNG output rejected", false, spek_write_new_png(root + "new.wav", image));
        test("no non-PNG output created", false, wxFileName::Exists(root + "new.wav"));
        test("source output rejected", false, spek_write_new_png(audio, image));
        test("source bytes unchanged", original, read_bytes(audio));
        test("existing audio with PNG suffix rejected", false, spek_write_new_png(other, image));
        test("other audio bytes unchanged", original, read_bytes(other));
        test("fresh PNG saved", true, spek_write_new_png(fresh, image));
        wxImage loaded;
        test("new PNG decodes", true, loaded.LoadFile(fresh, wxBITMAP_TYPE_PNG));
        test("new PNG dimensions", true, loaded.IsOk() && loaded.GetWidth() == 2 && loaded.GetHeight() == 2);
        const std::string png = read_bytes(fresh);
        test("existing PNG rejected", false, spek_write_new_png(fresh, image));
        test("existing PNG unchanged", png, read_bytes(fresh));
        test("missing output parent rejected", false, spek_write_new_png(root + "missing/new.png", image));
#if defined(OS_UNIX) || defined(OS_OSX)
        const wxString hard = root + "hard.png", sym = root + "sym.png", dangling = root + "dangling.png";
        test("hard link created", 0, link(audio.fn_str(), hard.fn_str()));
        test("symbolic link created", 0, symlink(audio.fn_str(), sym.fn_str()));
        test("dangling link created", 0, symlink((root + "absent").fn_str(), dangling.fn_str()));
        test("hard link rejected", false, spek_write_new_png(hard, image));
        test("symbolic link rejected", false, spek_write_new_png(sym, image));
        test("dangling link rejected", false, spek_write_new_png(dangling, image));
        test("dangling link reserved in GUI suggestion", (root + "dangling (1).png").ToStdString(),
            spek_unused_png_path(dangling).ToStdString());
        test("hard link reserved in GUI suggestion", (root + "hard (1).png").ToStdString(),
            spek_unused_png_path(hard).ToStdString());
        test("symbolic link reserved in GUI suggestion", (root + "sym (1).png").ToStdString(),
            spek_unused_png_path(sym).ToStdString());
        test("alias target bytes unchanged", original, read_bytes(audio));
        test("dangling target not created", false, wxFileName::Exists(root + "absent"));
#ifdef OS_OSX
        wxString recovery;
        test("disguised audio not eligible", false, spek_review_png(other, audio).ready);
        test("audio hard link not eligible", false, spek_review_png(hard, audio).ready);
        test("audio symbolic link not eligible", false, spek_review_png(sym, audio).ready);
        test("dangling symbolic link not eligible", false, spek_review_png(dangling, audio).ready);
        test("current source never eligible even if PNG", false, spek_review_png(fresh, fresh).ready);
        test("PNG review requires source identity", false, spek_review_png(fresh, root + "missing.wav").ready);
        const wxString png_hard = root + "png-hard.png";
        const wxString png_sym = root + "png-sym.png";
        test("valid PNG hard link created", 0, link(fresh.fn_str(), png_hard.fn_str()));
        test("multiply linked PNG not eligible", false, spek_review_png(fresh, audio).ready);
        test("PNG hard link not eligible", false, spek_review_png(png_hard, audio).ready);
        unlink(png_hard.fn_str());
        test("valid PNG symlink created", 0, symlink(fresh.fn_str(), png_sym.fn_str()));
        test("PNG symlink not eligible", false, spek_review_png(png_sym, audio).ready);
        unlink(png_sym.fn_str());
        const auto approval = spek_review_png(fresh, audio);
        test("single-link PNG eligible", true, approval.ready);
        test("invalid replacement image rejected", false,
            spek_replace_png(fresh, wxImage(), audio, approval, recovery));
        test("failed replacement preserves PNG", png, read_bytes(fresh));
        wxImage changed(3, 4);
        changed.SetRGB(wxRect(0, 0, 3, 4), 70, 80, 90);
        test("approved PNG replaced atomically", true,
            spek_replace_png(fresh, changed, audio, approval, recovery));
        test("successful replacement no recovery needed", true, recovery.IsEmpty());
        wxImage replaced;
        test("replacement PNG decodes", true, replaced.LoadFile(fresh, wxBITMAP_TYPE_PNG));
        test("replacement PNG dimensions", true,
            replaced.IsOk() && replaced.GetWidth() == 3 && replaced.GetHeight() == 4);
        const std::string replaced_bytes = read_bytes(fresh);
        test("stale approval rejected", false,
            spek_replace_png(fresh, image, audio, approval, recovery));
        test("stale approval preserves new PNG", replaced_bytes, read_bytes(fresh));
        const wxString corrupt = root + "corrupt.png";
        test("truncated PNG fixture created", true, wxCopyFile(fresh, corrupt, false));
        {
            wxFile f(corrupt, wxFile::write);
            f.Write("not a PNG", 9);
        }
        test("corrupt PNG not eligible", false, spek_review_png(corrupt, audio).ready);
        test("corrupt fixture removed", true, wxRemoveFile(corrupt));
        test("replacement never changes original audio", original, read_bytes(audio));
        test("replacement never changes disguised audio", original, read_bytes(other));
#endif
        unlink(hard.fn_str());
        unlink(sym.fn_str());
        unlink(dangling.fn_str());
#endif
    }
    wxRemoveFile(audio);
    wxRemoveFile(other);
    wxRemoveFile(fresh);
    test("disposable directory removed", true, wxFileName::Rmdir(temp));
}

void test_export()
{
    run("source-safe PNG export", check_export);
}
