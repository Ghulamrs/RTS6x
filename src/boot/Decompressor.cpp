// Spec: SPRAB89B 18.3 (uncompressed and zero-initialised cinit data) and the rle24 stream as
// LNK6x's rle24_encode writes it - the encoder of this toolchain, so the two are one format.

#include "Decompressor.h"

namespace rts6x {

void Decompressor::none(const unsigned char *source, unsigned char *destination)
{
    unsigned n = size(source);
    const unsigned char *from = source + 7;
    for (unsigned i = 0; i < n; i++) destination[i] = from[i];
}

void Decompressor::zero(const unsigned char *source, unsigned char *destination)
{
    fill(destination, 0, size(source));
}

// After the escape byte, literals; the escape and a count: 1-3 that many escapes, 4-255 a run of
// the next byte, 0 a 16-bit big-endian length (below 256, the top of a 24-bit one), a 0 length the end.
void Decompressor::rle24(const unsigned char *source, unsigned char *destination)
{
    const unsigned char escape = *source++;
    for (;;) {
        unsigned char b = *source++;
        if (b != escape) { *destination++ = b; continue; }
        unsigned count = *source++;
        if (count >= 4) { fill(destination, *source++, count); continue; }
        if (count != 0) { fill(destination, escape, count); continue; }
        unsigned length = (source[0] << 8) | source[1];
        source += 2;
        if (length == 0) return;
        if (length < 256) {
            length = (length << 16) | (source[0] << 8) | source[1];
            source += 2;
        }
        fill(destination, *source++, length);
    }
}

// A flag byte for the eight items after it, lowest bit first. 1: a byte as it is. 0: two bytes - twelve
// bits of how far back less one, four of the length less three; a length field of 15 is 18 and more,
// the rest in one byte, or two when the first has 0x80. A distance field of 4095 ends the stream.
void Decompressor::lzss(const unsigned char *source, unsigned char *destination)
{
    for (;;) {
        unsigned flags = *source++;
        for (int item = 0; item < 8; item++, flags >>= 1) {
            if (flags & 1) { *destination++ = *source++; continue; }
            unsigned offset = (source[0] << 4) | (source[1] >> 4);
            unsigned length = (source[1] & 15) + 3;
            source += 2;
            if (offset == 4095) return;
            if (length == 18) {
                unsigned more = *source++;
                if (more & 0x80) more = (more & 0x7F) | (*source++ << 7);
                length += more;
            }
            const unsigned char *from = destination - offset - 1;
            for (unsigned i = 0; i < length; i++) *destination++ = *from++;
        }
    }
}

}  // namespace rts6x
