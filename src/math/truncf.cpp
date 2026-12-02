// Spec: ISO C99 7.12.9.8 truncf and F.9.6.8 - toward zero, on the bits: from 2^23 (and an infinity) x is whole, a
// NaN itself; below 1 a zero of x's sign; between, the fraction bits under the binary point cleared.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float truncf(float x)
{
    unsigned u = FloatMath::bits(x);
    int e = (int)(u >> 23 & 0xFF) - 127;
    if (e >= 23) return x;
    if (e < 0) return FloatMath::fromBits(u & 0x80000000u);
    return FloatMath::fromBits(u & ~(0x007FFFFFu >> e));
}
