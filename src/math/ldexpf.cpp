// Spec: ISO C99 7.12.6.6 ldexpf - ldexp of the float as a double (RTS6x's ldexp, with its special values and errno),
// rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float ldexpf(float x, int n)
{
    return rts6x::FloatMath::narrow(ldexp(x, n));
}
