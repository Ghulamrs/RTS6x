// Spec: ISO C99 7.12.4.6 sinf and F.9.1.6. Below 2^-12 sin x rounds to x; below 2^28, x = n pi/2 + r and sin x is
// +-sin r or +-cos r by n's low two bits (FloatMath.h); past 2^28, an infinity or a NaN, sin's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float sinf(float x)
{
    unsigned u = FloatMath::bits(x);
    if (FloatMath::below(u, -12)) return x;
    if (!FloatMath::below(u, 28)) return (float)sin(x);
    double r;
    int n = FloatMath::reduce(x, r);
    double v = (n & 1) ? FloatMath::cosine(r) : FloatMath::sine(r);
    return (float)((n & 2) ? -v : v);
}
