// Spec: ISO C99 7.12.6.1 expf and F.9.3.1. Below 2^7 in magnitude by FloatMath's kernel, rounded to a float: past
// 88.72 it is past the largest float, a range error (ERANGE, +inf), and a zero below -103.97 an underflow; past
// 2^7, an infinity or a NaN, exp's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float expf(float x)
{
    if (FloatMath::below(FloatMath::bits(x), 7)) return FloatMath::narrow(FloatMath::exponential(x));
    return FloatMath::narrow(exp(x));
}
