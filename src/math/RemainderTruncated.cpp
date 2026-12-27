// Spec: ISO C 7.12.10.1 fmod; F.9.7.1: fmod(+-0, y) is +-0 for y not zero, fmod(x, +-inf) is x
// for x finite, an infinite x or a zero y is a domain error, and a NaN operand gives a NaN. Quotients
// below 2^20 by one division; the rest in integers.

#include "Remainder.h"
#include "MathBits.h"
#include "MathError.h"

namespace rts6x {

double Remainder::truncated(double x, double y)
{
    union { double d; unsigned w[2]; } v;
    v.d = x;
    unsigned hx = v.w[1], ax = hx & 0x7FFFFFFFu;
    v.d = y;
    unsigned hy = v.w[1], ay = hy & 0x7FFFFFFFu;
    // y normal and far from the least, x finite and at least as large in its high word.
    if (ay - 0x06000000u < 0x79F00000u && ax - ay < 0x01300000u && ax < 0x7FF00000u) {
        double a = MathBits::signedBy(x, hx & 0x80000000u), b = MathBits::signedBy(y, hy & 0x80000000u);
        if (a < b) return x;
        double h = MathBits::cut(b, 0xF8000000u);
        // k = nearest(a/b) below 2^20 and b cut at 26 bits: each product exact, and each difference
        // a multiple of b's last place no larger than b.
        double k = (a / b + 6755399441055744.0) - 6755399441055744.0;
        double r = (a - k * h) - k * (b - h);
        if (r < 0.0) r += b;
        return MathBits::signedBy(r, hx & 0x80000000u);
    }
    unsigned long long ux = MathBits::of(x), uy = MathBits::of(y);
    if (MathBits::isNaN(ux)) return x;
    if (MathBits::isNaN(uy)) return y;
    // A zero y answers the positive quiet NaN on the Microsoft runtime ("nan", measured: fmod(-1, 0)), an infinite x
    // its negative one ("-nan(ind)"); EDOM both ways.
    if (MathBits::isZero(uy)) return MathError::domainC99();
    if (MathBits::isInfinite(ux)) return MathError::domain();
    if (MathBits::isInfinite(uy) || MathBits::isZero(ux)) return x;
    if ((ux & MathBits::magnitudeMask()) < (uy & MathBits::magnitudeMask())) return x;
    UnpackedFloat m(ux, FloatFormat::binary64()), n(uy, FloatFormat::binary64());
    // x = mx * 2^ex and y = my * 2^ey, ex >= ey since |x| >= |y| and both significands are normalised.
    unsigned long long r = m.significand() % n.significand(), my = n.significand();
    int steps = m.exponent() - n.exponent();
    while (steps > 0 && r != 0) {
        int s = steps < 11 ? steps : 11;
        r = (r << s) % my;
        steps -= s;
    }
    if (r == 0) return MathBits::zero(m.negative());
    return MathBits::from(FloatPacker::pack(FloatFormat::binary64(), m.negative(), n.exponent(), r, false));
}

}  // namespace rts6x
