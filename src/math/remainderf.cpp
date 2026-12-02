// Spec: ISO C99 7.12.10.2 remainderf - remainder of the float as a double (RTS6x's remainder, with its special values
// and errno), the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float remainderf(float x, float y)
{
    return rts6x::FloatMath::narrow(remainder(x, y));
}
