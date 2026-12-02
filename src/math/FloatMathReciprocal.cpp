// Spec: 1/d by Newton's method, y <- y(2 - m y) on d's significand m in [1, 2): from NewtonIteration's seed, 1/m
// at the middle of m's bin of 1/128 (within 2^-8), three steps take the error below double's own rounding.

#include "FloatMath.h"
#include "MathBits.h"
#include "NewtonIteration.h"

namespace rts6x {

double FloatMath::reciprocal(double d)
{
    unsigned hi = MathBits::high(d);
    int e = (int)(hi >> 20 & 0x7FF) - 1023;
    double m = MathBits::fromWords((hi & 0x000FFFFFu) | 0x3FF00000u, MathBits::low(d));
    double y = NewtonIteration::seed_[hi >> 13 & 0x7F];
    y = y * (2.0 - m * y);
    y = y * (2.0 - m * y);
    y = y * (2.0 - m * y);
    y = MathBits::scaled(y, -e);
    return (hi & 0x80000000u) ? -y : y;
}

}  // namespace rts6x
