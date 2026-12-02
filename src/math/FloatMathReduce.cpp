// Spec: x = n pi/2 + r for a float's sine, cosine and tangent (FloatMath.h), |x| < 2^28: n the integer nearest
// x 2/pi, and r = (x - n p1) - n p2 with p1 = pi/2's first 25 bits and p2 = pi/2 - p1 (FreeBSD's pio2_1 and
// pio2_1t), so that n p1 is exact and x - n p1 too: r is good to about 2^-80, more than a float's argument nearest
// a multiple of pi/2 needs.

#include "FloatMath.h"

namespace rts6x {

int FloatMath::reduce(double x, double &r)
{
    double t = x * 6.36619772367581382433e-01;
    int n = (int)(t < 0.0 ? t - 0.5 : t + 0.5);
    double fn = n;
    r = (x - fn * 1.57079631090164184570e+00) - fn * 1.58932547735281966916e-08;
    return n;
}

}  // namespace rts6x
