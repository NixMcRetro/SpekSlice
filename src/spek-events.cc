#include "spek-events.h"

DEFINE_EVENT_TYPE(SPEK_HAVE_SAMPLE)

SpekHaveSampleEvent::SpekHaveSampleEvent(int bands, int sample,
    const float *values, uint64_t generation)
    : wxEvent(), bands(bands), sample(sample), generation(generation)
{
    SetEventType(SPEK_HAVE_SAMPLE);
    if (values && bands > 0) {
        this->values.assign(values, values + bands);
    }
}

SpekHaveSampleEvent::SpekHaveSampleEvent(const SpekHaveSampleEvent& other)
    : wxEvent(other), bands(other.bands), sample(other.sample),
      generation(other.generation), values(other.values)
{
    SetEventType(SPEK_HAVE_SAMPLE);
}
