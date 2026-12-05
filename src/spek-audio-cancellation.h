#pragma once

#include <atomic>

// Owned by the decoder for the lifetime of its format context. FFmpeg
// polls this callback from supported blocking I/O operations.
class AudioReadCancellation
{
public:
    void cancel() noexcept { cancelled.store(true); }
    bool requested() const noexcept { return cancelled.load(); }

    static int interrupt(void *opaque) noexcept
    {
        return static_cast<AudioReadCancellation *>(opaque)->requested() ? 1 : 0;
    }

private:
    std::atomic<bool> cancelled{false};
};
