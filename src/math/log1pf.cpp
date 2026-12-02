// Spec: ISO C99 7.12.6.9 log1pf - log1p of the float as a double (RTS6x's log1p, with its special values and errno),
// rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float log1pf(float x)
{
    return rts6x::FloatMath::narrow(log1p(x));
}
