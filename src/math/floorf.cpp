// Spec: ISO C99 7.12.9.2 floorf and F.9.6.2 - toward minus infinity, on the bits: truncf's, less 1 for a negative
// x that had a fraction (-0 stays -0; -0.5 is -1).
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float floorf(float x)
{
    unsigned u = FloatMath::bits(x);
    int e = (int)(u >> 23 & 0xFF) - 127;
    if (e >= 23) return x;
    if (e < 0) {
        if (!(u & 0x80000000u)) return FloatMath::fromBits(0);
        return (u & 0x7FFFFFFFu) ? -1.0f : x;
    }
    unsigned fraction = 0x007FFFFFu >> e;
    if (!(u & fraction)) return x;
    float t = FloatMath::fromBits(u & ~fraction);
    return (u & 0x80000000u) ? t - 1.0f : t;
}
