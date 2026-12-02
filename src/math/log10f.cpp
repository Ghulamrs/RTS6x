// Spec: ISO C99 7.12.6.8 log10f and F.9.3.8. For a positive normal x = 2^e m, log10 x = e log10(2) + ln m
// log10(e) by FloatMath's kernel; the rest are log10's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float log10f(float x)
{
    unsigned u = FloatMath::bits(x);
    if (!FloatMath::positiveNormal(u)) return (float)log10(x);
    int e;
    double m = FloatMath::logarithm(u, e);
    return (float)(e * 3.0102999566398120e-01 + m * 4.3429448190325183e-01);
}
