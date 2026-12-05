#pragma once

#include <wx/wx.h>
#include <cstdint>
#include <vector>

class SpekHaveSampleEvent: public wxEvent
{
public:
    SpekHaveSampleEvent(int bands, int sample, const float *values, uint64_t generation);
    SpekHaveSampleEvent(const SpekHaveSampleEvent& other);
    ~SpekHaveSampleEvent() override = default;

    int get_bands() const { return this->bands; }
    int get_sample() const { return this->sample; }
    const float *get_values() const { return this->values.empty() ? nullptr : this->values.data(); }
    uint64_t get_generation() const { return this->generation; }

    wxEvent *Clone() const { return new SpekHaveSampleEvent(*this); }

private:
    int bands;
    int sample;
    uint64_t generation;
    std::vector<float> values;
};

DECLARE_EVENT_TYPE(SPEK_HAVE_SAMPLE, wxID_ANY)

#define SPEK_EVT_HAVE_SAMPLE(fn) \
    DECLARE_EVENT_TABLE_ENTRY(SPEK_HAVE_SAMPLE, -1, -1, \
    (wxObjectEventFunction) &fn, (wxObject *) NULL ),
