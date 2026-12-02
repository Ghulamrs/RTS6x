// Spec: ISO C99 7.12.9.7 lroundf - lround of the float as a double (RTS6x's lround, with its special values and
// errno), the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" long lroundf(float x)
{
    return lround(x);
}
