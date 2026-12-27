// Spec: ISO C 7.12.4.3 atan and F.9.1.3 - where ArcTangentArcTangent has no answer: a NaN itself, below
// 2^-27 atan x rounded to x, and from 2^60 to pi/2.

#include "ArcTangent.h"
#include "MathBits.h"
#include "MathConstants.h"

namespace rts6x {

double ArcTangent::arcTangentSpecial(double x)
{
    unsigned hx = MathBits::high(x);
    if ((hx & 0x7FFFFFFFu) < 0x3E400000u || MathBits::isNaN(MathBits::of(x))) return x;
    return MathBits::signedBy(MathConstants::halfPiHi, hx & 0x80000000u);
}

}  // namespace rts6x
