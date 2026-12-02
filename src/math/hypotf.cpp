// Spec: ISO C99 7.12.7.3 hypotf - hypot of the float as a double (RTS6x's hypot, with its special values and errno),
// rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float hypotf(float x, float y)
{
    return rts6x::FloatMath::narrow(hypot(x, y));
}
