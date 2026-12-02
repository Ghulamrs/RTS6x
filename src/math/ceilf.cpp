// Spec: ISO C99 7.12.9.1 ceilf and F.9.6.1 - toward plus infinity, on the bits: truncf's, plus 1 for a positive x
// that had a fraction (+0 stays +0; -0.5 is -0).
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float ceilf(float x)
{
    unsigned u = FloatMath::bits(x);
    int e = (int)(u >> 23 & 0xFF) - 127;
    if (e >= 23) return x;
    if (e < 0) {
        if (u & 0x80000000u) return FloatMath::fromBits(0x80000000u);
        return u ? 1.0f : x;
    }
    unsigned fraction = 0x007FFFFFu >> e;
    if (!(u & fraction)) return x;
    float t = FloatMath::fromBits(u & ~fraction);
    return (u & 0x80000000u) ? t : t + 1.0f;
}
