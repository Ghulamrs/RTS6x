// Spec: ISO C 7.12.4.7 tan and F.9.1.7 - where TrigonometricTangent has no answer: a NaN itself, an infinity
// a domain error, below 2^-27 tan x rounded to x, and every other x by ArgumentReduction and the
// double-double kernels.

#include "Trigonometric.h"
#include "ArgumentReduction.h"
#include "MathBits.h"
#include "MathError.h"

namespace rts6x {

double Trigonometric::tangentSpecial(double x)
{
    unsigned long long u = MathBits::of(x);
    if (MathBits::isNaN(u)) return x;
    if (MathBits::isInfinite(u)) return MathError::domain();
    if (MathBits::below(x, -27)) return x;
    DoubleDouble r;
    int q = ArgumentReduction::reduce(x, r);
    DoubleDouble s = sineKernel(r), c = cosineKernel(r);
    if (q & 1) return -c.over(s).value();
    return s.over(c).value();
}

}  // namespace rts6x
