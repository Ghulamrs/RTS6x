// Spec: ISO C99 7.12.9.3 nearbyintf - nearbyint of the float as a double (RTS6x's nearbyint, with its special values
// and errno), the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float nearbyintf(float x)
{
    return rts6x::FloatMath::narrow(nearbyint(x));
}
