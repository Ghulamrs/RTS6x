// Spec: ISO C 7.12.4.1 acos, 7.12.4.2 asin, 7.12.4.3 atan, 7.12.4.4 atan2, F.9.1.1-F.9.1.4. One
// kernel: atan y = atan c + atan((y - c)/(1 + y c)) with c = j/16 from a table (the addition
// formula for the arctangent), the rest by its Taylor series; every quotient a double-double. asin
// and acos by a polynomial in x^2 to 1/2, above it from the half angle.
#ifndef RTS6X_ARC_TANGENT_H
#define RTS6X_ARC_TANGENT_H

#include "DoubleDouble.h"

namespace rts6x {

class ArcTangent {
public:
    static double arcTangent(double x);             // atan
    static double arcTangent2(double y, double x);  // atan2: the angle of (x, y), in [-pi, pi]
    static double arcSine(double x);                // asin: |x| > 1 a domain error
    static double arcCosine(double x);              // acos: |x| > 1 a domain error

    // atan y as a double-double for 0 <= y.hi <= 1 + 2^-20, error about 2^-64 relative.
    static DoubleDouble kernel(const DoubleDouble &y);

    // FloatMath::arcTangent reads atan(j/16) from the table.
    friend class FloatMath;

private:
    // atan of an x outside [2^-27, 2^60).
    static double arcTangentSpecial(double x);
    // atan2 for every other pair: the zeros, infinities and NaNs, and exponents far apart.
    static double edge(double y, double x);
    // atan(n/d), 0 < n <= d and 1 <= d < 2, n/d >= 2^-61; or, k + it, k - it where asked, k a constant
    // kh + kl not below the angle.
    static double ofRatio(double n, double d, double kh, double kl, int subtract);
    // (asin a - a)/a^3 as a polynomial in z = a^2 <= 1/4.
    static double arcSeries(double z);
    // asin(sqrt z), 0 < z <= 1/4: the root returned, the rest of the angle in lo.
    static double halfAngle(double z, double &lo);
    static DoubleDouble halfPi();
    static DoubleDouble pi();

    static const double atanHi_[17], atanLo_[17];
    // atan(j/32) for j = 0..32, atan2's finer table.
    static const double atan32Hi_[33], atan32Lo_[33];
};

}  // namespace rts6x

#endif
