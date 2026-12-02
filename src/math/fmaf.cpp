// Spec: ISO C99 7.12.13.1 fmaf - x y + z rounded once. x y is exact as a double (48 bits), s = x y + z rounded to a
// double, and e the part of the sum s lost (Knuth's two-sum), so s + e is exact; s rounded to a float is then
// right but where s is exactly halfway between two floats and e is not zero, when s is first moved one ulp of its
// own toward e.
#include <math.h>
#include "FloatMath.h"
#include "MathBits.h"
using rts6x::FloatMath;
using rts6x::MathBits;
extern "C" float fmaf(float x, float y, float z)
{
    double p = (double)x * (double)y;
    double s = p + z;
    unsigned long long u = MathBits::of(s);
    if (MathBits::isFinite(u) && (u & 0x1FFFFFFFull) == 0x10000000ull) {
        double b = s - p;
        double e = (p - (s - b)) + (z - b);
        if (e != 0.0) s = MathBits::from((e > 0.0) == !MathBits::negative(u) ? u + 1 : u - 1);
    }
    return FloatMath::narrow(s);
}
