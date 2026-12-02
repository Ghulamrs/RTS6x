// Spec: ISO C99 7.12.12.3 fminf - fmin of the float as a double (RTS6x's fmin, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float fminf(float x, float y)
{
    return rts6x::FloatMath::narrow(fmin(x, y));
}
