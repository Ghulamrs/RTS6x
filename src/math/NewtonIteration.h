// Spec: IEEE 754 binary64; Newton's method for 1/d (y <- y(2 - d y)) from a line on the significand
// alone and four steps, so with multiplications only: the C674x divides in software, and this needs
// no division at all. Every other target's divide instruction is the quicker way.
#ifndef RTS6X_NEWTON_ITERATION_H
#define RTS6X_NEWTON_ITERATION_H

namespace rts6x {

class NewtonIteration {
public:
    // 1/d for a normal d whose reciprocal is normal, within 2^-32: the factor of a quotient that
    // is then corrected by its exact remainder.
    static double approximate(double d)
    {
#if defined(__TMS320C6X__)
        union { double d; unsigned w[2]; } v;
        v.d = d;
        unsigned sign = v.w[1] & 0x80000000u, e = (v.w[1] & 0x7FF00000u) - 0x3FF00000u;
        v.w[1] = (v.w[1] ^ sign) - e;
        double m = v.d, r = seed_[v.w[1] >> 13 & 127];
        r = r + r * (1.0 - m * r);
        v.d = r + r * (1.0 - m * r);
        v.w[1] = (v.w[1] - e) | sign;
        return v.d;
#else
        return 1.0 / d;
#endif
    }
    // 1/d to within about 2 ulps, for 2^-1020 < |d| < 2^1020.
    static double reciprocal(double d);
    // 1/m at the middle of each of 128 bins of [1, 2), by m's top seven fraction bits: within 2^-8,
    // the first guess for a Newton step written out where it is used (ReciprocalTable.cpp).
    static const double seed_[128];
};

}  // namespace rts6x

#endif
