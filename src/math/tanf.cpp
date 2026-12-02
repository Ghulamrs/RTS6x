// Spec: ISO C99 7.12.4.7 tanf and F.9.1.7. Below 2^-12 tan x rounds to x; below 2^28, x = n pi/2 + r and tan x is
// sin r / cos r for an even n, -cos r / sin r for an odd one (FloatMath.h), the quotient a product by the
// reciprocal; past 2^28, an infinity or a NaN, tan's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float tanf(float x)
{
    unsigned u = FloatMath::bits(x);
    if (FloatMath::below(u, -12)) return x;
    if (!FloatMath::below(u, 28)) return (float)tan(x);
    double r;
    int n = FloatMath::reduce(x, r);
    double s = FloatMath::sine(r), c = FloatMath::cosine(r);
    return (float)((n & 1) ? -c * FloatMath::reciprocal(s) : s * FloatMath::reciprocal(c));
}
