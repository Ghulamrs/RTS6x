// Spec: ISO C99 7.12.6.10 log2f and F.9.3.10. For a positive normal x = 2^e m, log2 x = e + ln m log2(e) by
// FloatMath's kernel, so a power of two gives its exponent exactly; the rest are log2's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float log2f(float x)
{
    unsigned u = FloatMath::bits(x);
    if (!FloatMath::positiveNormal(u)) return (float)log2(x);
    int e;
    double m = FloatMath::logarithm(u, e);
    return (float)(e + m * 1.4426950408889634);
}
