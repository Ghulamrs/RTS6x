// Spec: ISO C99 7.12.6.3 expm1f - expm1 of the float as a double (RTS6x's expm1, with its special values and errno),
// rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float expm1f(float x)
{
    return rts6x::FloatMath::narrow(expm1(x));
}
