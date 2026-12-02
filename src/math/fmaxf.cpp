// Spec: ISO C99 7.12.12.2 fmaxf - fmax of the float as a double (RTS6x's fmax, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float fmaxf(float x, float y)
{
    return rts6x::FloatMath::narrow(fmax(x, y));
}
