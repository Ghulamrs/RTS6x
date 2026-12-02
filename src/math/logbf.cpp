// Spec: ISO C99 7.12.6.11 logbf - logb of the float as a double (RTS6x's logb, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float logbf(float x)
{
    return rts6x::FloatMath::narrow(logb(x));
}
