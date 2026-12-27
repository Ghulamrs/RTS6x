// Spec: ISO C 7.12.4.3 atan and F.9.1.3: atan(+-0) is +-0, atan(+-inf) +-pi/2; above 1, atan x =
// pi/2 - atan(1/x). Below 2^-27 atan x rounds to x; above 2^60 to pi/2.
// On the C674x ArcTangentArcTangent.s does this; there it is the reference (make reference).
#if defined(RTS6X_REFERENCE) || !defined(__TMS320C6X__)

#include "ArcTangent.h"
#include "MathBits.h"
#include "MathConstants.h"

namespace rts6x {

double ArcTangent::arcTangent(double x)
{
    union { double d; unsigned w[2]; } v;
    v.d = x;
    unsigned hx = v.w[1], ax = hx & 0x7FFFFFFFu;
    if (ax - 0x3E400000u >= 0x05700000u) return arcTangentSpecial(x);
    unsigned sign = hx & 0x80000000u;
    if (ax < 0x3FF00000u) return MathBits::signedBy(ofRatio(MathBits::signedBy(x, sign), 1.0, 0.0, 0.0, 0), sign);
    // 1/|x| as 2^-e over the significand.
    double n = MathBits::withHigh(0.0, 0x7FE00000u - (ax & 0x7FF00000u));
    double d = MathBits::withHigh(x, (ax & 0x000FFFFFu) | 0x3FF00000u);
    return MathBits::signedBy(ofRatio(n, d, MathConstants::halfPiHi, MathConstants::halfPiLo, 1), sign);
}

}  // namespace rts6x

#endif
