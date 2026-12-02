// Spec: ISO C99 7.12.11.1 copysignf and F.9.8.1 - x's magnitude with y's sign, on the bits.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float copysignf(float x, float y)
{
    return FloatMath::fromBits((FloatMath::bits(x) & 0x7FFFFFFFu) | (FloatMath::bits(y) & 0x80000000u));
}
