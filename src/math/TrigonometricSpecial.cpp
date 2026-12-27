// Spec: ISO C 7.12.4.5 cos, 7.12.4.6 sin, F.9.1.5-6 - where TrigonometricEvaluate has no answer: a NaN
// itself, an infinity a domain error, below 2^-27 sin x rounded to x and cos x to 1, and every other x
// by ArgumentReduction and the double-double kernels.

#include "Trigonometric.h"
#include "MathBits.h"
#include "MathError.h"

namespace rts6x {

double Trigonometric::special(double x, int shift)
{
    unsigned long long u = MathBits::of(x);
    if (MathBits::isNaN(u)) return x;
    if (MathBits::isInfinite(u)) return MathError::domain();
    if (MathBits::below(x, -27)) return shift ? 1.0 : x;
    return slow(x, shift);
}

}  // namespace rts6x
