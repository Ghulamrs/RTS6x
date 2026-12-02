// Spec: ISO C99 7.12.6.4 frexpf - frexp of the float as a double (RTS6x's frexp, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float frexpf(float x, int *e)
{
    return rts6x::FloatMath::narrow(frexp(x, e));
}
