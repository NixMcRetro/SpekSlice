#pragma once

#include <cerrno>

extern "C" {
#include <libavutil/error.h>
}

// Pull decoded frames before sending more input. This follows the FFmpeg
// send/receive contract: EAGAIN from receive means send must accept input
// (or report a different error). No packet is silently lost on EAGAIN.
// See https://ffmpeg.org/doxygen/trunk/group__lavc__encdec.html
class AudioPacketPump
{
public:
    // Callbacks return FFmpeg status codes. read_packet selects the audio
    // stream; send_packet(true) sends NULL to drain; release_packet unrefs
    // the selected packet. Return 1 for a frame, 0 for EOF, -1 for error.
    template <typename Receive, typename Read, typename Send, typename Release>
    int next(Receive receive, Read read_packet, Send send_packet, Release release_packet)
    {
        if (terminal != 1) {
            return terminal;
        }
        for (;;) {
            const int received = receive();
            if (received == 0) {
                return 1;
            }
            if (received == AVERROR_EOF) {
                return terminal = 0;
            }
            if (received != AVERROR(EAGAIN) || draining) {
                return terminal = -1;
            }

            const int read = read_packet();
            if (read == AVERROR_EOF) {
                const int sent = send_packet(true);
                if (sent == AVERROR_EOF) {
                    return terminal = 0;
                }
                if (sent < 0) {
                    return terminal = -1;
                }
                draining = true;
                continue;
            }
            if (read < 0) {
                return terminal = -1;
            }

            const int sent = send_packet(false);
            release_packet();
            if (sent == AVERROR_INVALIDDATA) {
                // Preserve the established policy of skipping rejected
                // corrupt packets, rather than inventing samples.
                continue;
            }
            if (sent < 0) {
                // EAGAIN here contradicts the immediately preceding
                // receive EAGAIN. Stop rather than spin or lose input.
                return terminal = -1;
            }
        }
    }

private:
    bool draining = false;
    int terminal = 1;
};
