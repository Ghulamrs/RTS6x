// Spec: ISO C99 7.12.7.2 fabsf and F.9.4.2 - x with its sign bit cleared, on the bits.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float fabsf(float x)
{
    return FloatMath::fromBits(FloatMath::bits(x) & 0x7FFFFFFFu);
}
