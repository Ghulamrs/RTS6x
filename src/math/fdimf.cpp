// Spec: ISO C99 7.12.12.1 fdimf and F.9.9.1, as fdim gives it: a NaN argument passed back, else x - y rounded once
// as a float where x > y, and +0 where not.
#include <math.h>
extern "C" float fdimf(float x, float y)
{
    if (x != x) return x;
    if (y != y) return y;
    return x > y ? x - y : 0.0f;
}
