// Spec: ISO C99 7.12.9.6 roundf and F.9.6.6 - to nearest, halfway away from zero, on the bits: half an ulp of the
// units place added to the magnitude, then the fraction cleared; below 1/2 a zero of x's sign, from 1/2 to 1 +-1.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float roundf(float x)
{
    unsigned u = FloatMath::bits(x);
    int e = (int)(u >> 23 & 0xFF) - 127;
    if (e >= 23) return x;
    if (e < 0) return FloatMath::fromBits((u & 0x80000000u) | (e == -1 ? 0x3F800000u : 0));
    unsigned fraction = 0x007FFFFFu >> e;
    if (!(u & fraction)) return x;
    return FloatMath::fromBits((u + (0x00400000u >> e)) & ~fraction);
}
