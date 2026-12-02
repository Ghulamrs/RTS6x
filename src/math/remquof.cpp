// Spec: ISO C99 7.12.10.3 remquof - remquo of the float as a double (RTS6x's remquo, with its special values and
// errno), the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float remquof(float x, float y, int *q)
{
    return rts6x::FloatMath::narrow(remquo(x, y, q));
}
