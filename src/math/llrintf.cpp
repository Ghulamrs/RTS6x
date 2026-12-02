// Spec: ISO C99 7.12.9.5 llrintf - llrint of the float as a double (RTS6x's llrint, with its special values and
// errno), the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" long long llrintf(float x)
{
    return llrint(x);
}
