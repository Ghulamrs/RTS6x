// Spec: ISO C99 7.12.10.1 fmodf - fmod of the float as a double (RTS6x's fmod, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float fmodf(float x, float y)
{
    return rts6x::FloatMath::narrow(fmod(x, y));
}
