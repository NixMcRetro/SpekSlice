#include <cmath>

#include "spek-ruler.h"
#include "spek-ruler-layout.h"

SpekRuler::SpekRuler(
    int x, int y, Position pos, wxString sample_label,
    int *factors, int min_units, int max_units, double spacing,
    double scale, double offset, formatter_cb formatter)
    :
    x(x), y(y), pos(pos), sample_label(sample_label),
    factors(factors), min_units(min_units), max_units(max_units), spacing(spacing),
    scale(scale), offset(offset), formatter(formatter)
{
}

std::vector<int> SpekRuler::ticks(wxDC& dc) const
{
    const wxSize size = dc.GetTextExtent(sample_label);
    const int len = pos == TOP || pos == BOTTOM ? size.GetWidth() : size.GetHeight();
    return spek_ruler_ticks(factors, min_units, max_units, spacing, scale, len);
}

double SpekRuler::tick_offset(int tick) const
{
    return spek_ruler_offset(tick, min_units, max_units,
        pos == LEFT || pos == RIGHT, scale, offset);
}

void SpekRuler::draw(wxDC& dc)
{
    for (const int tick : ticks(dc)) draw_tick(dc, tick);
}

void SpekRuler::blend_frequency_grid(wxDC& dc, wxImage& image) const
{
    if (pos != LEFT || !image.IsOk()) return;
    for (const int tick : ticks(dc)) {
        if (tick == min_units || tick == max_units) continue;
        // Same integer conversion as DrawLine in draw_tick().
        const int row = static_cast<int>(y + tick_offset(tick)) - y;
        spek_blend_frequency_row(image.GetData(), image.GetWidth(), image.GetHeight(), row);
    }
}

void SpekRuler::draw_tick(wxDC& dc, int tick)
{
    double GAP = 10;
    double TICK_LEN = 4;

    wxString label = this->formatter(tick);
    double p = tick_offset(tick);
    wxSize size = dc.GetTextExtent(label);
    int w = size.GetWidth();
    int h = size.GetHeight();

    if (this->pos == TOP) {
        dc.DrawText(label, this->x + p - w / 2, this->y - GAP - h);
    } else if (this->pos == RIGHT){
        dc.DrawText(label, this->x + GAP, this->y + p - h / 2);
    } else if (this->pos == BOTTOM) {
        dc.DrawText(label, this->x + p - w / 2, this->y + GAP);
    } else if (this->pos == LEFT){
        dc.DrawText(label, this->x - w - GAP, this->y + p - h / 2);
    }

    if (this->pos == TOP) {
        dc.DrawLine(this->x + p, this->y, this->x + p, this->y - TICK_LEN);
    } else if (this->pos == RIGHT) {
        dc.DrawLine(this->x, this->y + p, this->x + TICK_LEN, this->y + p);
    } else if (this->pos == BOTTOM) {
        dc.DrawLine(this->x + p, this->y, this->x + p, this->y + TICK_LEN);
    } else if (this->pos == LEFT) {
        dc.DrawLine(this->x, this->y + p, this->x - TICK_LEN, this->y + p);
    }
}
