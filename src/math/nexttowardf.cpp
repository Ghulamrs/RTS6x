// Spec: ISO C99 7.12.11.4 nexttowardf - nextafterf with the direction a long double, which on both targets is a
// double: the direction compared as a double, the step the float's.
#include <errno.h>
#include <math.h>
#include "FloatMath.h"
#include "../misc/ErrorNumber.h"
using rts6x::FloatMath;
extern "C" float nexttowardf(float x, long double y)
{
    double d = x, t = (double)y;
    if (d != d || t != t) return (float)(d + t);
    if (d == t) return (float)t;
    unsigned u = FloatMath::bits(x);
    if (!(u & 0x7FFFFFFFu)) {
        rts6x::ErrorNumber::set(ERANGE);
        return FloatMath::fromBits((t < 0.0 ? 0x80000000u : 0) | 1);
    }
    unsigned v = (t > d) == !(u & 0x80000000u) ? u + 1 : u - 1;
    unsigned m = v & 0x7FFFFFFFu;
    if ((u & 0x7FFFFFFFu) < 0x7F800000u && (m >= 0x7F800000u || m < 0x00800000u)) rts6x::ErrorNumber::set(ERANGE);
    return FloatMath::fromBits(v);
}
