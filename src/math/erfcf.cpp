// Spec: ISO C99 7.12.8.2 erfcf - erfc of the float as a double (RTS6x's erfc, with its special values and errno),
// rounded once to a float, within half an ulp but where the double is within its own error of halfway.
#include <math.h>
#include "FloatMath.h"
extern "C" float erfcf(float x)
{
    return rts6x::FloatMath::narrow(erfc(x));
}
