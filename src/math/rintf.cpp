// Spec: ISO C99 7.12.9.4 rintf - rint of the float as a double (RTS6x's rint, with its special values and errno), the
// answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float rintf(float x)
{
    return rts6x::FloatMath::narrow(rint(x));
}
