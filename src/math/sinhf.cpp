// Spec: ISO C99 7.12.5.5 sinhf - sinh of the float as a double (RTS6x's sinh, with its special values and errno),
// rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float sinhf(float x)
{
    return rts6x::FloatMath::narrow(sinh(x));
}
