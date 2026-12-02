// Spec: IEEE 754 binary32 (sign, 8-bit biased exponent, 23-bit fraction) and ISO C99 7.12's float functions, the
// ones named with an f. A float's function is worked in double - the C674x multiplies and adds doubles in hardware
// (MPYDP, ADDDP) - by kernels written for a float's 24 bits rather than a double's 53: the double library's tables
// with short Taylor series, no double-double, and no division (the C674x divides in software; a quotient here is a
// product by a reciprocal from NewtonIteration's seed). Each kernel is good to 2^-32 relative or better, so a result
// is the float nearest the true value but for the few within 2^-8 ulp of halfway between two floats, where it may be
// the other: within 1 ulp everywhere.
// What a kernel does not take - a NaN, an infinity, a zero or subnormal where that matters, an argument past the
// kernel's range - goes to the double function, so the special values and errno are the double library's (ISO C
// 7.12.1, F.9), rounded once to a float.
#ifndef RTS6X_FLOAT_MATH_H
#define RTS6X_FLOAT_MATH_H

#include "MathConstants.h"

namespace rts6x {

class FloatMath {
public:
    static unsigned bits(float f) { union { float f; unsigned u; } x; x.f = f; return x.u; }
    static float fromBits(unsigned u) { union { float f; unsigned u; } x; x.u = u; return x.f; }
    // x > 0, normal and finite: its bits in [0x00800000, 0x7F800000).
    static bool positiveNormal(unsigned u) { return u - 0x00800000u < 0x7F000000u; }
    // Normal and finite, of either sign.
    static bool normal(unsigned u) { return (u & 0x7FFFFFFFu) - 0x00800000u < 0x7F000000u; }
    // |x| < 2^k, x's bits u (a NaN or an infinity is not).
    static bool below(unsigned u, int k) { return (u & 0x7FFFFFFFu) < (unsigned)(k + 127) << 23; }

    // r rounded to a float. A finite r past the largest float is a range error (ERANGE, and the infinity), and so
    // is a nonzero r that rounds to a zero; a result left subnormal is not one (C99 7.12.1/5 lets either be).
    static float narrow(double r);

    // 2^(n/128) e^a for |a| <= ln2/256 + 2^-30 and |n| < 2^16, by exp's table of 2^(j/128) and a Taylor series
    // to a^3 (error below 2^-38).
    static double power(int n, double a);
    // e^z for |z| < 256: n the integer nearest z 128/ln2 (by the 1.5 * 2^52 shift: its low word is n) and a =
    // z - n ln2/128, ln2/128 in two parts so that n times the first is exact (as exp has it).
    static double exponential(double z)
    {
        union { double d; int w[2]; } s;
        s.d = z * MathConstants::oneTwentyEightByLn2 + 6755399441055744.0;
        double nd = s.d - 6755399441055744.0;
        return power(s.w[0], (z - nd * MathConstants::ln2By128Hi) - nd * MathConstants::ln2By128Lo);
    }
    // ln m for x = 2^e m positive and normal (its bits u), e set: by log's table, m r_j = 1 + u exact with |u| <
    // 2^-7.4, ln m = -ln r_j + ln(1 + u), the last by its Taylor series to u^5 (error below 2^-39 relative).
    static double logarithm(unsigned u, int &e);
    // 1/d for a normal d: NewtonIteration's seed of 8 bits and three steps (to within an ulp or two).
    static double reciprocal(double d);
    // atan t for 0 <= t <= 1: c = j/16 the nearest sixteenth, atan t = atan c + atan d, d = (t - c)/(1 + t c),
    // |d| < 1/32, by its series to d^7 (error below 2^-43); atan c from ArcTangent's table.
    static double arcTangent(double t);
    // x = n pi/2 + r for |x| < 2^28: n returned (its low two bits are the quadrant), |r| <= pi/4 + 2^-30. pi/2 in
    // two parts, the first of 25 bits so that n times it is exact (FreeBSD's e_rem_pio2f.c): r to about 2^-80.
    static int reduce(double x, double &r);

    // sin r and cos r for |r| <= pi/4 + 2^-30, by their Taylor series to r^11 and r^12 (errors below 2^-36 and
    // 2^-41).
    static double sine(double r)
    {
        double z = r * r;
        return r + r * z * (-1.6666666666666666e-01 + z * (8.3333333333333333e-03 + z * (-1.9841269841269841e-04 +
               z * (2.7557319223985891e-06 + z * -2.5052108385441719e-08))));
    }
    static double cosine(double r)
    {
        double z = r * r;
        return 1.0 + z * (-0.5 + z * (4.1666666666666667e-02 + z * (-1.3888888888888889e-03 + z * (2.4801587301587302e-05 +
               z * (-2.7557319223985891e-07 + z * 2.0876756987868099e-09)))));
    }

    static double halfPi() { return 1.5707963267948966; }
    static double pi() { return 3.1415926535897931; }
};

}  // namespace rts6x

#endif
