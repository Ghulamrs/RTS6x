// Spec: ISO C99 7.12.6.5 ilogbf - ilogb of the float as a double (RTS6x's ilogb, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" int ilogbf(float x)
{
    return ilogb(x);
}
