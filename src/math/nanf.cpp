// Spec: ISO C99 7.12.11.2 nanf - nan of the float as a double (RTS6x's nan, with its special values and errno), the
// answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" float nanf(const char *tag)
{
    return rts6x::FloatMath::narrow(nan(tag));
}
