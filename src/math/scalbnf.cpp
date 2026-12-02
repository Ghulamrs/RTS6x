// Spec: ISO C99 7.12.6.13 scalbnf - scalbn of the float as a double (RTS6x's scalbn, with its special values and
// errno), rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float scalbnf(float x, int n)
{
    return rts6x::FloatMath::narrow(scalbn(x, n));
}
