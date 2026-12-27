// Spec: ISO C 7.12.4.4 atan2 - the smaller magnitude over the larger, and the quadrant.
// On the C674x ArcTangentArcTangent2.s does this; there it is the reference (make reference).
#if defined(RTS6X_REFERENCE) || !defined(__TMS320C6X__)

#include "ArcTangent.h"
#include "MathBits.h"
#include "MathConstants.h"

namespace rts6x {

double ArcTangent::arcTangent2(double y, double x)
{
    union { double d; unsigned w[2]; } v;
    v.d = y;
    unsigned hy = v.w[1];
    v.d = x;
    unsigned hx = v.w[1];
    // Both normal and finite, their exponents at most 60 apart, on the high words alone; else edge().
    unsigned ay = hy & 0x7FFFFFFFu, ax = hx & 0x7FFFFFFFu;
    if (ay - 0x00100000u >= 0x7FE00000u || ax - 0x00100000u >= 0x7FE00000u
        || (ay >> 20) - (ax >> 20) + 60u > 120u) return edge(y, x);
    int ey = (int)(hy >> 20 & 0x7FF), ex = (int)(hx >> 20 & 0x7FF);
    int top = ey > ex ? ey : ex;
    // Both scaled by one power of two, the larger into [1, 2), the smaller still normal.
    double d = MathBits::withHigh(x, (hx & 0x000FFFFFu) | (unsigned)(ex - top + 1023) << 20);
    double n = MathBits::withHigh(y, (hy & 0x000FFFFFu) | (unsigned)(ey - top + 1023) << 20);
    int swap = n > d;
    if (swap) { double larger = n; n = d; d = larger; }
    // atan(n/d), pi - it, pi/2 - it or pi/2 + it.
    unsigned xNegative = hx >> 31;
    d = swap ? ofRatio(n, d, MathConstants::halfPiHi, MathConstants::halfPiLo, !xNegative)
        : xNegative ? ofRatio(n, d, MathConstants::piHi, MathConstants::piLo, 1)
        : ofRatio(n, d, 0.0, 0.0, 0);
    return MathBits::signedBy(d, hy & 0x80000000u);
}

}  // namespace rts6x

#endif
