// Spec: ISO C99 7.12.6.13 scalblnf - scalbln of the float as a double (RTS6x's scalbln, with its special values and
// errno), rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float scalblnf(float x, long n)
{
    return rts6x::FloatMath::narrow(scalbln(x, n));
}
