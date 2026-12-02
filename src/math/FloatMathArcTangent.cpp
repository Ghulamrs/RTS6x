// Spec: atan t for 0 <= t <= 1 for a float's arctangents (FloatMath.h): the addition formula about c = j/16,
// atan t = atan c + atan d with d = (t - c)/(1 + t c), |d| <= 1/32, atan d = d - d^3/3 + d^5/5 - d^7/7, whose
// next term is below 2^-43 of the sum; atan c is ArcTangent's table, atan(j/16) to a double's precision.

#include "FloatMath.h"
#include "ArcTangent.h"

namespace rts6x {

double FloatMath::arcTangent(double t)
{
    int j = (int)(t * 16.0 + 0.5);
    double c = j * 0.0625;
    double d = (t - c) * reciprocal(1.0 + t * c);
    double z = d * d;
    return ArcTangent::atanHi_[j] + (d + d * z * (-3.3333333333333333e-01 + z * (0.2 + z * -1.4285714285714286e-01)));
}

}  // namespace rts6x
