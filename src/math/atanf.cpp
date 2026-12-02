// Spec: ISO C99 7.12.4.3 atanf and F.9.1.3. Below 2^-12 atan x rounds to x; up to 1 in magnitude FloatMath's kernel,
// past it pi/2 - atan(1/|x|), the sign x's; from 2^25 (where the float nearest is pi/2's), an infinity or a NaN,
// atan's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float atanf(float x)
{
    unsigned u = FloatMath::bits(x);
    if (FloatMath::below(u, -12)) return x;
    if (!FloatMath::below(u, 25)) return (float)atan(x);
    double a = FloatMath::fromBits(u & 0x7FFFFFFFu);
    double v = a <= 1.0 ? FloatMath::arcTangent(a) : FloatMath::halfPi() - FloatMath::arcTangent(FloatMath::reciprocal(a));
    return (float)((u & 0x80000000u) ? -v : v);
}
