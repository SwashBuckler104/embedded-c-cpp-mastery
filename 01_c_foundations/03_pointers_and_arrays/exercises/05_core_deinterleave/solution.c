#include "api.h"

size_t deinterleave(const int16_t *in, size_t frames, size_t channels, size_t ch, int16_t *out) {
    if (channels == 0 || ch >= channels) {
        return 0;
    }
    const int16_t *src = in + ch;
    for (size_t f = 0; f < frames; f++) {
        out[f] = *src;
        if (f + 1 < frames) {
            src += channels; /* never step beyond the last frame */
        }
    }
    return frames;
}
