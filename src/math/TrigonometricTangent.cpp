// Spec: ISO C 7.12.4.7 tan and F.9.1.7: tan(+-0) is +-0, tan(+-inf) a domain error. |x| = n pi/256 + t
// as in TrigonometricEvaluate.cpp, sin and cos of it from the table's row each as a head and a rest,
// and their quotient (-cos/sin in the odd quadrants) by a near reciprocal and one correction.

#include "Trigonometric.h"
#include "ArgumentReduction.h"
#include "MathBits.h"
#include "MathConstants.h"
#include "MathError.h"
#include "NewtonIteration.h"

namespace rts6x {

double Trigonometric::tangentSlow(double x)
{
    DoubleDouble r;
    int q = ArgumentReduction::reduce(x, r);
    DoubleDouble s = sineKernel(r), c = cosineKernel(r);
    if (q & 1) return -c.over(s).value();
    return s.over(c).value();
}

double Trigonometric::tangent(double x)
{
    union { double d; unsigned w[2]; } v;
    v.d = x;
    unsigned hx = v.w[1], ax = hx & 0x7FFFFFFFu;
    if (ax - 0x3E400000u >= 0x02800000u) {
        unsigned long long u = MathBits::of(x);
        if (MathBits::isNaN(u)) return x;
        if (MathBits::isInfinite(u)) return MathError::domain();
        if (ax < 0x3E400000u) return x;
        return tangentSlow(x);
    }
    double t = MathBits::signedBy(x, hx & 0x80000000u);
    v.d = t * MathConstants::twoFiftySixByPi + 6755399441055744.0;
    int n = (int)v.w[0];
    double kd = v.d - 6755399441055744.0;
    double y = t - kd * MathConstants::piBy256Part1;
    t = y - kd * MathConstants::piBy256Part2;
    double b = t - y;
    double u = ((y - (t - b)) - (kd * MathConstants::piBy256Part2 + b))
               - (kd * MathConstants::piBy256Part3 + kd * MathConstants::piBy256Part4);
    int j = n & 127, odd = n >> 7 & 1;
    // t itself is the answer or its reciprocal (j = 0): where it is tiny its rest is not enough.
    if (j == 0) {
        v.d = t;
        if ((v.w[1] & 0x7FFFFFFFu) < 0x3DA00000u) return tangentSlow(x);
    }
    const double *f = rows_ + 4 * j;
    double sine = f[0], cosine = f[2];
    // t's top 26 bits, so that its products with the row's heads are exact.
    double th = t * 134217729.0;
    th = th - (th - t);
    double tl = (t - th) + u;
    y = t * t;
    // sin(t + u) - t - u and cos(t + u) - 1.
    double ds = y * (t * (-0.16666666666666666 + y * (0.008333333333333333 + y * -0.0001984126984126984)) - 0.5 * u);
    double dc = y * (-0.5 + y * (0.041666666666666664 + y * -0.001388888888888889)) - t * u;
    double p = cosine * th, q = sine * th;
    double sh = sine + p, ch = cosine - q;
    double sl = (p - (sh - sine)) + (f[1] + (cosine * tl + f[3] * t) + ((sine + f[1]) * dc + (cosine + f[3]) * ds));
    double cl = ((cosine - ch) - q) + (f[3] - (sine * tl + f[1] * t) + ((cosine + f[3]) * dc - (sine + f[1]) * ds));
    double nh = odd ? ch : sh, nl = odd ? cl : sl, dh = odd ? sh : ch, dl = odd ? sl : cl;
    b = dh + dl;
    dl = (dh - b) + dl;
    // The quotient cut at 26 bits, then what is left of nh + nl over b.
    double r = NewtonIteration::approximate(b);
    double g = (nh + nl) * r;
    th = g * 134217729.0;
    th = th - (th - g);
    y = b * 134217729.0;
    y = y - (y - b);
    return MathBits::signedBy(th + (((nh - th * y) - th * (b - y)) + (nl - th * dl)) * r,
                              (hx & 0x80000000u) ^ (unsigned)odd << 31);
}

}  // namespace rts6x
