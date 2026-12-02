// Spec: ISO C99 7.12.9.7 llroundf - llround of the float as a double (RTS6x's llround, with its special values and
// errno), the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" long long llroundf(float x)
{
    return llround(x);
}
