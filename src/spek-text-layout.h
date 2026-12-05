#pragma once

#include <algorithm>
#include <wx/string.h>

enum class SpekTextTrim { End, Middle };

// Use the actual drawing font's width in production; a supplied measuring
// function also allows deterministic tests without a GUI or installed font.
template<class Measure>
wxString spek_fit_text(const wxString& text, int width, SpekTextTrim mode, Measure measure)
{
    if (width <= 0 || text.empty()) return wxEmptyString;
    if (measure(text) <= width) return text;
    const wxString ellipsis = wxString::FromUTF8("\xE2\x80\xA6");
    if (measure(ellipsis) > width) return wxEmptyString;
    auto candidate = [&](size_t count) -> wxString {
        if (mode == SpekTextTrim::End) return text.Left(count) + ellipsis;
        // Prefer the tail of a path (normally the filename).
        const size_t prefix = count / 3;
        return text.Left(prefix) + ellipsis + text.Right(count - prefix);
    };
    size_t low = 0, high = text.length();
    wxString best = ellipsis;
    while (low < high) {
        const size_t mid = low + (high - low + 1) / 2;
        const wxString trial = candidate(mid);
        if (measure(trial) <= width) {
            best = trial;
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    return best;
}

struct SpekHeaderLayout
{
    int right;
    int version_x;
    int title_width;
    int detail_width;
    bool show_version;
};

inline SpekHeaderLayout spek_header_layout(int width, int left, int gap, int version_width)
{
    const int right = std::max(0, width - gap);
    const int detail = std::max(0, right - left);
    // Keep a complete version label if it fits, with a separate title gap.
    // At extreme widths, omit it instead of drawing outside the window.
    const bool show = version_width > 0 && version_width <= detail;
    const int x = show ? right - version_width : right;
    return {right, x, std::max(0, x - left - (show ? gap : 0)), detail, show};
}
