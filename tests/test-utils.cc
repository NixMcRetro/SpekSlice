#include "spek-utils.h"
#include "spek-text-layout.h"

#include "test.h"

static void test_vercmp()
{
    test<int>("1.2.3 == 1.2.3", 0, spek_vercmp("1.2.3", "1.2.3"));
    test("1.2.3 > 1.2.2", 1, spek_vercmp("1.2.3", "1.2.2"));
    test("1.2.2 < 1.2.3", -1, spek_vercmp("1.2.2", "1.2.3"));
    test("1.2.3 > 1", 1, spek_vercmp("1.2.3", "1"));
    test("1.2.3 > 1.", 1, spek_vercmp("1.2.3", "1."));
    test("1.2.3 > 1.2", 1, spek_vercmp("1.2.3", "1.2"));
    test("1.2.3 > 1.2.", 1, spek_vercmp("1.2.3", "1.2."));
    test("1.15.3 > 1.2", 1, spek_vercmp("1.15.3", "1.2"));
    test("2 > 1.2.2", 1, spek_vercmp("2", "1.2.2"));
    test("1.2.3 > ''", 1, spek_vercmp("1.2.3", ""));
    test("'' == ''", 0, spek_vercmp("", ""));
    test("123 == 123", 0, spek_vercmp("123", "123"));
    test("0.2.3 < 1", -1, spek_vercmp("0.2.3", "1"));
    test("0.9.8 < 0.10.1", -1, spek_vercmp("0.9.8", "0.10.1"));
    test("1.200 < 2.20", -1, spek_vercmp("1.200", "2.20"));
    test("1.0.0 < 2.0.0", -1, spek_vercmp("1.0.0", "2.0.0"));
    test("1.0.0 < 1.0.1", -1, spek_vercmp("1.0.0", "1.0.1"));
}

static void test_text_layout()
{
    const auto measure = [](const wxString& text) { return static_cast<int>(text.length()); };
    const wxString ellipsis = wxString::FromUTF8("\xE2\x80\xA6");
    const wxString path = "/long/parent/folder/recording.flac";
    test("untrimmed text fits", true, spek_fit_text(path, 80, SpekTextTrim::Middle, measure) == path);
    test("zero width", true, spek_fit_text(path, 0, SpekTextTrim::End, measure).empty());
    test("negative width", true, spek_fit_text(path, -1, SpekTextTrim::Middle, measure).empty());
    test("one character ellipsis", true, spek_fit_text(path, 1, SpekTextTrim::End, measure) == ellipsis);
    const auto wide_measure = [](const wxString& text) { return static_cast<int>(text.length()) * 3; };
    test("ellipsis cannot fit", true, spek_fit_text(path, 2, SpekTextTrim::Middle, wide_measure).empty());
    test("empty string", true, spek_fit_text(wxEmptyString, 10, SpekTextTrim::End, measure).empty());
    const auto middle = spek_fit_text(path, 24, SpekTextTrim::Middle, measure);
    test("middle retains filename", true, middle.EndsWith("recording.flac"));
    test("middle retains beginning", true, middle.StartsWith("/long/"));
    test("middle fits budget", true, measure(middle) <= 24);
    const wxString warning = "Shorter than duration estimate (2.000 s decoded)";
    const auto trimmed = spek_fit_text(warning, 20, SpekTextTrim::End, measure);
    test("warning ends in ellipsis", true, trimmed.EndsWith(ellipsis));
    test("warning retains prefix", true, trimmed.StartsWith("Shorter than"));
    test("warning fits budget", true, measure(trimmed) <= 20);
    const wxString unicode = wxString::FromUTF8("音楽/録音.flac");
    for (int width = 0; width <= 12; ++width) {
        test("Unicode path stays within width", true,
            measure(spek_fit_text(unicode, width, SpekTextTrim::Middle, measure)) <= width);
    }
    const auto normal = spek_header_layout(640, 60, 10, 100);
    test("version within right margin", 630, normal.version_x + 100);
    test("title separated from version", true, 60 + normal.title_width + 10 <= normal.version_x);
    test("details use available width", 570, normal.detail_width);
    const auto narrow = spek_header_layout(130, 60, 10, 100);
    test("hide version if it cannot fit", false, narrow.show_version);
    test("narrow title width", 60, narrow.title_width);
    const auto tiny = spek_header_layout(40, 60, 10, 100);
    test("tiny title width not negative", 0, tiny.title_width);
    test("tiny detail width not negative", 0, tiny.detail_width);
}

void test_utils()
{
    run("vercmp", test_vercmp);
    run("bounded spectrogram header text", test_text_layout);
}
