// Spec: ISO C 7.12.4.2 asin and F.9.1.2: asin(+-0) is +-0, |x| > 1 a domain error. Above 1/2,
// asin x = pi/2 - 2 asin(sqrt((1 - x)/2)). Below 2^-27 asin x rounds to x.

#include "ArcTangent.h"
#include "MathBits.h"
#include "MathConstants.h"
#include "MathError.h"

namespace rts6x {

double ArcTangent::arcSine(double x)
{
    union { double d; unsigned w[2]; } v;
    v.d = x;
    unsigned hx = v.w[1], ax = hx & 0x7FFFFFFFu;
    if (ax < 0x3FE00000u) {
        if (ax < 0x3E400000u) return x;
        double z = x * x;
        return x + x * z * arcSeries(z);
    }
    unsigned sign = hx & 0x80000000u;
    double z = (1.0 - MathBits::signedBy(x, sign)) * 0.5;
    if (!(z > 0.0)) {
        if (z == 0.0) return MathBits::signedBy(MathConstants::halfPiHi, sign);
        return MathBits::isNaN(MathBits::of(x)) ? x : MathError::domain();
    }
    double lo, s = 2.0 * halfAngle(z, lo);
    double b = MathConstants::halfPiHi - s;
    return MathBits::signedBy(b + (((MathConstants::halfPiHi - b) - s) + (MathConstants::halfPiLo - 2.0 * lo)), sign);
}

}  // namespace rts6x
