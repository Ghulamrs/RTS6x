// Spec: ISO C99 7.12.4.5 cosf and F.9.1.5. Below 2^-12 cos x rounds to 1; below 2^28, x = n pi/2 + r and cos x is
// +-cos r or +-sin r by n's low two bits (FloatMath.h); past 2^28, an infinity or a NaN, cos's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float cosf(float x)
{
    unsigned u = FloatMath::bits(x);
    if (FloatMath::below(u, -12)) return 1.0f;
    if (!FloatMath::below(u, 28)) return (float)cos(x);
    double r;
    int n = FloatMath::reduce(x, r);
    double v = (n & 1) ? FloatMath::sine(r) : FloatMath::cosine(r);
    return (float)(((n + 1) & 2) ? -v : v);
}
