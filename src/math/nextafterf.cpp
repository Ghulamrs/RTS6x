// Spec: ISO C99 7.12.11.3 nextafterf and F.9.8.3, as nextafter gives it: a NaN for a NaN, y when x = y, the least
// subnormal of y's sign from a zero; otherwise one float on, on the bits. A step to an infinity, a subnormal or a
// zero is a range error (ERANGE), and so is the step from a zero.
#include <errno.h>
#include <math.h>
#include "FloatMath.h"
#include "../misc/ErrorNumber.h"
using rts6x::FloatMath;
extern "C" float nextafterf(float x, float y)
{
    if (x != x || y != y) return x + y;
    if (x == y) return y;
    unsigned u = FloatMath::bits(x);
    if (!(u & 0x7FFFFFFFu)) {
        rts6x::ErrorNumber::set(ERANGE);
        return FloatMath::fromBits((FloatMath::bits(y) & 0x80000000u) | 1);
    }
    unsigned v = (y > x) == !(u & 0x80000000u) ? u + 1 : u - 1;
    unsigned m = v & 0x7FFFFFFFu;
    if ((u & 0x7FFFFFFFu) < 0x7F800000u && (m >= 0x7F800000u || m < 0x00800000u)) rts6x::ErrorNumber::set(ERANGE);
    return FloatMath::fromBits(v);
}
