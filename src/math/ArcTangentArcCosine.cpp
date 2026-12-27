// Spec: ISO C 7.12.4.1 acos and F.9.1.1: acos(1) is +0, |x| > 1 a domain error. To 1/2 acos x =
// pi/2 - asin x; above it acos |x| = 2 asin(sqrt((1 - |x|)/2)), and a negative x gives pi - that.

#include "ArcTangent.h"
#include "MathBits.h"
#include "MathConstants.h"
#include "MathError.h"

namespace rts6x {

double ArcTangent::arcCosine(double x)
{
    union { double d; unsigned w[2]; } v;
    v.d = x;
    unsigned hx = v.w[1], ax = hx & 0x7FFFFFFFu;
    if (ax < 0x3FE00000u) {
        if (ax < 0x3C300000u) return MathConstants::halfPiHi;
        double z = x * x, b = MathConstants::halfPiHi - x;
        return b + (((MathConstants::halfPiHi - b) - x) + (MathConstants::halfPiLo - x * z * arcSeries(z)));
    }
    double z = (1.0 - MathBits::signedBy(x, hx & 0x80000000u)) * 0.5;
    if (!(z > 0.0)) {
        if (z == 0.0) return hx >> 31 ? MathConstants::piHi : 0.0;
        return MathBits::isNaN(MathBits::of(x)) ? x : MathError::domain();
    }
    double lo, s = halfAngle(z, lo);
    if (!(hx >> 31)) return 2.0 * (s + lo);
    s = 2.0 * s;
    double b = MathConstants::piHi - s;
    return b + (((MathConstants::piHi - b) - s) + (MathConstants::piLo - 2.0 * lo));
}

}  // namespace rts6x
