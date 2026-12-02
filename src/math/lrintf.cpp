// Spec: ISO C99 7.12.9.5 lrintf - lrint of the float as a double (RTS6x's lrint, with its special values and errno),
// the answer is a float's value, so exact.
#include <math.h>
#include "FloatMath.h"
extern "C" long lrintf(float x)
{
    return lrint(x);
}
