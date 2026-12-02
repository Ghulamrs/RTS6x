// Spec: ISO C99 7.12.7.5 sqrtf and F.9.4.5 - the correctly rounded root, as IEEE 754 asks. For a positive normal x:
// 1/sqrt x to within 3.5% from the bits (x's exponent halved and negated by one subtraction, the trick of Quake III's
// fast inverse square root), three Newton steps y <- y(3/2 - x y^2/2) in double to 2^-34, and f = x y rounded to a
// float, which is the root or one of its neighbours. f^2 (exact in double) against x says on which side of f the
// root is; the midpoint between f and that neighbour, of 25 bits, is squared exactly too, and if the root is past
// it f moves. Zeros, subnormals, negatives, infinities and NaNs are sqrt's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float sqrtf(float x)
{
    unsigned u = FloatMath::bits(x);
    if (!FloatMath::positiveNormal(u)) return (float)sqrt(x);
    double d = x;
    double y = FloatMath::fromBits(0x5F3759DFu - (u >> 1));
    y = y * (1.5 - 0.5 * d * y * y);
    y = y * (1.5 - 0.5 * d * y * y);
    y = y * (1.5 - 0.5 * d * y * y);
    float f = (float)(d * y);
    double fd = f;
    unsigned b = FloatMath::bits(f);
    unsigned n = fd * fd < d ? b + 1 : b - 1;
    double mid = 0.5 * (fd + (double)FloatMath::fromBits(n));
    double square = mid * mid;
    return (n > b ? square < d : square > d) ? FloatMath::fromBits(n) : f;
}
