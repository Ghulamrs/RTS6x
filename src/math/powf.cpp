// Spec: ISO C99 7.12.7.4 powf and F.9.4.4. x positive and normal, y finite: x^y = e^(y ln x), ln x = e ln2 + ln m
// and the exponential by FloatMath's kernels, y ln x good to 2^-32 absolute while the result is within a float's
// range; past it (|y ln x| >= 128) and every other pair - x zero, negative, subnormal, infinite or a NaN, y
// infinite or a NaN - pow's. A result past the largest float, or a nonzero one rounded to zero, is a range error.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float powf(float x, float y)
{
    unsigned ux = FloatMath::bits(x), uy = FloatMath::bits(y);
    if (FloatMath::positiveNormal(ux) && (uy & 0x7FFFFFFFu) < 0x7F800000u) {
        int e;
        double m = FloatMath::logarithm(ux, e);
        double z = y * (e * 6.9314718055994531e-01 + m);
        if (z < 128.0 && z > -128.0) return FloatMath::narrow(FloatMath::exponential(z));
    }
    return FloatMath::narrow(pow(x, y));
}
