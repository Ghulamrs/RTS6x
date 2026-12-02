// Spec: ISO C99 7.12.4.4 atan2f and F.9.1.4. Both normal: with a = |y|, b = |x|, the angle is atan(a/b) for a <= b,
// else pi/2 - atan(b/a), by FloatMath's kernel; pi less it when x < 0, and y's sign. Zeros, subnormals, infinities
// and NaNs are atan2's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float atan2f(float y, float x)
{
    unsigned uy = FloatMath::bits(y), ux = FloatMath::bits(x);
    if (!FloatMath::normal(uy) || !FloatMath::normal(ux)) return (float)atan2(y, x);
    double a = FloatMath::fromBits(uy & 0x7FFFFFFFu), b = FloatMath::fromBits(ux & 0x7FFFFFFFu);
    double v = a <= b ? FloatMath::arcTangent(a * FloatMath::reciprocal(b))
                      : FloatMath::halfPi() - FloatMath::arcTangent(b * FloatMath::reciprocal(a));
    if (ux & 0x80000000u) v = FloatMath::pi() - v;
    return (float)((uy & 0x80000000u) ? -v : v);
}
